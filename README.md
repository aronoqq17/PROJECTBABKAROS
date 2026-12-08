# Проект Бабка: Дорвались

Playable C++20 / raylib prototype for a 2D isometric-inspired village action game. It includes a preparation objective (take Lefondyai's gnome), an OMON wave, and a two-boss finale. Kasyan balances health and panic, Tuzlim steadies nearby allies, and Pudzhik is a damage-resistant tank.

## Repository layout

```text
.
├── CMakeLists.txt
├── README.md
├── assets/
│   ├── audio/README.md
│   └── shaders/heat_distortion.frag
├── include/
│   ├── AudioSystem.hpp
│   ├── Character.hpp
│   ├── Game.hpp
│   └── RenderSystem.hpp
└── src/
    ├── AudioSystem.cpp
    ├── Character.cpp
    ├── Game.cpp
    ├── RenderSystem.cpp
    └── main.cpp
```

## Build

Requires CMake 3.20+, a C++20 compiler, and raylib 5.x. CMake first looks for an installed raylib package and fetches raylib 5.5 from GitHub if it is not installed (disable with `-DBABKAROS_FETCH_RAYLIB=OFF`). raylib is a single linked library containing its core, shapes, textures, text, audio, models, and shader modules; this project does not use SFML.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/project_babkaros
```

On Windows, launch `build/Release/project_babkaros.exe` for a multi-configuration generator.

## Controls and progression

- **WASD / arrow keys:** move
- **Left Shift:** sprint (increases panic)
- **F / left mouse button:** melee attack against the nearest target in range
- **E:** take the garden gnome when standing close to it; this starts the OMON wave
- Clear the wave to trigger Babka and Ded. Defeat both to win; **Enter** or **Escape** exits the result screen.

The game uses procedurally drawn shapes so no art assets are required. Audio files are optional; see `assets/audio/README.md`. The Babka flame state drives the screen-space heat-warp and crimson shader pass.
