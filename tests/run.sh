#!/bin/sh
# Font pack tests: the reader's UTF-8 decoder, the 나랏글 Korean input, the lookup index against the search of the file,
# a full read of the test pack, BDF input, then the corruption test
set -e
cd "$(dirname "$0")/.."
cc -std=c99 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -o out/test_utf8 tests/test_utf8.c c/fontpack.c
out/test_utf8
cc -std=c99 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -o out/test_hangul tests/test_hangul.c c/hangul.c
out/test_hangul
cc -std=c99 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -o out/test_index tests/test_index.c c/fontpack.c
out/test_index out/cjk12.mfp out/astral2.mfp
for pack in out/cjk12.mfp out/astral2.mfp; do
    out/fpview -c "$pack"
    out/fpview -c -n "$pack"
done
.venv/bin/python tests/test_bdf.py out/fpview
.venv/bin/python tests/test_sets.py out/fpview
.venv/bin/python tests/fuzz.py out/cjk12.mfp "${ROUNDS:-300}"
.venv/bin/python tests/fuzz.py out/astral2.mfp "${ROUNDS:-300}"
