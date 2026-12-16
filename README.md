# Game Hub (Bare Metal)

A three-game console written in bare-metal C for an STM32F4 microcontroller. It runs on a 128×160 colour TFT with three push buttons, and can also be controlled over UART.

There is no HAL library, no RTOS and no graphics library: every peripheral driver is written from scratch at register level.

## Games

| Menu icon | Game | Details |
|---|---|---|
| **S** | Space Invaders | Three lives, randomised alien waves, falling bombs, scrolling starfield. 10 points per alien. |
| **C** | Connect 4 | Two players, or one player against an AI. Win totals are kept until power-off or reset. |
| **T** | Tetris | 10×20 board, all seven pieces, rotation and line clearing. 10 points per line. |

### Connect 4 AI

The AI uses minimax with alpha-beta pruning:

- Centre columns are searched first, which prunes more branches.
- Win checks only look at lines through the last piece played, not the whole board.
- Moves are made and undone on a single board, so the board is never copied.
- Faster wins and slower losses score higher.

The search depth is currently `1`, which makes the AI easy to beat. For a stronger opponent, raise the second argument of `Game_u8GetBestMove(G_u8Board, 1)` in `APP/main.c`. Higher values take longer per move.

## Controls

| Button | UART byte | Menus | Space Invaders | Connect 4 | Tetris |
|---|---|---|---|---|---|
| Left | `L` | Previous | Move left | Move cursor left | Move left |
| Right | `R` | Next | Move right | Move cursor right | Move right |
| Drop | `D` | Select | Fire | Drop piece | Rotate |

Hold **Left + Right** for about half a second to return to the main menu. This works with the physical buttons only.

In the Connect 4 menu, **2P** is two players and **A** is against the AI.

## Hardware

- An STM32F4 board with a **25 MHz external crystal**. The drivers refer to the STM32F401.
- A 128×160 RGB565 SPI TFT with an ST7735-style command set
- Three push buttons, wired to ground (internal pull-ups are enabled)
- Optional: a UART device, such as a Wi-Fi module, for remote control

### Pinout

| Pin | Function |
|---|---|
| PA0 | TFT reset |
| PA1 | TFT A0 / DC (data/command) |
| PA5 | SPI1 SCK |
| PA7 | SPI1 MOSI |
| PA2 | Right button |
| PA3 | Left button |
| PA4 | Drop button |
| PA9 | USART1 TX |
| PA10 | USART1 RX |

The firmware does not drive a chip-select pin, so the display's CS must be held low.

UART settings are 9600 baud, 8 data bits, no parity, 1 stop bit.

## Project structure

```
APP/    Game loop, menus, Space Invaders and Tetris (main.c),
        Connect 4 rules and AI (game_logic), Connect 4 cursor (game_ui)
HAL/    Drivers for external hardware
MCAL/   Drivers for on-chip peripherals
LIB/    Fixed-width types and bit-manipulation macros
```

Most drivers follow the same file naming:

| Suffix | Contents |
|---|---|
| `_int.h` | Public interface |
| `_prg.c` | Implementation |
| `_prv.h` | Register maps and private definitions |
| `_cfg.h` | Configuration options |

### Drivers

The game uses **RCC, GPIO, SPI, SysTick, UART** and the **TFT** driver.

The repository also includes drivers the game does not currently use:

- **MCAL:** DMA, EXTI, I2C, NVIC, SYSCFG, TIM
- **HAL:** DAC, LED matrix, MPU6050 (accelerometer and gyroscope), QMC5883L (magnetometer), S2P (serial-to-parallel shift registers)

## Building

This repository contains the application and driver sources only. It does not include startup code, a linker script or an IDE project.

1. Create an empty bare-metal C project for your STM32F4 chip, for example in STM32CubeIDE. It should provide the startup file and linker script.
2. Copy `APP`, `HAL`, `MCAL` and `LIB` into the project and add them to its source folders.
3. Remove the project's generated `main.c`, because `APP/main.c` contains `main()`.
4. Build and flash.

If your crystal is not 25 MHz, update the SysTick delay constants in `MCAL/SYSTICK/SYSTICK_prg.c` and the baud rate divider in `MCAL/UART/UART_prg.c`. Both are hard-coded for 25 MHz.

## Credits

According to the source file headers, several drivers were written by or based on work by **Hager Adel**, and the TIM driver is by **Khaled Ahmed Elwan**.
