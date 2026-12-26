#!/bin/sh
# One-command Wayland GUI app launcher inside the Craft MicroVM.
#
# Automatically starts the host waypipe+socat TCP bridge, boots the Craft kernel
# with host / (ro) + writable /tmp + virtio-net, and launches the requested GUI app
# on your host Wayland compositor.
#
# Usage:
#   ./examples/kernel/run-gui.sh                       # launches gedit --standalone
#   ./examples/kernel/run-gui.sh /usr/bin/foot         # launches foot terminal
#   ./examples/kernel/run-gui.sh gedit --standalone    # explicit command
set -eu

DIR="$(cd "$(dirname "$0")" && pwd)"
PORT="${CRAFT_WAYPIPE_PORT:-$((18000 + ($$ % 1000)))}"
HOST_SOCK="/tmp/craft-wp-host-${PORT}.sock"
GUEST_TMP="/tmp/craft-guest-tmp"
MEM_MB="${CRAFT_MEM_MB:-1024}"

if [ $# -eq 0 ]; then
    APP_CMD="gedit --standalone"
else
    APP_CMD="$*"
fi

if ! command -v waypipe >/dev/null 2>&1; then
    echo "run-gui: waypipe not found (install with: sudo pacman -S waypipe)" >&2
    exit 2
fi
if ! command -v socat >/dev/null 2>&1; then
    echo "run-gui: socat not found (install with: sudo pacman -S socat)" >&2
    exit 2
fi

mkdir -p "$GUEST_TMP"
rm -f "$HOST_SOCK"

# Start host-side waypipe client + TCP bridge
WP_PID=""
SOCAT_PID=""
cleanup() {
    [ -n "$SOCAT_PID" ] && kill "$SOCAT_PID" 2>/dev/null || true
    [ -n "$WP_PID" ] && kill "$WP_PID" 2>/dev/null || true
    rm -f "$HOST_SOCK"
}
trap cleanup EXIT INT TERM

waypipe --no-gpu -s "$HOST_SOCK" client &
WP_PID=$!
sleep 0.3

socat "TCP-LISTEN:${PORT},reuseaddr,fork" "UNIX-CONNECT:${HOST_SOCK}" &
SOCAT_PID=$!
sleep 0.2

GUEST_SCRIPT="export HOME=/tmp XDG_RUNTIME_DIR=/tmp XDG_DATA_HOME=/tmp XDG_CONFIG_HOME=/tmp XDG_CACHE_HOME=/tmp GSETTINGS_BACKEND=memory NO_AT_BRIDGE=1 GTK_A11Y=none DBUS_SESSION_BUS_ADDRESS=unix:path=/tmp/no-dbus; rm -f /tmp/wp-guest.sock; socat UNIX-LISTEN:/tmp/wp-guest.sock,fork TCP:10.0.2.2:${PORT} & sleep 1; waypipe --no-gpu -s /tmp/wp-guest.sock server -- ${APP_CMD}"

echo "[run-gui] launching '${APP_CMD}' inside Craft MicroVM (mem=${MEM_MB}MiB, port=${PORT})..."
echo "[run-gui] press Ctrl-C to stop app, or Ctrl-A then x to exit QEMU."

sh "$DIR/craft-vm.sh" \
    --root=/,ro \
    --mount "type=bind,src=${GUEST_TMP},dst=/tmp,rw" \
    --mem="$MEM_MB" \
    --net \
    --init=/usr/bin/bash \
    --cmd="$GUEST_SCRIPT"
