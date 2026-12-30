#!/bin/sh
set -eu
mkdir -p build
for flavor in release lab; do
    opts=
    if [ "$flavor" = lab ]; then opts=-DBALATRO_LAB; fi
    cc -DHOST_UI -Itests/host -g -O1 -Wno-deprecated-declarations -Wno-unused-variable -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie $opts src/animation.c src/core.c src/market.c src/save_format.c tests/host_ui.c -lm -l:liblz4.so.1 -o build/host_ui_$flavor
    ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 build/host_ui_$flavor
done
