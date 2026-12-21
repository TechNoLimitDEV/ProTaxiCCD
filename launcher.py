import ctypes
import json
import os
import sys
from pathlib import Path
from PySide6.QtCore import Qt, QTimer, QPointF, QRectF
from PySide6.QtGui import QColor, QPainter, QPen, QLinearGradient, QFont, QPixmap, QIcon, QFontDatabase, QFontMetrics
from PySide6.QtWidgets import (QApplication,QWidget,QLabel,QComboBox,QPushButton,
    QHBoxLayout,QVBoxLayout,QLineEdit,QFileDialog,QCheckBox,QMessageBox,QFrame)
import manager as m
from taxi import Shift,STOPS,POINTS

STYLE="""
QWidget{background:#101219;color:#f6f7fc;font-family:'Inter';font-size:14px}
QFrame#card{background:#1b1f2a;border:1px solid #303543;border-radius:18px}
QLabel,QCheckBox{background:transparent}
QLabel#muted{color:#aeb7ca;font-size:13px}
QLabel#title{font-size:26px;font-weight:700}
QLabel#tag{font-size:13px;font-weight:700;color:#ffda26}
QPushButton,QLineEdit,QComboBox{background:#282e3b;border:1px solid #383f51;border-radius:10px;padding:10px}
QPushButton{font-weight:700} QPushButton:hover{background:#3c4559}
QPushButton#primary{background:#ffda26;color:#151922;border:0;font-weight:700}
QPushButton#primary:hover{background:#ffe873}
QCheckBox{spacing:9px;padding:5px 0} QCheckBox::indicator{width:18px;height:18px;background:#343c4d;border-radius:5px}
QCheckBox::indicator:checked{background:#ffda26;border:4px solid #544a22;width:10px;height:10px}
QComboBox{padding:5px 12px;min-height:27px}
QComboBox::drop-down{width:26px;border:none}
QComboBox QAbstractItemView{background:#222733;selection-background-color:#424961}
"""
FLAGS=Qt.Tool|Qt.FramelessWindowHint|Qt.WindowStaysOnTopHint


def configure(app):
    app.setStyle("Fusion")
    for file in sorted((m.BASE/"assets").glob("Inter*.ttf")):
        QFontDatabase.addApplicationFontFromData(file.read_bytes())
    app.setFont(QFont("Inter",10))
    app.setStyleSheet(STYLE)
    app.setWindowIcon(QIcon(str(m.BASE/"assets/ProTaxi.ico")))


def check_text(widget):
    for child in widget.findChildren(QWidget):
        if not child.isVisible() or not isinstance(child,(QLabel,QComboBox,QCheckBox,QPushButton)):
            continue
        text=child.currentText() if isinstance(child,QComboBox) else child.text()
        metrics=child.fontMetrics()
        assert all(metrics.inFont(ch) for ch in text if not ch.isspace()), (text,child.fontInfo().family())
        if isinstance(child,(QPushButton,QCheckBox,QComboBox)):
            assert child.height()>=metrics.height()+4, (text,child.height())
            assert child.width()>=max(metrics.horizontalAdvance(line) for line in text.split("\n"))+12,text


def label(layout,text,kind=""):
    w=QLabel(text)
    w.setObjectName(kind)
    w.setWordWrap(kind=="muted")
    layout.addWidget(w)
    return w


def button(layout,text,action,primary=False):
    b=QPushButton(text)
    b.setMinimumHeight(40)
    b.setCursor(Qt.PointingHandCursor)
    b.clicked.connect(action)
    if primary:
        b.setObjectName("primary")
    layout.addWidget(b)
    return b


def row(layout):
    box=QHBoxLayout()
    layout.addLayout(box)
    return box


class Map(QWidget):
    def __init__(self,shift):
        super().__init__()
        self.shift=shift
        self.setFixedSize(336,130)

    def paintEvent(self,event):
        p=QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.setBrush(QColor("#222936"))
        p.setPen(Qt.NoPen)
        p.drawRoundedRect(self.rect(),14,14)
        a,b=self.shift.jobs[self.shift.index]
        x,y=POINTS[a]
        u,v=POINTS[b]
        p.setPen(QPen(QColor("#394151"),2))
        for j in range(-60,410,45):
            p.drawLine(j,0,j-56,130)
        for j in range(10,170,36):
            p.drawLine(0,j,336,j-32)
        p.setPen(QPen(QColor("#ffda26"),5))
        p.drawPolyline([QPointF(x,y),QPointF((x+u)/2,y),QPointF((x+u)/2,v),QPointF(u,v)])
        for xx,yy,t in [(x,y,"A"),(u,v,"Б")]:
            p.setPen(Qt.NoPen)
            p.setBrush(QColor("#ffda26" if t=="A" else "#ffffff"))
            p.drawEllipse(QPointF(xx,yy),13,13)
            p.setPen(QColor("#101219"))
            p.drawText(QRectF(xx-12,yy-12,24,24),Qt.AlignCenter,t)
        p.end()


