#!/bin/sh
# Renders the PNG icons from hawthorn.svg, regenerates include/window_icon.h
# (the X11 window icon) and the banner of the setup wizard and splash screen
# (src/postoffice/icons/xbanner.xpm, from banner.svg; run fluid afterwards).
# Needs rsvg-convert, ImageMagick (convert) and python3.
set -e
cd "$(dirname "$0")"
for s in 16 22 24 32 48 64 128 256; do
	rsvg-convert -w $s -h $s hawthorn.svg -o icons/hawthorn-$s.png
done
python3 - <<'PY'
sizes = [16, 32, 48, 64, 128]
out = ['// Generated from data/hawthorn.svg (data/icons/*.png): the window icon.',
       '// Regenerate with data/make-icon-header.sh.', '#ifndef _WINDOW_ICON_H', '#define _WINDOW_ICON_H 1', '']
for s in sizes:
    b = open(f'icons/hawthorn-{s}.png', 'rb').read()
    out.append(f'static const unsigned char window_icon_{s}[{len(b)}] = {{')
    for i in range(0, len(b), 16):
        out.append('\t' + ', '.join(f'0x{x:02x}' for x in b[i:i+16]) + ',')
    out.append('};')
out.append('static const struct { const unsigned char *data; int size; int px; } window_icons[] = {')
for s in sizes:
    out.append(f'\t{{ window_icon_{s}, (int) sizeof (window_icon_{s}), {s} }},')
out += ['};', '', '#endif', '']
open('../include/window_icon.h', 'w').write('\n'.join(out))
PY
rsvg-convert banner.svg -o banner.tmp.png
convert banner.tmp.png -alpha off -colors 96 xpm:- | sed 's/^static .*\[\] = {/static const char *xbanner_xpm[] = {/' > ../src/postoffice/icons/xbanner.xpm
rm -f banner.tmp.png
