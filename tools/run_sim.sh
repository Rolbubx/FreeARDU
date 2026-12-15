#!/usr/bin/env bash
# Runs the screen simulation: builds the sim firmware, starts a virtual X
# display, the host window (tools/sim_window.py) and Renode.
#
#   tools/run_sim.sh            build + start everything
#   tools/run_sim.sh shot FILE  save a PNG of the virtual screen
#   tools/run_sim.sh stop       stop Renode, the window and Xvfb
#
# Environment:
#   RENODE    path to the renode binary (default: renode in PATH)
#   SIM_DISPLAY  X display number for the virtual screen (default 99)
#   SIM_ZOOM  window zoom factor (default 2)

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
XNUM="${SIM_DISPLAY:-99}"
ZOOM="${SIM_ZOOM:-2}"
STATE="${TMPDIR:-/tmp}/freeardu-sim"
PTY=/tmp/freeardu-display
mkdir -p "$STATE"

pid_alive() { [ -f "$1" ] && kill -0 "$(cat "$1")" 2>/dev/null; }

stop_all() {
    # Renode ignores SIGTERM in console mode, so it is killed after a short wait
    pkill -f "Renode_sim.resc" 2>/dev/null || true
    sleep 2
    pkill -9 -f "Renode_sim.resc" 2>/dev/null || true
    pkill -f "sleep 100000" 2>/dev/null || true
    for name in renode window xvfb; do
        f="$STATE/$name.pid"
        if pid_alive "$f"; then kill "$(cat "$f")" 2>/dev/null || true; fi
        rm -f "$f"
    done
    echo "simulation stopped"
}

shot() {
    out="${1:?usage: run_sim.sh shot FILE.png}"
    # Capture the top-left 800x600 of the virtual X screen (the window area)
    DISPLAY=":$XNUM" import -window root -crop 800x600+0+0 "$out"
    echo "saved $out"
}

case "${1:-start}" in
    stop) stop_all; exit 0 ;;
    shot) shot "${2:-}"; exit 0 ;;
    start) ;;
    *) echo "usage: $0 [start|shot FILE|stop]"; exit 1 ;;
esac

RENODE_BIN="${RENODE:-$(command -v renode || true)}"
[ -n "$RENODE_BIN" ] || { echo "renode not found: set RENODE=/path/to/renode"; exit 1; }

cd "$ROOT"
pio run -e mimxrt1060_evk_sim

# Virtual screen
if ! pid_alive "$STATE/xvfb.pid"; then
    Xvfb ":$XNUM" -screen 0 800x600x24 >"$STATE/xvfb.log" 2>&1 &
    echo $! >"$STATE/xvfb.pid"
    sleep 2
fi

# Host window (reads the serial frames from the pseudo-terminal)
if ! pid_alive "$STATE/window.pid"; then
    rm -f "$PTY"
    DISPLAY=":$XNUM" python3 tools/sim_window.py --zoom "$ZOOM" >"$STATE/window.log" 2>&1 &
    echo $! >"$STATE/window.pid"
    sleep 2
fi

# Renode: the sleep keeps its stdin open, otherwise it exits at EOF
if ! pid_alive "$STATE/renode.pid"; then
    ( sleep 100000 | "$RENODE_BIN" --disable-xwt --console -e 'include @Renode_sim.resc' >"$STATE/renode.log" 2>&1 ) &
    echo $! >"$STATE/renode.pid"
fi

echo "simulation started (Renode log: $STATE/renode.log)"
echo "capture: tools/run_sim.sh shot FILE.png   stop: tools/run_sim.sh stop"
