
<img width="757" height="96" alt="Optolith_Banner" src="https://github.com/user-attachments/assets/d9a2148a-8999-4cc6-b97e-8d61590fe76e" />

---

🚧 <strong>**UNDER CONSTRUCTION**</strong> 🏗️

> Development currently paused.


---

## ❓ What is Optolith Engine?

**Optolith Engine** is a custom-built 2D (and 2.5D) game engine and development environment designed to bring multiple independent games together into one interconnected experience.

<details>
<summary>  🙊 more yapping... *click to read more* </summary>

Rather than treating every game as an entirely separate application, Optolith integrates its games into a shared environment.

Imagine exploring a house in an RPG:

- A chessboard sits on a table. Interacting with it launches [**Twilight Chess**](https://github.com/TrueArChanum/chess.pno).
- A SEGA Genesis console stands in a corner. Interacting with it launches [**Hyperwurm is back!**](https://github.com/TrueArChanum/Hyperwurm-is-back)
- Other objects, locations and interactions can lead to entirely different games.

Each game has its own mechanics, identity and gameplay, yet they coexist within the same engine.

The ultimate idea is to create an interconnected collection of games, with the RPG serving as the central hub that connects them all.

---

</details>

**One engine. Multiple games. One interconnected world.**

<img width="1538" height="737" alt="Optolith-Engine" src="https://github.com/user-attachments/assets/fc9d482d-3c83-4d48-b17b-c390792264f1" />

---

<details>
<summary>  🧮 Some statistics </summary>

**Optolith-Engine Version 0.31** 
> //TODO: properly generated report via "cloc".

#### Lines of Code * Optolith Engine

bash

```bash
find ~/Desktop/Optolith_Engine/ -maxdepth 1 -type f -name "*.h" -exec cat {} + | wc -l
find ~/Desktop/Optolith_Engine/ -maxdepth 1 -type f -name "*.c" -exec cat {} + | wc -l
find ~/Desktop/Optolith_Engine/ -maxdepth 1 -type f -name "*.cpp" -exec cat {} + | wc -l
find ~/Desktop/Optolith_Engine/ -maxdepth 1 -type f -name "*.js" -exec cat {} + | wc -l
find ~/Desktop/Optolith_Engine/ -maxdepth 1 -type f -name "*.html" -exec cat {} + | wc -l
```

| File type | Lines |
| --- | --- |
| `.h` | 9,400 |
| `.c` | 69,728 |
| `.cpp` | 874 |
| `.js` | 257 |
| `.html` | 58 |
| **Total** | **80,317** |

</details>

---

## 🎮 Games of the Optolith Engine

---

**Development Preview / Disclaimer**

Optolith Engine is currently under development. 🏗️

Some visual assets shown in this preview are temporary placeholders originating from third-party games (including Shining Force). 
They are not original assets of Optolith Engine and are intended to be replaced with original artwork in future development.

All respective third-party copyrights and trademarks remain with their original owners.

This video is intended solely as a demonstration of the engine's current development progress.

> //NOTE: no cuts were made in this video! Engine Version 0.31

---

https://github.com/user-attachments/assets/c90a9289-14a2-4bc3-b6c1-bcde87e3e6c9

---

The engine currently contains several games at different stages of development.

| Game | Genre | Status |
|---|---|---|
| [**Hyperwurm is back!**](https://github.com/TrueArChanum/Hyperwurm-is-back) | Snake-like arcade game | Complete |
| [**Ruinrunners: Shaia**](https://note.com/picopico68000/n/nd7d90cb7d890?sub_rt=share_pb) | Metroidvania | Incomplete |
| **Death Metzler** | Doom-like 2.5D FPS | Incomplete |
| [**Twilight Chess**](https://github.com/TrueArChanum/chess.pno) | Chess | Complete |
| **Kingdom Game** | [**Sort The Court-like**](https://graebor.itch.io/sort-the-court) | Incomplete |
| **Slotmachine Game** | Slot machine simulator | Complete · Primitive |
| **Clanker Coin** | Stock market simulator | Complete · Primitive |
| **RPG Game** | 2D top-down real-time RPG | Incomplete |

---

<details>
<summary>  🔍 A closer look... *click to expand* </summary>

🪱 **Hyperwurm is back!**

A V12-powered, snake-like arcade game. The game is complete and available on Steam and itch.io.

👠 **Ruinrunners: Shaia**

A Metroidvania adventure currently under development.

🪓 **Death Metzler**

A Doom-inspired 2.5D first-person shooter.

♟️ **Twilight Chess**

A chess game featuring multiple AI difficulty levels. Its adapted engine components have also made their way into a standalone Penetrizzel Native Object (.pno) version.

👑 **Kingdom Game**

A kingdom-management game inspired by *Sort The Court!*.

🎰 **Slotmachine Game**

A functional, albeit primitive, slot machine simulator.

🪙 **Clanker Coin**

A stock market simulation game. Currently functional, but still primitive.

⚔️ **RPG Game**

A 2D top-down, real-time RPG featuring a unique, wound-based combat system.

The RPG is intended to be the central experience connecting the other games.

</details>

---

<details>
<summary>  🧩 An interconnected gaming experience *click to expand* </summary>

One of the defining concepts behind Optolith Engine is that its games aren't necessarily isolated experiences.

They can be accessed from within one another.

For example:

```text
                    OPTOLITH ENGINE
                           |
                     RPG GAME WORLD
                           |
             +-------------+-------------+-------------+
             |             |             |             |
           House         NPCs          Other         NPC wants stuff
             |             |           Locations       |
        +----+----+        |             |           Kingdom-Minigame
        |         |        |           Shaia
     Chessboard  SEGA    SlotMachine   or
        |       Console  or            DeathMetzler
        |         |      ClankerCoin
   Twilight    Hyperwurm Minigames
    Chess      is back!
```

The player doesn't necessarily need to exit the current game and launch another executable.

Instead, the game world itself can provide access to other experiences.

This is the foundation of the interconnected-game concept.

</details>

---

## 🎮 Controls

### ⌨️ Keyboard

Hold **ESC** to terminate, while being ingame.
**SPACE** to trigger Menu.

WASD or Arrow Keys to move around.

🎲 **Launch Minigames:**

- **F6 Key** → Kingdom
- **F7 Key** → Shaia
- **F8 Key** → Death Metzler

🪓 **While being in Death Metzler:**

- **F8 Key** → Stop Time, start Editor-Mode
- **F1 & F2Key** → Editor // sadly full of BUGs still :I

💗 **While being in Shaia (Hm...that sounds wrong...):**

- **WASD** → Movement
- Double-Tap **LEFT/RIGHT** to perform a "Shield-Charge".
- **H** → Spark-Attack
> //NOTE: Shaia still does not have any Attack animations...
- **J** → Guard
- **K** → Hold to RUN
- **SPACE** → Jump

> //NOTE: Shaia can do "Shinespark" (RUN until full speed, then crouch to charge)
> and some other Super-Metroid "Tricks" (e.g. Walljump).

### 🖱️ Mouse

- **LMB** to click stuff.
- **Middle-Mouse-Button** to "scan" a Unit.
- **RMB** ... uhm... idk what it does rly.

### 🎮 Gamepad

Gamepad is still experimental (try it out).

---

## 📦 Download & Installation

**[🦠 ☢️ Download the latest release of the Assets.pak](https://github.com/TrueArChanum/Optolith-Engine/releases/latest)**

> //NOTE: Do unzip the Assets.pak

| Image | Size |
| --- | --- |
| `Assets.pak` | 110 MiB |

Detailed installation instructions: [INSTALLATION.md](INSTALLATION.md)

---

## 🛠️ Technology

Optolith Engine is a custom-developed engine rather than a game built around an off-the-shelf engine.

The current codebase includes:

- C (and minimal C++ components; mostly for the STEAM-API wrapper, 'cause... n1 can rly understand C++, right? ...)
- SDL2 and its associated multimedia libraries
> //NOTE: did not up to SDL3, yet, cause i am too lazy...
- OpenGL rendering (GLEW)
- Custom game-state management
- Custom gameplay systems and mechanics
- Asset loading and management
- Custom editors and development tools
- Integrated game-specific systems
- Optional Emscripten support for browser-based WebAssembly builds

The engine has grown considerably over time, with individual games sharing the underlying environment.

---

<details>
<summary>  🚧 Development Status </summary>

<blockquote>
  **Development currently paused.**

  Optolith Engine is temporarily on hold while development efforts are focused on the Penetrizzel operating system.

  (...until i get rich, and can afford a 500$ per month plan for ChatGPT, 
so GPT-6 Astra shall continue the development, while running wild on a separate PC, with full control over it 
[--sandbox danger-full-access, --dangerously-bypass-approvals-and-sandbox, --ask-for-approval never], 
while i continue developing Penetrizzel).

</blockquote>

This does not mean the project is abandoned.

The existing codebase and its games represent an ongoing long-term project.

### Future plans

The current development roadmap includes:

- [ ] Resume active engine development.
- [ ] Continue development of unfinished games.
- [ ] Expand the interconnected RPG experience.
- [ ] Improve the existing engine architecture and tools.
- [ ] Polish currently primitive game implementations.
- [ ] Convert individual games into standalone applications.
- [ ] Explore porting Optolith Engine to the Penetrizzel operating system as a native `.pno` application.

### The Penetrizzel connection

One particularly ambitious future goal is to port Optolith Engine itself to [**Penetrizzel**](https://github.com/TrueArChanum/Penetrizzel).

The intention is to eventually have the engine run natively on the custom operating system, packaged as a Penetrizzel Native Object (`.pno`).

This would bring the Optolith ecosystem and Penetrizzel closer together.

</details>

---

<details>
<summary>  📦 Standalone Games </summary>

Although the games are currently integrated into Optolith Engine, the long-term intention is to make individual games available as standalone applications wherever practical.

This means that games such as Hyperwurm is back! and Twilight Chess can exist independently of the larger interconnected experience.

The integrated RPG experience, however, remains a central part of the engine's original vision.

</details>

---

## 📜 License

Optolith Engine is proprietary software.

All rights to the engine and its original source code are reserved by the author.

See license for the applicable terms.

- [LICENSE.txt](Optolith_Engine/LICENSE.txt) 

Third-party libraries retain their respective licenses and copyrights. Refer to the accompanying license documentation for details.

- [Credits.txt](Optolith_Engine/Credits.txt) 💖
- [LICENSE.Electron.txt](Optolith_Engine/LICENSE.Electron.txt)
- [LICENSE.GLEW..txt](Optolith_Engine/LICENSE.GLEW..txt) // ? typo ? xD
- [LICENSE.SDL2..txt](Optolith_Engine/LICENSE.SDL2..txt)
- [LICENSE.Shaia.txt](Optolith_Engine/LICENSE.Shaia.txt)
- [LICENSES.LZ4.txt](Optolith_Engine/LICENSES.LZ4.txt)


---

## 👤 Author

**ArChanum / TrueArChanum**

Independent Noob Kernel Developer & F-Tier Game Developer.

Optolith Engine is a long-term personal project, developed alongside the Penetrizzel operating system and its native application ecosystem.

---

<p align="center">
  <strong>OPTOLITH ENGINE</strong>
  <br>
  <em>One engine. Multiple games. One interconnected world.</em>
  <br><br>
  ⛧
</p>

**More documentation and project information will follow as development resumes.**
