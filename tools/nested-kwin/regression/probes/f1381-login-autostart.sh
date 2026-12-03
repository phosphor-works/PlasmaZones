#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# f1381-login-autostart: two autostarted apps whose snapped records are on the second output open
# at login on the first one, where KWin's active output starts (#1381). Runner: 2 outputs, flags
# SK, after f1381-snapped-on-second-output (it runs on the state home that probe leaves, where
# org.pz.alpha and org.pz.beta are snapped on Virtual-1).
# The row sets PZR_LOGIN. With PZR_LOGIN=1 the daemon is restarted with
#   PLASMAZONES_SESSION_START_NOW=1, so the opens fall in the login phase (the nested session has
#   no systemd user manager to read the session start from). With PZR_LOGIN=0 the daemon has no
#   session start, which is also how an open after the login phase is handled.
# Staging: a KWin script stays loaded and prints each window add, each activation and the active
#   output with a millisecond time. With no pointer or keyboard input, a2 (org.pz.alpha) and b2
#   (org.pz.beta) start 0.3 s apart, as autostart starts them. KWin opens both on Virtual-0, its
#   active output.
# Asserts: with PZR_LOGIN=1, both windows end snapped on Virtual-1, and the daemon logs the login
#   restore. With PZR_LOGIN=0, both stay floating on Virtual-0 (the reopen contract).
# A FAIL with PZR_LOGIN=1 means: a window stayed floating on the output it opened on, because no
#   record of its app is on that output. With PZR_LOGIN=0 it means: a window was pulled to
#   another monitor outside the login phase.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
SESSION="$XDG_CONFIG_HOME/phosphor-works/plasmazones/session.json"
kwjs_ok
need_outputs 2
[ -f "$SESSION" ] || stage_fail "no session.json (f1381-snapped-on-second-output must run first, and this one with flag K)"
grep -q org.pz.alpha "$SESSION" && grep -q org.pz.beta "$SESSION" \
    || stage_fail "the kept state holds no record of org.pz.alpha and org.pz.beta"
case "${PZR_LOGIN:-}" in
1)
    export PLASMAZONES_SESSION_START_NOW=1
    drestart
    sleep 2
    grep -q "PLASMAZONES_SESSION_START_NOW is set" "$NEST/daemon.log" \
        || stage_fail "the restarted daemon did not start the login phase"
    ;;
0) ;;
*) stage_fail "the row must set PZR_LOGIN to 1 or 0" ;;
esac

TRACE="$NEST/f1381-trace.js"
cat > "$TRACE" << 'EOF'
function out() { return workspace.activeScreen ? workspace.activeScreen.name : "(none)"; }
print("TRACE " + Date.now() + " start active=" + (workspace.activeWindow ? workspace.activeWindow.caption : "(none)")
      + " activeOutput=" + out());
workspace.windowAdded.connect(function (w) {
    if (!w.normalWindow) return;
    print("TRACE " + Date.now() + " added " + w.caption + " on=" + w.output.name + " activeOutput=" + out());
    w.outputChanged.connect(function () {
        print("TRACE " + Date.now() + " moved " + w.caption + " to=" + w.output.name + " activeOutput=" + out());
    });
});
workspace.windowActivated.connect(function (w) {
    print("TRACE " + Date.now() + " activated " + (w ? w.caption : "(none)") + " activeOutput=" + out());
});
EOF
qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript "$TRACE" f1381trace >/dev/null
qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.start >/dev/null 2>&1
on_exit 'qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript f1381trace >/dev/null 2>&1'
sleep 1
grep -q "js: TRACE .* start " "$LOG" || stage_fail "the trace script printed nothing (the KWin scripting flake); rerun"

dmark
emark
for spec in "a2 org.pz.alpha" "b2 org.pz.beta"; do
    set -- $spec
    setsid env WAYLAND_DISPLAY="$WAYLAND_DISPLAY" GDK_BACKEND=wayland python3 "$PZR_CLIENTS/appid_gtk.py" \
        "$1" "$2" 400 300 > /dev/null 2>&1 < /dev/null &
    sleep 0.3
done
sleep 6
echo "trace:"
elog "TRACE .*" | sed 's/^/    /'
echo "effect lines about the two windows:"
elog "[^ ]*(org\\.pz\\.alpha|org\\.pz\\.beta)[^ ]*.*" | grep -v TRACE | sed 's/^/    /' | head -40
echo "daemon restore lines:"
dlog "(resolveWindowRestore|claimPlacementForOpen|restoreFreeSize)[^\n]*(alpha|beta).*" | sed 's/^/    /'
ids
AU=$(uuid a2)
BU=$(uuid b2)
GA=$(geo a2)
GB=$(geo b2)
echo "a2: $GA floating=$(floating "org.pz.alpha|$AU") zone='$(zoneof "org.pz.alpha|$AU")'"
echo "b2: $GB floating=$(floating "org.pz.beta|$BU") zone='$(zoneof "org.pz.beta|$BU")'"
if [ "$PZR_LOGIN" = 1 ]; then
    check "a2 ends on Virtual-1" "$(outof "$GA")" = Virtual-1
    check "b2 ends on Virtual-1" "$(outof "$GB")" = Virtual-1
    check "a2 is snapped" "$(zoneof "org.pz.alpha|$AU" | cut -c1)" = "{"
    check "b2 is snapped" "$(zoneof "org.pz.beta|$BU" | cut -c1)" = "{"
    check "the daemon logs a login restore of each window" \
        "$(dlog "login open of [^ ]*(alpha|beta)[^ ]* on [^ ]*Virtual-0[^ ]* restores its app's snapped record on [^ ]*Virtual-1" | wc -l)" -ge 2
else
    check "a2 stays on Virtual-0" "$(outof "$GA")" = Virtual-0
    check "b2 stays on Virtual-0" "$(outof "$GB")" = Virtual-0
    check "a2 floats" "$(floating "org.pz.alpha|$AU")" = true
    check "b2 floats" "$(floating "org.pz.beta|$BU")" = true
fi
finish
