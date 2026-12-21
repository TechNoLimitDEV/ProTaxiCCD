"""Local profiles and reversible deployment for CCD 1."""
import json
import os
import re
import tempfile
from hashlib import sha256
from pathlib import Path
from phone import build_phone as phone
from driver import build_driver as driver
from driver import coffee

BASE = Path(__file__).resolve().parent
HOME = Path(os.getenv("LOCALAPPDATA",str(Path.home()))) / "ProTaxiCCD"
EXE = Path("bin/win32/starter.exe")
CARS = Path("data/gamedata/cars")


def detect():
    import winreg
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER,r"Software\Valve\Steam") as k:
        steam=Path(winreg.QueryValueEx(k,"SteamPath")[0])
    vdf=steam/"steamapps/libraryfolders.vdf"
    roots=[steam]
    if vdf.exists():
        roots.extend(Path(x.replace("\\\\","\\")) for x in
                     re.findall(r'"path"\s+"([^"]+)"',vdf.read_text(encoding="utf8")))
    for root in roots:
        p=root/"steamapps/common/City Car Driving"
        if (p/EXE).is_file():
            return str(p)
    return ""


def cars(game):
    if not (game/EXE).is_file() or not (game/CARS).is_dir():
        raise ValueError("Выберите папку City Car Driving с bin и data.")
    names=sorted(p.name for p in (game/CARS).iterdir()
                 if p.is_dir() and (p/"CarProperty.ini").is_file())
    if not names:
        raise ValueError("В data/gamedata/cars нет машин с CarProperty.ini.")
    return names


def atomic(path,data):
    path.parent.mkdir(exist_ok=True,parents=True)
    fd,name=tempfile.mkstemp(dir=path.parent)
    try:
        with os.fdopen(fd,"wb") as fp:
            fp.write(data)
        os.replace(name,path)
    finally:
        Path(name).unlink(missing_ok=True)


def digest(data):
    return sha256(data).hexdigest() if data is not None else None


def read(path):
    return path.read_bytes() if path.is_file() else None


def backup(game):
    return HOME/digest(str(game.resolve()).casefold().encode())[:20]


GRAPHICS=Path("bin/win32/reshade-shaders/Shaders")
ALLOWED={phone.RELATIVE,driver.SCENE,driver.PROP,driver.MAP,coffee.CUP,coffee.MAP,coffee.ANIM}
ALLOWED.update(GRAPHICS/p for p in ["CCD_Smoke.fx","CCD_Light.fx","CCD_Coffee.fx"])


def update(game,skin=0,mode=0,fx=False):
    """Install a complete selection or restore the previous originals."""
    game=game.resolve()
    cars(game)
    store=backup(game)
    manifest=store/"installed.json"
    old=json.loads(manifest.read_text()) if manifest.exists() else {}
    current={}
    original={}
    for path in ALLOWED:
        target=game/path
        if not target.resolve().is_relative_to(game) or target.is_symlink():
            raise ValueError(str(target))
        current[path]=read(target)
        original[path]=current[path]
        if str(path) in old:
            installed,source=old[str(path)]
            if digest(current[path])!=installed:
                raise ValueError(f"Файл изменился после установки. Сохраните его и проверьте копии в {store}: {path}")
            original[path]=read(store/path) if source else None
            if digest(original[path])!=source:
                raise ValueError(f"Повреждена резервная копия {store/path}")
    desired={}
    if skin:
        raw=original[phone.RELATIVE] or b""
        if digest(raw)!=phone.PROFILE:
            raise ValueError("Нужен оригинальный WindowPhone.layout. Для независимых заказов отключите оформление.")
        xml=phone.skin(raw,styled=skin==1)
        phone.validate(raw,xml,skin==1)
        desired[phone.RELATIVE]=xml
    if mode:
        inputs={p:original[p] if p==driver.SCENE else read(game/p) for p in driver.PROFILE}
        if any(not val or digest(val)!=driver.PROFILE[p] for p,val in inputs.items()):
            raise ValueError("Другая версия водителя Car01. Выключите 3D. Кофе от первого лица доступен.")
        desired.update((driver.generate if mode==1 else coffee.generate)(inputs))
    if fx:
        for name in ['CCD_Light.fx','CCD_Smoke.fx','CCD_Coffee.fx']:
            desired[GRAPHICS/name]=(BASE/'graphics'/name).read_bytes()
    new={str(p):[digest(val),digest(original[p])] for p,val in desired.items()}
    for p in desired:
        if str(p) not in old and original[p] is not None:
            atomic(store/p,original[p])
    changed=[]
    def write(p,data):
        if data is None:
            (game/p).unlink(missing_ok=True)
        else:
            atomic(game/p,data)
    try:
        for p in sorted(ALLOWED):
            data=desired.get(p,original[p])
            if current[p]!=data:
                write(p,data)
                changed.append(p)
        if old or new:
            atomic(manifest,json.dumps(new).encode())
    except Exception:
        for p in reversed(changed):
            write(p,current[p])
        raise
    return len(changed)
