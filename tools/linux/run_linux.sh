#!/bin/bash
# Runs the demo's unattended autotest on Linux with two joined serial ports and no hardware.
#   bash run_linux.sh pty <command that starts the game ...>   two pseudo terminals (pty_pair.py)
#   bash run_linux.sh usb <command that starts the game ...>   two emulated USB serial devices (usb_serial_pair.py;
#                                                              needs sudo: loads vhci_hcd and unloads it at the end)
# The command gets GMASIO_AUTOTEST and GMASIO_SERIAL_PAIR in its environment, e.g.: bash run_linux.sh pty ./GMAsio
HERE="$(cd "$(dirname "$0")" && pwd)"
KIND=$1; shift
LOG=$(mktemp)
case $KIND in
    pty) python3 "$HERE/pty_pair.py" /tmp/gmasio_a /tmp/gmasio_b "$LOG" & ;;
    usb) lsmod | grep -q ^vhci_hcd || { sudo modprobe vhci_hcd || exit 1; LOADED=1; }
         sudo python3 "$HERE/usb_serial_pair.py" > "$LOG" 2>&1 & ;;
    *)   echo "pty or usb?"; exit 2 ;;
esac
PAIR=$!
for _ in $(seq 100); do grep -q ^ready "$LOG" && break; sleep 0.1; done
PORTS=$(sed -n 's/^ready //p' "$LOG" | tr ' ' ',')
if [ -n "$PORTS" ]; then
    sleep 1 # udev sets the new ports' group
    export GMASIO_AUTOTEST=1 GMASIO_SERIAL_PAIR="$PORTS"
    "$@"; R=$?
else echo "the $KIND pair did not start"; R=1; fi
if [ "$KIND" = usb ]; then sudo kill $PAIR; else kill $PAIR; fi
wait $PAIR 2>/dev/null
[ -n "${LOADED:-}" ] && { sleep 1; sudo modprobe -r vhci_hcd; }
echo "== the $KIND pair saw"; cat "$LOG"; rm -f "$LOG"
exit $R
