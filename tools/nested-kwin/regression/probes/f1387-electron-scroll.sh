#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# f1387-electron-scroll: an Electron window that opens on a scrolling screen takes a column (#1387).
# Runner: 1 output, flag S. Needs electron on PATH (PZR_ELECTRON names another binary).
# The row sets PZR_EMODE, how clients/electron/main.js shows its window: plain (shown at once),
#   deferred (show: false, shown at ready-to-show), maximized (maximized at ready-to-show) or
#   splash (a frameless 300x350 splash closes, then the main window opens).
# Staging: Virtual-0 scrolling with one GTK column g1. Then the Electron window e1 opens.
# Asserts: e1 is a column of the Virtual-0 strip, and it is not floating.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
EL=$(command -v "${PZR_ELECTRON:-electron}") || stage_fail "no electron on PATH (set PZR_ELECTRON)"
kwjs_ok
assign Virtual-0 "scrolling:"
sleep 2
# PZR_KRULE=SCREEN adds the reporter's KWin rule for e1's class: screen SCREEN, forced (screenrule=2).
if [ -n "${PZR_KRULE:-}" ]; then
    RF="$XDG_CONFIG_HOME/kwinrulesrc"
    printf '[General]\ncount=1\nrules=pz1387\n\n[pz1387]\nDescription=pz1387\nscreen=%s\nscreenrule=2\nwmclass=org.pz.electron\nwmclassmatch=1\n' "$PZR_KRULE" > "$RF"
    on_exit 'rm -f "$XDG_CONFIG_HOME/kwinrulesrc"; qdbus6 org.kde.KWin /KWin reconfigure >/dev/null 2>&1'
    qdbus6 org.kde.KWin /KWin reconfigure >/dev/null
    sleep 1
fi
open g1 400 300
sleep 2
emark
dmark
setsid env -u QT_PLUGIN_PATH WAYLAND_DISPLAY="$WAYLAND_DISPLAY" ELECTRON_OZONE_PLATFORM_HINT=wayland \
    "$EL" --ozone-platform=wayland "$PZR_CLIENTS/electron" e1 "${PZR_EMODE:-plain}" > "$NEST/electron.log" 2>&1 < /dev/null &
sleep 8
kwjs 'const wins = workspace.windowList();
for (var i = 0; i < wins.length; i++) {
    var w = wins[i];
    print("EWIN cap=" + w.caption + " class=" + w.resourceClass + " desktopFile=" + w.desktopFileName + " normal="
          + w.normalWindow + " dialog=" + w.dialog + " splash=" + w.splash + " transient=" + w.transient
          + " skipTaskbar=" + w.skipTaskbar + " minSize=" + w.minSize.width + "x" + w.minSize.height
          + " maxSize=" + w.maxSize.width + "x" + w.maxSize.height + " geo=" + w.frameGeometry.width + "x"
          + w.frameGeometry.height + " onAll=" + w.onAllDesktops + " desktops=" + w.desktops.length
          + " activities=" + w.activities.length);
}'
sleep 1
elog "EWIN .*" | sed 's/^/    /'
ids
U=$(uuid e1)
[ -n "$U" ] || { echo "electron log:"; tail -20 "$NEST/electron.log" | sed 's/^/    /'; stage_fail "e1 never mapped"; }
APP=$(elog "EWIN cap=e1 .*" | head -1 | sed 's/.* desktopFile=\([^ ]*\) .*/\1/')
[ -n "$APP" ] && [ "$APP" != "e1" ] || APP=$(elog "EWIN cap=e1 .*" | head -1 | sed 's/.* class=\([^ ]*\) .*/\1/')
echo "effect lines since the open:"
elog "[^ ]*(e1|$U|electron)[^ ]*.*" | grep -v -E 'EWIN|IDWIN' | sed 's/^/    /' | head -30
echo "daemon lines since the open:"
dlog ".*($U|electron).*" | sed 's/^/    /' | head -30
ORDER=$(striporder Virtual-0)
echo "strip: $ORDER   e1 $(geo e1)"
check "e1 is a column of the strip" "$(echo "$ORDER" | grep -cw e1)" -ge 1
check "e1 is not floating" "$(floating "$APP|$U")" = false
finish