class Dispatch(QWidget):
    def __init__(self):
        super().__init__(None,FLAGS)
        self.setWindowTitle("Pro Taxi · Смена")
        self.setFixedWidth(380)
        self.s=Shift()
        v=QVBoxLayout(self)
        v.setContentsMargins(22,20,22,20)
        v.setSpacing(9)
        top=row(v)
        label(top,"ЯНДЕКС ТАКСИ","tag")
        button(top,"Скрыть  F6",self.hide)
        self.balance=label(v,"","title")
        self.status=label(v,"","muted")
        self.map=Map(self.s)
        v.addWidget(self.map)
        self.routes=[button(v,"",lambda _,i=i:self.choose(i)) for i in range(3)]
        self.detail=label(v,"")
        self.action=button(v,"",self.advance,True)
        self.extra=button(v,"",self.other)
        label(v,"Укажите точку на карте CCD вручную.","muted")
        self.refresh()
        self.move(20,14)

    def choose(self,i):
        self.s.index=i
        self.refresh()

    def other(self):
        if self.s.stage:
            self.s.cancel()
        else:
            self.s.refresh()
        self.refresh()

    def advance(self):
        self.s.advance()
        self.refresh()

    def refresh(self):
        s=self.s
        a,b=s.jobs[s.index]
        self.balance.setText(f"{s.total} ₽   ·   Поездок {s.rides}")
        self.status.setText(["Выбор заказа   ·   F7","Подача","Ожидание пассажира","В пути","Оплата зачислена"][s.stage])
        for i,(x,y) in enumerate(s.jobs):
            w=self.routes[i]
            w.setVisible(s.stage==0)
            w.setText(f"{STOPS[x]} → {STOPS[y]}")
            w.setMinimumHeight(42)
            w.setStyleSheet("font-size:13px;padding:5px;"+("border:2px solid #ffda26;color:#ffda26" if i==s.index else ""))
        self.detail.setText((f"А   {STOPS[a]}\nБ   {STOPS[b]}\n" if s.stage else "") + f"Стоимость поездки    {s.price} ₽")
        self.action.setText("F8    "+["Принять","Я на месте","Начать поездку","Завершить","К заказам"][s.stage])
        self.extra.setText("Отменить заказ" if s.stage else "Обновить список")
        self.extra.setVisible(s.stage!=4)
        self.map.update()
        self.layout().activate()
        self.resize(self.width(),self.layout().sizeHint().height())


class Cup(QWidget):
    def __init__(self):
        super().__init__(None,FLAGS|Qt.WindowTransparentForInput|Qt.WindowDoesNotAcceptFocus)
        self.setAttribute(Qt.WA_TranslucentBackground)
        self.setAttribute(Qt.WA_ShowWithoutActivating)
        self.setFixedSize(320,400)
        self.k=0

    def step(self,held):
        self.k=max(0,min(1,self.k+(.046 if held else -.06)))
        if not self.k:
            self.hide()
            return
        r=QApplication.primaryScreen().geometry()
        k=self.k*self.k*(3-2*self.k)
        self.move(int(r.center().x()-160+180*(1-k)),int(r.bottom()-265*k))
        self.show()
        self.update()

    def paintEvent(self,event):
        p=QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.translate(160,80)
        p.rotate(-16*(1-self.k))
        p.setPen(Qt.NoPen)
        for top,bottom,w,h,colors in [(0,285,101,79,["#796858","#fff9eb","#c7b698"]),
                                    (74,232,98,88,["#bf780b","#ffdd2c","#c19208"])]:
            g=QLinearGradient(-w,0,w,0)
            for i,c in enumerate(colors):
                g.setColorAt(i/2,QColor(c))
            p.setBrush(g)
            p.drawPolygon([QPointF(-w,top),QPointF(w,top),QPointF(h,bottom),QPointF(-h,bottom)])
        p.setBrush(QColor("#17181c"))
        for i in range(-4,4):
            p.drawRect(i*20,114+(i%2)*20,20,20)
        dy=25+34*self.k
        for y,r,c in [(16,110,"#111217"),(0,110,"#34363b"),(0,103,"#16191e"),(0,92,"#41454b"),(0,88,"#22252a")]:
            p.setBrush(QColor(c))
            p.drawEllipse(QPointF(0,y),r,dy*r/110)
        p.setBrush(QColor("#08090a"))
        p.drawEllipse(QPointF(0,dy*.62),21,5)
        p.end()


