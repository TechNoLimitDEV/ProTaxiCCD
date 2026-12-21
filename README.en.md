# Pro Taxi City Car Driving

Version 0.3 for City Car Driving 1 on Windows, monitor mode. The Russian-language phone uses the original game controls. The yellow Яндекс Такси tile opens Ruber passenger jobs. CarGo remains available. CCD provides districts, passengers, rating and navigation. There is no live taxi service connection or separate dispatcher.

## Install the phone

1. Close CCD. In Steam open Properties → Installed Files → Browse. Back up `data\gui\Common\layouts\WindowPhone.layout` outside the game. Restore the stock file before building. Disable the old Pro Taxi | Phone overlay if installed.
2. If Mod and Basic are already present, skip this step. For a source download, extract the ZIP, install [Python 3.10+ with Tk](https://www.python.org/downloads/windows/) and run Build.cmd. Choose the game root, an output directory outside the game and whether to include the optional Car01 driver. The builder checks original files and opens the result. It never installs into CCD.
3. Merge **Mod/data** into the game root next to bin. Replace only WindowPhone.layout. In Free Driving open the regular phone, choose Яндекс Такси, select districts and start work. Check Back and CarGo.
4. If the skin fails, try **Basic/data** instead. Restore your backup to uninstall. Leave the VR layout unchanged.

## Optional components

- **Driver-Car01** is an experimental head-mounted cigarette for the supported Car01 only. Back up `export/gfxlib/cars/Car01/driver.n2`. Merge Driver-Car01/export into the game root. The prop stays visible on the driver. To undo, restore driver.n2 and remove only the new `export/meshes/cars/Car01/protaxi_tip.nvx2` and `export/texturesdds/cars/Car01/protaxi_tip.tga.dds`. Preserve any pre-existing files. There is no key-controlled hand gesture.
- **ReShade** is optional. For DX11 use [ReShade](https://reshade.me/) with bin/win32/starter.exe. Copy the desired .fx files from graphics to bin/win32/reshade-shaders/Shaders. Enable Light for grading or Cabin for first-person smoke. The optional CCD_Light.ini preset enables Light alone. Close ReShade, press F10 to toggle the screen effect, hold F11 and release to exhale. Disable it before changing views. Uncheck Show cigarette if the prop appears twice. Restore your prior preset and remove the added files to uninstall.

This is a test build. Offline structural and rendering checks do not establish in-game compatibility. See [Russian instructions](START_RU.txt) and [build notes](docs/Build.md).
