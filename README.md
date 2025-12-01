# **Space Defender**

### Team 06 - CPSC 427 Video Game Programming (Fall 2025)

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

---

## **User Inputs**

| Action         | Control                         | Description                     |
| :------------- | :------------------------------ | :------------------------------ |
| Move           | **W / A / S / D**               | Move player ship                |
| Drift          | **Hold Space + WASD**           | Enter drift mode with inertia |
| Aim            | **Mouse**                       | Control gun direction           |
| Shoot          | **Left Mouse Button (hold)**    | Fire continuously               |
| Sniper Mode    | **Hold Right Mouse Button (HE only)** | Activate HE sniper aiming       |
| Switch Ammo    | **Mouse Wheel / 1 / 2 / 3**     | Cycle through AP/HE/Bullet      |
| Restart        | **R**                           | Restart game                    |
| Exit Game      | **Esc**                         | Back to Menu / Quit game                       |




---

# **Milestone 4**



### **Screenshot 1: Spawner Boss**
![M4 Screenshot](doc/screenshots/boss_2.png)

*This is the spawner boss.  
It carries 2 turret modules and 1 spawner, each with its own health bar.  


### **Screenshot 2: Spawner Boss**
![M4 Screenshot](doc/screenshots/boss_2_1.png)

*The boss’s spawner spawns 5 helldogs every 2 seconds.

### **Screenshot 3: Black Hole Boss**
![M4 Screenshot](doc/screenshots/boss_3.png)

*This is the black hole boss.  
It carries 4 turret modules and has the ability to generate black hole in the battlefield.  

### **Screenshot 3: Black Hole Boss**
![M4 Screenshot](doc/screenshots/boss_3_1.png)

*The black hole boss create blackholes on the battlefield (random spawn time, position, size)



## **Screenshot 4: Freeze power up**

![M4 Screenshot](doc/screenshots/m4_freeze.png)
![M4 Screenshot](doc/screenshots/m4_freeze_1.png)
*Activating Freeze locks enemy motion,  and shifts the scene into a cold palette.*

## **Screenshot 5: Sniper**
![M4 Screenshot](doc/screenshots/m4_sniper.png)
*Holding RMB with HE ammo enters sniper mode: precise shooting, super high shell velocity, and an aiming line.*

