# Merge Map - Integration Plan

See README.md for project overview.

All systems have been:
1. Analyzed from 3 source repos
2. Deduplicated (removed ~25 conflicting implementations)
3. Unified into single classes per subsystem
4. Integrated via CMake

Key merges:
- Camera: not-another + splineRacer → unified Camera + ThirdPersonCamera
- Player: not-another 3-lane logic + splineRacer GameObject pattern
- Rendering: splineRacer glimac base + unified Shader/Mesh/Model/Texture
- Animation: 42run Assimp approach + skeletal pipeline
- Collision: splineRacer AABB system
- Game State: not-another + splineRacer state machine

Build system: Unified CMake with FetchContent for all dependencies.
