/* lifebarart.c - PORT: made by tools/lifebar/draw-lifebar.js; change that and run it again.
 * A character is a color of LIFEBARART_aColor (0-9, a-z, A-Z) or clear ('.'). */
#include "game/hud/lifebarart.h"

const unsigned LIFEBARART_aColor[LIFEBARART_COLORS] = {
    0x0c0a14, 0xc3c8de, 0xf4f4fb, 0x8c92b4, 0xb4243a, 0x565b7e, 0xf1e6e4, 0x12080f,
    0x2c3f86, 0x241019, 0xffffff, 0x5f86d2, 0x8fc0ec, 0xd9b9bc, 0x2c2f4a, 0x2e141d,
    0x5e0c22, 0x86122c, 0xa81c32, 0xcf3a3c, 0xee7a5e, 0x1c1426, 0xe5967e, 0xe7423d,
    0xfff6f0, 0xcb1937, 0x891c44, 0x080c16, 0x8ed3e9, 0x101a2c, 0x4daaeb, 0x196be0,
    0x152238, 0x1e3c9c, 0x152f7e, 0x1b49a8, 0x2468cc, 0x3f93e6, 0x8ccdf4, 0xeaceb8,
};

const char *const LIFEBARART_apFoeFrame[LIFEBARART_FOE_FRAME_H] = {
    "....................................................................................................................",
    ".................00.........................................0..............................................0........",
    "......00000.....0110.......................................020............................................010.00....",
    "....002222200..010010...................................0.01210.0.........................................0100110...",
    "...022222221100100010000000000000000000000000000000000001032023010000000000000000000000000000000000000000032210310..",
    "..0222444441110310505333333333333331311111111111111222013310201331021111111111111131333333333333335355555133213010..",
    ".0222466666411107777777777777777777777777777777777777777777777777777777777777777777777777777777777777777700331210...",
    ".02246688866433099999999999999999999999999999999999999999999999999999999999999999999999999999999999999999020330130..",
    "0224668a0b86643309999999999999999999999999999999999999999999999999999999999999999999999999999999999999999020330130..",
    "021468bb0bb864330999999999999999999999999999999999999999999999999999999999999999999999999999999999999999902002133130",
    "011468bb0bb864330999999999999999999999999999999999999999999999999999999999999999999999999999999999999999902022111122",
    "011468cc0cc864350999999999999999999999999999999999999999999999999999999999999999999999999999999999999999902002133130",
    "0114dd8c0c8dd45509999999e99999999e99999999999999999999999999999999999999999999999999999e99999999e99999999020330130..",
    ".0134dd888dd4550ffffffffeffffffffefffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffffeffffffff020330130..",
    ".03334ddddd45550ffffffffeffffffffefffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffffeffffffff00331210...",
    "..0333444445550310505333333333333331311111111111111222033010201033021111111111111131333333333333335355555133213010..",
    "...033355555500100010000000000000000000000000000000000000001210000000000000000000000000000000000000000000032210310..",
    "....005555500..010010......................................010............................................0100110...",
    "......00000.....0110........................................0.............................................010.00....",
    ".................00........................................................................................0........",
    "....................................................................................................................",
};

const char *const LIFEBARART_apFoeFill[LIFEBARART_FOE_FILL_H] = {
    "gggghghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "hhhhhihiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiihihihhhh",
    "gggghghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "ggggghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghghgggg",
    "gggghghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "hhhhhihiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiihihihhhh",
    "hhhhihihi1iiiiiiii1iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii1iiiiiiii1ihihhhhh",
    "iiiiijijj1jjjjjjjj1jjjjjjjjjjjjjkjkkkkkkkkkkkkkkkkkkkkkkkjjjjjjjjjjjjjjj1jjjjjjjj1ijijiiii",
    "hhhhihihi1iiiiiiii1iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii1iiiiiiii1ihihhhhh",
};

