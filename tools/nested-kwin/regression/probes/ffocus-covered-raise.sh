#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# ffocus-covered-raise: with Animations.FocusedMode at covered or revealed, the window focus leg
# starts only for the window that gets the focus when it comes to the front over a window that
# covered it, and revealed gives that leg the reveal mask. Runner: 1 output, S.
# Staging: two 600x400 windows, a and b, first with b over part of a, then side by side with a
#   gap, then b moved over part of a again.
#   Each step activates a window through KWin scripting (workspace.activeWindow), which raises it
#   and then focuses it, as a click does. No shader is assigned to the focus event in a fresh
#   session, so every leg the effect starts logs 'tryBeginShader[ "window.appearance.focus" ]' and
#   returns, and those lines are what is counted. Each leg of the covered and revealed modes also
#   logs 'focused raise:' with the caption of its window. The reveal mask goes only on a leg that
#   installs, so the revealed step assigns the fade pack to the focus event, counts the
#   'focused reveal:' lines in place of the legs, then assigns the surface-extent bounce pack, and
#   then puts the tree back. To focus a window before it is raised, as raise on release and auto
#   raise do, one script focuses it while it is kept below and then lets it back up. To lower a
#   window without a focus change, a script keeps it below.
# Asserts: in a fresh session the mode is always, the default. At covered, after the effect loads
#   again while b covers a, raising a over b starts one leg on a, with no later mode change from the
#   daemon. So the effect takes its first stack when it learns the mode. Control, at always, swapping focus between the side-by-side
#   windows starts a leg per swap. The daemon refuses a mode it does not know. At covered, the same
#   swaps start none, raising a over b while b covers it starts one on a, raising b back over a
#   starts one, and focusing a first and raising it after starts one on a. Lowering b under a while
#   b keeps the focus starts none. Focusing a window p whose dialog stays above it, while b covers
#   both, starts one on p and none on the dialog. At revealed, each raise of a and b installs one
#   leg with the reveal mask, and a surface-extent pack plays the whole window with no mask. None
#   start for a restored from minimized and raised over b in one script, and one starts when the
#   raise comes a second after the restore. None start for a minimized a that is activated, as the
#   taskbar does, and one starts when b is raised over a after it. None start for a switch to
#   another desktop and back, for focus swaps between a and b snapped into neighboring zones of
#   COLS3, or for a window that opens on top of the others.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
kwjs_ok
FOCUSLEG='tryBeginShader\[ "window\.appearance\.focus" \]'
focuslegs() { elog "$FOCUSLEG" | wc -l; }
reveals() { elog 'focused reveal:' | wc -l; }
unmasked() { elog 'focused unmasked:' | wc -l; }
# raised CAPTION: the legs of the covered and revealed modes that played on the window CAPTION
raised() { elog "focused raise: \"$1\"\$" | wc -l; }

open a 600 400
open b 600 400
moveto a 100 100
moveto b 400 100
sleep 1.5
echo "staged: a $(geo a) | b $(geo b)"
[ -n "$(geo a)" ] && [ -n "$(geo b)" ] || stage_fail "a window never mapped"

echo "== covered, a raised over b after the effect loads again"
check "the mode in a fresh session" "$(PZ org.phosphor_works.Placement.Settings.getSetting animationFocusedMode)" = always
gsetting_ok animationFocusedMode "<'covered'>"
activate b 1
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_effect_plasmazones >/dev/null
sleep 1
[ "$(qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.isEffectLoaded kwin_effect_plasmazones)" = false ] \
    || stage_fail "the effect did not unload"
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin_effect_plasmazones >/dev/null
sleep 4
[ "$(qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.isEffectLoaded kwin_effect_plasmazones)" = true ] \
    || stage_fail "the effect did not load again"
emark
activate a 1
check "legs started by raising a over b after the load" "$(focuslegs)" -eq 1
check "raises played on a after the load" "$(raised a)" -eq 1

