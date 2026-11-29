#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# f1196-split-schemes: on a 32:9 screen, a lone tiled window takes the single-window shape, and
# Binary Split's Alternate split direction makes a 2 x 2 grid of four windows (issue #1196).
# Runner: 1 output, flag W (5120x1440).
# Staging: Virtual-0 autotile:bsp, o1 alone, then o2..o4. Staging gate: o1 fills the screen
#   (smart gaps leave a lone window no gaps), and with the default split direction the four
#   windows are four columns.
# Asserts: with autotileSingleWindowAspect 1 (16:9) o1 is 2560x1440 centered at x=1280. With bsp's
#   splitScheme Alternate the four windows stand in two columns and two rows.
# A FAIL means: the host's single-window shape or bsp's split scheme did not reach the layout.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
kwjs_ok
read -r VX VY VW VH <<< "$(scr Virtual-0)"
[ "$VW" = 5120 ] && [ "$VH" = 1440 ] || stage_fail "Virtual-0 is ${VW}x${VH}, not 5120x1440"
assign Virtual-0 "autotile:bsp"
sleep 2
open o1 400 300
sleep 2
F=$(geo o1)
echo "o1 alone: $F"
[ "$(size "$F")" = "5120x1440" ] || stage_fail "o1 does not fill the screen ($F)"

echo "== single window shape 16:9"
gsetting_ok autotileSingleWindowAspect "<1>"
sleep 2
A=$(geo o1)
echo "  o1 $A"
check "o1 at 16:9, centered" "$(rect "$A")" = "1280 0 2560 1440"
gsetting_ok autotileSingleWindowAspect "<0>"
sleep 2
check "o1 fills the screen again" "$(size "$(geo o1)")" = "5120x1440"

# distinct XS YS for the four frames: the number of different x and y origins
shape() {
    frames o1 o2 o3 o4 | python3 -c '
import sys
parts = [p.split()[1] for p in sys.stdin.read().strip().split(" | ") if p]
xy = [tuple(round(float(v)) for v in p.split(",")) for p in parts]
print(len(parts), len({x for x, _ in xy}), len({y for _, y in xy}))'
}
open o2
open o3
open o4
sleep 2
read -r N XS YS <<< "$(shape)"
echo "four windows, Longest side: $N frames, $XS x origins, $YS y origins | $(frames o1 o2 o3 o4)"
[ "$N" = 4 ] || stage_fail "four frames were not read"
[ "$XS" = 4 ] && [ "$YS" = 1 ] || stage_fail "the default split direction did not make four columns"

echo "== bsp split direction Alternate"
gsetting_ok autotilePerAlgorithmSettings "<{'bsp': <{'customParams': <{'splitScheme': <'Alternate'>}>}>}>"
sleep 3
read -r N XS YS <<< "$(shape)"
echo "  $N frames, $XS x origins, $YS y origins | $(frames o1 o2 o3 o4)"
check "x origins with Alternate" "$XS" = 2
check "y origins with Alternate" "$YS" = 2
finish
