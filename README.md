# Mystic Match: The Multiverse Cup

A serial-terminal soccer RPG for the NUCLEO-L476RG. Earth-616 and the Dark Dimension are tied 2–2 after 120 minutes. With penalties about to begin, Kaecilius sabotages your equipment. Follow Coach Wong’s clue, recover your Sling-Cleats, and reopen the route to the pitch.

![Opening title and main menu on PuTTY](docs/screenshots/opening_title_artwork.png)

**Emmanuel Mozu-Simpson · Kennesaw State University · CPE 2200 Hardware Programming · Fall 2026**  
Milestone 4 demo · branch `main` · tag `milestone4-demo-v1.0`

## Start here

| Path | Contents |
|---|---|
| [myUSART2app](myUSART2app/) | Import this directory as the existing System Workbench project. Keep its project name. |
| [Core/Src/main.c](myUSART2app/Core/Src/main.c) | UART input, ASCII art, room navigation, puzzles, inventory, and the game-state switch |
| [Core/Src/game_asm.s](myUSART2app/Core/Src/game_asm.s) | Two GNU Thumb assembly functions called by C |
| [Drivers](myUSART2app/Drivers/) and [startup](myUSART2app/startup/) | Bundled HAL, CMSIS headers, device support, vendor notices, and startup assembly |
| [Project configuration](myUSART2app/) | Eclipse project metadata, CubeMX .ioc, linker script, board XML, and OpenOCD debug configuration |
| [Diagrams](docs/diagrams/) and [screenshots](docs/screenshots/) | Implemented state transitions, player journey, and original game captures |

## Build, flash, and connect

1. Use a NUCLEO-L476RG, a USB data cable for its ST-LINK connector, System Workbench for STM32 (SW4STM32) with the GNU Arm Embedded toolchain and ST-LINK/OpenOCD support, and PuTTY. On Windows, the board should appear as an ST-LINK Virtual COM Port under Device Manager → Ports.
2. Extract or clone the full tree. In System Workbench choose **File → Import → General → Existing Projects into Workspace**. Select the directory containing `myUSART2app/.project` and finish the import. A fresh workspace avoids a name conflict with the instructor’s starter project.
3. Select **myUSART2app → Build Configurations → Set Active → Debug** from the project context menu. Choose **Project → Build Project**. The managed build generates `Debug/myUSART2app.elf`. If the project type is unrecognized, check that the AC6 System Workbench plug-ins are installed.
4. Connect the ST-LINK USB port. Select **Run As → Ac6 STM32 C/C++ Application**, or use the corresponding **Debug As** option and press **Resume** after flashing. The project includes its board-specific debug configuration.
5. In PuTTY choose **Serial**. Enter the COM port identified for this board. Under **Connection → Serial**, set **115200 baud, 8 data bits, 1 stop bit, parity None, flow control None**. Open the terminal and press the board’s reset button to see the title. Leave local echo off or on Auto because the firmware echoes typed characters.
6. At the main menu choose **1**, then press **Enter**. If the terminal stays blank, check that execution has resumed, the selected port belongs to the board, and another terminal hasn’t opened it.

## Playing the game

Each screen prints its own choices. Enter one number and press Enter. On either 2×2 map, **P** marks your position. Use **1 north, 2 east, 3 south, 4 west, 5 inspect, 6 main menu, 7 inventory**. In the Sanctum, **8** opens the tunnel from the restored Rift. In the tunnel, **8** returns from its entrance and **9** enters the unlocked pitch from the portal tile. Inspecting the unlocked portal also starts the shootout.

| Selection | Effect |
|---|---|
| Easy / Hard | Base mana of 100 / 50. The missing prime, replay options, and Referee answers change with difficulty. |
| Chronos Striker | Adds 20 starting mana, waives the first wrong Referee answer’s cost, and rewinds one missed defensive dive. |
| Portal Playmaker | Gets extra prime clues and can score from 40° through 50° inclusive. Chronos requires exactly 45°. |

### Two rooms and a shootout

- **Sanctum Locker Room.** The entrance and Coach Wong occupy the top row. The one-use flask (+25 mana) and Mirror Rift occupy the bottom row. Inspect the Rift and complete the prime sequence to recover the Sling-Cleats.
- **Astral Tunnel.** The entrance and Astral VAR are above the Referee and Pitch Portal. Identify the valid goal to restore VAR and gain 15 mana. Answer the Referee’s riddle to obtain the Eye. You can complete these challenges in either order. Both are required at the portal.
- **Multiverse Pitch.** The Eye rules out one direction. Dive left, center, or right, then enter an angle (1–90°) and a mana investment (30 through the current balance). The game deducts the entire amount. Class and angle determine accuracy. A save plus a goal wins. Conceding and missing loses. Other combinations tie and trigger another round if at least 30 mana remains. Insufficient mana to shoot ends the game.

| Sanctum navigation | Astral Tunnel navigation |
|---|---|
| ![Sanctum map](docs/screenshots/sanctum_locker_map.png) | ![Tunnel map](docs/screenshots/astral_tunnel_map.png) |

[Mirror Rift interaction](docs/screenshots/Puzzle_interaction_MirrorRift.png) · [Shootout interaction](docs/screenshots/shootout_player_interaction.png) · [Trophy](docs/screenshots/multiverse_cup_ascii.png)

## How C calls assembly

The C game loop dispatches 14 enumerated states through `switch (currentState)`. C owns the player’s position, inventory flags, terminal I/O, mana balance, and outcome. Two integer-only calculations run in Thumb assembly on the Cortex-M4.

| C call | Inputs on entry | Return in r0 |
|---|---|---|
| `asm_starting_mana(difficulty, character)` | r0 = difficulty, r1 = class | Easy/Hard base + Chronos bonus if selected |
| `asm_shot_success(angle, character)` | r0 = degrees, r1 = class | 1 for a successful angle, otherwise 0 |

The assembly exports each symbol as a Thumb function. Both are leaf routines and return with `bx lr`. C checks the shot budget before calling assembly. Mana spent is never passed to the accuracy routine.

## Limits and next steps

Continue restores the current session’s exploration state from RAM. Resetting the board loses progress. The opponent repeats a three-round direction pattern. Future work could store checkpoints in flash, vary the opponent’s choices, and make additional mana widen the successful angle range.

## Credits and provenance

Developed for CPE 2200 using the instructor-provided USART starter project and course guidance. STMicroelectronics supplied the STM32 HAL and board support. System Workbench, GNU Arm tools and PuTTY supported development and serial testing. ChatGPT assisted with planning, implementation, debugging and narrative refinement. The terminal captures show the submitted game. Existing third-party license notices accompany the bundled sources.

The two game sources match the standalone Milestone 4 uploads byte for byte. Generated Debug output was omitted. Eight historical workstation paths in CubeMX bookkeeping were made project-relative. The supplied board screenshots document the author’s playthroughs. Packaging verification did not include a new board flash.

[NUCLEO-L476RG board](https://www.st.com/en/evaluation-tools/nucleo-l476rg.html) · [STM32CubeL4](https://github.com/STMicroelectronics/STM32CubeL4) · [PuTTY](https://www.chiark.greenend.org.uk/~sgtatham/putty/)
