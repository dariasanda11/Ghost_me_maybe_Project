# Ghost Me Maybe

![Ghost Me Maybe](docs/cover.jpg)

A 3D horror-adventure game written in **C++ and OpenGL**. You walk through a haunted graveyard at night, avoid ghosts, collect a key to open the gate, find the holy water in the church and defeat the demon.

## The story

It all started as a stupid idea on a Friday night. Three friends, **Lena**, **Rebekah** and **Sophie**, wanted to find out what had happened to **Ethan**, the guy Lena couldn't stop talking about. He had simply disappeared: no texts, no calls, nothing. Lena found a *location spell* online.

They lit candles, drew the strange symbol and read the words out loud. The lights flickered, the candles went out all at once, a cold wind rushed through the room and the floor vanished beneath their feet.

Lena wakes up alone outside an old cemetery gate, surrounded by thick fog. Her phone is dead, and from deep inside the cemetery she hears Rebekah and Sophie screaming for help. A ghostly woman with faint blue eyes appears between the tombstones: *"They shouldn't have called me. Now they belong here."*

Now Lena has to get inside, uncover what went wrong with the spell and save her friends before the ghost keeps them forever.

## In-game

<table>
<tr>
<td align="center" valign="top"><img src="docs/graveyard.gif" alt="Lena in the haunted graveyard among tombstones and ghosts" width="420"><br><em>The haunted graveyard: tombstones, ghosts, the health bar and the task panel.</em><br><a href="docs/graveyard.mp4">▶ video with sound</a></td>
</tr>
</table>

<table>
<tr>
<td align="center" valign="top"><img src="docs/demon-fight.gif" alt="Fighting the demon with holy water" width="230"><br><em>Boss fight: defeating the demon with holy water.</em><br><a href="docs/demon-fight.mp4">▶ video with sound</a></td>
<td align="center" valign="top"><img src="docs/ending.gif" alt="Lena reunited with her friends after the demon is killed" width="230"><br><em>The ending: the demon is killed and the friends are saved.</em><br><a href="docs/ending.mp4">▶ video with sound</a></td>
</tr>
</table>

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

## From 2D prototype to 3D game

The game started as a **2D prototype** in OpenGL with freeglut. In it, Lena fires projectiles at a translucent ghost to free Sophie and Rebekah from a cage, with collision detection, transparency and a lifting wall. The team then rebuilt it as a full **3D game**, with models, textures, a third-person camera, physics, quests, sound and a boss fight.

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

Măceșanu Miruna-Andreea · Oscar Sansaloni Fenollar · Sanda Daria-Florentina · Spiridon Georgiana-Alina
