#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bin_dir=$(mktemp -d /tmp/promo-tests.XXXXXX)
trap 'rm -rf "$bin_dir"' EXIT
flags=(-std=c11 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -g -Itests/host -Icomponents/buttons/include -Icomponents/board/include -Icomponents/study/include -Icomponents/storage/include -Icomponents/ui/include -Icomponents/graphics/include -Icomponents/battery/include)
domain=(components/study/study.c components/study/preferences.c)
ui=(components/ui/ui.c components/ui/ui_keyboard.c components/ui/ui_settings.c components/ui/ui_time.c)
render=(components/ui/ui_render.c components/ui/ui_widgets.c components/ui/ui_study_render.c components/ui/ui_settings_render.c components/graphics/graphics.c)
cc "${flags[@]}" tests/host/test_buttons.c components/buttons/buttons.c -o "$bin_dir/buttons"
"$bin_dir/buttons"
cc "${flags[@]}" tests/host/test_battery.c components/battery/battery.c components/battery/battery_model.c -o "$bin_dir/battery"
"$bin_dir/battery"
cc "${flags[@]}" tests/core/test_study.c "${domain[@]}" -o "$bin_dir/study"
"$bin_dir/study"
cc "${flags[@]}" tests/core/test_storage.c "${domain[@]}" components/storage/storage.c -o "$bin_dir/storage"
"$bin_dir/storage"
for suite in ui confirm network_ui; do
    cc "${flags[@]}" "tests/core/test_$suite.c" tests/core/mock_storage.c "${domain[@]}" "${ui[@]}" "${render[@]}" -lm -o "$bin_dir/$suite"
    "$bin_dir/$suite"
done