## **Screenshot 6: Particle Effects**
![M4 Screenshot](doc/screenshots/m4_particle_1.png)
![M4 Screenshot](doc/screenshots/m4_particle_2.png)
![M4 Screenshot](doc/screenshots/m4_particle_3.png)
*Contextual emitters (black hole swirls, drift thrusters, enemy shell's trail, enemy hit effect, and sniper shell tracers) are triggerred automatically to reinforce each mechanic with clear visuals.*

## **Screenshot 7: Multi-Gunpoint power up**
![M4 Screenshot](doc/screenshots/m4_multi-gunpoint.png)



# Milestone 4 - Required Elements

| Category | Element | Description |
|----------|---------|-------------|
| **1. Playability** | **Power-Ups** | |
| | (New) Multi-Gunpoint Power-Up | Spawns two auxiliary gunpoints that use the current ammo, fire with the main gunpoint, and expire after a timed duration (shell flicker warning before expiry). |
| | (New) Time-Freeze Power-Up | When the Player eat a freeze power-up:<br>1. The screen changes to be in color shading of freezing ice blue, and the screen flashes white once with audio effect.<br>2. Disable the timed auto-spawn of entities.<br>3. Remove all Shells whose owner is not the Player.<br>4. Disable all enemies' shooting.<br>5. Disable all entities' movement, except the Player.<br>6. Start a freeze timer, a temporary counting-down text label is displayed at the bottom-center of the screen (unit: seconds).<br>7. For the last 2 seconds left of the timer: At 2,1 seconds left -> play count-down sound effect; At times-up -> play times-up sound effect.<br>8. Disable most surrounding sprite animations and the background rolling.<br>Note that the power-ups can still be picked up during the freeze. |
| | Healing Power-Up | New mechanic: +2 health. If the healing is capped at the max health, then +1 max health. (e.g., 4/6 -> 6/6, 3/6 -> 5/6, 5/6 -> 7/7, 6/6 -> 7/7.) |
| | Shield Power-Up | 1. Shrink shield size.<br>2. Shield durability bar color. |
| | **(New) HE Sniper Aiming Mode** | When HE shell type is selected:<br>Holding right mouse button enables the sniper aiming mode. |
| | (New) Sniper Mode Features | 1. Show blue raycast aiming line(s) (from the player Gunpoint position(s), follow their Gunpoint direction, to the first intersecting point with any Enemy's mesh bounding box). When the sniper HE is loading, the raycast is red.<br>2. Player shooting spread angle = 0 degrees (precise shot, follow the aim line).<br>3. Super shell speed when shoot during this aiming mode.<br>4. High shell damage: floor(base_dmg * rand[1, 1.25]).<br>5. Long firing cooldown time = 1s.<br>6. Extreme high shell penetration. (penetrate anything, no block or ricochet)<br>7. Larger shell size.<br>8. Slow Motion during aiming; Make screen blueish (interpolated color switching); Lower the sound volume a little bit. |
| | **(New) Particle System** | New emitter presets for black holes, enemy shells, drift thrusters, damage effect, and sniper shells, each tied directly to gameplay states for immediate feedback. |
| | **Bosses** | |
| | (New) Spawner Boss | This boss is a helldog mothership equipped with a helldog incubator (disc-shaped) that spawns 5 helldogs every 2 seconds, and has two boss turrets that can fire shells to attack the player. |
| | (New) Black Hole Boss | This boss can create multiple black holes on the screen. The black holes influence both the player and bullets, try to restrict player movement and preventing shells from hitting the boss. The boss itself is also equipped with four boss turrets that can fire shells to attack the player. |
| | Boss Changes | 1. Now the invincible mode also applies invincibility on the Player when colliding with the Boss.<br>2. Player on collide with Boss -> the Player take 2 points of damage.<br>3. Boss Modules rendering layer overlapping not jittering each other. (And also have the opacity pulsing to show the destroyable modules as expected) |
| | **(New) Black Hole Mechanic** | |
| | Attraction Formula | a = (S / d²) × K × C, where S is strength, d distance to center, K the target multiplier (player < enemy < shell), and C spikes during collapse. Direction always points inward. |
| | Players / Enemies | After applying acceleration we damp radial velocity (v -= dir × (dot(v, dir) × damping)) so they slide straight toward the core; entering the damage radius applies damage. |
| | Shells | Within ~0.8R we blend velocity toward the center (v = normalize(v × (1-τ) + dir × τ) × clamp(\|v\|, speed_cap)). During collapse we swap to v = dir × BLACK_HOLE_COLLAPSE_SHELL_SPEED, instantly spiraling shells inward. |
| | Collapse Phase | Visual radius shrinks while C spikes, sweeping nearby shells into the core. |
| | Damage Logic | Crossing the inner radius deletes shells; living targets take continuous damage. |
| | **Menu Update** | Main menu now uses an background and colors change so it feels alive rather than static text. |
| | **Audio Update** | Separate BGM tracks for menu, gameplay, and boss battles swap automatically with game state. |
| | **Tutorial Update** | Tutorial covers movement, shooting, ammo swapping, ricochet, armor, drift, and sniper mode with guided instructions and checkpoints so newcomers need no outside help. |
| **2. Stability** | **Completion** | All prior M3 features are complete |
| | **Bug Fixes** | All known P0–P2 bugs are fixed |
| | **Consistency** | Resolution & aspect ratio are consistent across devices |
| | **Crash Prevention** | No crashes during tab-out, minimize, resize |
| **3. User Experience** | **Tutorial Flow** | The onboarding path walks players through movement → drift (hold Space+WASD for 5s) → ammo switching → AP practice → HE splash/penetration → sniper mode (hold RMB) → Bullet practice → ricochet → heavy armor penetration.<br>Each step resets the arena, spawns the needed targets, and locks progression until the goal is met. |
| | **Zero External Instructions** | Every step renders instruction + description text in-screen, HUD icons highlight the required keys (WASD, mouse wheel, RMB).<br>The steps require the correct behaviour to advance, proving the mechanic is learnable with no outside guide. |
| | **Navigation** | All tutorial instructions and HUD cues live on screen, eliminating guesswork. |
| **4. Robustness** | **Memory Management** | **Cleanup system:** cleanup_system iterates every component pool each frame, removing destroyOnAnimEnd, dead shells, expired power-ups, and orphaned attachments. Tutorial resets now copy shell IDs before removal, preventing iterator corruption.<br>**No leaks:** Every entity creation path has a mirrored remove_all_components_of call (tutorial transitions, menu state changes, boss deaths). Particle emitters and audio sources are destroyed when the owning entity despawns, so long sessions (hour-long soak tests) show stable memory usage. |
| | **User Input** | Validated that tabbing out, minimizing/restoring the window, and losing mouse focus pause input cleanly and resume without crash.<br>Pressing unused/invalid keys is ignored; only the mapped controls are consumed, so random key mashing causes no errors.<br>Window events (close, ESC to exit) route through our shutdown path; runtime resizing remains unsupported, but unsupported events are safely ignored.<br>After repeated tab-out/minimize cycles there were no crashes or input glitches, confirming all high-risk user input scenarios are handled safely. |
| | **Realtime Performance** | **FPS stability:** Stable frames; stress runs with dozens of enemies, bosses, particle emitters, and the black hole system active show no frame drops thanks to spatial culling and lightweight ECS updates.<br>**Stress testing:** During the multi-boss survival sessions (>10 minutes) with continuous enemy waves and power-up drops, performance remained stable with no hitches.|
| **5. Reporting** | **Documentation** | README Updated (this document)<br>Bug List Updated<br>Test Plan Updated |



# Milestone 4 - Creative Elements
| Category | Element | Description |
|----------|---------|-------------|
| **[8] Basic Physics** | **Spacebar Drifting & Black Hole Attraction & Ricochet & Warship Collision** | Holding Space enables drift mode. Instead of instantly setting velocity, it applies continuous acceleration toward the active WASD vector, lowers drag coef, and thruster emits particles. Release Space to disable drifting. Black hole gravity uses the same acceleration idea: a target is pulled inward with `a = (S / d²) × K × C`, so the closer it is, the stronger the pull. Gravity: Blackhole attraction. Friction: Drifting drag. Elastic collision: Ricochet. Inelastic collision: Warship Collisions. |
| **[5] Particle Systems** | **Contextual Particle System** | Dedicated emitters for black holes, enemy shells, drift thrusters, and sniper shells trigger dynamically to reinforce each mechanic with distinct visuals (blackhole swirls, enemy shell tracer, engine flames, damage sparks, sniper shell tracer). |

### M4 Notes:

- Shells with extremely slow speed is going to be cleaned up.

### Tips for Player

1. Bullet or AP (2nd choice) is effective to kill Hell dog swarm.
2. AP or Bullet is effective to kill Cruisers.
3. Try to hit enemy armor at a more perpendicular angle to increase the chance to penetrate and damage the enemy.
4. Boss & Boss Module Armor is thick, so HE Sniper mode or AP is more effective than Bullet and HE basic mode.
5. Player can rotate the plane to try to ricochet enemy's Shell (facing the incoming Shells, if the Shell hit the wing at a big incident angle (> 45 degs), it can ricochet off, thus avoid the damage).
6. Try combinations of Power-Ups & Shell Types & Sniper Aiming Mode. (e.g., multi-gunpoint power-up + sniper mode shot)
7. You can hold the left mouse button to shoot continously.
8. When battle against the blackhole Boss, escape from the blackholes and take advantage of the interaction of the blackhole bend shell's moving direction to curvely hit the Boss. If you feel hard to hit the moving Boss turret, try HE sniper shot.
9. Before encounter the blackhole Boss, try to accumulate your HP & max HP, you will need them.
10. Try tutorial first before starting the game.
11. When battle against the spawner Boss, try to survive and clean the spawned Helldogs first, and wait for the time-freeze power-up / multi-gunpoint power-up to come.
12. If you are trapped by a blackhole, spiraling out is the key.

---



# **Milestone 3 – Advanced Game Release**




## **Screenshots**




### **Screenshot 1: Multimodule BOSS**




![M3 Screenshot](doc/screenshots/boss_1.png)

*This is the freshly spawned, fully assembled boss.  
It carries 5 separate weapon modules, each with its own health bar.  
Damage dealt to a module is partially transferred to the boss’s main body.*




### **Screenshot 2: Multimodule BOSS**




![M3 Screenshot](doc/screenshots/boss_1_lose_module.png)

*The boss’s modules can be individually destroyed.  
As more weapon modules are blown up, the boss gradually loses its firepower and becomes easier to handle.*




### **Screenshot 3: Multimodule BOSS**




![M3 Screenshot](doc/screenshots/boss_no_module.png)

*After all modules have been destroyed, the boss is reduced to a helpless target.  
At this stage, it can barely threaten the player, so we encourage players to focus on dismantling the modules first instead of brute-forcing the boss’s main HP bar.*




### **Screenshot 4: Hitflash**

![M3 Screenshot](doc/screenshots/hitflash.png)

*Whenever an enemy not boss, a short hit-flash effect is applied*

### **Screenshot 5: Health Bar**

![M3 Screenshot](doc/screenshots/popup.png)

*Player and enemies has helth bar*

### **Screenshot 6: PopUp**

![M3 Screenshot](doc/screenshots/popup.png)

![M3 Screenshot](doc/screenshots/healing.png)

*pop-ups appear during gameplay*

### **Screenshot 7: Damaged Textures**

![M3 Screenshot](doc/screenshots/cruiser.png)

![M3 Screenshot](doc/screenshots/cruiser_1.png)

![M3 Screenshot](doc/screenshots/helldog.png)

*When enemies take enough damage, their textures switch to a damaged variant.*

### **Screenshot 8: Shield Power-Up**

![M3 Screenshot](doc/screenshots/shield.png)

![M3 Screenshot](doc/screenshots/shield_1.png)

![M3 Screenshot](doc/screenshots/shield_2.png)

*a new type of powerUp "shield"*

---




## **Required Elements**




|    #    | Category                 | Requirement                                    | Implementation in *Space Defender*                                                                                                                                                                                                                |
| :-----: | ------------------------ | ---------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **[1]** | **Playability**          | 5 minutes of non-repetitive gameplay           | - Multi-module boss (spawns around score 20): module damage transfers 50% to the boss body (floored value). Four turret modules + one main gun always track (rotate toward) the player. Boss body/modules have no physical pushback (textures can overlap). Touching any boss part instantly kills the player.<br>- HUD improvements: Popup damage/healing for player/enemies. Player low-HP, text turns red. HUD layout is more conspicuous. Health bar for enemies and player. Shell-type icon opacity. Enlarged shell icon indicates the selected ammo.<br>- Mesh & texture updates: redesigned red cruiser mesh/texture and more recognizable power-up textures.<br>- Animation updates: player/cruiser death explosion, boss death mega explosion. Cruiser (not Boss) flashes white once when hit.<br>- Cheats: Key `I` toggles invincible mode for testing purposes (still vulnerable to crush collide with Boss, as expected)<br>- Tutorial: levels for movement, Shell Types switching, AP/HE/bullet mechanics, ricochet mechanics, and armor penetration/block mechanics.<br>- Systems: Dynamic enemy spawning speed (increasing along scores) <br>- Controls: The mouse wheel also switches shell types.<br>- Shield: shields also apply armor mechanics. A shield can block shells, but its durability/health will decrease when got hit by shells (if ricochet, no damage). When a shield collides with an enemy (including Boss), the shield will immediately disappear and it will use the shield's remaining health as damage deal to the colliding enemy.<br>- Damaged Texture: When enemies take enough damage, their textures switch to a damaged variant.
| **[2]** | **Robustness**           | Memory management                              | - All entities are properly handle by the cleanup system                         |
| **[3]** | **Robustness**           | Handle all user input                          | - Handles tabbing out of the game, minimize window /reopen window, mouse lost-focus, invalid keys (used keys), and window events safely.<br>- Runtime window resizing unsupported.<br>- No crashes encountered during these tests.      |
| **[4]** | **Robustness**           | Real-time gameplay                             | -  Broad + narrow phase mesh detection maintains a stable playable FPS with 12+ enemies and 50+ shells in profiling captures.<br>- No noticeable input lag even under stress.                      |
| **[5]** | **Stability**            | Prior milestone bug fixes | - Fixed ricochet resolution: unexpected shell reflecting direction & shell may go into target mesh BBox.<br>- Improved behavior by disabling enemy shooting when they touch the screen bounds. |
| **[6]** | **README**               | Completed Milestone 3 section                  | - Includes all Milestone 3 screenshots with descriptions.<br>- Document Required Elements and the Creative Components.                                                           |
| **[7]** | **Software Engineering** | Updated Test Plan                              | - `/doc/test-plan.pdf`
| **[8]** | **Reporting**            | Updated bug list                               | - Previously reported bugs are resolved.  <br>- New opening issues/bugs from M3.                                                                                             |




---




## **Creative Elements (M3)**




|     #    | Feature                                                    | Level    | Description / Implementation                                                                                                                                                                                                                                                     |
| :------: | ---------------------------------------------------------- | -------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **[15]** | **Advanced AI (Utility-Weighted Decision Layer)**          | Advanced | - Enemy personalities are driven by aggression, fear, and survival parameters.<br>- Each frame, enemies evaluate HP ratio, player distance, and incoming bullet threat, then compute utilities for Attack/Chase/Dodge/Retreat scaled by those parameters.<br>- Different reward values per enemy type yield unique behaviors; utilities aren’t hard-coded so outcomes vary per situation.<br>- EMA smoothing, hysteresis, and injected noise prevent rapid state flipping or purely robotic behavior.<br>- Example: Helldog’s high aggression/low fear keeps it chasing unless surrounded (e.g., 50+ bullets). Cruiser’s higher fear/survival makes it retreat on low HP and dodge nearby bullets.<br>- Final intent comes from the highest utility (after smoothing/noise plus a small decision-tree bias), so behavior isn’t perfectly predictable.|
| **[10]** | **Precise Collisions**                                     | Advanced | see below description
|

---

## Precise Collision & Collision Physics Resolution Detailed Notes

### Collision Detection Upgrade Overview

The collision detection and resolution has been upgraded to provide **precise, efficient, and physically accurate** collision handling for non-trivial meshes.

- Previous collision detection: `AABB (broad phase) + edge segments intersection (narrow phase)`.

- New precise collision detection: `Spatial Hashing Grid (broad phase) + Separating Axis Theorem for convex-shaped mesh collisions (narrow phase)`.

Note that all *concave* parts of the mesh will be "filled" to approximate as a *convex* shape. <br>
"You may support only convex meshes (e.g. by approximating all objects with convex proxy polygons)." -- Retrieved from *Detailed Explanation* of *Precise Collisions* in *Suggested Game Features list*.

---

### Spatial Hashing Grid - (Acceleration Structure)

**Procedure:**

- Divides the game world into a grid of cells (100x100 units)
- Each entity is placed into cells based on its mesh-generated AABB
- Only entities with AABB overlapped cells are filtered for further narrow phase collision check
- Uses hash map for O(1) cell lookups

**Benefits:**

n = number of entities (which are applied mesh-based collision)<br>
Assuming each mesh project onto the grids takes about a constant C (assume about the same mesh size).

- Original AABB broad phase time complexity: O(n²). (Check possible collision for each pair of entities)
- Spatial Hashing Grid broad phase time complexity: O(n). (Project a mesh-generated AABB onto the grids: O(1), for n entities: O(n). Check an entity's AABB have some overlap with others': O(1), for n entities: O(n).)

---

### Separating Axis Theorem (SAT) - (Convex-Shaped Mesh Collision Handling)

#### SAT Theorem

> Two convex shapes collide if and only if no axis (edge normals) exists where the 2 polygon projections don't overlap.

*Defination of Polygons' Axis-Separable*:<br>

```[]
Two convex shapes A and B are separated ⟺
∃ axis L such that: proj_L(A) ∩ proj_L(B) = ∅

Potential separating axes: all mesh edge normals from those 2 entity meshes.
```

**Procedure:**

- Tests all edge normals as potential separating axes
- Projects both polygons onto each axis
- Detects overlaps and computes Minimum Translation Vector (MTV)
- For MTV: Direction is along the minimum overlaping axis (collision edge's normal); Scalar is the overlapping depth on that axis.

```[]
For each edge normal from both polygons:
  1. Project both polygons onto the axis
  2. Check if projections overlap
  3. Track minimum overlap (for MTV)
If exists one axis can separate the 2 shapes -> no collision
If all axes show overlap -> collision detected
```

---

### Collision Physics Resolution (impulsion)

Apply impulsion to separate objects and change velocities.

**Equations:**

`j = -(1 + e) * v_rel · n / (1/m1 + 1/m2)`<br>
`Δv = j * n / m`

Where:

- `j` = impulse magnitude
- `e` = restitution (bounciness) coef
- `v_rel` = relative velocity
- `n` = collision normal
- `m1, m2` = masses

---

### Consequences

- Fixed bug: Ricochet Resolution
  1. Unexpected shell reflecting direction (bad normal). Solution: MTV as reflection normal.
  2. Shell may go into target mesh BBox (tunneling). Solution: SAT uses polygon projection overlapping to detect collisions, thus also deals with the containment case. After collision detected, the impulse-based physics resolution is conducted to push the colliders to separate.
- Realistic Collision Physics Resolution, no texture overlapping if collision physics applied (e.g., enabled: collisions among Cruisers & Helldogs & Player; disabled: among Boss Modules & Boss Body).

### Why do not enable Continuous Collision Detection (CCD) ?

CCD is for preventing the tunneling effect for fast-moving small object collisions.<br>
Our new solution do not have this tunneling issue any more (due to SAT), and the CCD is computationally heavy (In a tunneling frame: find the impact time using binary search, multiple timestamp interpolates within a frame). So there is no reason to enable this computationally heavy CCD since there is no tunneling issue.

References: [Separating Axis Theorem](https://dyn4j.org/2010/01/sat/)

---

# Milestone 2  Minimal Playability

### Overview Screenshot


![Milestone 2 Overview](doc/screenshots/menu.png)  

*Main menu with Start Game and Tutorial option.*

![Milestone 2 Overview](doc/screenshots/tutorial.png)  

*Step-by-step tutorial guiding player movement and shooting.*

![Milestone 2 Overview](doc/screenshots/game_overview.png)  

*Player and enemy ships with HP bars, AI-driven motion, and parallax background. The HUD displays key information: **player HP** at the bottom-left, **FPS counter** at the top-left, **score** at the top-right, and **current shell type** at the bottom-right.*

![Milestone 2 Overview](doc/screenshots/invincible.png) 

*Player flashing yellow during invincibility phase, controlled by fragment shader.*

![Milestone 2 Overview](doc/screenshots/ap.png) 

*AP shell type in action*

![Milestone 2 Overview](doc/screenshots/he.png)

*HE shell type in action*

![Milestone 2 Overview](doc/screenshots/bullet.png) 

*Bullet shell type in action*

![Milestone 2 Overview](doc/screenshots/ricochet.png)  

*Bullet ricochet visualized on armor surfaces*

---

## Required Elements

| # | Category | Requirement | Implementation in Space Defender |
|:-:|-----------|--------------|----------------------------------|
| **[1]** | **Game AI** | Decision tree driven enemy logic | Implemented a tree-based AI decision system in `ai_system.cpp` and `decision_tree_.cpp` (not hard-coded). Each enemy evaluates health ratio, distance to the player, and nearby bullet threat to choose between ATTACK, CHASE, RETREAT, and DODGE. The decision tree structure is modular and reusable across enemy types. A utility-scoring framework has also been implemented and tested, but its full integration and tuning are planned for the next milestone (M3) as an advanced requirement. |
| **[2]** | **Animation** | Sprite-sheet / frame animation | Added two animation systems: (1) Player Thruster Animation - creates a continuous tail-flame effect; (2) Power-Up Rotation Animation - collectible PowerUps rotate smoothly using looping frames. Both animations are handled by the unified AnimationSystem using per-entity frame timing and looping parameters. |
| **[3]** | **Assets** | New integrated sprites | Added PowerUp sprite and Helgedog enemy with its own tracking AI. Also introduced a new Cruiser variant with distinct textures and behavior. |
| **[4]** | **Mesh Based Collision** | Combined AABB + mesh collision detection | Implemented a two-phase collision system in PhysicsSystem: first performs AABB broad-phase detection for fast overlap filtering, then applies convex mesh narrow-phase detection using pre-computed vertex lists and edge intersection checks. All key entities - player, enemies, and bullets - are now assigned their own .obj mesh files for accurate collision boundaries. |
| **[5]** | **Tutorial / Help** | Interactive in-game tutorial | Added an interactive tutorial mode accessible from the main menu's Tutorial option. During the tutorial, on-screen instructions guide the player step-by-step to perform actions such as moving and shooting. Each task is verified through gameplay events, and once completed, players can exit back to the main menu. |
| **[6]** | **FPS Counter** | On-screen frame-rate display | Added a real-time FPS counter at the top-left corner, toggled with F. Computed from frame delta time each update cycle. |
| **[7]** | **Playability** | 2 minutes of non-repetitive gameplay | With randomized enemy spawns, three enemy types (Cruiser, Cruiser_1, Helgedog), and dynamic AI transitions, gameplay remains varied beyond 2 minutes. |
| **[8]** | **Stability  Frame Rate** | Consistent FPS | Stable at or above 60 FPS under normal and heavy scenes. |
| **[9]** | **Stability  Crashes** | No crashes or glitches | All major P0 and P1 bugs fixed; no crashes observed during extended playtests. |
| **[10]** | **README** | Updated sections and screenshots | This document includes all Milestone 2 updates, screenshots, and detailed documentation of required and creative elements. |
| **[11]** | **Software Engineering** | Updated test plan | /doc/test-plan.pdf expanded to include AI decision tests, mesh-collision tests, and animation playback validation. |
| **[12]** | **Reporting** | Updated bug list | GitHub Issues updated with open/closed labels, severity levels (P0 to P5), and assigned members. |

---

## Creative Elements

| # | Feature | Level | Description / Implementation in Space Defender |
|:-:|----------|:-----:|-----------------------------------------------|
| **[1]**  **Simple Rendering Effects**| **Invincibility Shader Effect** | Basic | Implemented a fragment shader-based invincibility effect that makes enemies flash yellow when hit or during temporary invincibility. The flashing frequency increases over time to visually signal the effect fading. The shader uses a time-based uniform variable to control brightness and oscillation speed. |
| **[24]** Basic integrated assets| **Custom 2D Mesh Assets** | Basic | Created and exported custom player, enemy, and bullet models in Blender, converted them to .obj meshes, and fully integrated them into the game. These meshes are now used both for rendering and precise mesh-based collision detection in PhysicsSystem. |

---

## AI System Notes

Our current AI system combines a decision-tree structure with a reward-based evaluation system.  
Each enemy evaluates multiple factors - health ratio, distance to the player, and incoming bullet threat - using a reusable tree-based decision model (not hard-coded).  
At the same time, a Reward System provides numerical weights for different behavioral tendencies (aggression, fear, and survival), influencing the scoring functions used in each decision branch.  
During testing, the AI behavior may show minor fluctuations due to the presence of noise factors and reward balancing, but the overall behavioral direction remains correct (for example, low-HP enemies retreat, surrounded enemies dodge, and aggressive types chase more frequently).  
The Reward System and utility-based scoring layer have been implemented and validated internally, but their full integration and fine-tuning are planned for the next milestone (M3) as a creative element.  

The Helgedog's behavior is influenced by multiple internal states and weighted reward factors (aggression, fear, survival). Because the system uses continuous scoring rather than fixed thresholds, its reactions may vary slightly between runs - it behaves somewhat like a black box.  
The Helgedog is tuned to be aggressive but still capable of dodging bullets when under heavy fire. During testing, try engaging it from longer distances while firing multiple projectiles to observe its evasion triggers.  

Unlike the Helgedog, which has high aggression and tends to pursue the player more actively, the Cruiser's balanced rewards make its actions less predictable but generally steady. This enemy can sometimes dodge, retreat, or attack depending on small variations in distance and perceived threat. This variety helps create more dynamic and non-repetitive encounters during gameplay.

## Shell System Notes

### Shell Ownership

Shells cannot damage or collide with their own owner entity.
This prevents self-inflicted damage and ensures consistent combat logic.

---

### Shell Colors

Each shell type has a distinct visual color for quick identification:

* Armor-Piercing (AP): Light Blue
* High-Explosive (HE): Orange
* Bullet: Yellow
* Enemy Shells: White

---

### Shell Attributes

Different shell types have unique gameplay behaviors and characteristics:

* **Armor-Piercing (AP):** High penetration, medium damage, can ricochet, normal firing frequency, normal shell speed.
* **High-Explosive (HE):** Low penetration, high damage if penetrated / low damage if not, cannot ricochet, normal firing frequency, normal shell speed.
* **Bullet:** Low penetration, low damage, can ricochet, super rapid firing, fast shell speed.

---

### Armor Shell Interaction

The effectiveness of armor depends on both its thickness and the shell incident angle.

* **Effective Armor (Ea):** `Ea = a / cos(theta)`
  where `a` is the armor thickness and `theta` is the incident angle between shell and armor surface.

* **Penetration:** Occurs if `Ea < shell_penetration`.

* **Ricochet:** Happens when the incident angle `theta > 45 degree`, forcing a ricochet.

* **After Ricochet:** The shell penetration decreases by 10% (`shell_penetration *= 0.9`), and it can still travel and hit other enemies until its penetration value drops to zero, at which point the shell is destroyed.

---

### Damage Calculation

Damage outcomes depend on whether the shell penetrates the target armor:

* If penetration succeeds => deal full shell damage.
* If a HE shell fails to penetrate => deal 33% of shell damage as splash damage.


---

### Audio & Visual Feedback

All shell types include synchronized **audio and visual effects**:

* A clear metallic sound for ricochets.
* A dull impact sound for blocked (non-penetrating) hits.
* A heavy explosion or impact sound for successful damage.

---

## **Milestone 1**

### **Screenshot**

![Milestone 1 Overview](doc/screenshots/screenshot1.png)
*Shows player and enemy ships in the active battle scene.  
Enemies spawn randomly from the top of the screen, and the red cruisers follow curved and linear motion paths.  
The player can move freely using **W/A/S/D**, restart the game with **R**, and exit with **Esc**.  
The background uses layered parallax scrolling, and enemy bullets fire toward the player with &plusmn;30&deg; dispersion.*



![Milestone 1 Overview](doc/screenshots/flicker_opacity.png)

*Demonstrates the simple rendering + key-frame interpolation feature: the red cruiser transparency oscillates smoothly between visible and invisible states.*

![Milestone 1 Overview](doc/screenshots/boundary.png)
*The player ship (bottom left) is positioned at the edge of the playable area.
All four sides (top, bottom, left, and right) have collision boundaries.
The player cannot move outside the 1440 &times; 850 px game window (with a 10 px safety margin defined in GameConfig).*

![Milestone 1 Overview](doc/screenshots/shoot.png)

*The player ship rotates toward the aiming direction and fires bullets with a &plusmn;5&deg; random spread.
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
|  [3] | Rendering            | **Key-frame / State Interpolation (10 pts)**         | Implemented `FlickerSystem` which smoothly interpolates opacity (&alpha;) between 0.25 and 1.0 using a sinusoidal function. This creates a periodic fade / invisibility effect over &asymp;1.2 s per cycle. |
|  [4] | Gameplay             | **Keyboard / Mouse Control (5 pts)**                 | Player movement controlled with `WASD`; aim follows mouse position; left mouse fires bullets. Keys `R` and `Esc` restart and exit respectively.                                    |
|  [5] | Gameplay             | **Random / Coded Action (5 pts)**                    | Randomized bullet spread: player &plusmn;5&deg; (`PLAYER_SHOOT_SPREAD_DEG`), enemy &plusmn;30&deg; (`ENEMY_SHOOT_SPREAD_DEG`). Random spawn timing adds variation to enemy waves.                                     |
|  [6] | Gameplay             | **Well-defined Game-space Boundaries (10 pts)**      | All entities are clamped within `WINDOW_WIDTH &times; WINDOW_HEIGHT` (1440&times;850) with `SCREEN_BOUNDARY_MARGIN = 10 f`. Projectiles despawn when leaving screen bounds.                                 |
|  [7] | Gameplay             | **Simple Collision Detection & Resolution (10 pts)** | Axis-aligned bounding-box (AABB) collision between sprites handled in `PhysicsSystem`. On collision: damage applied and entities marked for cleanup.                                            |
|  [8] | Stability            | **Stable Frame Rate (5 pts)**                        | Frame rate stable &asymp;60 FPS on Windows and macOS. Optimized water effect and texture draw calls to minimize lag.                                                                                  |
|  [9] | README               | **All Sections Completed (5 pts)**                   | README includes team info, description, user inputs, screenshot, required + creative elements, and build instructions.                                                                          |
| [10] | Software Engineering | **Test Plan (5 pts)**                                | `/doc/test-plan.pdf` covers all gameplay features and expected results, including angle dispersion and opacity interpolation tests.                                               |
| [11] | Reporting            | **GitHub Issues (5 pts)**                            | All bugs and enhancements recorded under GitHub Issues with severity tags (P0 to P5) and assigned members.                                                                                         |

---

### **Creative Elements**
 * [1] Simple Rendering Effects  Fragment shader receives a dynamic uniform float alpha from C++ to control entity transparency. Produces smooth fade-in/fade-out and short invisibility effects.

 * [2] Parallax Scrolling Backgrounds  Three textured layers (stars, nebula, stone) scroll at different speeds to create real depth instead of flat translation.

 * [23] Audio Feedback Event-based audio system with shooting, collision, and death sounds, plus looping background music.


|   #  | Feature                            | Level | Description / Implementation in *Space Defender*                                                                                                                                                                                                                                                                             |
| :--: | :--------------------------------- | :---- | :--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
|  [1] | **Simple Rendering Effects**       | Basic | Implemented `FlickerOpacity` system that passes a dynamic `uniform float alpha` to the fragment shader. The shader multiplies the sprites color by `alpha`, causing smooth transparency oscillation over time. This produces a periodic **fade / invisibility effect**, satisfying the fragment-shader uniform requirement. |
|  [2] | **Parallax Scrolling Backgrounds** | Basic | Three independent texture layers (stars, nebula, water) scroll at distinct speeds using the `ScrollSpeed` component. Combined movement creates a **depth illusion** instead of simple translation, implementing true parallax scrolling.                                                                                     |
| [23] | **Audio Feedback**                 | Basic | Added background music and multiple sound effects via `SDL2_mixer`: (1) player shooting, (2) enemy explosion, (3) player death. Background track reflects the battle atmosphere. All sounds are event-triggered within `AudioSystem`.                                                                             |
