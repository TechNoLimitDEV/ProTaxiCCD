import hashlib
import sys
import unittest
from pathlib import Path
from struct import unpack_from
from tempfile import TemporaryDirectory
from unittest.mock import patch
from xml.etree import ElementTree as ET

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import build
from phone import build_phone as phone
from driver import build_driver as driver


def example():
    root = ET.Element('GUILayout')
    desktop = ET.SubElement(root,'Window',Name='WindowPhone/Desktop',Type='Root')
    for suffix in ('IconRuber','IconCarGo','RuberCaption','CarGoCaption'):
        node = ET.SubElement(desktop,'Window',Name=phone.DESKTOP+suffix,Type='Test')
        phone.properties(node, Visible='True', MousePassThroughEnabled='False')
    for prefix in (phone.APP,phone.CARGO):
        app = ET.SubElement(desktop,'Window',Name=prefix[:-1],Type='App')
        for key in ('LabelMenu','BackButton','StartButton','CheckBoxTemplate','LevelText',
                    'RapairInfoWindow/RepairInfoText','WindowProgressBar/Text',
                    'WindowProgressBar/Filling','LabelMessageText','PanelSubMenu','LabelSubMenu'):
            node=ET.SubElement(app,'Window',Name=prefix+key,Type='Widget')
            phone.properties(node, TextColours='sample', Visible='True')
        ET.SubElement(app,'Event',Name='Clicked',Function='TestEvent')
    return ET.tostring(root)


class Package(unittest.TestCase):
    def test_native(self):
        raw = example()
        for styled in (True,False):
            xml=phone.skin(raw,styled=styled)
            old,new=phone.validate(raw,xml,styled)
            self.assertEqual(new-old,30 if styled else 0)
            nodes=phone.index(phone.parse(xml))
            for prefix in (phone.APP,phone.CARGO):
                self.assertEqual(nodes[prefix[:-1]].find('Event').get('Function'),'TestEvent')
            self.assertIn(phone.BRAND,xml.decode())
            self.assertNotIn(b'ReShade',xml)
            broken=xml.replace(b'Visible" Value="True"',b'Visible" Value="False"',1)
            with self.assertRaises(ValueError):
                phone.validate(raw,broken,styled)

    def test_local_output(self):
        with TemporaryDirectory() as folder:
            target=Path(folder)
            game=target/'City Car Driving'
            layout=game/phone.RELATIVE
            layout.parent.mkdir(parents=True)
            raw=example()
            layout.write_bytes(raw)
            with self.assertRaises(ValueError):
                build.assemble(game,target,False)
            self.assertEqual(list(target.iterdir()),[game])
            with patch.object(phone,'PROFILE',hashlib.sha256(raw).hexdigest()):
                with self.assertRaises(ValueError):
                    build.assemble(game,game,False)
                out,note=build.assemble(game,target,True)
                self.assertTrue(note)
                self.assertFalse((out/'Driver-Car01').exists())
                for variant in ('Basic','Mod'):
                    self.assertTrue((out/variant/phone.RELATIVE).exists())
                self.assertTrue((out/'graphics/CCD_Smoke.fx').exists())
                self.assertTrue((out/'START_RU.txt').exists())
                self.assertEqual(layout.read_bytes(),raw)
                with self.assertRaises(FileExistsError):
                    phone.build(raw,out)

    def test_accessory(self):
        mesh=driver.cylinder(lambda p,normal=False:p)
        magic,groups,n,width,triangles=unpack_from('<4s4I',mesh)
        self.assertEqual((magic,groups,n,width,triangles),(b'2XVN',1,106,32,140))
        self.assertEqual(len(mesh),52+n*128+triangles*6)
        self.assertLess(max(unpack_from('<420H',mesh,52+n*128)),n)
        for i in range(n):
            self.assertEqual(unpack_from('<8f',mesh,52+128*i+96),(1,0,0,0,0,0,0,0))
        tex=driver.texture()
        self.assertEqual(tex[:4],b'DDS ')
        self.assertEqual(len(tex),128+128*16*4)
        with self.assertRaises(ValueError):
            driver.generate({driver.SCENE:b'wrong profile'})


if __name__=='__main__':
    unittest.main()
