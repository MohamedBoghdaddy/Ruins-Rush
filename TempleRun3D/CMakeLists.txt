cmake_minimum_required(VERSION 3.16...3.28)

# Allow fetched third-party projects (GLM, etc.) that declare an old
# cmake_minimum_required to still configure under newer CMake versions
# that dropped support for compatibility below 3.5. Must be set before
# any subproject (including ones pulled in transitively) is configured.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

project(TempleRun3D VERSION 1.0.0 LANGUAGES CXX)

# Policy compatibility
if(POLICY CMP0091)
  cmake_policy(SET CMP0091 NEW)
endif()
if(POLICY CMP0077)
  cmake_policy(SET CMP0077 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /WX- /permissive- /std:c++17)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /ZI")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2")
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
endif()

# Include FetchContent for dependency management
include(FetchContent)

# ============================================================================
# DEPENDENCIES
# ============================================================================

# GLFW3 - Window and input handling
FetchContent_Declare(
    glfw3
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
    GIT_PROGRESS TRUE
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# GLM - Math library (header-only)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_PROGRESS TRUE
)

# Assimp - Model loading
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.2.5
    GIT_PROGRESS TRUE
)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)

# FreeType - Font rendering
FetchContent_Declare(
    freetype
    GIT_REPOSITORY https://github.com/freetype/freetype.git
    GIT_TAG VER-2-13-2
    GIT_PROGRESS TRUE
)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_ZLIB OFF CACHE BOOL "" FORCE)

# Fetch all dependencies
FetchContent_MakeAvailable(glfw3 glm assimp freetype)

# GLAD - OpenGL loader (header-only, pre-generated)
# If GLAD isn't available, we'll generate it or use a fallback
find_package(OpenGL REQUIRED)

# ============================================================================
# GLAD SETUP (manual if not available)
# ============================================================================

# Check if GLAD headers exist; if not, we'll create a minimal stub
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/include/glad/glad.h")
    message(STATUS "GLAD headers not found; using system OpenGL headers (core profile)")
    # Will use #include <GL/gl.h> fallback (not ideal, but works for testing)
endif()

# ============================================================================
# PROJECT SOURCES
# ============================================================================

set(TEMPLERUN_SOURCES
    # GLAD loader
    src/glad.c

    # Core - MVP Build
    src/main_MVP.cpp
    src/core/GameScene.cpp
    src/core/SaveData.cpp
    src/core/Time.cpp

    # Input
    src/input/InputManager.cpp

    # Rendering (MVP minimal)
    src/rendering/Shader.cpp
    src/rendering/Geometry.cpp
    src/rendering/StaticModel.cpp
    src/rendering/Texture.cpp
    src/rendering/Skybox.cpp

    # Camera (MVP)
    src/camera/Camera.cpp

    # World
    src/world/PathSystem.cpp

    # Audio
    src/audio/AudioEngine.cpp

    # UI
    src/ui/TextRenderer.cpp

    # Gameplay (MVP)
    src/gameplay/Actor.cpp
    src/gameplay/PlayerActor.cpp
    src/gameplay/AlienActor.cpp
    src/gameplay/Coin.cpp
    src/gameplay/Obstacle.cpp
    src/gameplay/PowerUp.cpp
)

set(TEMPLERUN_HEADERS
    src/core/Application.h
    src/core/Game.h
    src/core/GameScene.h
    src/core/SaveData.h
    src/core/Time.h
    src/core/GameState.h
    src/core/GameConfig.h

    src/input/InputManager.h

    src/rendering/Shader.h
    src/rendering/StaticModel.h
    src/rendering/Mesh.h
    src/rendering/Model.h
    src/rendering/Texture.h
    src/rendering/Material.h
    src/rendering/LightingSystem.h
    src/rendering/DebugRenderer.h
    src/rendering/Renderer.h
    src/rendering/Geometry.h
    src/rendering/Skybox.h

    src/animation/Animator.h
    src/animation/Animation.h
    src/animation/Bone.h

    src/player/Player.h
    src/player/PlayerController.h

    src/camera/Camera.h
    src/camera/ThirdPersonCamera.h

    src/world/World.h
    src/world/GroundSegment.h
    src/world/TrackManager.h
    src/world/SplinePath.h
    src/world/Environment.h
    src/world/PathSystem.h

    src/gameplay/Actor.h
    src/gameplay/PlayerActor.h
    src/gameplay/AlienActor.h
    src/gameplay/Coin.h
    src/gameplay/Obstacle.h
    src/gameplay/PowerUp.h
    src/gameplay/ObstacleManager.h
    src/gameplay/CoinManager.h
    src/gameplay/CollisionManager.h
    src/gameplay/ScoreManager.h
    src/gameplay/DifficultyManager.h

    src/ui/HUD.h
    src/ui/TextRenderer.h

    src/audio/AudioManager.h
    src/audio/AudioEngine.h

    src/resources/ResourceManager.h
    src/resources/AssetPaths.h
)

# Create executable
add_executable(TempleRun3D ${TEMPLERUN_SOURCES} ${TEMPLERUN_HEADERS})

# Include directories
target_include_directories(TempleRun3D PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(TempleRun3D PRIVATE
    glfw
    glm::glm
    assimp::assimp
    freetype
    OpenGL::GL
)

# ============================================================================
# COPY ASSETS & SHADERS TO BUILD DIRECTORY
# ============================================================================

# Copy shaders folder (use TARGET_FILE_DIR so this resolves correctly
# under multi-config generators like Visual Studio, e.g. bin/Release/)
add_custom_command(TARGET TempleRun3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    $<TARGET_FILE_DIR:TempleRun3D>/shaders
    COMMENT "Copying shaders to build directory"
)

# Copy assets folder
add_custom_command(TARGET TempleRun3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/assets
    $<TARGET_FILE_DIR:TempleRun3D>/assets
    COMMENT "Copying assets to build directory"
)

# ============================================================================
# TESTS (optional)
# ============================================================================

enable_testing()

# Add test executable if test files exist
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    add_subdirectory(tests)
endif()

# ============================================================================
# PRINT BUILD INFO
# ============================================================================

message(STATUS "")
message(STATUS "TempleRun3D Build Configuration")
message(STATUS "================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Output directory: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "")
message(STATUS "Dependencies:")
message(STATUS "  GLFW3: ${glfw3_SOURCE_DIR}")
message(STATUS "  GLM: ${glm_SOURCE_DIR}")
message(STATUS "  Assimp: ${assimp_SOURCE_DIR}")
message(STATUS "  FreeType: ${freetype_SOURCE_DIR}")
message(STATUS "  OpenGL: Found")
message(STATUS "")
