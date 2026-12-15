#!/usr/bin/env bash
# Builds and runs the host tests against the real firmware sources.
# Usage: Claude/scratch_pad/run_tests.sh   (from anywhere)
# Needs gcc, python3. Sanitizers: ASan + UBSan.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
SRC="$ROOT/FreeARDU/src"
OUT="${TMPDIR:-/tmp}/freeardu-host-tests"
mkdir -p "$OUT"
CFLAGS="-std=c11 -Wall -Wextra -DFREEARDU_BARE_METAL -fsanitize=address,undefined -g -I$SRC -I$SRC/thirdparty/ugui -I$SRC/drivers"

DRV="$SRC/drivers/driver.c $SRC/drivers/hooks.c $SRC/drivers/pin/pin.c $SRC/drivers/ps2/ps2.c"
FAKE="$HERE/drivers/fake_gpio.c"
fail=0

run() {  # name, then the sources
    local name="$1"; shift
    echo "== $name"
    if gcc $CFLAGS -o "$OUT/$name" "$@" && "$OUT/$name" | tail -1; then :; else echo "FAILED: $name"; fail=1; fi
}

DISP="$SRC/drivers/display/ili9341.c $SRC/drivers/display/st7789.c $SRC/drivers/display/spi_tft.c $SRC/drivers/display/sim.c $HERE/drivers/fake_uart.c"
run drivers   "$HERE/drivers/test_drivers.c" "$FAKE" $DRV $DISP
run keyboard  "$HERE/drivers/test_keyboard.c" "$FAKE" $DRV "$SRC/drivers/keyboard/keyboard.c"
run mouse     "$HERE/drivers/test_mouse.c" "$FAKE" $DRV "$SRC/drivers/mouse/mouse.c"
run bmp       "$HERE/bmp/test_bmp.c" "$HERE/bmp/stub_ugui.c" "$SRC/bitmaps/bmp.c" "$SRC/bitmaps/sample.c"
run cursor    "$HERE/cursor/test_cursor.c" "$SRC/cursor/cursor.c" "$SRC/bitmaps/bmp.c" "$SRC/bitmaps/cursor.c"
echo "== sim_window"
python3 "$HERE/sim_window/test_sim_window.py" | tail -1 || fail=1

exit $fail