const char *const LIFEBARART_apLifeFrame[LIFEBARART_LIFE_FRAME_H] = {
    "..........................................................................................................",
    "........0..........................................0...................................00.................",
    "....00.010........................................020.................................0110.....00000......",
    "...0110010.....................................0.01210.0.............................010010..002222200....",
    "..01301223000000000000000000000000000000000000010320230100000000000000000000000000000010001002222222110...",
    "..010312331555535333333333333131111111111112201331020133101211111111111133333333333333050130222lllll1110..",
    "...0121330077777777777777777777777777777777777777777777777777777777777777777777777777777770222lllllll1110.",
    "..0310330209999999999999999999999999999999999999999999999999999999999999999999999999999999022lmnllmnll330.",
    "..031033020999999999999999999999999999999999999999999999999999999999999999999999999999999022lmonnnnnpll330",
    "03133120020999999999999999999999999999999999999999999999999999999999999999999999999999999021lmonnnnnpll330",
    "22111122020999999999999999999999999999999999999999999999999999999999999999999999999999999011lmnnnnnppll330",
    "03133120020999999999999999999999999999999999999999999999999999999999999999999999999999999011llnnnnpplll350",
    "..0310330209999999999e999999999e999999999999999999999999999999999999999e999999999e9999999011lllnnpqllll550",
    "..031033020ffffffffffefffffffffefffffffffffffffffffffffffffffffffffffffefffffffffeffffffff013lllpqllll550.",
    "...01213300ffffffffffefffffffffefffffffffffffffffffffffffffffffffffffffefffffffffeffffffff0333lllllll5550.",
    "..010312331555535333333333333131111111111112203301020103301211111111111133333333333333050130333lllll5550..",
    "..01301223000000000000000000000000000000000000000012100000000000000000000000000000000010001003335555550...",
    "...0110010........................................010................................010010..005555500....",
    "....00.010.........................................0..................................0110.....00000......",
    "........0..............................................................................00.................",
    "..........................................................................................................",
};

const char *const LIFEBARART_apLifeFill[LIFEBARART_LIFE_FILL_H] = {
    "gggghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "hhhhhihiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiihihhhh",
    "gggghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "ggggghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghgggg",
    "gggghghhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhghggggg",
    "hhhhhihiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiihihhhh",
    "hhhhihiiii1iiiiiiiii1iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii1iiiiiiiii1iihihhhhh",
    "iiiiijijjj1jjjjjjjjj1jjjjjjjkjkkkkkkkkkkkkkkkkkkkkkjjjjjjjjj1jjjjjjjjj1jjjijiiii",
    "hhhhihiiii1iiiiiiiii1iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii1iiiiiiiii1iihihhhhh",
};

const char *const LIFEBARART_apManaFrame[LIFEBARART_MANA_FRAME_H] = {
    "................................................................................",
    "................................................................................",
    "........0....................................................00......00000......",
    "....00.010..................................................0110...002222200....",
    "...0110010.................................................010010.02222222110...",
    "..0130122300000000000000000000000000000000000000000000000000100010222lllll1110..",
    "..010312331555533333333111111111122222222212111111113333333303010222lllllll1110.",
    "...01213300rrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr022llllsllll330.",
    "..031033020tttttttttttttttttttttttttttttttttttttttttttttttttttt022llllssullll330",
    "03133120020tttttttttttttttttttttttttttttttttttttttttttttttttttt021lssoouuuuvl330",
    "22111122020tttttttttttttttttttttttttttttttttttttttttttttttttttt011llsouuuvvll330",
    "03133120020tttttttttetttttttttttttttttttttttttttttttttttetttttt011llluuuuvlll350",
    "..031033020wwwwwwwwwewwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwewwwwww011lluuuvuvvll550",
    "...01213300wwwwwwwwwewwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwewwwwwww013luvlllvxl550.",
    "..010312331555533333333111111111122222222212111111113333333303010333lllllll5550.",
    "..0130122300000000000000000000000000000000000000000000000000100010333lllll5550..",
    "...0110010.................................................010010.03335555550...",
    "....00.010..................................................0110...005555500....",
    "........0....................................................00......00000......",
    "................................................................................",
    "................................................................................",
};

const char *const LIFEBARART_apManaFill[LIFEBARART_MANA_FILL_H] = {
    "yyyyzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzyzyyy",
    "zzzAzAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAzzzz",
    "yyyyzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzyzyyy",
    "yyyzyzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzyyyy",
    "zzzzAAAAA1AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA1AAAzAzzz",
    "AAABABBBB1BBBBBBBBBBCCCCCCCCCCCCCBCBBBBBBBBBB1BBBBAAAA",
    "zzzzAAAAA1AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA1AAAzAzzz",
};

const char *const LIFEBARART_apHeart[LIFEBARART_HEART_H] = {
    "222lllll111",
    "22lllllll11",
    "2lDmllDmll3",
    "lDommmmmnll",
    "lDommmmmnll",
    "lDmmmmmnnll",
    "llmmmmnnlll",
    "lllmmnpllll",
    "3lllnpllll5",
    "33lllllll55",
    "333lllll555",
};
