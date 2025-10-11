

# **Space Defender**

### Team 06 每 CPSC 427 Video Game Programming (Fall 2025)

**Team Members**
- Ryan Ge (78444452)
- Zhuo Liu (24514457)
- Egan Liu (33236720)
- Hancheng Shi (46442950)
- Guoping Luo (37721602)

---

## **Game Description**

*Space Defender* is a 2D side-scrolling survival shooter built in C++ and OpenGL.
The player controls a fighter ship using keyboard and mouse to evade enemy cruisers and destroy them before being overrun.
Enemies spawn periodically with curved or circular motion patterns and fire bullets with ㊣30～ dispersion.
The game features smooth movement, collision feedback, audio cues, and layered parallax backgrounds.

---

## **User Inputs**

| Action         | Control                         | Description                     |
| :------------- | :------------------------------ | :------------------------------ |
| Move           | **W / A / S / D**  | Move player ship                |
| Aim            | **Mouse**                       | Control gun direction           |
| Shoot          | **Left Mouse Button (hold)**    | Fire continuously               |
| Restart        | **R**                           | Restart Game             |
| Exit Game      | **Esc**                         | Quit game                       |


---

## **Milestone 1**

### **Screenshot**

![Milestone 1 Overview](doc/screenshots/screenshot1.png)
*Shows player and enemy ships in the active battle scene.  
Enemies spawn randomly from the top of the screen, and the red cruisers follow curved and linear motion paths.  
The player can move freely using **W/A/S/D**, restart the game with **R**, and exit with **Esc**.  
The background uses layered parallax scrolling, and enemy bullets fire toward the player with ㊣30～ dispersion.*



![Milestone 1 Overview](doc/screenshots/flicker_opacity.png)

*Demonstrates the simple rendering + key-frame interpolation feature: the red cruiser＊s transparency oscillates smoothly between visible and invisible states.*

![Milestone 1 Overview](doc/screenshots/boundary.png)
*The player ship (bottom left) is positioned at the edge of the playable area.
All four sides 〞 top, bottom, left, and right 〞 have collision boundaries.
The player cannot move outside the 1440 ℅ 850 px game window (with a 10 px safety margin defined in GameConfig).*

![Milestone 1 Overview](doc/screenshots/shoot.png)
*The player ship rotates toward the aiming direction and fires bullets with a ㊣5～ random spread.
When bullets collide with enemies, the enemies take damage and disappear upon destruction.
This demonstrates basic 2D transformations (rotation), randomized coded actions, and simple collision detection with resolution.*



![Milestone 1 Overview](doc/screenshots/death.png)
*The player ship (center) has turned red after colliding with an enemy bullet(Dead).
This demonstrates collision detection, damage response, and the color transition*

![Milestone 1 Overview](doc/screenshots/death_with_enemy.png)

*The player ship collides with a red enemy cruiser and turns red upon death.*

---

### **Required Elements**

*  Playable prototype (builds and runs without crash)
*  Player movement and shooting controls
*  Enemy spawn + AI tracking / attack
*  Collision and damage response
*  Restart cycle (R key)
*  Basic UI (score in window title)
*  README with screenshot and user inputs


