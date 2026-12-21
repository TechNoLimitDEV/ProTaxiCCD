"""Windows folder picker. Generate files outside CCD without touching the installation."""
from pathlib import Path
from shutil import copytree, copy2
from tempfile import mkdtemp
from phone.build_phone import build as phone, RELATIVE
from driver.build_driver import build as driver

BASE = Path(__file__).resolve().parent


def assemble(game, target, with_driver):
    game, target = game.resolve(), target.resolve()
    if target == game or game in target.parents:
        raise ValueError("Выберите папку для результата вне игры.")
    layout = game / RELATIVE
    if not layout.is_file():
        raise FileNotFoundError(layout)
    out = Path(mkdtemp(prefix="ProTaxi-0.3-", dir=target))
    try:
        phone(layout.read_bytes(), out / "Phone")
    except Exception:
        if not list(out.iterdir()):
            out.rmdir()
        raise
    for variant in ("Mod", "Basic"):
        (out / "Phone" / variant).rename(out / variant)
    (out / "Phone").rmdir()
    copytree(BASE / "graphics", out / "graphics")
    copy2(BASE / "START_RU.txt", out)
    note = ""
    if with_driver:
        try:
            driver(game, out / "Driver-Car01")
        except (OSError, ValueError) as error:
            note = f"\n\nМод водителя пропущен. {error}"
    return out, note


def main():
    from tkinter import Tk, filedialog, messagebox
    import os
    root = Tk()
    root.withdraw()
    title = "Pro Taxi City Car Driving 0.3"
    game = filedialog.askdirectory(title="Выберите папку City Car Driving с data и bin")
    if not game:
        return
    target = filedialog.askdirectory(title="Куда сохранить сборку? Выберите папку вне игры")
    if not target:
        return
    extra = messagebox.askyesno(title, "Также собрать экспериментальную 3D-модель сигареты для Car01?\n"
                                       "Игра и файлы водителя останутся без изменений.")
    try:
        out, note = assemble(Path(game), Path(target), extra)
    except (OSError, ValueError) as error:
        messagebox.showerror(title, f"Сборка прервана. Проверьте оригиналы файлов.\n{error}")
        return
    messagebox.showinfo(title, f"Телефон собран. Откройте START_RU.txt для установки.\n{out}{note}")
    if os.name == "nt":
        os.startfile(out)


if __name__ == "__main__":
    main()
