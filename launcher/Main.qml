import QtQuick
import QtQuick.Window
import QtQuick.Dialogs
Window {
    id: win
    visible: true
    width: 940; height: 565
    minimumWidth: 810; minimumHeight: 535
    title: "DPS SIMULATOR Launcher"
    color:"#0b1321"
    property string stateText: service.check(false)
    FolderDialog {
        id: choose
        onAccepted: { service.select(selectedFolder); path.text=service.location(); win.stateText=service.check(false) }
    }
    component Caption: Text { color:"#f2f6ff"; font.family:"Segoe UI"; font.pixelSize:16 }
    Rectangle {
        width:parent.width; height:5
        gradient:Gradient { orientation: Gradient.Horizontal; GradientStop { position:0; color:"#358aff" } GradientStop { position:.68; color:"#163a88" } GradientStop { position:1; color:"#f03855" } }
    }
    Column {
        x:48; y:38; spacing:13
        Caption { text:"МОСКВА     /     ПРЕСНЕНСКАЯ НАБЕРЕЖНАЯ"; color:"#77b5ff"; font.letterSpacing:2; font.bold:true }
        Caption { text:"DPS SIMULATOR"; font.pixelSize:53; font.bold:true }
        Caption { text:"EVERY SHIFT TELLS A STORY."; color:"#92a4bc"; font.letterSpacing:2 }
    }
    Rectangle {
        x:48; y:204; width:win.width-96; height:138; radius:14; color:"#131f32"
        Column {
            x:24; y:18; spacing:9
            Caption { text:"Первая смена     /     Road Test     •     0.1.0-dev.1"; font.pixelSize:21; font.bold:true }
            Caption { text:"Тестовый клиент C++   •   855 м   •   один экипаж   •   офлайн"; color:"#bed3ef" }
            Caption { text:"E   принять смену      T   багажник      G   комплект      F   сесть за руль"; color:"#91a3bd" }
        }
    }
    Caption {
        x:48; y:365; text:"Папка игры    /    Изменить"; color:"#69abff"
        MouseArea { anchors.fill:parent; cursorShape:Qt.PointingHandCursor; onClicked:choose.open() }
    }
    Caption { id:path; x:48; y:392; width:win.width-110; text:service.location(); elide:Text.ElideMiddle; color:"#9eafc5" }
    Caption { x:48; y:win.height-82; text:"Версии на GitHub   ↗"; MouseArea { anchors.fill:parent; onClicked:service.news() } }
    Rectangle {
        anchors.right:parent.right; anchors.bottom:parent.bottom; anchors.margins:40
        width:Math.min(win.width-280,Math.max(260,action.implicitWidth+54)); height:64; radius:12
        color:mouse.containsMouse?"#418aff":"#2066df"
        Behavior on color { ColorAnimation { duration:160 } }
        Caption { id:action; anchors.centerIn:parent; text:win.stateText; font.bold:true; font.pixelSize:17 }
        MouseArea { id:mouse; anchors.fill:parent; hoverEnabled:true; cursorShape:Qt.PointingHandCursor
            onClicked:win.stateText=win.stateText==="ИГРАТЬ"?service.launch():service.check(true) }
    }
}
