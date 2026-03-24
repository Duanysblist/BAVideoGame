# Bionic Apocalypse

A 2D RPG built in **C++** with **SDL2** as part of a 4-student agile team for the Game Design course at William & Mary.

![Gameplay Screenshot](https://user-images.githubusercontent.com/33470234/219825620-c702cbc9-0322-4d2d-b306-e7cc9c56c81b.png)

## About the Game

Bionic Apocalypse is a post-apocalyptic RPG where the player explores a ruined world, scavenges resources, crafts weapons, and battles enemies in turn-based combat. The game features an open 48-room map divided into themed zones, a resource economy that feeds into weapon crafting, and a story told through cutscenes.

**4,800+ lines of C++** · **313 commits** · **Cross-platform (Linux, Windows, Mac)**

## Technical Highlights

### Collision Detection (`CollisionDetector.cpp` — 470 lines)
- Grid-based spatial mapping: the player's four corners are independently mapped to cells in each scene's 10×18 grid
- Handles wall collisions, resource pickups (6 types + 3 key items), and obstacle detection
- AABB (axis-aligned bounding box) detection for player-enemy collisions
- Boundary clamping to prevent out-of-bounds access

### Turn-Based Combat System (`bionic_apocalypse_battlelogic.cpp` — 227 lines)
- **12 player moves** with resource-cost requirements tied to the crafting/inventory system
- Crafting-based weapon progression: Crowbar → Throwing Knives → Electric Crowbar → Tactical Nuke → Large Nuke
- Status effects: damage-over-time (Molotov, Nuclear Projectile), armor/blocking, enemy debuff with stun chance (Electric Net)
- Time Bomb mechanic with 3-turn countdown and bomb stacking
- Random loot drop system on victory
- Three enemy types: Normal, Tank (high HP/low damage), Glass Cannon (low HP/high damage)

### Scene & Map System (`Scene.cpp`, `bionic_apocalypse_main.cpp`)
- 8×6 grid of scenes (48 rooms), each with a 10×18 tile layout
- Four themed zones with zone-based resource distribution and configurable spawn probability
- Screen-edge transitions between rooms with player position preservation
- Visit tracking per scene to control resource regeneration

### Renderer (`bionic_apocalypse_renderer.cpp` — 1,054 lines)
- SDL2 window management with hardware-accelerated rendering
- Texture loading and sprite animation (walk cycles, directional facing)
- Cutscene system with sequential frame advancement
- Battle UI with move selection, damage display, and health bars
- HUD showing inventory, health, and resource counts
- Interactive map overlay

### Player Systems (`bionic_apocalypse_player.cpp` — 378 lines)
- Dual inventory system: regular resources (scrap metal, rags, oil, power source, wire, nuclear waste) and key items
- Move availability dynamically determined by current inventory
- Overworld healing via Bandages and Tourniquets (resource-consuming)
- Delta-time movement with directional state tracking

## Architecture

```
include/                          # Header files
├── CollisionDetector.h           # Collision detection interface
├── Scene.h                       # Scene/map data structures
├── bionic_apocalypse_battlelogic.h
├── bionic_apocalypse_constants.h # Game configuration (813 lines of constants)
├── bionic_apocalypse_enemy.h     # Enemy class with type system
├── bionic_apocalypse_player.h    # Player class with inventory
└── bionic_apocalypse_renderer.h  # Rendering interface

src/                              # Implementation files
├── CollisionDetector.cpp         # Grid-based collision (470 lines)
├── Scene.cpp                     # Scene management (294 lines)
├── bionic_apocalypse_battlelogic.cpp  # Combat system (227 lines)
├── bionic_apocalypse_enemy.cpp   # Enemy AI and types (145 lines)
├── bionic_apocalypse_player.cpp  # Player mechanics (378 lines)
└── bionic_apocalypse_renderer.cpp # SDL2 rendering (1,054 lines)

bin/
└── bionic_apocalypse_main.cpp    # Game loop and scene setup (1,045 lines)
```

## Build Instructions

### Prerequisites
- GCC
- CMake ([cmake.org](http://www.cmake.org))
- SDL2, SDL2_image, SDL2_gfx, SDL2_ttf, SDL2_mixer

### Linux
```bash
# Install dependencies (Ubuntu/Debian)
sudo apt install cmake libsdl2-dev libsdl2-image-dev libsdl2-gfx-dev libsdl2-ttf-dev libsdl2-mixer-dev

# Build
mkdir Debug && cd Debug
cmake ..
make

# Run
./bionic_apocalypse_main
```

### Windows (MSYS2)
```bash
pacman -S mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_gfx mingw-w64-x86_64-SDL2_image mingw-w64-x86_64-SDL2_ttf mingw-w64-x86_64-SDL2_mixer

mkdir Debug && cd Debug
cmake.exe -G "MinGW Makefiles" ..
mingw32-make.exe
./bionic_apocalypse_main.exe
```

### Mac
```bash
brew install cmake sdl2 sdl2_image sdl2_gfx sdl2_ttf sdl2_mixer

mkdir Debug && cd Debug
cmake ..
make
./bionic_apocalypse_main
```

## Gameplay Videos

See the [gameplay recordings](https://github.com/Duanysblist/BAVideoGame) in the repository for combat, exploration, and cutscene demos.

## Team

Built by a 4-student team at William & Mary (CSCI 437 — Game Design, 2022).
