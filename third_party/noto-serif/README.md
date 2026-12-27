# Noto Serif

"Noto Serif" by Google, SIL Open Font License 1.1 (LICENSE.txt), https://fonts.google.com/noto.

The original game drew its texts with Android's `Typeface.SERIF`, which is this font on every phone
since Android 5. The Android version reads the phone's own file as the original did; the PC version
has no such file, so `cs_font.c` reads `fonts/NotoSerif-Regular.ttf` in the data folder or beside it.
