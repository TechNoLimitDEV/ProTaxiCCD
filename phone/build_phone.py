"""Build the CCD monitor skin locally from an original WindowPhone.layout."""
import argparse
import hashlib
from pathlib import Path
from xml.etree import ElementTree as ET

PROFILE = "5c0085e1cfc3b31eac6cb827d88f8d851697fe83544903b8a07f7c62d333098f"
RELATIVE = Path("data/gui/Common/layouts/WindowPhone.layout")
DESKTOP = "WindowPhone/Desktop/"
APP = DESKTOP + "Ruber/"
BRAND = "Яндекс Такси"
INK = "20232B"
YELLOW = "FFDA21"
PLANE = "set:PhoneImageset image:CenterCenterDisplay"


def colour(rgb):
    return " ".join(f"{corner}:FF{rgb}" for corner in ("tl", "tr", "bl", "br"))


def properties(node, **entries):
    for key, value in entries.items():
        prop = node.find(f"./Property[@Name='{key}']")
        if prop is None:
            prop = ET.Element("Property", Name=key)
            # CEGUI properties must precede child windows.
            node.insert(len(node.findall("Property")), prop)
        prop.set("Value", value)


def rect(node, x, y, w, h):
    properties(node, UnifiedXPosition="{0,%d}" % x,
               UnifiedYPosition="{0,%d}" % y, UnifiedSize="{{0,%d},{0,%d}}" % (w, h))


SURFACE = "151922"
LIGHT = "F5F6F9"
CARGO = DESKTOP + "CarGo/"


def deco(parent, name, bounds, rgb, text="", size=10, before=None):
    """Non-interactive art. Hit testing stays with the existing CCD buttons."""
    kind = "PDDLook/StaticText" if text else "CommonLook/StaticImage"
    child = ET.Element("Window", Type=kind, Name="WindowPhone/ProTaxi/" + name)
    if before is not None:
        parent.insert(list(parent).index(before), child)
    else:
        parent.append(child)
    rect(child, *bounds)
    properties(child, FrameEnabled="False", BackgroundEnabled="False",
               MousePassThroughEnabled="True", RiseOnClick="False")
    if text:
        properties(child, Text=text, TextColours=colour(rgb), Font=f"pdd_{size}_font")
    else:
        properties(child, Image=PLANE, ImageColours=colour(rgb))
    return child


def checks(parent, name, x, y, size, rgb):
    for i,j in ((0,0), (1,1), (2,0)):
        deco(parent, name + str(i), (x+i*size, y+j*size, size, size), rgb)


def home(nodes):
    desktop = nodes["WindowPhone/Desktop"]
    bg = deco(desktop, "Home", (0,0,230,420), SURFACE, before=nodes[DESKTOP+"IconRuber"])
    checks(bg, "HomeMark", 21, 12, 5, YELLOW)
    deco(bg, "Wordmark", (42,8,113,19), "DDE2ED", "PRO TAXI", 8)
    deco(bg, "Heading", (20,43,194,34), LIGHT, "Перевозки", 18)
    deco(bg, "Prompt", (21,78,188,21), "ABB5C9", "Выберите сервис", 10)
    for taxi in (True, False):
        key = "Ruber" if taxi else "CarGo"
        name = "Ride" if taxi else "Load"
        icon, caption = nodes[DESKTOP+"Icon"+key], nodes[DESKTOP+key+"Caption"]
        top = 113 if taxi else 242
        fill = YELLOW if taxi else "303847"
        ink = SURFACE if taxi else LIGHT
        rect(icon, 19, top, 192, 117)
        face = deco(icon, name+"Face", (0,0,192,117), fill)
        if taxi:
            checks(face,"RideMark",14,16,10,ink)
        else:
            deco(face,"Parcel",(14,15,26,22),"FFAB65")
            deco(face,"Tape",(24,15,6,9),fill)
        deco(face,name+"Arrow",(160,9,27,29),ink,">",18)
        # A transparent caption lies above the card. Keep all of it clickable.
        rect(caption, 33, top+48, 167, 29)
        properties(caption, Text=BRAND if taxi else "CarGo", TextColours=colour(ink),
                   Font="pdd_13_font", HorzFormatting="WordWrapLeftAligned",
                   MousePassThroughEnabled="True")
        deco(face,name+"Type",(14,83,171,23),"544917" if taxi else "CBD2DF",
             "Поездки с пассажирами" if taxi else "Доставка грузов",8)
    deco(bg,"Divider",(20,380,190,1),"3D4453")
    deco(bg,"Footer",(20,388,194,21),"AEB7C7","CITY CAR DRIVING   /   01",8)


