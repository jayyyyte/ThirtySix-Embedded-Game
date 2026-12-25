# ThirtySix · DROP 36 for STM32

DROP 36 is a falling-block puzzle for the STM32F429I Discovery. Fill horizontal rows to score points. Team ThirtySix developed the game for Embedded Systems 2026.1, project 7 (registered as Tetris).

**Version 0.3.0** runs on Windows. CMake builds passed for Debug and Release firmware. The new version has not been tested on the board. See the [test results](docs/test_results.md).

| Main menu | Gameplay | Pause | Game over |
|---|---|---|---|
| ![Main menu](docs/menu.png) | ![Sample board](docs/play.png) | ![Pause controls](docs/pause.png) | ![Game over](docs/end.png) |

DROP 36 uses a 240 × 320 framebuffer on both platforms. The title screen shows all nine pieces around the pink Cross. Press **Enter** on Windows or **USER** on the board to start. The Windows window doubles each pixel. The gameplay image uses a sample board rendered by the same code.

## How to play

Move the white-outlined piece into place. The dashed outline shows where Drop will land it. **Next** shows the piece that will spawn after it locks. The sidebar also tracks your score, session best and level.

Every horizontal row with all 11 cells filled clears for **110 points**. Rows above move down one position per cleared row below them. Gaps stay intact. Every three lines raise the level. The game ends when a new piece cannot spawn.

### Pieces and difficulty

| Group | Pieces (cells) | Levels 1–3 | Levels 4–6 | Level 7+ |
|---|---|---:|---:|---:|
| Basic | Beam (3), Corner (3), Core (4) | 50% | 35% | 25% |
| Standard | Hook (5), Fork (5), Wave (5) | 35% | 45% | 45% |
| Advanced | Cross (5), Gate (5), Bolt (5) | 15% | 20% | 30% |

Each piece has one third of its group's probability. A level change keeps the piece already shown in **Next** and applies the new odds to the next draw. Restart draws both pieces at level 1.

Use Hook to reach a deep gap. Turn Gate so its opening fits over a single raised cell. Leave room for Cross on both sides of its center.

### Controls

| Action | Windows | Discovery board |
|---|---|---|
| Start from the menu | Enter | USER |
| Pause while playing | Enter | USER |
| Resume while paused | Enter | USER |
| Restart while paused | Space | Drop (PE6) |
| Restart after game over | Enter | USER |
| Move left or right | Left or Right arrow | PE2 or PE3 |
| Rotate 90° clockwise | Up arrow | PE4 |
| Fall faster | Hold Down | Hold PE5 |
| Drop and lock | Space | PE6 |

Restart clears the board and score, keeps the session best and continues the random sequence.

## Run on Windows

After cloning the repository, open PowerShell in the project root. Install MSYS2 UCRT64 GCC, CMake and Ninja. The [build script](build.ps1) looks for tools on PATH and in common installation directories. See the [setup guide](docs/setup.md) for custom paths.

```powershell
powershell -NoProfile -File .\build.ps1
.\build\host\CircuitDrop.exe
```

**Try your first line.** Launch a fresh instance and press Enter. Without rotating, move the first four pieces **left 4, left 1, right 2, then right 5**. Press Space after each move sequence. Three Beams and a Corner complete the bottom row. After the flash, one yellow cell remains and the score reads 110.

![Before dropping the Corner](docs/before.png) ![Full row flashing](docs/link.png) ![One cell survives](docs/after.png)

The Windows version starts with the same piece sequence each time you launch it. It simulates PWM silently. The board uses the STM32 hardware random number generator, so the same moves may produce a different result.

### Build and test manually

With a C11 compiler and CMake on PATH, run these commands from the project root.

```sh
cmake -S . -B build/host
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
```

The desktop window uses Win32. Linux supports the logic and I/O tests. Run `sh Tests/sanitize.sh` on Linux with GCC, AddressSanitizer and UndefinedBehaviorSanitizer for additional checks. The course workbook and lecture files are optional.

## Build and flash the firmware

Install STM32CubeF4 1.28.3, Arm GNU Toolchain, CMake and Ninja. Generating the IDE project also requires STM32CubeIDE and Python 3.10 or later.

```powershell
powershell -NoProfile -File .\build.ps1 -Target All -GenerateIDE
```

1. Find `ThirtySix.elf`, `ThirtySix.hex`, `ThirtySix.bin` and `ThirtySix.map` in each of `build/arm-Debug` and `build/arm-Release`. For debugging, import `build/cubeide/ThirtySix` using **Existing Projects into Workspace** in STM32CubeIDE.
2. **Check the [wiring diagram](Hardware/pin_mapping.md) before connecting components.** The LCD uses PC6 for horizontal synchronization. Connect the buzzer signal to PC8 (P1-55). Verify the board revision and module supply voltage. Test the first boot with the external headers disconnected.
3. To flash the board, connect ST-LINK over a USB data cable and select SWD in STM32CubeProgrammer. Confirm the target is an STM32F429ZI. Select the desired `ThirtySix.hex`, enable verification, program the device and reset it. See the [setup guide and LED fault codes](docs/setup.md) if the LCD stays blank, an error appears or the buzzer stays on.

### Hardware checklist

Prepare an STM32F429I Discovery board, a Mini-B USB data cable, five normally open push buttons, a compatible 3.3 V passive buzzer module with a transistor driver, a breadboard and jumper wires. The firmware uses the STM32CubeF4 HAL and BSP. STM32CubeMX is optional for this build.

On the board, check the 240 × 320 LCD, the five external buttons and USER, hardware RNG readings, and PWM feedback for locking a piece, clearing a row and ending a game. Finish with a 30-minute play test and measure input latency and display updates.

## Team

| Member | Responsibilities |
|---|---|
| Chu Tuấn Linh (team lead) | Game logic, RNG, integration and host testing |
| Nguyễn Đức Hoàng | Wiring, board configuration, LCD, buttons and sound |

## Documentation in Vietnamese

- [Project specification](AGENTS.md)
- [Architecture](docs/architecture.md)
- [Progress log](docs/progress.md)
- [Three-minute demo](docs/demo.md)
