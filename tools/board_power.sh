#!/bin/bash
# The power switch of the board that the pipeline tests on.
# Usage: tools/board_power.sh on|off|cycle|status
# A real switch is a command: BOARD_RELAY_ON and BOARD_RELAY_OFF hold the commands
# that apply and remove the power (a port of a USB hub, a relay board, a network
# socket). Without them the script drives a QEMU machine that stands in for the board,
# started from the image BOARD_IMAGE. The machine takes BOARD_BOOT_SECONDS to start,
# as the boot loader of a board does, and the first BOARD_SIM_STUCK power-ups never
# start, as a board does that latches up at power-on.
set -eu
dir=${BOARD_DIR:-build/board}
off_seconds=${BOARD_OFF_SECONDS:-1}
mkdir -p "$dir"

running() { [ -s "$dir/pid" ] && kill -0 "$(cat "$dir/pid")" 2> /dev/null; }

sim_on() {
    local image=${BOARD_IMAGE:?BOARD_IMAGE is not set: the board needs a program}
    local count=0 pts="" tries=0
    [ -s "$dir/powerups" ] && count=$(cat "$dir/powerups")
    echo $((count + 1)) > "$dir/powerups"
    rm -f "$dir/tty" "$dir/monitor"
    : > "$dir/qemu.log"
    qemu-system-arm -machine mps2-an386 -cpu cortex-m4 -display none -S \
        -monitor "unix:$dir/monitor,server,nowait" -serial pty -kernel "$image" \
        > "$dir/qemu.log" 2>&1 &
    echo $! > "$dir/pid"
    # QEMU names the pseudo terminal of the serial port in its first line of output.
    while [ -z "$pts" ]; do
        pts=$(sed -n 's/^char device redirected to \(\/dev\/pts\/[0-9]*\).*/\1/p' \
            "$dir/qemu.log")
        tries=$((tries + 1))
        [ "$tries" -lt 100 ] || { echo "no start, see $dir/qemu.log" >&2; exit 1; }
        [ -n "$pts" ] || sleep 0.05
    done
    ln -sf "$pts" "$dir/tty"
    if [ "$count" -ge "${BOARD_SIM_STUCK:-0}" ]; then
        # The processor starts after the time of the boot loader.
        ( sleep "${BOARD_BOOT_SECONDS:-1}"
          echo cont | socat - "UNIX-CONNECT:$dir/monitor" > /dev/null 2>&1 ) &
    fi
}

sim_off() {
    if running; then
        kill "$(cat "$dir/pid")"
        wait "$(cat "$dir/pid")" 2> /dev/null || true
    fi
    rm -f "$dir/pid" "$dir/tty"
}

power_on() {
    if [ -n "${BOARD_RELAY_ON:-}" ]; then eval "$BOARD_RELAY_ON"; else sim_on; fi
    echo "power on"
}

power_off() {
    if [ -n "${BOARD_RELAY_OFF:-}" ]; then eval "$BOARD_RELAY_OFF"; else sim_off; fi
    echo "power off"
}

case ${1:-} in
    on) power_on ;;
    off) power_off ;;
    cycle) power_off; sleep "$off_seconds"; power_on ;;
    status)
        if running; then
            echo "on, port $(readlink "$dir/tty"), power-up $(cat "$dir/powerups")"
        else
            echo "off"
        fi ;;
    *) echo "usage: board_power.sh on|off|cycle|status" >&2; exit 2 ;;
esac
