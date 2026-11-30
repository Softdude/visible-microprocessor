# Visible Microprocessor (Intel 8080)

An HDMI-based visible 8-bit Intel 8080 microprocessor simulator written in C and SDL2 for the Raspberry Pi, featuring a dual-screen operator console, an interactive **Page 4-2 TTL Functional Block Diagram** with discrete register LEDs, clock strobes, and two-beat (`Bus Setup -> Strobe & Latch`) single-stepping.

## Included Programs & Custom `.hex` Files

You can write your own Intel 8080 machine-language programs as plain-text `.hex` files (supporting `EQU` symbolic constants, labels, and `ADDR: HH HH ; MNEMONIC` lines) and load them at startup or live while running:

- **`TI_Soda_Machine.hex`** *(default)* — Faithful to the classic Texas Instruments 8080 Soda Machine lab plus a 1-minute Real-Time Clock (`RST 1`) interrupt.
- **`dual_interrupt.hex`** — Dual-interrupt (`RST 1` RTC + `RST 2` coin/button) vending machine controller with automatic change-making.
- **Load a custom `.hex` file:** Run `./vis8080 your_program.hex`, or drop any `.hex` file into the folder and press **`[F]`** inside the simulator to cycle programs and **`[L]`** to reload live after editing.

## Operator Controls

- **`[SPACE]`** — Single-step micro-cycle (`Beat 1: Data Setup on Bus` -> `Beat 2: Strobe Pulse & Latch Flash`)
- **`[TAB]`** — Toggle between Memory/Code/Stack view and Page 4-2 Block Diagram
- **`[F]`** — Cycle and load available `.hex` program files (`TI_Soda_Machine.hex`, `dual_interrupt.hex`, or custom `.hex`)
- **`[L]` / `[Backspace]`** — Reload active `.hex` file live from disk
- **`[1]`–`[8]`** — Toggle Input Port `00H` bits `D0`–`D7` and trigger `RST 2`
- **`[T]`** — Trigger 1-minute RTC interrupt (`RST 1`)
- **`[R]`** — Toggle auto-run | **`[M]`** — Toggle micro-step vs. full instruction step | **`[Q]`** — Quit