gsetting_ok animationFocusedMode "<'always'>"
moveto b 800 100
sleep 1
echo "side by side: a $(geo a) | b $(geo b)"

echo "== control: always, focus swaps between windows that do not overlap"
activate a
emark
activate b 1
activate a 1
check "legs started by two swaps at always" "$(focuslegs)" -ge 2

echo "== a mode the daemon does not know"
check "answer to setSetting of an unknown mode" "$(gsetting animationFocusedMode "<'sometimes'>")" = "(false,)"

echo "== covered, the same swaps"
gsetting_ok animationFocusedMode "<'covered'>"
sleep 1
emark
activate b 1
activate a 1
check "legs started by two swaps between windows that do not overlap" "$(focuslegs)" -eq 0

echo "== b moved over part of a, then a raised over it"
activate b 1
moveto b 400 250
sleep 1
echo "  a $(geo a) | b $(geo b) | active $(activecap)"
case "$(activecap)" in *b*) ;; *) stage_fail "b is not the active window before the raise" ;; esac
emark
activate a 1
check "legs started by raising a over b, which covers it" "$(focuslegs)" -eq 1
check "raises played on a" "$(raised a)" -eq 1
emark
activate b 1
check "legs started by raising b back over a" "$(focuslegs)" -eq 1
check "reveal masks at covered" "$(reveals)" -eq 0

echo "== covered, a focused first and raised over b after (raise on release, auto raise)"
emark
on a 'w[i].keepBelow = true; workspace.activeWindow = w[i]; w[i].keepBelow = false;'
sleep 1
case "$(activecap)" in a) ;; *) stage_fail "a is not the active window after the focus" ;; esac
check "legs started by focusing a, then raising it over b" "$(focuslegs)" -eq 1
check "raises played on a" "$(raised a)" -eq 1

echo "== covered, b lowered under a while b keeps the focus"
activate b 1
emark
on b 'w[i].keepBelow = true;'
sleep 1
case "$(activecap)" in b) ;; *) stage_fail "b lost the focus when it was lowered" ;; esac
check "legs started by uncovering a without the focus" "$(focuslegs)" -eq 0
on b 'w[i].keepBelow = false;'
activate b 1

echo "== revealed, a raised over b again, with the fade pack on the focus event"
TREE0=$(PZ org.phosphor_works.Placement.Settings.getSetting shaderProfileTree)
case "$TREE0" in "{"*) ;; *) TREE0='{}' ;; esac
# focus_tree PACK: TREE0 with PACK assigned to the focus event
focus_tree() {
    printf '%s' "$TREE0" | python3 -I -c '
import json, sys
t = json.load(sys.stdin)
o = [e for e in t.get("overrides", []) if e.get("path") != "window.appearance.focus"]
o.append({"path": "window.appearance.focus", "profile": {"effectId": sys.argv[1]}})
t["overrides"] = o
print(json.dumps(t, separators=(",", ":")))' "$1"
}
gsetting_ok shaderProfileTree "<'$(focus_tree fade)'>"
gsetting_ok animationFocusedMode "<'revealed'>"
sleep 1
emark
activate a 1
check "reveal masks given to the leg of a raised over b at revealed" "$(reveals)" -eq 1
emark
activate b 1
check "reveal masks given to the leg of b raised back over a at revealed" "$(reveals)" -eq 1

echo "== revealed, with the surface-extent bounce pack on the focus event"
gsetting_ok shaderProfileTree "<'$(focus_tree bounce)'>"
sleep 1
emark
activate a 1
check "reveal masks given to a surface-extent leg" "$(reveals)" -eq 0
check "surface-extent legs that play the whole window" "$(unmasked)" -eq 1
activate b 1
gsetting_ok shaderProfileTree "<'$TREE0'>"
gsetting_ok animationFocusedMode "<'covered'>"
sleep 1.5

