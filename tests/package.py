"""Check the Pro Taxi City Car Driving distribution and package only mod files."""
import re
import struct
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / "Pro-Taxi-City-Car-Driving-0.1.zip"
FILES = ["CCD_Taxi.ini", "START_RU.txt", "reshade-shaders/Shaders/CCD_Taxi.fx",
         "reshade-shaders/Shaders/CCD_Light.fx", "reshade-shaders/Textures/CCD_Shift.png"]
preset = (ROOT / FILES[0]).read_text("utf-8").splitlines()
order = "CCD_Light@CCD_Light.fx,CCD_Taxi@CCD_Taxi.fx"
assert preset[:2] == ["Techniques=" + order, "TechniqueSorting=" + order]
for path in FILES[2:4]:
    shader = (ROOT / path).read_text("utf-8")
    assert "technique " + Path(path).stem in shader
    assert "Pro Taxi" in shader
assert 'source="CCD_Shift.png"' in (ROOT / FILES[2]).read_text("utf-8")
png = (ROOT / FILES[-1]).read_bytes()
assert png.startswith(b"\x89PNG\r\n\x1a\n") and struct.unpack(">II", png[16:24]) == (2048, 2048)
for doc in ROOT.rglob("*.md"):
    for link in re.findall(r'\]\(([^)]+)\)', doc.read_text("utf-8")):
        if not link.startswith("https://"):
            assert (doc.parent / link).is_file(), link
for name in ["WindowPhone.layout", "passengers.ini", "transportation.ini"]:
    assert name in (ROOT / "docs/game-files.md").read_text("utf-8")
    assert name in (ROOT / "tools/Collect-CCD.ps1").read_text("utf-8")
with ZipFile(PACKAGE, "w", ZIP_DEFLATED) as archive:
    for path in FILES:
        archive.write(ROOT / path, path)
with ZipFile(PACKAGE) as archive:
    assert archive.namelist() == FILES and archive.testzip() is None
print(PACKAGE.name, "OK")

# Independent distributions. Neither contains the old phone overlay.
packages = {
    "Pro-Taxi-Phone-Preview": {
        "phone/Build-Phone.ps1": "Build-Phone.ps1",
        "phone/README.md": "README.md",
    },
    "Pro-Taxi-Light": {
        "graphics/CCD_Light.ini": "CCD_Light.ini",
        "graphics/README.md": "README.md",
        FILES[3]: FILES[3],
    },
}
assert (ROOT / "graphics/CCD_Light.ini").read_text().splitlines()[:2] == [
    "Techniques=CCD_Light@CCD_Light.fx", "TechniqueSorting=CCD_Light@CCD_Light.fx"]
for product, paths in packages.items():
    destination = ROOT / (product + ".zip")
    with ZipFile(destination, "w", ZIP_DEFLATED) as archive:
        for path, target in paths.items():
            archive.write(ROOT / path, target)
    with ZipFile(destination) as archive:
        assert archive.namelist() == list(paths.values()) and archive.testzip() is None
        assert not any(name.endswith((".layout", "CCD_Taxi.fx", "CCD_Shift.png")) for name in archive.namelist())
    print(destination.name, "OK")
