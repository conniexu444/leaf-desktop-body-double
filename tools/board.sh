#!/bin/zsh
set -eu
cd "${0:a:h}/.."
out="$PWD/build/leaf-board"
board='esp32:esp32:esp32s3:PSRAM=enabled,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB'
pins='-DUSER_SETUP_LOADED -DGC9A01_DRIVER -DTFT_WIDTH=240 -DTFT_HEIGHT=240 -DTFT_MISO=12 -DTFT_MOSI=11 -DTFT_SCLK=10 -DTFT_CS=9 -DTFT_DC=8 -DTFT_RST=14 -DSPI_FREQUENCY=80000000 -DLOAD_GLCD'
if (( $# )); then echo 'Compile only. See BUILD-LEAF.md for flashing.' >&2; exit 2; fi
python3 tools/embed.py
arduino-cli compile --fqbn "$board" --build-path "$out" --build-property "compiler.cpp.extra_flags=$pins -ffile-prefix-map=$HOME=." --build-property "compiler.c.extra_flags=-ffile-prefix-map=$HOME=." Leaf
