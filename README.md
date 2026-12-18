# Meshtastic font packs

Unicode text (Chinese, Japanese, Korean, and any other script without shaping) on Meshtastic screens, for
any device, from font packs installed at run time. Step 1 of the plan: the format, a generator and a reader.

| Path | What |
|---|---|
| `SPEC.md` | The pack format (`.mfp`), version 2 |
| `tools/mkfontpack.py` | Builds a pack from a TrueType/OpenType font or BDF bitmap fonts: one pixel size, chosen code points |
| `tools/upload_pack.py` | Installs (or removes) a pack on a device, over USB or TCP, with the protobuf API's XModem transfer |
| `c/fontpack.h`, `c/fontpack.c` | The reader, plain C99 with no allocation, for the firmware (and this test) |
| `c/fpview.c` | Desktop test: pack info, a full read, text laid out on a screen of a given width |
| `tests/` | UTF-8 decoder tests, and a corruption test (bad packs must never crash the reader) |

The work is in three repositories: this one (the format, the tools, the reader);
[meshtastic-fontpacks](https://github.com/Kongduino/meshtastic-fontpacks), the firmware (branch `font-packs`), with
builds for several boards in its [releases](https://github.com/Kongduino/meshtastic-fontpacks/releases); and
[FontPackBuilder](https://github.com/Kongduino/FontPackBuilder), the app that makes and uploads packs.

## Use

```
python3 -m venv .venv && .venv/bin/pip install pillow fonttools
make            # out/fpview and the test pack out/cjk12.mfp (downloads the test font first)
make test
make cjk16      # 16 px full CJK pack from GNU Unifont, for larger (e-ink) screens
out/fpview -i out/cjk12.mfp
out/fpview -o out/hello.pbm out/cjk12.mfp "你好，世界！こんにちは 안녕하세요"
python3 tools/upload_pack.py --port /dev/cu.usbmodem101 out/cjk12.mfp   # needs the meshtastic package
```

The upload needs firmware with font pack support (below); it runs at about 8 KB/s over USB (a 320 KB pack in
40 s).

Version 2 stores a range in 3 bytes and a glyph in 1 (an index into a table of the distinct glyph metrics), with
checkpoints every 64 entries: the same packs are 40 to 46% smaller than in version 1.

`mkfontpack.py --help` lists the character sets (`latin1`, `kana`, `hangul-ksx1001`, `hanzi-gb2312`,
`kanji-jis0208`, `jis0208`, `cp932`, `hanzi-big5`, `hkscs`...); `--ranges` and `--text` add any code points, and
`--set all` takes every character in the font. `make cjk12full` and
`make cjk16` build full CJK packs (with HKSCS, for Cantonese) at 12 and 16 px. For large screens, `make cjk24` (every
character of the CJK block, Hong Kong glyph forms, 1.35 MB) and `make hangul24` (all of Hangul, 612 KB) build 24 px packs
from Noto Sans CJK, an outline font.

BDF bitmap fonts are copied pixel for pixel, Unicode (ISO10646), JIS X 0208 or JIS X 0201 encoded; `--font` can be
repeated to merge several, the first font with a character winning. Japanese bitmap fonts that work this way:
[k8x12](https://littlelimit.net/k8x12.htm) (8 x 12, JIS level 1 and 2, made for small screens, 90 KB),
[Misaki](https://littlelimit.net/misaki.htm) (8 x 8) and Shinonome (12, 14, 16 px, JIS-encoded: give the kanji font, then
the JIS X 0201 one for half-width katakana). JIS-encoded glyphs whose Windows code point differs, such as the wave
dash (U+301C, and U+FF5E on Windows), are filed under both.

For Japanese, `kanji-jis0208` is only the kanji: `jis0208` adds the symbols Japanese text uses (※ → … “ ” ℃ ○ ★, 221
of them), and `cp932` the Windows extensions (① Ⅰ ㈱ ㌔, IBM kanji such as 髙 﨑). Together they also cover both code
points where JIS and Windows disagree (〜 U+301C and U+FF5E). A Japanese-only font can simply take `--set all`.

```
tools/mkfontpack.py --font k8x12.bdf --size 12 --set all \
    --name k8x12 --license "free (k8x12.txt)" --source "k8x12 (Num Kadoma)" --out out/k8x12.mfp
```

The packs above take their kanji from Chinese fonts, so many are drawn the Chinese way. Four Japanese packs (JIS level 1
and 2 with its symbols, the Windows extensions, kana, half-width katakana) have Japanese forms: `make k8x12` (the BDF font, 90 KB, for 128 x 64 OLEDs: its kana
sit well next to the built-in ArialMT_Plain_10), `make ja12` (Fusion Pixel's Japanese variant, 136 KB), `make ja16`
(Unifont's Japanese build, 233 KB, the size of `cjk16`) and `make ja24` (Noto Sans CJK JP, 482 KB, for large screens). All
four are in `fontpacks_samples`. Installed beside `cjk16`, `ja16` gives the kanji their Japanese forms in the color UI
(MUI), and `cjk16` the characters it doesn't have.

[FontPackBuilder](https://github.com/Kongduino/FontPackBuilder) is a macOS app that does the same with a glyph editor;
`tools/export_sets.py` writes the named sets for it, so both select the same characters.

The test pack (Latin-1, CJK punctuation, kana, the 2350 common Hangul syllables and the 6763 GB2312 hanzi at
12 px) is 9613 glyphs in 174 KB, with 13-pixel lines: the Station G2's small font is 13 pixels high too.

## Stroke input

[STROKES.md](STROKES.md) specifies a stroke dictionary (`.msd`) for typing Chinese on a device by strokes, in
writing order (五笔画: 横 竖 撇 点 折, keys 1 to 5), simplified and traditional alike. `tools/mkstrokedict.py` builds one
from stroke tables (one `strokes<TAB>character[<TAB>standards]` per line, strokes as `h s p n z`, standards among
`hk tw cn`) and ranks the candidates with the Unicode Character Database's Unihan data; `c/strokedict.c` is the
reader the firmware uses, and `out/sdview` shows its candidates.

```
make strokes                                  # out/strokes.msd from the mainland (cn) table, Hong Kong forms first
out/sdview out/strokes.msd pzpn hszhhspn      # 风狼獄狱…  東鶇
make strokes TABLES="out/strokes-cn.txt hk.txt" PREFER=hk,tw,cn   # with a table of Hong Kong orders
make test-strokes                             # the C reader against the builder's reference lookup
```

The mainland table comes from the English Wiktionary's lists of stroke orders (`tools/wiktionary_strokes.py`, CC
BY-SA 4.0, which the table and the dictionaries built from it keep): 21,483 characters, a 252 KB dictionary. Hong
Kong and Taiwan orders are added as tables of the characters where they differ (STROKES.md).

On a device, the dictionary goes to `/fonts/strokes.msd` (`tools/upload_pack.py --port ... out/strokes.msd`), next
to a font pack that has the characters. On the T-Deck Pro, Alt+Space switches the compose screen to strokes: W E R
S D (printed 1 to 5) type 横 竖 撇 点 折 and A (printed *) any stroke; the candidates show at the bottom, Space or Enter
takes the first, Sym+1 to 9 the others, Alt+S and Alt+F page, Backspace removes a stroke and Esc all of them.

On a touch screen (the LilyGo T5 E-Paper S3 Pro), the on-screen keyboard is typed by tapping its keys: a long press
types the key's other character (a capital letter, `;` instead of the mode key, five characters deleted with BACK), and
swipes move the highlight. Its `;` key shows 筆 and switches to the stroke pad and the candidates, as on the Nodara.

## Korean input

`c/hangul.c` types Korean two ways. On a touch screen or an on-screen keyboard, with the 나랏글 (Naratgeul) keypad of
Samsung phones: 12 keys (ㄱ ㄴ ㅏㅓ / ㄹ ㅁ ㅗㅜ / ㅅ ㅇ ㅣ / 획추가 ㅡ 쌍자음), where 획추가 adds a stroke to the letter just
typed (ㄴ→ㄷ→ㅌ, ㅇ→ㅎ, ㅏ→ㅑ) and 쌍자음 doubles it (ㄱ→ㄲ). On a keyboard, with 2벌식 (Dubeolsik), the layout of Korean
keyboards: each letter key types its letter (Q ㅂ, W ㅈ, E ㄷ, R ㄱ ... H ㅗ, J ㅓ, K ㅏ, L ㅣ ... M ㅡ), Shift ㄲ ㄸ ㅃ ㅆ ㅉ ㅒ ㅖ,
and two vowels make a compound one (ㅗ+ㅏ ㅘ, ㅜ+ㅔ ㅞ, ㅡ+ㅣ ㅢ). Both build syllables the same way, a final consonant moving
to the next syllable when a vowel follows. Plain C99, no allocation; `tests/test_hangul.c` checks it against what a phone
and a keyboard type (`make test`).

It needs a pack with the `hangul` set: all 11,172 syllables and the letters on their own (Compatibility Jamo), 290 KB
at 16 px. On a device without a keyboard (the Nodara), the on-screen keyboard's mode key (`;`) shows 한 and switches to
the 12 keys. On a keyboard, the compose screen switches to 한 with Alt+Space (T-Deck Pro) or Shift+Space (T-LoRa
Pager), and the letter keys type 2벌식. On the T5 E-Paper's touch screen, the 12 keys are tapped (any of a key's three
cells).

## Cyrillic input

Russian and Ukrainian, with a pack that has the `cyrillic` set (U+0400..U+045F, Ґ ґ), or on a build whose built-in font
has Cyrillic (`OLED_RU`, `OLED_UA`). The on-screen keyboard has the phones' ЙЦУКЕН rows, eleven letters wide:

```
й ц у к е н г ш щ з х ←    long press: е → ё є, и → і ї, ь → ъ, г → ґ,
ф ы в а п р о л д ж э ↵    and the top row's digit (1 to 0); a popup when there are several
^ я ч с м и т ь б ю . ␣    ^: one capital, pressed twice all capitals (^^), a third time off
, ? ! - ' " : ; ( ) EN ✕   EN: back to the letters
```

On the T-Deck Pro the letter keys type the Russian PC layout (Q W E R … → й ц у к …, Shift for capitals). The letters
without a key of their own come after the mic key, which shows them: mic, then H J E B U O M I Y R G for х ж э б ю ё ъ
і ї є ґ. Esc, or mic again, cancels.

## Input modes

Every build has the three input methods, and each shows only when what it needs is installed: strokes with
`/fonts/strokes.msd`, 한 with a pack that has Hangul, Кир with Cyrillic in a pack or the built-in font. On the
on-screen keyboard each has its own key on the letters' layout, and each layout has an EN key back to the letters:

```
1 2 3 4 5 6 7 8 9 0 - ←
q w e r t y u i o p @ ↵
a s d f g h j k l 筆 ' ␣    筆 in place of ;
z x c v b n m . К 한 / ✕    К (Кир) and 한 in place of , and ?; ✕ is ESC where "ESC" doesn't fit
```

A long press on a mode key types its own character, and a long press on `.` the punctuation the mode keys replaced
(`,` `?`). On the T-Deck Pro, Alt+Space goes from the letters to 筆,
한, Кир, then back to the letters, skipping a mode that isn't installed. A board short of flash can leave one out (`-DFONTPACK_INPUT_STROKES=0`,
`-DFONTPACK_INPUT_HANGUL=0` or `-DFONTPACK_INPUT_CYRILLIC=0`).

## Firmware

Branch `font-packs` of [meshtastic-fontpacks](https://github.com/Kongduino/meshtastic-fontpacks), a fork of the
Meshtastic firmware, `src/graphics/fontpack/`. Text drawn through the emote renderer
(messages, node names, notifications...) takes the glyphs the built-in font lacks from the installed packs, and a box
(tofu) stands for the characters no pack has. Message lines wrap between CJK characters, following the CJK
line-breaking rules (kinsoku): no line starts with closing punctuation, a small kana or the long-vowel mark, and none
ends with an opening bracket. A pack is checked (CRC) when
it is installed and put in place even when the one it replaces is in use; an interrupted or damaged upload changes
nothing (SPEC.md, "Installing").

Packs are kept as files in `/fonts`, or in a board's own storage: the board implements `RawFlash` (read, write,
erase), and `FlashSlots` keeps one pack per slot. Boards with packs in an nRF52840's QSPI flash (`QspiRawFlash`):

| Board | Flash | Slots |
|---|---|---|
| Nodara | 4 MB on board | 3 × 1 MB |
| WisMesh Pocket v2 with a RAK15001 (env `rak_wismesh_pocket_fontflash`) | 2 MB in slot C | 2 × 1 MB |
| Elecrow ThinkNode M1 (env `thinknode_m1`, BaseUI) | 2 MB on board (MX25R1635F) | 2 × 1 MB |

Tested on a Station G2 (OLED, 12 px pack in LittleFS), a T-Deck Pro (e-ink, 16 px pack in LittleFS), a LilyGo T5
E-Paper S3 Pro V2 (960 x 540 e-ink with a touch screen, 24 px packs in LittleFS, env `t5s3-epaper-v2`), and the boards above (16 px or 12 px packs in QSPI flash), exchanging messages in Chinese
(simplified and traditional, Cantonese), Japanese and Korean.

[FontPackBuilder](https://github.com/Kongduino/FontPackBuilder) (macOS) builds packs from any font, with a glyph
editor, and uploads them over USB serial or TCP.

Next: more sizes, the TFT (LVGL) screens, InkHUD, compressed packs.

## Credits

The CJK line-breaking rules and their character lists come from
[meshtastic/firmware#12469](https://github.com/meshtastic/firmware/pull/12469) (Japanese text on OLED displays) by
[mntszk](https://github.com/mntszk). The fonts are credited under Licence.

## Licence

GPL-3.0 (see `LICENSE`), like the Meshtastic firmware the reader is meant for. The fonts aren't part of this
repository: `make` downloads them into `fonts/`. [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) by
TakWolf is OFL-1.1; [GNU Unifont](https://unifoundry.com/unifont/) is OFL-1.1 or GPL-2.0-or-later with the font
embedding exception; [Noto Sans CJK](https://github.com/notofonts/noto-cjk) is OFL-1.1. A pack made from a font carries that font's licence.
