# TempleRun3D - Unified Temple Run Clone

A 3D endless runner game built by merging three separate game engine implementations:
- **not-another-temple-run** (Ahmad45123) - Lane-based gameplay, 3DS models
- **42run** (bshanae) - Skeletal animation, Assimp integration
- **splineRacer** (OMeyer973) - Game engine architecture, spline paths

## Features

- Auto-running 3D endless runner (3 lanes)
- Smooth lane transitions (A/D keys)
- Jump physics (Space)
- Obstacles and collectible coins
- Collision detection (AABB)
- Progressive difficulty
- Third-person camera with mouse control
- Modern OpenGL 3.3 Core Profile rendering
- Pause/resume (P key)
- Restart on game over (R key)

## Controls

- **A**: Move left lane
- **D**: Move right lane  
- **Space**: Jump
- **Mouse**: Look around
- **P**: Pause/Resume
- **R**: Restart (game over)
- **Esc**: Exit
- **F2**: FPS stats
- **F3**: Debug colliders

## Build

Prerequisites: CMake 3.16+, C++17 compiler (MSVC, GCC, Clang)

```bash
cd TempleRun3D
mkdir build && cd build
cmake .. -G "Visual Studio 16 2019"    # Windows (adjust version for your VS)
cmake --build . --config Release
```

Or on Linux/macOS:
```bash
cmake ..
make -j 4
```

## Run

```bash
./bin/TempleRun3D              # Linux/macOS
./bin/TempleRun3D.exe          # Windows
```

## Architecture

All source code is in `src/`:
- `core/` - Application, Game loop, Time, Config
- `input/` - InputManager (keyboard, mouse)
- `rendering/` - Shader, Mesh, Model, Texture, Lighting
- `animation/` - Skeletal animation (Animator, Bones)
- `player/` - Player entity and controller
- `camera/` - Camera systems
- `world/` - Track generation, ground segments
- `gameplay/` - Obstacles, coins, collision, scoring
- `ui/` - HUD, text rendering
- `audio/` - Audio system
- `resources/` - Asset loading

Shaders are in `shaders/`, assets in `assets/`.

## Dependencies (Auto-Fetched)

- GLFW 3.3 - Window & input
- GLAD - OpenGL loader
- GLM - Math library
- Assimp 5.0 - Model loading
- FreeType 2 - Font rendering

## Documentation

See `docs/`:
- `FILE_INVENTORY.md` - Detailed source analysis
- `MERGE_MAP.md` - Integration plan & decisions
- `ARCHITECTURE.md` - Design docs (in progress)
- `BUILD_FIX_LOG.md` - Build issues & fixes (in progress)

## Status

**Phase 1** ✅ - Scaffolding & planning complete
**Phase 2** 🚧 - Core implementation in progress  
**Phase 3** ⏳ - Runtime fixes & assets
**Phase 4** ⏳ - Polish & enhancement

## Known Limitations

- Audio not yet implemented
- Animation system framework only (no content)
- Basic rendering (no advanced shaders yet)
- No mobile support

## Attribution

Built by merging and unifying three student game projects. Original authors retain copyright to their contributions. See individual source repositories for details.