class Launcher(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Pro Taxi City Car Driving  •  0.4.1")
        self.setMinimumWidth(900)
        self.panel=Dispatch()
        self.cup=Cup()
        self.active=False
        self.previous=set()
        self.conf=m.HOME/"profiles.json"
        self.data=json.loads(self.conf.read_text(encoding="utf8")) if self.conf.exists() else {}
        v=QVBoxLayout(self)
        v.setContentsMargins(28,24,28,24)
        v.setSpacing(14)
        heading=row(v)
        logo=QLabel()
        logo.setPixmap(QApplication.windowIcon().pixmap(56,56))
        heading.addWidget(logo)
        heading.addSpacing(6)
        text=QVBoxLayout()
        heading.addLayout(text,1)
        label(text,"PRO TAXI   /   CITY CAR DRIVING","tag")
        label(text,"Подготовка к смене","title")
        button(heading,"Инструкция",lambda:os.startfile(m.BASE/"START_RU.txt"))
        label(v,"Папка игры","tag")
        path=row(v)
        self.path=QLineEdit(self.data.get("path",""))
        self.path.setPlaceholderText("Выберите папку City Car Driving")
        path.addWidget(self.path)
        button(path,"Обзор",self.browse)
        button(path,"Найти в Steam",self.auto)
        content=row(v)
        content.setSpacing(16)
        def card(title):
            frame=QFrame()
            frame.setObjectName("card")
            content.addWidget(frame,1)
            box=QVBoxLayout(frame)
            box.setContentsMargins(20,18,20,18)
            box.setSpacing(10)
            label(box,title,"tag")
            return box
        left=card("Автомобиль")
        self.car=QComboBox()
        left.addWidget(self.car)
        self.coffee=QCheckBox("Кофе в салоне   ·   удерживайте F9")
        left.addWidget(self.coffee)
        label(left,"Выберите ту же машину в игре. Настройка кофе сохраняется для каждой машины.","muted")
        left.addStretch()
        label(left,"Управление сменой","tag")
        for key,caption in [("F6","Показать или скрыть диспетчер"),("F7","Выбрать следующий заказ"),("F8","Подтвердить действие")]:
            line=row(left)
            label(line,key,"tag").setFixedWidth(32)
            label(line,caption)
        right=card("Дополнения для игры")
        self.skin=QComboBox()
        self.skin.addItems(["Телефон CCD без изменений","Новый вид Ruber и CarGo","Упрощённый вид Ruber"])
        right.addWidget(self.skin)
        self.driver=QComboBox()
        self.driver.addItems(["Водитель без изменений","Car01  ·  Сигарета","Car01  ·  Кофе в правой руке"])
        right.addWidget(self.driver)
        self.fx=QCheckBox("Скопировать эффекты ReShade")
        right.addWidget(self.fx)
        label(right,"Перед установкой или восстановлением файлов закройте игру.","muted")
        right.addStretch()
        actions=row(right)
        button(actions,"Применить",lambda:self.install(False))
        button(actions,"Восстановить",lambda:self.install(True))
        self.note=label(v,"Укажите папку игры или запустите диспетчер отдельно.","muted")
        bottom=row(v)
        button(bottom,"Открыть диспетчер",self.open_panel)
        button(bottom,"Запустить через Steam",self.run_game,True)
        self.path.editingFinished.connect(self.scan)
        self.car.currentTextChanged.connect(self.profile)
        self.coffee.toggled.connect(self.save)
        if self.path.text():
            self.scan()
        elif sys.platform=="win32":
            self.auto()
        self.timer=QTimer(self)
        self.timer.timeout.connect(self.tick)
        if sys.platform=="win32":
            self.timer.start(32)

    def auto(self):
        try:
            value=m.detect()
        except OSError:
            value=""
        if value:
            self.path.setText(value)
            self.scan()
        else:
            self.note.setText("Steam не найден. Нажмите «Обзор» и выберите папку CCD.")

    def browse(self):
        value=QFileDialog.getExistingDirectory(self,"Папка City Car Driving")
        if value:
            self.path.setText(value)
            self.scan()

    def scan(self):
        self.car.clear()
        try:
            names=m.cars(Path(self.path.text()))
            self.car.blockSignals(True)
            self.car.addItems(names)
            self.car.setCurrentText(self.data.get("last","Car01"))
            self.car.blockSignals(False)
            manifest=m.backup(Path(self.path.text()))/"installed.json"
            installed=json.loads(manifest.read_text()) if manifest.is_file() else {}
            self.skin.setCurrentIndex(max(1,self.data.get("skin",1)) if str(m.phone.RELATIVE) in installed else 0)
            self.driver.setCurrentIndex(2 if str(m.coffee.ANIM) in installed else int(str(m.driver.PROP) in installed))
            self.fx.setChecked(str(m.GRAPHICS/"CCD_Light.fx") in installed)
            self.profile()
            self.note.setText(f"Машин найдено: {len(names)}. Для работы диспетчера дополнения не нужны.")
        except (OSError,ValueError) as e:
            self.note.setText(str(e))

    def profile(self):
        self.coffee.blockSignals(True)
        self.coffee.setChecked(self.data.get("coffee",{}).get(self.car.currentText(),False))
        self.coffee.blockSignals(False)
        self.save()

    def save(self):
        name=self.car.currentText()
        if name:
            self.data.update(path=self.path.text(),last=name)
            self.data.setdefault("coffee",{})[name]=self.coffee.isChecked()
            m.atomic(self.conf,json.dumps(self.data).encode())

    def install(self,restore):
        try:
            if QMessageBox.question(self,"Файлы CCD","Закройте CCD. "+("Вернуть оригиналы?" if restore else
                "Применить выбранные дополнения? Отключённые будут восстановлены из копий."))!=QMessageBox.Yes:
                return
            args=() if restore else (self.skin.currentIndex(),self.driver.currentIndex(),self.fx.isChecked())
            n=m.update(Path(self.path.text()),*args)
            if restore:
                self.skin.setCurrentIndex(0)
                self.driver.setCurrentIndex(0)
                self.fx.setChecked(False)
            self.data["skin"]=self.skin.currentIndex()
            self.save()
            self.note.setText(f"Изменено файлов: {n}. Копии в %LOCALAPPDATA%\\ProTaxiCCD.")
        except Exception as e:
            QMessageBox.warning(self,"Установка",str(e))

    def open_panel(self):
        self.active=True
        self.panel.show()

    def run_game(self):
        try:
            m.cars(Path(self.path.text()))
            self.save()
            os.startfile("steam://rungameid/493490")
            self.active=True
            self.showMinimized()
        except (OSError,ValueError) as e:
            self.note.setText(str(e))

    def tick(self):
        if not self.active:
            return
        api=ctypes.windll.user32
        api.GetForegroundWindow.restype=ctypes.c_void_p
        title=ctypes.create_unicode_buffer(256)
        api.GetWindowTextW(ctypes.c_void_p(api.GetForegroundWindow()),title,256)
        focused="city car driving" in title.value.lower() or self.panel.isActiveWindow()
        keys={k for k in range(117,121) if api.GetAsyncKeyState(k)&0x8000} if focused else set()
        hits=keys-self.previous
        self.previous=keys
        if 117 in hits:
            self.panel.setVisible(not self.panel.isVisible())
        if self.panel.isVisible():
            if 118 in hits:
                self.panel.s.select()
                self.panel.refresh()
            if 119 in hits:
                self.panel.advance()
        if self.cup.k or 120 in keys:
            self.cup.step(120 in keys and self.coffee.isChecked())

    def closeEvent(self,event):
        self.timer.stop()
        self.panel.close()
        self.cup.close()
        super().closeEvent(event)


if __name__=="__main__":
    test="--self-test" in sys.argv
    if test:
        os.environ["QT_QPA_PLATFORM"]="windows" if sys.platform=="win32" else "offscreen"
    if sys.platform=="win32":
        ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID("ProTaxiCCD.Launcher")
    app=QApplication(sys.argv)
    configure(app)
    if test:
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            m.HOME=Path(tmp)
            m.detect=lambda:""
            window=Launcher()
            window.show()
            app.processEvents()
            check_text(window)
            assert not app.windowIcon().pixmap(32,32).isNull()
            assert not window.grab().isNull()
            assert (m.BASE/"docs/phone.png").exists()
            assert (m.BASE/"graphics/CCD_Coffee.fx").exists()
            window.close()
        sys.exit(0)
    launcher=Launcher()
    launcher.show()
    sys.exit(app.exec())
