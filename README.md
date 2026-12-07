# Ghost me maybe

A 3D horror-adventure game written in **C++ and OpenGL**. You walk through a haunted graveyard at night, avoid ghosts, collect a key to open the gate, find the holy water in the church and defeat the demon.

<!-- Add 2–3 screenshots or a short GIF here, e.g.:
![Graveyard](docs/screenshot1.png)
![Demon fight](docs/screenshot2.png)
-->

## Gameplay

- **Animated intro** with music before the game starts. Press `Space` to skip.
- **Quest system.** An on-screen task panel guides you step by step:
  1. Get past the ghosts and find the key.
  2. Use the key to open the gate.
  3. Find the holy water and defeat the demon.
- **Ghosts** patrol the graveyard and damage you on contact. A 3D health bar floats above the player, and health pickups restore it.
- **Gate and key.** Pick up the key, walk to the gate and interact to open it.
- **Boss fight.** Once you have the holy water, splash the demon to take a third of its health per hit.
- **Physics.** Gravity, jumping, falling into the void and respawning at a safe point.
- **Sound effects** for walking, jumping, pickups, the gate, getting hit, spells and the final celebration.

## Controls

| Key | Action |
|---|---|
| `W` `A` `S` `D` | move |
| `Space` | jump / skip intro |
| Mouse | look around, click UI buttons |
| `Esc` | quit |

## Technical highlights

- **Rendering:** OpenGL with GLEW and GLFW, custom GLSL vertex and fragment shaders (lighting plus a separate sun shader), and GLM for the math.
- **Asset pipeline:** an OBJ model loader and BMP texture loader feeding 20+ 3D models (church, tombstones, trees, fence, ghosts, demon, characters) and 20 textures.
- **Camera:** a third-person camera that follows the player.
- **Game logic in C++:** player physics and collisions, ghost movement, the quest state machine, distance-based interactions, the boss health system, a 3D health bar and an in-game text UI drawn with OpenGL.
- **Audio:** WAV sound effects and music through the Windows multimedia API.

## Project structure

```
GhostMeMaybe/
  GameEngine.sln              Visual Studio solution
  Dependencies/               GLEW, GLFW, GLM
  GameEngine/
    main.cpp                  game loop, gameplay, UI
    Camera/                   camera
    Graphics/                 window and input
    Model Loading/            mesh, OBJ loader, textures
    Shaders/                  GLSL shaders
    Resources/                models, textures, sounds, intro frames
```

## Build and run

1. Clone with Git LFS so the textures download correctly: `git lfs install`, then `git clone ...`.
2. Open `GhostMeMaybe/GameEngine.sln` in **Visual Studio** (Windows).
3. Build and run with **F5**.

## Team

Made by a team of 4.
