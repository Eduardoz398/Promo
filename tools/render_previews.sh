#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p tools/previews
bin_dir=$(mktemp -d /tmp/promo-tests.XXXXXX)
trap 'rm -rf "$bin_dir"' EXIT
flags=(-std=c11 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -g -Itests/host -Icomponents/buttons/include -Icomponents/board/include -Icomponents/study/include -Icomponents/storage/include -Icomponents/ui/include -Icomponents/graphics/include -Icomponents/battery/include)
domain=(components/study/study.c components/study/preferences.c)
ui=(components/ui/ui.c components/ui/ui_keyboard.c components/ui/ui_settings.c components/ui/ui_time.c)
render=(components/ui/ui_render.c components/ui/ui_widgets.c components/ui/ui_study_render.c components/ui/ui_settings_render.c components/graphics/graphics.c)
cc "${flags[@]}" tools/render_preview.c tests/core/mock_storage.c "${domain[@]}" "${ui[@]}" "${render[@]}" -lm -o "$bin_dir/preview"
"$bin_dir/preview"
python3 - <<'PYTHON'
from PIL import Image, ImageDraw
from pathlib import Path
names=['home','subject','stopwatch','timer','settings','pomodoro','wifi','keyboard','clock','confirm','sessions','archive','timer-stop','timer-paused','keyboard-accents','keyboard-password','home-scroll','storage','battery','battery-full','battery-low','battery-unknown','settings-battery','dpad-test']
for path in Path('tools/previews').glob('*.ppm'):
 Image.open(path).save(path.with_suffix('.png'))
out=Image.new('RGB',(320*4,510*6),'#111111');d=ImageDraw.Draw(out)
for i,name in enumerate(names):
 im=Image.open('tools/previews/'+name+'.png');x=i%4*320;y=i//4*510;out.paste(im,(x,y+30));d.text((x+10,y+8),name,fill='white')
out.save('tools/previews/contact-sheet.png')
PYTHON
