# FreeARDU

A bare-metal learning project for Cortex-M7 (NXP i.MX RT1060), with a custom startup sequence, linker script, and a small framebuffer layer to drive a display.

This is **not** a generic framework or a finished product: it's a personal project to understand how a microcontroller works "from scratch," with no OS or Arduino core underneath. Feedback and contributions welcome.

> **What this project is :** a personal, in-progress learning exercise. It is **not** a real framework, not something meant to be adopted by other teams, and not something you should compare to mature platform tooling. If that's what you're looking for, see the "What this project is NOT (yet)" section below for direct pointers to the real thing.

## Status

🚧 **Actively in development.** Compilation may fail depending on your setup. Only tested on the NXP i.MX RT1060 EVK board.

## What this project actually does

- **Bare-metal startup** (`onstart/boot/startup.S`): Cortex-M7 initialization in assembly — stack setup, copying `.data`, zeroing `.bss`, calling C++ global constructors. Supports either a `main()` entry point or an Arduino-style `setup()`/`loop()`.
- **Linker script** (`imxrt1060.ld`): memory layout for the i.MX RT1060 (ITCM, DTCM, OCRAM, external Flash). Specific to this chip — you'll need to adapt it for any other board.
- **Minimal framebuffer**: a small API to write pixels into a buffer and push it to a display (`INIT`, `CLEAR`, `PUSH_PIXEL`, `FLUSH`).
- **Display configuration** (`DisplayDetector`): selects the explicitly configured controller and wiring. Passive pin scanning is not used because it cannot identify a TFT reliably.
- **µGUI integration** (`src/thirdparty/ugui`): the project bundles [µGUI](http://www.embeddedlightning.com/) (Achim Döbler, 2015), a small third-party embedded GUI library, wired up to the framebuffer as a pixel-drawing backend. This is used for basic on-screen rendering (filling the screen, drawing frames/lines, putting text) — it is **someone else's library integrated into the project**, not something FreeARDU itself implements from scratch. Its original license is preserved and included separately (see `THIRD_PARTY_LICENSES.md` / `src/thirdparty/ugui/LICENSE.txt`).

## What this project is NOT (yet)

To be upfront about the current limitations:

- **The supported real display paths are ILI9341 (320x240) and ST7789 SPI TFTs.** It uses GPIO1 bit-banged SPI with explicit CS/DC/RST control and RGB565 frame transfers. The wiring and controller are configured in `FreeARDU/src/infos/infos.h`; other controllers and parallel panels still need their own drivers.
- **Only one board is supported** (i.MX RT1060 EVK). Nothing is tested or guaranteed on other Cortex-M7 targets, despite the architecture being designed to be portable in theory.
- **Physical validation is still required** on the target panel and wiring; the firmware build alone cannot validate electrical connections.
- **This is not comparable to CMSIS or a vendor HAL** (like ST's HAL): those layers are validated across dozens of chip families, with years of field feedback and real error handling. FreeARDU is a learning starting point, not an alternative to those tools.
- **This is not a framework, and it is not trying to become one.** A framework implies a stable, general-purpose API meant for other teams and projects to build on top of — that requires years of iteration, real-world usage, and broad hardware validation. FreeARDU doesn't have that, doesn't claim to have it, and isn't attempting to shortcut its way there. If you came here expecting something you could drop into a production project, this isn't it — and it isn't trying to pretend otherwise.

## Project structure

Think of the repo in three layers: **build/tools at the root**, **firmware under `FreeARDU/`**, and **source modules under `FreeARDU/src/`**.

```
FreeARDU_OT_ACCNT/
│
├── platformio.ini              # PlatformIO build / flash / debug
├── platformio_post.py          # Post-build hook
├── build.sh / build.bat        # Convenience build scripts
├── Renode.* / run_*.resc       # Emulator (Renode) scripts
├── LICENSE
├── README.md                   # You are here
│
└── FreeARDU/                   # Firmware package
    ├── imxrt1060.ld            # Memory map (linker script)
    ├── include/                # Extra public headers (if any)
    ├── test/                   # Unit tests (empty for now)
    └── src/                    # All firmware source (include root)
        │
        │ ── Boot ──────────────────────────────────────────
        ├── onstart/
        │   ├── boot/           # startup.S, updmode.S (CPU bring-up)
        │   └── entrypoint/     # main.c (application entry)
        │
        │ ── Core runtime ──────────────────────────────────
        ├── bios/               # Early board / BIOS-style init
        ├── api/                # High-level FreeARDU API
        ├── process/            # Process / task helpers
        ├── command/            # Shell-style command handling
        ├── panic/              # Panic / fault reporting (C++)
        ├── hardfault/          # hardfaulthandler.S (fault entry)
        ├── memory/             # Memory helpers
        ├── string/             # String helpers
        │
        │ ── Hardware I/O ──────────────────────────────────
        ├── hardware/           # GPIO (bare-metal stubs)
        ├── uart/               # UART putchar output
        ├── infos/              # Board / build info (infos.h)
        │
        │ ── Drivers ────────────────────────────────────────
        ├── drivers/            # Driver registry, hooks, pin driver
        │   ├── driver.h/.c     # Register / start / stop drivers
        │   ├── hooks.h/.c      # Startup, shutdown and draw hooks
        │   ├── drivers.h/.c    # Built-in driver registration
        │   ├── pin/            # Pin driver (the only code touching GPIO)
        │   └── display/        # Display controller interface, shared SPI layer, ILI9341, ST7789
        │
        │ ── Graphics ──────────────────────────────────────
        ├── framebuffer/        # Pixel buffer + flush API
        ├── displaydetector/    # Guess connected display type
        └── thirdparty/
            └── ugui/           # µGUI (external library)
```

| Folder | Role in one line |
|--------|------------------|
| `onstart/` | Power-on → `main()` |
| `bios/` + `api/` | Init and public API surface |
| `process/` + `command/` | Runtime / command layer |
| `panic/` + `hardfault/` | Crash / HardFault path |
| `hardware/` + `uart/` | Low-level I/O |
| `drivers/` | Driver registry, hooks, pin and display drivers |
| `framebuffer/` + `displaydetector/` | Drawing + display probe |
| `thirdparty/ugui/` | Bundled GUI library (not FreeARDU code) |

## Prerequisites

- PlatformIO Core (or VS Code + PlatformIO extension)
- Arm GNU Toolchain (auto-installed by PlatformIO)
- A J-Link debugger
- An NXP i.MX RT1060 EVK board

## Build & flash

```bash
# Interactive Windows CLI
FreeARDU.bat

# Compile
FreeARDU.bat build debug
FreeARDU.bat build release

# Compile and run in Renode
FreeARDU.bat build-run release

# Flash via J-Link
FreeARDU.bat upload release

# Debug
FreeARDU.bat debug debug
```

The CLI also provides clean, run-existing-firmware, and serial-monitor commands:

```bash
FreeARDU.bat clean debug
FreeARDU.bat run release
FreeARDU.bat monitor

```

## Drivers and hooks

Every piece of hardware control is a **driver** (`driver_t`) with a `startup()` and a `shutdown()`. Drivers don't run on their own: the system starts and stops them, or your code calls them.

- **Pins**: a driver lists the pins it needs in `pins[]`. The pin driver (`drivers/pin/`) claims them before startup, so two drivers can't drive the same pin. Read and write pins only through `pin_write()` / `pin_read()` / `pin_claim()`.
- **Hooks** (`drivers/hooks.h`), up to 8 per event:
  - `hook_on_startup(fn)` / `hook_on_shutdown(fn)`: called with the driver that started or is about to stop.
  - `hook_on_draw(fn)`: called for every pixel drawn, with `(x, y, color)`. It returns the colour to store, so hooks can chain.
- **Keyboard**: a PS/2 keyboard on `FREEARDU_KBD_CLK_PIN` / `FREEARDU_KBD_DATA_PIN` (`infos/infos.h`). `keyboard_read()` returns key events (ASCII, or `KEY_*` for Enter, Backspace, Esc, Tab and the arrows). The GPIO interrupt on CLK calls `keyboard_on_clock_falling()`.
- **Mouse**: a PS/2 mouse on `FREEARDU_MOUSE_CLK_PIN` / `FREEARDU_MOUSE_DATA_PIN`. `mouse_read()` returns `mouse_event_t` (relative `dx`/`dy`, `dy` positive downwards, and the button mask). At startup the driver sends "enable data reporting" (0xF4). Both keyboard and mouse use the shared PS/2 framing in `drivers/ps2/`. Both lines are open-drain and need external pull-ups (about 4.7 kΩ) to 3.3 V.
- **Display controllers** implement `display_ops_t` (`drivers/display/display.h`). ILI9341 and ST7789 are built in, and they share the SPI layer in `drivers/display/spi_tft.c`. The controller is chosen with `FREEARDU_SPI_CONTROLLER` in `infos/infos.h`.

```c
#include "drivers/driver.h"
#include "drivers/hooks.h"

static uint32_t grayscale(int16_t x, int16_t y, uint32_t c) {
    (void)x; (void)y;
    uint8_t g = (uint8_t)(((c >> 16) + (c >> 8 & 0xFF) + (c & 0xFF)) / 3);
    return ((uint32_t)g << 16) | ((uint32_t)g << 8) | g;
}

void on_start(const driver_t *drv) { /* drv->name just started */ }

void app_boot(void) {
    hook_on_startup(on_start);
    hook_on_draw(grayscale);
}
```

A new driver is a `driver_t` with its pins, registered in `drivers_init()`:

```c
static const int led_pins[] = {13};
static int led_start(driver_t *self)  { pin_set_output(13, false); return 0; }
static void led_stop(driver_t *self)  { pin_write(13, false); }
driver_t led_driver = {"led", led_pins, 1, led_start, led_stop, NULL, DRIVER_STATE_STOPPED};
```

At boot, `main()` calls `drivers_init()` then `driver_start_all()`. Stopping (the kernel stopping hook, see `memory/memory.h`) calls `driver_stop_all()`, in reverse order.

## Screen simulation (no hardware)

The `mimxrt1060_evk_sim` PlatformIO env builds the firmware with `FREEARDU_DISPLAY_SIM=1`. Then the display is a simulated screen: each flushed frame goes out over the UART, and `tools/sim_window.py` opens a window on your computer to show it. The rest of the firmware runs unchanged under Renode.

```bash
RENODE=/path/to/renode tools/run_sim.sh        # build, then start the virtual screen, the window and Renode
tools/run_sim.sh shot screen.png               # save a picture of the screen
tools/run_sim.sh stop                          # stop everything
```

The script needs `Xvfb` (or a real display), `python3-tk`, and Renode. Without a display it fails at the window step. The frames go to the pseudo-terminal `/tmp/freeardu-display`, which Renode creates.

Frames are sent once per `display_flush()`, not per pixel: one UART message per pixel would be far too slow. The window size is `FREEARDU_DISPLAY_WIDTH/HEIGHT` in `infos/infos.h`.

## Bitmaps (.bmp)

BMP files are embedded in the firmware as C arrays, then drawn pixel by pixel (so draw hooks apply to them too):

```bash
python3 tools/bmp2c.py assets/logo.bmp   # writes FreeARDU/src/bitmaps/logo.c and .h
```

```c
#include "bitmaps/bmp.h"
#include "bitmaps/logo.h"

bmp_draw(10, 10, logo_bmp, logo_bmp_len);  // top-left corner at (10, 10)
```

Supported: uncompressed 24 or 32 bit BMP, top-down or bottom-up. Palette, RLE and 8/16 bit files are refused with `BMP_ERR_UNSUPPORTED`. `assets/sample.bmp` is the sample used by the simulation demo.

## Minimal example

```cpp
#include "framebuffer/framebuffer.h"

extern Framebuffer framebuffer;

extern "C" int main() {
    if (framebuffer.INIT() != 0) {
        while (1); // no display detected
    }

    Color black = {0.0f, 0.0f, 0.0f};
    framebuffer.CLEAR(black);
    framebuffer.FLUSH();

    Color red = {1.0f, 0.0f, 0.0f};
    framebuffer.PUSH_PIXEL({10, 10}, red);
    framebuffer.FLUSH();

    while (1) {}
}
```

## What's left to do 

- [x] Add a real GPIO/SPI TFT initialization and framebuffer flush path
- [ ] Validate the configured pin wiring and µGUI rendering on the target physical display
- [ ] Add real error handling (timeouts, retries) to screen detection
- [x] Add a driver system (registry, hooks, pin driver, display controller interface)
- [ ] Test on at least one second board to validate the claimed portability
- [ ] Add tests (the `test/` folder is currently empty)
- [ ] Document the registers and timings used in `Startup.S` so it's genuinely educational, not just functional

## Why this project exists

This is mainly an exercise to understand, step by step, what happens between powering up a Cortex-M7 board and drawing the first pixel — without relying on an existing framework. If you're looking for a polished SDK or production-ready HAL, this isn't it.

## License

MIT for FreeARDU's own code — see [LICENSE](LICENSE).

This project bundles third-party software (µGUI by Achim Döbler) under its own separate license terms — see  `src/thirdparty/ugui/LICENSE.txt`.