def service(nodes, taxi):
    prefix = APP if taxi else CARGO
    name = "Ride" if taxi else "Load"
    app = nodes[prefix[:-1]]
    title = nodes[prefix+"LabelMenu"]
    # Keep the original label bound even when CCD writes its own title.
    rect(title, 52, 31, 0, 0)
    header = deco(app,name+"Header",(0,18,230,50),YELLOW if taxi else "FFAB65",
                  before=nodes[prefix+"BackButton"])
    deco(header,name+"Title",(51,13,141,27),INK,BRAND if taxi else "CarGo",13)
    checks(header,name+"HeadMark",192,18,7,INK)
    properties(nodes[prefix+"PanelSubMenu"], Image=PLANE, ImageColours=colour(SURFACE))
    properties(nodes[prefix+"LabelSubMenu"], TextColours=colour("FFFFFF"),
               UnifiedSize="{{1,-16},{0,25}}")
    properties(nodes[prefix+"CheckBoxTemplate"],TextColours=colour("2B3546"))
    properties(nodes[prefix+"LevelText"],TextColours=colour(SURFACE))
    properties(nodes[prefix+"LabelMessageText"],TextColours=colour("AD263B"))
    # Retain CCD's controls and its clipping container for the dynamic fill.
    properties(nodes[prefix+"WindowProgressBar/Filling"], Image=PLANE,
               ImageColours=colour(YELLOW if taxi else "FFAB65"))
    properties(nodes[prefix+"WindowProgressBar/Text"], TextColours=colour("121820"))


def parse(raw):
    if len(raw) > 4*1024*1024 or b'<!DOCTYPE' in raw.upper():
        raise ValueError("Expected the unmodified CCD monitor layout")
    return ET.fromstring(raw.decode("utf-8-sig"), parser=ET.XMLParser(
        target=ET.TreeBuilder(insert_comments=True)))


def index(root):
    windows = list(root.iter("Window"))
    mapping = {node.attrib["Name"]: node for node in windows}
    if root.tag != "GUILayout" or len(windows) != len(mapping):
        raise ValueError("Invalid or ambiguous window tree")
    return mapping


def skin(raw, *, styled):
    root = parse(raw)
    nodes = index(root)
    if styled:
        home(nodes)
        service(nodes, True)
        service(nodes, False)
    else:
        caption = nodes[DESKTOP+"RuberCaption"]
        rect(caption, 14, 76, 54, 37)
        properties(caption, Text=BRAND, HorzFormatting="WordWrapCentred")
        title = nodes[APP+"LabelMenu"]
        properties(title, Text=BRAND, Font="pdd_13_font", TextColours=colour(INK))
        rect(title, 52, 31, 162, 27)
        for key in ("CheckBoxTemplate", "LevelText", "RapairInfoWindow/RepairInfoText"):
            properties(nodes[APP+key], TextColours=colour(INK))
    ET.indent(root, space="\t")
    xml = '<?xml version="1.0" encoding="UTF-8"?>\n\n' + ET.tostring(root, encoding="unicode") + '\n'
    return xml.replace("\n", "\r\n").encode("utf-8")


def snapshot(root):
    return {n.get("Name"): (n.get("Type"), parent.get("Name"),
            {p.get("Name"): p.get("Value") for p in n.findall("Property")})
            for parent in root.iter() for n in parent.findall("Window")}


def validate(raw, result, styled):
    original, modified = parse(raw), parse(result)
    index(modified)
    before, after = snapshot(original), snapshot(modified)
    for name, (kind, parent, attrs) in before.items():
        k, owner, changed = after[name]
        if k != kind or parent != owner:
            raise ValueError(f"Changed binding: {name}")
        editable = name.startswith(APP) or name == DESKTOP+"RuberCaption"
        if styled:
            editable |= name.startswith(CARGO) or name in [DESKTOP+k for k in
                          ("IconCarGo", "IconRuber", "CarGoCaption")]
        if not editable and attrs != changed:
            raise ValueError(f"Unexpected changes: {name}")
        for key in ("Visible", "MousePassThroughEnabled", "NormalImage", "HoverImage", "PushedImage"):
            if styled and key == "MousePassThroughEnabled" and name in (
                    DESKTOP+"RuberCaption", DESKTOP+"CarGoCaption"):
                if changed.get(key) != "True":
                    raise ValueError("Caption blocks an icon")
                continue
            if attrs.get(key) != changed.get(key):
                raise ValueError(f"Changed input or visibility: {name}")
    additions = after.keys() - before.keys()
    if bool(additions) != styled:
        raise ValueError("Unexpected decorative window count")
    for name in additions:
        if not name.startswith("WindowPhone/ProTaxi/") or after[name][2].get("MousePassThroughEnabled") != "True":
            raise ValueError("Decoration might intercept input")
    if after[DESKTOP+"RuberCaption"][2]["Text"] != BRAND:
        raise ValueError("Missing caption")
    return len(before), len(after)


def build(raw, folder):
    if hashlib.sha256(raw).hexdigest() != PROFILE:
        raise ValueError("Unsupported WindowPhone.layout. Use the original monitor version matching the profile.")
    outputs = {}
    for variant in ("Mod", "Basic"):
        data = skin(raw, styled=variant == "Mod")
        counts = validate(raw, data, variant == "Mod")
        outputs[folder / variant / RELATIVE] = data
        print(variant, *counts)
    folder.mkdir(parents=True, exist_ok=False)
    for path, data in outputs.items():
        path.parent.mkdir(parents=True)
        path.write_bytes(data)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("layout", type=Path)
    cli.add_argument("output", type=Path, help="A new folder outside the game")
    args = cli.parse_args()
    build(args.layout.read_bytes(), args.output)
