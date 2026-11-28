#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# fchord-button-held: a mouse button used as the modifier of the strip's wheel chord does not
# reach the window under the pointer, and a plain click of it still does (#1334).
# Runner: 1 output, flag F.
# Staging: Virtual-0 scrolling, the focus wheel chord set to the Back button with no keyboard
#   modifier (Scrolling.Wheel.Focus Triggers in config.json), windows a and b, and over them a Qt window w that logs
#   every button event it receives (buttonlog_qt.py). Staging gate: the setting is taken and w maps.
# Asserts: Back held while the wheel turns two notches moves the strip's focus, and w logs no Back
#   press and no Back release. A plain Back click with no wheel reaches w as one press and one
#   release, and so does a Back drag of 60 px with no wheel (its press is sent when it starts to
#   travel).
# A FAIL means: the chord's button reached the window (a browser goes back a page), or the hold
#   ate an ordinary click.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
kwjs_ok
BLOG="$NEST/fchord-buttonlog.txt"
rm -f "$BLOG"
on_exit 'rm -f "$BLOG"'
# In config.json, not setSetting: a trigger list sent with gdbus setSetting reaches the effect as
# an empty list.
CFG="$XDG_CONFIG_HOME/phosphor-works/plasmazones/config.json"
python3 -I - "$CFG" <<'PYEOF' || stage_fail "could not write the wheel trigger"
import json, os, sys
path = sys.argv[1]
data = json.load(open(path)) if os.path.exists(path) else {}
node = data
for part in ("Scrolling", "Wheel", "Focus"):
    node = node.setdefault(part, {})
node["Triggers"] = [{"modifier": 0, "mouseButton": 8}]
os.makedirs(os.path.dirname(path), exist_ok=True)
json.dump(data, open(path, "w"), indent=4)
PYEOF
PZ org.phosphor_works.Placement.Settings.reloadSettings >/dev/null
assign Virtual-0 "scrolling:"
sleep 2
open a
open b
qtclient buttonlog_qt.py w "$BLOG"
sleep 2
ids
G=$(geo w)
[ -n "$G" ] || stage_fail "w never mapped"
read -r X Y W H _ <<< "$G"
CX=$((${X%.*} + ${W%.*} / 2))
CY=$((${Y%.*} + ${H%.*} / 2))
activate w
fake abs "$CX" "$CY" wait 300
# A control click with the left button, so the log is known to work.
fake down left wait 60 up left wait 300
[ "$(grep -c '^press 1$' "$BLOG" 2>/dev/null)" -ge 1 ] || stage_fail "w logged no left click ($(cat "$BLOG" 2>/dev/null))"
: > "$BLOG"
A0=$(activecap)

echo "== Back held, two wheel notches back, Back released"
fake abs "$CX" "$CY" wait 200 down 275 wait 200 wheel -15 wait 300 wheel -15 wait 300 up 275 wait 500
echo "  log: $(tr '\n' ' ' < "$BLOG") | active $A0 -> $(activecap)"
check "the chord moved the strip's focus" "$(activecap)" != "$A0"
check "Back presses w received during the chord" "$(grep -c '^press 8$' "$BLOG")" -eq 0
check "Back releases w received during the chord" "$(grep -c '^release 8$' "$BLOG")" -eq 0

echo "== a plain Back click with no wheel"
: > "$BLOG"
activate w
G=$(geo w)
read -r X Y W H _ <<< "$G"
fake abs $((${X%.*} + ${W%.*} / 2)) $((${Y%.*} + ${H%.*} / 2)) wait 200 down 275 wait 100 up 275 wait 600
echo "  log: $(tr '\n' ' ' < "$BLOG")"
check "Back presses w received from the click" "$(grep -c '^press 8$' "$BLOG")" -eq 1
check "Back releases w received from the click" "$(grep -c '^release 8$' "$BLOG")" -eq 1

echo "== Back held and dragged 60 px with no wheel"
: > "$BLOG"
PX=$((${X%.*} + ${W%.*} / 2 - 30))
PY=$((${Y%.*} + ${H%.*} / 2))
fake abs "$PX" "$PY" wait 200 down 275 wait 100 path "$PX" "$PY" $((PX + 60)) "$PY" 6 30 wait 200 up 275 wait 600
echo "  log: $(tr '\n' ' ' < "$BLOG")"
check "Back presses w received from the drag" "$(grep -c '^press 8$' "$BLOG")" -eq 1
check "Back releases w received from the drag" "$(grep -c '^release 8$' "$BLOG")" -eq 1
finish
