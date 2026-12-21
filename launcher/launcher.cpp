#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QFile>
#include <QSaveFile>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QCryptographicHash>
#include <QStorageInfo>
#include <QDesktopServices>
#include <QUrl>

class Installer : public QObject {
    Q_OBJECT
    QDir package{QCoreApplication::applicationDirPath()+"/payload"};
    QDir folder{QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/RoadTest"};
    QByteArray hash(QString path) const{
        QFile f(path);
        if(!f.open(QIODevice::ReadOnly))return {};
        QCryptographicHash h(QCryptographicHash::Sha256);
        if(!h.addData(&f))return {};
        return h.result().toHex();
    }
public:
    Q_INVOKABLE QString location()const{return QDir::toNativeSeparators(folder.absolutePath());}
    Q_INVOKABLE void select(QUrl u){if(u.isLocalFile())folder=QDir(u.toLocalFile()+"/DPS-RoadTest");}
    Q_INVOKABLE QString check(bool install){
        QFile sums(package.filePath("SHA256SUMS.txt"));
        if(!sums.open(QIODevice::ReadOnly))return "Отсутствует манифест поставки";
        auto manifest=sums.readAll().split('\n');
        QStringList files={"Presnya.dps","NOTICE.txt","raylib-license.txt","DPSRoadTest.exe"};
        if(install&&!folder.mkpath("."))return "Нет доступа к папке установки";
        for(auto name:files){
            QByteArray expected;
            for(auto line:manifest)if(line.trimmed().mid(66)==name.toUtf8())expected=line.left(64);
            QString from=package.filePath(name),to=folder.filePath(name);
            if(expected.size()!=64||hash(from)!=expected)return "Повреждён комплект поставки: "+name;
            if(hash(to)==expected)continue;
            if(!install)return folder.exists("DPSRoadTest.exe")?"ВОССТАНОВИТЬ":"УСТАНОВИТЬ";
            QFile input(from);QSaveFile output(to);
            if(!input.open(QIODevice::ReadOnly)||!output.open(QIODevice::WriteOnly)||
               output.write(input.readAll())!=input.size()||!output.commit()||hash(to)!=expected)
                return "Ошибка установки: "+name;
        }
        return "ИГРАТЬ";
    }
    Q_INVOKABLE QString launch(){
        auto status=check(false);
        if(status!="ИГРАТЬ")return status;
        return QProcess::startDetached(folder.filePath("DPSRoadTest.exe"),QStringList{},folder.absolutePath())?status:"Не удалось запустить игру";
    }
    Q_INVOKABLE void news(){QDesktopServices::openUrl(QUrl("https://github.com/TechNoLimitDEV/DPS-SIMULATOR/releases"));}
};
int main(int argc,char** argv){
    QGuiApplication app(argc,argv);
    app.setOrganizationName("TechNoLimitDEV");app.setApplicationName("DPSLauncher");
    Installer installer;
    if(app.arguments().contains("--verify-install"))return installer.check(true)=="ИГРАТЬ"?0:2;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("service",&installer);
    engine.load(QUrl("qrc:/Main.qml"));
    if(engine.rootObjects().isEmpty())return 1;
    return app.exec();
}
#include "launcher.moc"
