#!/bin/bash
# Preview a snowman move as a GIF, with no lights or MQTT involved.
#   tools/preview/preview.sh OUT MOVE [ARGS] [--character NAME]
# e.g. tools/preview/preview.sh /tmp/grinch cannon-left --character "The Grinch"
# writes /tmp/grinch.gif. Run with no MOVE for the list of moves.
# SHEET=8 also writes a numbered contact sheet of every frame, 8 across.
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/../.." && pwd)
[ $# -ge 1 ] || { echo "usage: $0 OUT MOVE [ARGS] [--character NAME]"; exit 1; }
out=$(realpath -m "$1")
shift

make -s -C "$top" -f GregsLights.cbp.mak release
make -s -C "$here"
cd "$top"   # Pictures load from resources/
"$here/preview" "$out" "$@" 2>&1 >/dev/null | { grep -v "^libpng warning" || true; }
python3 "$here/render.py" "$out" ${SHEET:+--sheet "$SHEET"}
