# Где искать файлы CCD 1

В Steam выберите **City Car Driving → Свойства → Установленные файлы → Обзор**. Все пути ниже начинаются в открывшейся папке игры.

| Путь | Использование |
| --- | --- |
| data/gui/Common/layouts/WindowPhone.layout | Оригинал телефона для монитора, 37 548 байт |
| export/gfxlib/cars/Car01/driver.n2 | Сцена водителя, кости и материалы |
| export/meshes/cars/Car01/driver.nvx2 | Геометрия водителя и руля |
| export/anims/cars/Car01/driver0.nax2 | Клип водителя, перед точкой цифра 0 |
| data/gamedata/cars/Car01/CarProperty.ini | Ссылки на модель и камеры, справочно |
| data/gamedata/cars/Car01/cameras.xml | Позиции камер, справочно |
| bin/win32/starter.exe | Цель для необязательной установки ReShade |

Телефону нужен только первый файл. Для водителя нужны три файла из export. Сборщик проверяет SHA-256 до генерации. При несовпадении версии возьмите свою резервную копию оригинала. Не заменяйте файлы другой машины и не переименовывайте WindowPhone.vr.layout.

## Дополнительная диагностика

Из PowerShell в папке исходников можно запустить `.\tools\Collect-CCD.ps1` и указать папку игры. Он собирает локальный ZIP с WindowPhone.layout, data/config/transportation.ini и data/config/passengers.ini. Для установки это не требуется. Скрипт ничего не отправляет. Не публикуйте файлы игры в Issues.

[Список поставки Steam](https://steamdb.info/depot/493491/) · [К установке](../START_RU.txt)
