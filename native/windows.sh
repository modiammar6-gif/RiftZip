#!/bin/bash
set -eu
s=$SDL/x86_64-w64-mingw32
python3 - <<'PY'
import cairosvg
from PIL import Image
cairosvg.svg2png(url='../icon.svg',write_to='icon.png',output_width=256,output_height=256)
Image.open('icon.png').save('icon.ico')
PY
echo '1 ICON "icon.ico"' >icon.rc
x86_64-w64-mingw32-windres -i icon.rc -o icon.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -s -I. -I"$s/include/SDL2" -I"$GLM" main.cpp icon.o -L"$s/lib" -static -lmingw32 -lSDL2main -lSDL2 -mwindows -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -lopengl32 -lwinhttp -lws2_32 -o "$OUT/RiftZip.exe"
