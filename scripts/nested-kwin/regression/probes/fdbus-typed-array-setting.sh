#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# fdbus-typed-array-setting: setSetting takes a list in the typed shapes gdbus, busctl and most
#   non-Qt clients send, and none of them crashes the daemon. Runner: 1 output, no flags.
# Staging: none beyond the session. gdbus setSetting calls.
# Asserts: scrollingWheelFocusTriggers set as an aa{sv} reads back as that trigger (Back, no
#   modifier), not an empty list. setSetting of an ai and of an a{si} to that key answers false,
#   the trigger stays as it was, and the daemon keeps the same pid through all three calls.
# A FAIL means: the adaptor read a typed array as an array of variants, so the list arrived empty
#   or libdbus crashed the daemon, or a trigger setter stored a list the schema emptied.
set -u
NEST="$1"
LOG="$2"
. "$(dirname "$0")/../lib.sh"
kwjs_ok
P0=$(dpid) || stage_fail "no nested daemon"
[ -n "$P0" ] || stage_fail "no nested daemon pid"

echo "== an aa{sv} trigger list"
R=$(gsetting scrollingWheelFocusTriggers "<[{'modifier': <0>, 'mouseButton': <8>}]>")
echo "  setSetting: $R"
check "setSetting of the aa{sv} list" "$R" = "(true,)"
sleep 1
GOT=$(gdbus call --session --dest org.phosphor_works.Placement --object-path /org/phosphor_works/Placement \
    --method org.phosphor_works.Placement.Settings.getSetting scrollingWheelFocusTriggers 2>&1)
echo "  getSetting: $GOT"
check "the stored trigger's mouse button" "$(echo "$GOT" | grep -c "'mouseButton': <8>")" -eq 1

echo "== an ai and an a{si} to the same key"
R=$(gsetting scrollingWheelFocusTriggers "<[1, 2]>")
echo "  ai: $R"
check "setSetting of an ai to a trigger key" "$R" = "(false,)"
R=$(gsetting scrollingWheelFocusTriggers "<{'modifier': 1}>")
echo "  a{si}: $R"
check "setSetting of an a{si} to a trigger key" "$R" = "(false,)"
sleep 1
P1=$(dpid)
check "the daemon pid after the typed arrays" "$P1" = "$P0"
GOT=$(gdbus call --session --dest org.phosphor_works.Placement --object-path /org/phosphor_works/Placement \
    --method org.phosphor_works.Placement.Settings.getSetting scrollingWheelFocusTriggers 2>&1)
echo "  getSetting: $GOT"
check "the trigger after the refused writes" "$(echo "$GOT" | grep -c "'mouseButton': <8>")" -eq 1
finish
