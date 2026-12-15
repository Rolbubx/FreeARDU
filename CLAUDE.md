# CLAUDE.md — FreeARDU

Bare-metal firmware for the NXP i.MX RT1060 EVK (Cortex-M7). Work on branch
`claude/awesome-galileo-wsuna6`. Do not open a PR unless asked. `main` is
updated only when the user asks for it (fast-forward, never force).

## Build and run

Run everything from the **repo root** (where `platformio.ini` is).

| Command | What it does |
|---|---|
| `pio run -e mimxrt1060_evk` | Hardware build. ELF: `.pio/build/mimxrt1060_evk/firmware.elf` |
| `pio run -e mimxrt1060_evk_release` | Release build |
| `pio run -e mimxrt1060_evk_sim` | Simulation build (`-DFREEARDU_DISPLAY_SIM=1`) |
| `RENODE=/path/to/renode tools/run_sim.sh` | Build sim, start Xvfb + host window + Renode |
| `tools/run_sim.sh shot out.png` | Screenshot of the virtual screen |
| `tools/run_sim.sh stop` | Stop Renode (SIGKILL), window, Xvfb |

Renode 1.15.3 has no RT1060 board: `renode/imxrt1060_sim.repl` uses the RT1064 board
plus a flash at 0x60000000. Renode ignores SIGTERM in console mode.

## Where things are

All firmware source is under `FreeARDU/src/` (PlatformIO `src_dir`). Config lives in
`FreeARDU/src/infos/infos.h` (display size, SPI controller, driver pins, VERSION).

| Topic | Files |
|---|---|
| Entry point, shell, splash, boot | `onstart/entrypoint/main.c` (`main`, `display_splash`) |
| Startup / update mode assembly | `onstart/boot/startup.S`, `onstart/boot/updmode.S` |
| Driver system (register, start, stop, pin ownership) | `drivers/driver.{h,c}`, `drivers/drivers.{h,c}` (`drivers_init` registers all) |
| Hooks (startup, shutdown, per-pixel draw) | `drivers/hooks.{h,c}` |
| Pin driver (claims pins, read/write) | `drivers/pin/pin.{h,c}` |
| Display ops (init/write_pixel/flush) | `drivers/display/display.h`, `ili9341.c`, `st7789.c`, `sim.c`, shared SPI in `spi_tft.{h,c}` |
| Framebuffer (RGB888 buffer, uGUI backend, C API) | `framebuffer/framebuffer.{h,cpp}`, `framebufferapi.h` |
| Raw pixel get/put (no hooks) for save/restore | `framebuffer/framebuffer.cpp` (`display_get_pixel`, `display_put_pixel_raw`) |
| uGUI (third-party, do not edit) | `thirdparty/ugui/` |
| BMP decoder (24/32 bit, colour key) | `bitmaps/bmp.{h,c}` (`bmp_draw`, `bmp_draw_keyed`) |
| Embedded bitmaps (generated, do not edit) | `bitmaps/sample.*`, `bitmaps/wallpaper.*`, `bitmaps/cursor.*` |
| Mouse cursor | `cursor/cursor.{h,c}` (`cursor_init/show/hide/poll`) |
| PS/2 shared framing | `drivers/ps2/ps2.{h,c}` (RX frame decode, TX, `ps2_host_send`) |
| PS/2 keyboard | `drivers/keyboard/keyboard.{h,c}` (`keyboard_read`, `KEY_*` codes) |
| PS/2 mouse | `drivers/mouse/mouse.{h,c}` (`mouse_read`, `mouse_event_t`) |
| GPIO register access | `hardware/gpiobaremetal.{h,cpp}` (`gpio_configure_input`, `gpio_read`, ...) |
| UART (blocking reads, idle hook) | `uart/uartputchar.{h,cpp}` (`uart_set_idle_hook` runs while `uart_getc` waits) |
| Memory / smart pointer list | `memory/memory.{h,c}` |
| Processes (not scheduled yet) | `process/process.{h,cpp}` |
| Commands | `command/command.{h,cpp}`, `command/commands.cpp` |
| Panic / fault handlers | `panic/` |
| Linker script | `FreeARDU/imxrt1060.ld` |

Asset and tool scripts:
- `assets/*.bmp` are sources. `tools/bmp2c.py assets/x.bmp` regenerates
  `FreeARDU/src/bitmaps/x.{c,h}`. Never hand-edit the generated files.
- `tools/sim_window.py`: host window that reads frames from `/tmp/freeardu-display`.
- `renode/`, `Renode_sim.resc`: simulation platform and script.
- Older `.bat`/`.sh`/`.resc` files at the root come from the original project; they are not used by the workflow above.

## Conventions

- Drivers: C, with `driver_t` (`name`, `pins`, `pin_count`, `startup`, `shutdown`).
  Claim pins only through the pin driver. Register in `drivers/drivers.c`.
- Framebuffer and C API: C++ in `framebuffer.cpp`, exposed with `extern "C"`.
  Anything called from C needs an `extern "C"` declaration in a header.
- Draw path: `UG_DrawPixel` goes through `hooks_apply_draw`. Save/restore must use
  the raw functions, or hooks would run twice.
- Pin count: `GPIO_PIN_COUNT` is 20 (`hardware/gpiobaremetal.h`).
- Max 8 drivers, max 8 hooks per event (`drivers/driver.h`, `drivers/hooks.h`).
- Keep the default `FREEARDU_DISPLAY_SIM=0` in `infos.h`; the sim env sets it.

## Verification

- Host unit tests were written in the session scratchpad and are not in the repo
  yet (`FreeARDU/test/` is empty). The tests covered the driver system, keyboard,
  mouse, BMP and cursor. Build them with the repo sources and ASan/UBSan.
- For display changes: run `tools/run_sim.sh`, then `shot` and look at the picture.

## Not verified on hardware (do not claim they work)

- GPIO interrupt wiring for PS/2 CLK (keyboard and mouse). Nothing calls
  `keyboard_on_clock_falling()` or `mouse_on_clock_falling()` yet.
- PS/2 host-to-device timing in `ps2_host_send` (sending 0xF4 to the mouse).
- IOMUXC offsets: taken from memory, not checked against the reference manual.
- Flash writes (planned `save_data` driver, not written).
- USB: not implemented. The chip has two USB 2.0 HS OTG controllers; a stack such as TinyUSB is needed.
- In simulation there is no mouse or keyboard input, so the cursor is shown but
  does not move. Movement is covered only by host tests.
- The cursor is only polled while the shell waits for input (`uart_getc`). It
  does not move during command execution.
- The cursor saves the background once. If the screen changes under it, the
  restored pixels can be stale.

## Git

- Commit with the footers:
  `Co-Authored-By: Claude Haiku 5.5 <noreply@anthropic.com>` and
  `Claude-Session: https://claude.ai/code/session_011Eu5UssiE18i2K8GpU3MWS`.
- Do not put model identifiers in code comments, commit messages or PR text.
