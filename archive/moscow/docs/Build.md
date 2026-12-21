# Build and verification

## Portable core

From the repository root with Python 3.10+ and a C++20 compiler

```sh
mkdir -p build
python -m unittest discover -s tests -v
g++ -std=c++20 -Wall -Wextra -ISource/DPSCore/Public tests/shift.cpp -o build/shift
build/shift
```

City.h loads metric data and projects positions onto a linear route. Service.h owns the state machine, vehicle handling and NPC progression. The tests inject known drivers and move the player directly to interaction points to cover six decisions. They are not end-to-end keyboard tests. Evolution.h emits facade and crown meshes independently from rendering.

## Native road test

CMake 3.20+, Git, VS 2022 Desktop C++ x64 or GCC and X11/OpenGL development packages. First configure downloads raylib 5.5. Windows PowerShell from the repository root

```powershell
cmake -S . -B build -A x64 -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build build --parallel 3 --config Release
Copy-Item build/Release/DPSRoadTest.exe build/
Start-Process build/DPSRoadTest.exe
```

On Linux use the [CI recipe](../.github/workflows/native.yml). Launch from build for automatic captures with --capture. The runner sets up an equipped inspector via the same interaction methods and captures the live viewport. Native/Lighting.h contains the GLSL shader. Native/Scene.h draws building walls, street geometry and vehicles. Native/Game.cpp owns input, HUD and the local career file.

## Qt launcher

Qt 6.8.3, MSVC 2022 x64, Quick, QML, Windows deployment tools and Inno Setup 6. [Package workflow](../.github/workflows/package.yml) describes all commands. Preserve the payload folder. The offline installer hashes the distribution and the installed copy, then replaces differing files through QSaveFile. Hashes detect corruption. The local manifest has no publisher signature. Only run a trusted package. Online updates are not implemented.

## Unreal Engine

The separate C++ target requires Unreal Engine 5.9 and its compatible Visual Studio toolchain with the Windows SDK. Generate project files from DPSMoscow.uproject, build DPSMoscowEditor in Development Editor / Win64 and use Play on the default Entry map. APresnyaMode selects the patrol pawn and HUD. The pawn creates the scene from the packaged World data and engine primitives. Operate and CurrentPhase are available to Blueprints. This target is pending a real editor build, cooking and Windows playtesting. DX12, SM5 and Vulkan entries are build settings only. No claims of tested rendering paths, performance or compatibility.

Do not upload Engine sources, SDKs, secrets or Saved directories. Keep third-party data attribution with exports. Test both a clean and an expired document before changing the decision rules.
