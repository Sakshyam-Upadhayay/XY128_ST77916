# Technical notes

## It is not a GC9A01

The board is printed `XY1.28YTFT-S7P`, `240*240`, `IC:GC9A01`, but the chip says otherwise. SDA works in both
directions, so its registers can be read by toggling the pins:

| Read | This panel | A real GC9A01 |
|---|---|---|
| ID, command `04h` | `7F 7F 7F` | `00 9A 01` |
| ID bytes, `DAh` `DBh` `DCh` | `7F` `7F` `7F` | `00` `9A` `01` |

The hidden command page 1 (`F0h=01`, `F1h=01`, then `F4h` to allow reading) returns the
register defaults from the Sitronix ST77916 datasheet: `B0h` onwards reads
`66 4D 2C 01 88 45 89 62 0C 15 00 08 08`, and `C0h` onwards reads
`80 20 30 00 21 31 A9 41 51 A9 41 51 7F`. The one difference is the resolution in `D0h` to
`D2h`, which reads `80 F0 F0`. `F0h` is 240, so the factory has set the chip to 240x240.

## Why ordinary ST77916 settings fail

With a normal ST77916 driver the panel shows faint stripes along its columns. The column
drivers work, but the rows are never scanned.

The rows are switched by circuits on the glass itself, and the chip has to drive them with the
right clock signals. Public settings do this for 360 lines. Their clocks end at positions
around `2D6h` to `2E9h`, but a 240-line frame is over long before that, so the scan never
finishes.

Two changes to Arduino_GFX's `st77916_150` table fix it:

1. **Shorter frame.** Every end position from `2D0h` upwards is moved 240 earlier (minus
   `F0h`). On the gate page (`F0h=10`, `F3h=10`) these are the pairs `60/61`, `63/64`,
   `70/71`, `73/74`, `E9/EA`, and `83/84`, `8B/8C` and so on up to `BB/BC`.
2. **Reversed pin order.** The chip-to-glass pin map in `C0h` to `C9h` and `D0h` to `D9h` is
   written backwards: `AA BB 01 99 88 74 65 56 47 10`.

This was found by stepping through 32 combinations of timing and pin order on a real panel.
Number 6 gave a correct picture.

The voltage and gamma values are still those of the 1.5" panel, so contrast and colour can
probably be tuned further.

## SPI speed

The module has a 1k resistor in series with each signal, which rounds off fast edges. At
start-up the library writes test values to the rotation register at rising speeds, from 4 to
80 MHz, and reads each one back slowly. It then runs one step below the fastest speed without
errors, or at 4 MHz if reading does not work.

## Board differences

- **STM32:** pin numbers such as `PA5` are above 127 on many boards, and the core refuses to
  start SPI without a MISO pin. The library picks a MISO pin on the same port that the display
  is not using.
- **RP2040/RP2350:** SCK and MOSI must belong to the same SPI port. The library chooses `SPI`
  or `SPI1` from the pin numbers.
- **Pins without hardware SPI:** the library toggles the pins itself.
