#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build and run the host tests of the DPF app and of the platform code it uses with the system g++.
# usage: tools/test/run_host_tests.sh   (from anywhere in the repository)
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"
F="-Wall -Wextra -Werror -I$ROOT"
DPF="$ROOT/apps/dpf"

run() { echo "== $1"; "./$1"; }

g++ -std=c++03 $F -pthread "$ROOT/platform/idrive/test_notice_host.cpp" -o test_notice_host
run test_notice_host
g++ -std=c++03 $F "$ROOT/platform/idrive/test_guard_host.cpp" -o test_guard_host
run test_guard_host
g++ -std=c++03 $F "$ROOT/platform/idrive/test_removal_host.cpp" -o test_removal_host
run test_removal_host
g++ -std=c++03 $F -pthread "$ROOT/platform/idrive/test_keep_alive_host.cpp" -o test_keep_alive_host
run test_keep_alive_host
for wide in "" -DIDRIVE_WIDE_TEXT; do
    g++ -std=c++03 $F $wide "$ROOT/platform/idrive/test_text_host.cpp" -o test_text_host
    run test_text_host
done
for t in test_reader_host test_masks_host; do
    g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" "$ROOT/platform/sport-reader/$t.cpp" -o "$t"
    run "$t"
done
for t in test_values_host test_poll_host test_value_host test_feeds_host test_mixed_host test_program_host; do
    g++ -std=c++11 $F -pthread "$ROOT/platform/sport-page/$t.cpp" -o "$t"
    run "$t"
done
for t in test_wire_host test_demand_host test_session_host test_choice_host test_wake_host test_unlock_host test_pages_host test_survey_host test_extra_host test_lamp_host test_list_host test_passing_host test_wheels_host test_kept_host; do
    g++ -std=c++11 $F "$DPF/reader/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++11 $F -pthread "$DPF/reader/test_enet_host.cpp" -o test_enet_host
run test_enet_host
g++ -std=c++11 $F "$DPF/reader/test_profile_host.cpp" -o test_profile_host
echo "== test_profile_host"
./test_profile_host "$DPF/dids.cfg"
for t in test_values_host test_models_host test_cards_host test_motion_host test_screens_host test_list_change_host test_answer_host test_car_host test_scene_host test_page_host test_watch_host test_alert_host test_xdrive_host; do
    g++ -std=c++11 $F -pthread "$DPF/page/$t.cpp" -o "dpf_$t"
    run "dpf_$t"
done
python3 -I "$DPF/panel/test_panel.py"
python3 -I "$DPF/panel/test_words.py"
python3 -I "$DPF/page/test_fault_texts.py"
echo "all host tests passed"