# One act, as a script or applet does it: the restore leaves a under b, and the raise follows at
# once. The un-minimize leg already shows a, so the raise that ends the restore starts none.
echo "== a minimized, then restored and raised over b, which still covers it, in one script"
on a 'w[i].minimized = true;'
sleep 1
emark
on a 'w[i].minimized = false; workspace.activeWindow = w[i];'
sleep 1
case "$(activecap)" in *a*) ;; *) stage_fail "a is not the active window after the restore" ;; esac
check "legs started by restoring a from minimized and raising it" "$(focuslegs)" -eq 0

# A raise that comes a second after the restore is the user's, and it plays.
echo "== a minimized, restored under b, then raised over b a second later"
activate b 1
on a 'w[i].minimized = true;'
sleep 1
on a 'w[i].minimized = false;'
sleep 1
emark
activate a 1
case "$(activecap)" in *a*) ;; *) stage_fail "a is not the active window after the late raise" ;; esac
check "legs started by raising a over b a second after its restore" "$(focuslegs)" -eq 1
check "raises played on a after its restore" "$(raised a)" -eq 1

# The taskbar's shape: activating a minimized window raises it while it is still minimized and
# unminimizes it after, so the restack that puts a on top happens before a counts as a window.
echo "== a minimized, restored by activating it, then b raised over it"
on a 'w[i].minimized = true;'
sleep 1
emark
activate a 1
case "$(activecap)" in *a*) ;; *) stage_fail "a is not the active window after activating it minimized" ;; esac
check "legs started by restoring a through activation" "$(focuslegs)" -eq 0
emark
activate b 1
check "legs started by raising b over a, which covers it, after the restore" "$(focuslegs)" -eq 1

echo "== covered, p with a dialog that stays above it, both under b, then p focused"
client dialog_gtk.py p 600 400
moveto p 900 450
moveto p-dialog 1050 550
moveto b 950 480
sleep 1
echo "  p $(geo p) | p-dialog $(geo p-dialog) | b $(geo b)"
[ -n "$(geo p)" ] && [ -n "$(geo p-dialog)" ] || stage_fail "p or its dialog never mapped"
activate b 1
emark
activate p 1
case "$(activecap)" in p) ;; *) stage_fail "p is not the active window after the focus" ;; esac
check "legs started by focusing p under b" "$(focuslegs)" -eq 1
check "raises played on p" "$(raised p)" -eq 1
check "raises played on its dialog" "$(raised p-dialog)" -eq 0
on p-dialog 'w[i].closeWindow();'
on p 'w[i].closeWindow();'
moveto b 400 250
sleep 1

echo "== a desktop switch away and back"
newdesk 1 D2
emark
desk 2
desk 1
check "legs started by switching to desktop 2 and back" "$(focuslegs)" -eq 0

echo "== a and b snapped side by side into zones"
setting snapAssistEnabled false
assign Virtual-0 "$COLS3"
sleep 1.5
ids
AU=$(uuid a)
BU=$(uuid b)
[ -n "$AU" ] && [ -n "$BU" ] || stage_fail "no window ids for a and b"
PZ org.phosphor_works.Placement.Control.snapWindowToZone "org.pz.plain|$AU" 1 Virtual-0 >/dev/null
PZ org.phosphor_works.Placement.Control.snapWindowToZone "org.pz.plain|$BU" 2 Virtual-0 >/dev/null
sleep 2
echo "  a $(geo a) | b $(geo b)"
case "$(zoneof "org.pz.plain|$AU")$(zoneof "org.pz.plain|$BU")" in "{"*"}{"*"}") ;; *) stage_fail "a and b did not both snap" ;; esac
emark
activate a 1
activate b 1
activate a 1
check "legs started by three swaps between snapped windows" "$(focuslegs)" -eq 0

echo "== a new window that opens on top"
emark
open c 600 400
sleep 1.5
[ -n "$(geo c)" ] || stage_fail "c never mapped"
check "legs started by c opening over a and b" "$(focuslegs)" -eq 0
finish
