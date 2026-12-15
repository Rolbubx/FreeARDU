# Host tests

Unit tests that run on the computer, not on the board. They compile the real
firmware sources (`FreeARDU/src`) with ASan and UBSan. Only the hardware
(GPIO, UART, uGUI drawing, display, mouse) is replaced by stubs.

    Claude/scratch_pad/run_tests.sh

| Folder | Tests | Stubs |
|---|---|---|
| `drivers/` | driver system, hooks, pin ownership, display controllers | `fake_gpio.c`, `fake_uart.c` |
| `drivers/test_keyboard.c` | PS/2 keyboard decoding | `fake_gpio.c` |
| `drivers/test_mouse.c` | PS/2 mouse packets, enable command | `fake_gpio.c` |
| `bmp/` | BMP decoder (24/32 bit, colour key) | `stub_ugui.c` |
| `cursor/` | cursor save/restore, movement, clamping | real `bmp.c`, uGUI stub in the test |
| `sim_window/` | frame parser of `tools/sim_window.py` | none (Python) |

`cursor/make_cursor.py` regenerates `assets/cursor.bmp` (the sprite source).

The tests are not built by PlatformIO. Run them from the repo root with a
host gcc and python3.
