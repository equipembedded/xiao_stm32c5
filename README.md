# STM32C5 Bare-Metal XSPI Flash Driver (Lesson 04)

All code written by Equip Embedded in this repository is licensed under the MIT License.

STM32CubeIDE-generated files (startup code, linker scripts, HAL drivers) and any third-party or vendor-supplied components — including but not limited to files from STMicroelectronics and ARM — remain under their respective licenses and copyright notices.

## Overview

This lesson builds an **XSPI flash driver from scratch** for the STM32C5 — no HAL, no libraries, just registers.

Building on the GPIO driver from Lesson 02, we configure the XSPI peripheral in indirect mode and drive a PY25Q128HA serial flash chip. You'll see how a command frame (instruction, optional address, optional data) is assembled in the control registers, how the peripheral signals transfer completion, and how a small set of helpers turns that into read, program, and erase operations.

The driver is written to be understood: comments explain *why* each register write happens, not just *what* it does.

## Features

* Register-level XSPI configuration (`DCR1`, `DCR2`, `CCR`, `TCR`, `DLR`, `IR`, `AR`, `DR`)
* `XSPI_Enable()` — enables the XSPI peripheral
* `XSPI_Init()` — sets memory type, device size, chip-select high time, delay bypass, and clock prescaler
* `XSPI_CheckDeviceID()` — reads the JEDEC ID via `0x9F` and compares against an expected value
* `XSPI_Read()` — indirect-mode memory read (`0x03`) with byte-by-byte drain of the data register
* `XSPI_WriteEnable()` — issues `WREN` (`0x06`) before any erase or program
* `XSPI_SectorErase()` — 4 KB sector erase (`0x20`)
* `XSPI_PageProgram()` — page program (`0x02`), up to 256 bytes
* `XSPI_ReadStatus()` — reads the status register (`0x05`)
* `XSPI_WaitReady()` — polls the write-in-progress bit until the device is idle
* Shared `xspi_start_indirect()` helper that builds the command frame for all transactions
* Independent driver — usable anywhere, decoupled from application logic

## Files

| File | Purpose |
|------|---------|
| `xspi.h` | Public interface: PY25Q command/configuration constants, `xspi_status_t` enum, function prototypes |
| `xspi.c` | Implementation: indirect-mode helpers, init, ID check, read, program, erase, status, ready polling |
| `main.c` | Application: GPIO/XSPI pin setup, ID check, erase → read → program → readback smoke test |

## Code Overview

`xspi_start_indirect()` is the core of the driver. Every transaction is described by the same frame:

* `CCR` — instruction mode/size/transfer rate, optional address phase (24-bit, 1 line, SDR), optional data phase (1 line, SDR)
* `TCR` — dummy cycles (zero for the commands used here)
* `DLR` — data length in bytes minus one
* `CR` — functional mode: `01` for read, `00` for write
* `IR` — instruction opcode; writing it starts the transfer when there is no address phase
* `AR` — address; writing it starts the transfer when an address phase is present

`XSPI_Read()` waits for the `FTF` (FIFO threshold) flag before draining each byte from `DR`, then waits for `TCF` (transfer complete) and idle before clearing flags.

`XSPI_PageProgram()` writes bytes into `DR` after the frame is started, then waits for completion.

`XSPI_WaitReady()` repeatedly calls `XSPI_ReadStatus()` and returns once the WIP bit (`0x01`) clears, with a caller-supplied timeout.

`XSPI_CheckDeviceID()` reads three ID bytes and packs them into a 24-bit value, returning `XSPI_ERR_ID` on mismatch.

## Board

* STM32C562 (ARM Cortex-M33) on a custom breakout board
* STLINK-V3MINIE debugger
* PY25Q128HA serial flash module
* External power supply for the flash module

## Pin Assignments

| Pin | Function | Configuration |
|-----|----------|---------------|
| PA5 | XSPI1_IO1 (SDI) | Alternate function AF9 |
| PB1 | XSPI1_IO0 (SDO) | Alternate function AF11 |
| PB2 | XSPI1_CLK | Alternate function AF9 |
| PB10 | XSPI1_CS | Alternate function AF9 |

## Prerequisites

* Familiarity with C and basic bitwise operations (`&`, `|`, `~`, `<<`)
* The STM32C5 reference manual handy for register definitions
* Lesson 02 (GPIO driver) completed — this lesson builds directly on it

## Disclaimer

This code is provided for educational purposes only.

It demonstrates direct register-level programming of the STM32 microcontroller without using the STM32 HAL. While every effort has been made to keep the code simple and easy to understand, it may contain bugs, omissions, or simplifications.

Always consult the reference manual, datasheet, and relevant hardware documentation for your specific setup before using this code in your own projects.

This project is not intended for production, commercial, or safety-critical applications.

This code is provided "as is" without warranty of any kind. Equip Embedded assumes no responsibility or liability for any hardware damage, data loss, or other issues resulting from the use or misuse of this code.