#!/bin/sh
# builds the tests on a computer: sh test/build.sh [extra cc flags]
cd "$(dirname "$0")/.."
cc -DUI_TEST -DTOUCH_CHECK -std=gnu11 -O1 -g -Wall -Wextra -Werror -Wno-unused-parameter -Wno-sign-compare -Wno-missing-field-initializers -Wno-misleading-indentation -Wno-format-truncation -Wno-format-overflow -Imain -Itest "$@" \
  test/run.c test/plat_host.c main/ui.c main/art.c main/wx.c main/gfx.c main/cJSON.c -lm -o ${OUT:-/tmp/pcrun}
