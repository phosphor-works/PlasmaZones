#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# f1387-login-race: windows that open on a scrolling screen while the daemon starts, as apps that a
# login restores do, take columns once it is up (#1387). Runner: 1 output, flag S. Needs electron
# on PATH (PZR_ELECTRON names another binary).
# The row sets PZR_RACE: pre (both windows open while the daemon is stopped, then it starts) or
#   post (the daemon restarts, and the windows open PZR_DELAY seconds after daemon.sh returns).
# Staging: Virtual-0 scrolling with one GTK column g1. The daemon is stopped. Then the GTK window
#   g2 and the Electron window e1 open, before or after the daemon starts again.
# Asserts: g2 and e1 are columns of the Virtual-0 strip, and neither floats.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
EL=$(command -v "${PZR_ELECTRON:-electron}") || stage_fail "no electron on PATH (set PZR_ELECTRON)"
kwjs_ok
assign Virtual-0 "scrolling:"
sleep 2
open g1 400 300
sleep 2
eopen() {
    setsid env -u QT_PLUGIN_PATH WAYLAND_DISPLAY="$WAYLAND_DISPLAY" "$EL" --ozone-platform=wayland \
        "$PZR_CLIENTS/electron" e1 plain > "$NEST/electron.log" 2>&1 < /dev/null &
}
dkill
emark
case "${PZR_RACE:-}" in
pre)
    open g2 400 300
    eopen
    sleep 6
    ids
    drestart
    ;;
post)
    drestart
    sleep "${PZR_DELAY:-0}"
    open g2 400 300
    eopen
    ;;
*) stage_fail "the row must set PZR_RACE to pre or post" ;;
esac
sleep 8
ids
U=$(uuid e1)
G=$(uuid g2)
[ -n "$U" ] && [ -n "$G" ] || stage_fail "a window never mapped (e1=$U g2=$G)"
ORDER=$(striporder Virtual-0)
echo "strip: $ORDER   e1 $(geo e1)   g2 $(geo g2)"
echo "effect lines about the two windows:"
elog "[^ ]*($U|$G)[^ ]*.*" | grep -v IDWIN | sed 's/^/    /' | head -20
check "g2 is a column of the strip" "$(echo "$ORDER" | grep -cw g2)" -ge 1
check "e1 is a column of the strip" "$(echo "$ORDER" | grep -cw e1)" -ge 1
check "g2 is not floating" "$(floating "org.pz.plain|$G")" = false
check "e1 is not floating" "$(floating "org.pz.electron|$U")" = false
finish
