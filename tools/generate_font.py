"""Regenerate diagnostic ASCII font (requires Pillow and DejaVu Sans Mono)."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
root = Path(__file__).resolve().parents[1]
font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf', 14)
rows = []
for c in range(32, 127):
    im = Image.new('1', (9, 17))
    ImageDraw.Draw(im).text((0, -1), chr(c), font=font, fill=1)
    rows.append('{' + ','.join(str(sum(1 << x for x in range(9) if im.getpixel((x, y)))) for y in range(17)) + '}')
(root / 'components/display/font.h').write_text('/* Rasterized DejaVu Sans Mono; see docs/font-license.txt. */\nstatic const uint16_t font[95][17] = {\n' + ',\n'.join(rows) + '\n};\n')
