# Pro Taxi City Car Driving

## Native phone experiment

[Pro Taxi Phone](phone/README.md) builds a local copy of a compatible CEGUI layout, changing supported Ruber captions and colors without replacing control names or event handlers. It has no ReShade dependency. [Pro Taxi Light](graphics/README.md) ships separately. Check the two Windows workflow artifacts for this branch. The layout builder is tested on synthetic fixtures only. There is no native implementation of the custom order list or fare logic yet.

## Previous overlay 0.1

The following preview and instructions describe the earlier overlay. Leave it disabled when testing the native layout.

An unofficial ReShade mod for the first **City Car Driving**. Pick a trip, confirm stops and track simulated earnings and ratings in a Russian-language driver phone. An optional SDR filter adds edge smoothing, detail control, highlight diffusion and color grading.

[Русский](README.md) · [Game files](docs/game-files.md) · [Development](docs/Build.md)

![Pro Taxi City Car Driving test render of offers, trip and payment](docs/pro-taxi.png)

## Install

1. Use **Code → Download ZIP** on the main branch and extract the archive. Earlier GitHub releases belong to the previous project.
2. Install [ReShade](https://reshade.me/) for `bin\win32\Starter.exe` with DirectX 11 or use your existing ReShade installation. Check compatibility before combining loaders.
3. Copy `reshade-shaders` and `CCD_Taxi.ini` next to the executable. Select the preset in ReShade, or enable **Pro Taxi | Light** before **Pro Taxi | Phone**.
4. Enter Free Driving. Close the ReShade menu. F6 toggles the phone, F7 cycles offers or map views, F8 confirms the highlighted action and F9 goes back, cancels or shows your shift summary.

For a real in-game passenger, start Ruber on the game's phone and select the first card in the mod. Follow the game's navigator and confirm trip stages manually. The other cards are role-playing scenarios without NPCs or automatic waypoints. The optional navigator mirror needs screen calibration. Earnings are session-only. No real taxi service is connected.

Target: Windows, CCD 1.5.9.x, DirectX 11, SDR monitor. Shader generation and software rendering have been tested on Linux. Windows gameplay remains unverified. The original Moscow simulator is preserved on `legacy/dps-moscow`.
