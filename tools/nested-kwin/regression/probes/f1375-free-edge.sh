#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# f1375-free-edge: on one output, a scrolling column partly past the output's edge keeps its whole
# frame, at both edges, in crop mode and with crop mode off (#1375). Runner: 1 output, flag S.
# Staging: Virtual-0 scrolling, default gaps (8). PZR_CROP=false turns crop mode off; with no
#   PZR_CROP the default is kept. g is a plain GTK window, then q is minsize_qt.py with a minimum
#   width 120 px larger than half the work area, so the strip is [g | q] and the two do not fit
#   on the output together. This is the shape of #1375: System Settings has a minimum width
#   larger than its column.
#   Step 1: focus g, so q is partly past the right edge.
#   Step 2: focus q, so g is partly past the left edge.
# Asserts: after step 1, q is on the output (not parked below it) and at least its minimum wide.
#   After step 2, g keeps the width it had after step 1, and its frame starts left of the output.
# The old build: crop mode is off by default, and the engine clamps at every edge. q parks below
#   the output in step 1, because its minimum refuses the clamp, and g is resized to the visible
#   part in step 2.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
kwjs_ok
read -r OX OY OW OH <<< "$(scr Virtual-0)"
if [ -n "${PZR_CROP:-}" ]; then
    gsetting_ok scrollingCropStraddlers "<$PZR_CROP>"
fi
assign Virtual-0 "scrolling:"
sleep 2
MINW=$((OW / 2 + 120))
open g 400 300
qtclient minsize_qt.py q 500 400 "$MINW" 200
sleep 1
ids
[ -n "$(uuid g)" ] || stage_fail "g never mapped"
[ -n "$(uuid q)" ] || stage_fail "q never mapped"
[ "$(striporder Virtual-0)" = "g | q" ] || stage_fail "the strip is not [g | q] ($(striporder Virtual-0))"

# rd CAPTION: CAPTION's frame into RX RY RW RH, whole pixels
rd() {
    local g
    g=$(geo "$1")
    [ -n "$g" ] || stage_fail "no frame for $1"
    read -r RX RY RW RH _ <<< "$g"
    RX=${RX%.*}
    RY=${RY%.*}
    RW=${RW%.*}
    RH=${RH%.*}
}

echo "== focus g: q is partly past the right edge"
activate g 2.5
echo "strip $(stripx Virtual-0) | g $(geo g) | q $(geo q)"
rd g
GW=$RW
rd q
QX=$RX
QY=$RY
QW=$RW
[ $((QX + QW)) -gt $((OX + OW)) ] || [ "$QY" -ge $((OY + OH)) ] \
    || stage_fail "q is not past the right edge ($(geo q)), so the step does not stage #1375"

echo "== focus q: g is partly past the left edge"
activate q 2.5
echo "strip $(stripx Virtual-0) | g $(geo g) | q $(geo q)"
rd g

check "q stays on the output while g has focus (y $QY)" "$QY" -lt $((OY + OH))
check "q keeps at least its minimum width $MINW (width $QW)" "$QW" -ge "$MINW"
check "g keeps its width $GW past the left edge (width $RW)" "$(within "$RW" "$GW" 2)" = yes
check "g starts left of the output (x $RX)" "$RX" -lt "$OX"
finish
