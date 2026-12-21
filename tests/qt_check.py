from pathlib import Path
import os,sys,tempfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
os.environ["QT_QPA_PLATFORM"]="offscreen"
import launcher as ui
import manager as m
from PySide6.QtWidgets import QApplication
app=QApplication([])
app.setStyleSheet(ui.STYLE)
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    m.HOME=root/'profiles'
    m.detect=lambda:str(root)
    for p in [m.EXE,m.CARS/'Car01/CarProperty.ini',m.CARS/'Car02/CarProperty.ini']:
        (root/p).parent.mkdir(parents=True,exist_ok=True)
        (root/p).touch()
    window=ui.Launcher()
    window.show()
    app.processEvents()
    window.coffee.setChecked(True)
    window.car.setCurrentIndex(1)
    assert not window.coffee.isChecked()
    window.car.setCurrentIndex(0)
    assert window.coffee.isChecked()
    window.note.setText("F6   Телефон     •     F7   Выбор заказа     •     F8   Действие")
    window.path.setText(r"D:\SteamLibrary\steamapps\common\City Car Driving")
    assert window.grab().save("Launcher.png")
    window.open_panel()
    app.processEvents()
    assert window.panel.grab().save("Dispatch.png")
    for i in range(5):
        window.panel.advance()
    assert window.panel.s.rides==1
    for i in range(24):
        window.cup.step(True)
    assert window.cup.grab().save("Cup.png")
    window.close()
    assert m.update(root,fx=True)==3
    assert m.update(root)==3