|   #  | Feature              | Element                                              | Implementation in *Space Defender*                                                                                                                                                              |
| :--: | :------------------- | :--------------------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
|  [1] | Rendering            | **Textured geometry (10 pts)**                       | All entities (player, cruiser, bullets) are textured quads loaded via `stb_image`. Each entity uses a `sampler2D` in the fragment shader for texture sampling.                                  |
|  [2] | Rendering            | **Basic 2D transformations (10 pts)**                | Entities use translation, rotation, and scaling through the model matrix in `RenderSystem`. Enemies rotate along their velocity vector and bullets scale by `vec2(20, 20)` from `GameConfig`.   |
|  [3] | Rendering            | **Key-frame / State Interpolation (10 pts)**         | Implemented `FlickerSystem` which smoothly interpolates opacity (汐) between 0.25 and 1.0 using a sinusoidal function. This creates a periodic fade / invisibility effect over ＞1.2 s per cycle. |
|  [4] | Gameplay             | **Keyboard / Mouse Control (5 pts)**                 | Player movement controlled with `WASD`; aim follows mouse position; left mouse fires bullets. Keys `R` and `Esc` restart and exit respectively.                                    |
|  [5] | Gameplay             | **Random / Coded Action (5 pts)**                    | Randomized bullet spread: player ㊣5～ (`PLAYER_SHOOT_SPREAD_DEG`), enemy ㊣30～ (`ENEMY_SHOOT_SPREAD_DEG`). Random spawn timing adds variation to enemy waves.                                     |
|  [6] | Gameplay             | **Well-defined Game-space Boundaries (10 pts)**      | All entities are clamped within `WINDOW_WIDTH ℅ WINDOW_HEIGHT` (1440℅850) with `SCREEN_BOUNDARY_MARGIN = 10 f`. Projectiles despawn when leaving screen bounds.                                 |
|  [7] | Gameplay             | **Simple Collision Detection & Resolution (10 pts)** | Axis-aligned bounding-box (AABB) collision between sprites handled in `PhysicsSystem`. On collision: damage applied and entities marked for cleanup.                                            |
|  [8] | Stability            | **Stable Frame Rate (5 pts)**                        | Frame rate stable ＞60 FPS on Windows and macOS. Optimized water effect and texture draw calls to minimize lag.                                                                                  |
|  [9] | README               | **All Sections Completed (5 pts)**                   | README includes team info, description, user inputs, screenshot, required + creative elements, and build instructions.                                                                          |
| [10] | Software Engineering | **Test Plan (5 pts)**                                | `/doc/test-plan.pdf` covers all gameplay features and expected results, including angle dispersion and opacity interpolation tests.                                               |
| [11] | Reporting            | **GitHub Issues (5 pts)**                            | All bugs and enhancements recorded under GitHub Issues with severity tags (P0每P5) and assigned members.                                                                                         |

---

### **Creative Elements**
 * [1] Simple Rendering Effects 每 Fragment shader receives a dynamic uniform float alpha from C++ to control entity transparency. Produces smooth fade-in/fade-out and short invisibility effects.

 * [2] Parallax Scrolling Backgrounds 每 Three textured layers (stars, nebula, stone) scroll at different speeds to create real depth instead of flat translation.

 * [23] Audio Feedback 每 Event-based audio system with shooting, collision, and death sounds, plus looping background music.


|   #  | Feature                            | Level | Description / Implementation in *Space Defender*                                                                                                                                                                                                                                                                             |
| :--: | :--------------------------------- | :---- | :--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
|  [1] | **Simple Rendering Effects**       | Basic | Implemented `FlickerOpacity` system that passes a dynamic `uniform float alpha` to the fragment shader. The shader multiplies the sprite＊s color by `alpha`, causing smooth transparency oscillation over time. This produces a periodic **fade / invisibility effect**, satisfying the fragment-shader uniform requirement. |
|  [2] | **Parallax Scrolling Backgrounds** | Basic | Three independent texture layers (stars, nebula, water) scroll at distinct speeds using the `ScrollSpeed` component. Combined movement creates a **depth illusion** instead of simple translation, implementing true parallax scrolling.                                                                                     |
| [23] | **Audio Feedback**                 | Basic | Added background music and multiple sound effects via `SDL2_mixer`: (1) player shooting, (2) enemy explosion, (3) player death. Background track reflects the battle atmosphere. All sounds are event-triggered within `AudioSystem`.                                                                             |

### **Build & Run**

**Dependencies**  C++14, CMake ≡ 3.5, OpenGL, GLFW, GLM, GL3W, stb_image, SDL2_mixer

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/space_defender        # (macOS / Linux)
build\space_defender.exe      # (Windows)
```

---

