#include "themes.h"
#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>

// The palettes are Cid's (src/theme.rs), so a theme looks the same in both.
struct TokenTheme {
    const char *name;
    bool light;
    QRgb t[14];   // bg surface raised border fg muted accent ssh vnc green warn red blue onAccent
    bool hasAnsi;
    QRgb ansi[16];
    QRgb classic;   // 0 = none
};
struct SeedTheme {   // from a terminal palette
    const char *name;
    bool light;
    QRgb bg, fg, accent, ansi[16];
};
struct Base16Theme {   // tinted-theming schemes (MIT); accent and text are slots of the palette
    const char *name;
    bool light;
    int accent, text;
    QRgb b[16];
};

static const TokenTheme kTokens[] = {
    {"Tokyo Night", false, {0x16161e, 0x1a1b26, 0x24283b, 0x3b4261, 0xc0caf5, 0x9aa5ce, 0x7aa2f7, 0x73daca, 0xff9e64, 0x9ece6a, 0xe0af68, 0xf7768e, 0x7aa2f7, 0x16161e},
     true, {0x15161e, 0xf7768e, 0x9ece6a, 0xe0af68, 0x7aa2f7, 0xbb9af7, 0x7dcfff, 0xa9b1d6, 0x414868, 0xf7768e, 0x9ece6a, 0xe0af68, 0x7aa2f7, 0xbb9af7, 0x7dcfff, 0xc0caf5}, 0},
    {"Catppuccin Mocha", false, {0x11111b, 0x1e1e2e, 0x313244, 0x45475a, 0xcdd6f4, 0xa6adc8, 0xcba6f7, 0x94e2d5, 0xfab387, 0xa6e3a1, 0xf9e2af, 0xf38ba8, 0x89b4fa, 0x11111b},
     false, {}, 0},
    {"Gruvbox", false, {0x1d2021, 0x282828, 0x3c3836, 0x504945, 0xebdbb2, 0xbdae93, 0xfabd2f, 0x8ec07c, 0xfe8019, 0xb8bb26, 0xfabd2f, 0xfb4934, 0x83a598, 0x1d2021},
     false, {}, 0},
    {"Nord", false, {0x242933, 0x2e3440, 0x3b4252, 0x4c566a, 0xeceff4, 0xc0c8d6, 0x88c0d0, 0x8fbcbb, 0xd08770, 0xa3be8c, 0xebcb8b, 0xbf616a, 0x81a1c1, 0x242933},
     false, {}, 0},
    {"Everforest", false, {0x232a2e, 0x2d353b, 0x3d484d, 0x4f5b58, 0xd3c6aa, 0xa7b0a5, 0xa7c080, 0x83c092, 0xe69875, 0xa7c080, 0xdbbc7f, 0xe67e80, 0x7fbbb3, 0x232a2e},
     false, {}, 0},
    {"Matte Black", false, {0x0a0a0a, 0x121212, 0x1e1e1e, 0x333333, 0xeaeaea, 0xa0a0a0, 0xd6d6d6, 0x8fb8a8, 0xe0a043, 0x8fbf7f, 0xe0b050, 0xe06c6c, 0x8fa8c8, 0x0a0a0a},
     false, {}, 0},
    {"Catppuccin Latte", true, {0xdce0e8, 0xeff1f5, 0xe6e9ef, 0xbcc0cc, 0x4c4f69, 0x5c5f77, 0x8839ef, 0x137a7f, 0xc94f0a, 0x2f7d1f, 0xa86a10, 0xd20f39, 0x1e66f5, 0xeff1f5},
     false, {}, 0},
    {"Indra Claro", true, {0xe3e2da, 0xffffff, 0xf1f0eb, 0xcfcdc3, 0x00475d, 0x6e7073, 0x6b6959, 0x00798c, 0xb5602a, 0x2e7d32, 0x9a6700, 0xb3261e, 0x00639a, 0xffffff},
     true, {0x00475d, 0xb3261e, 0x2e7d32, 0x9a6700, 0x00639a, 0x7b3f8c, 0x00798c, 0x8a877a, 0x6e7073, 0xd13438, 0x3d8b40, 0xb7791f, 0x0078b4, 0x9154a3, 0x00899e, 0x6b6959}, 0},
    {"Indra Oscuro", false, {0x00242f, 0x00161e, 0x073140, 0x164756, 0xe3e2da, 0x93a5a9, 0xb3b09b, 0x5fc9d3, 0xf4a261, 0x8bc48a, 0xe9c46a, 0xf07167, 0x6cb4ee, 0x00161e},
     true, {0x073140, 0xf07167, 0x8bc48a, 0xe9c46a, 0x6cb4ee, 0xc39bd3, 0x5fc9d3, 0xc9c7bd, 0x5f7f88, 0xff8a80, 0xa8d5a2, 0xf4d58d, 0x90caf9, 0xd7b4e2, 0x8edce3, 0xf2f1ec}, 0},
    {"CWP", false, {0x222222, 0x181a1c, 0x2c3134, 0x3a4549, 0x8ab0b9, 0x5e7f87, 0x45e6f0, 0x3dc0ca, 0xe3ea2c, 0x1db31d, 0xff9a1a, 0xdc2222, 0x3a7ee6, 0x181a1c},
     true, {0x2c3134, 0xdc2222, 0x1db31d, 0xe3ea2c, 0x3a7ee6, 0xc58af0, 0x3dc0ca, 0x8ab0b9, 0x5e7f87, 0xff4a4a, 0x3ee03e, 0xf2f81b, 0x6aa2ff, 0xdcaaff, 0x45e6f0, 0xf2f4f4}, 0xc0c0c0},
};

static const SeedTheme kSeeds[] = {
    {"Amber Console", false, 0x100600, 0xff6b08, 0xffa86d,
     {0x1b0c02, 0xff3b1f, 0xa8c44a, 0xffc23d, 0x6f9fd8, 0xe070a0, 0x5fc4b0, 0xffa86d, 0xdd5800, 0xff6a4d, 0xc4dc6a, 0xffd876, 0x9dbde6, 0xf09cc0, 0x8edccb, 0xffa86d}},
    {"Amberbyte", false, 0x1b1112, 0xf2e8e8, 0xe87f7f,
     {0x1a0e0e, 0xd9585a, 0x9fbf7f, 0xe6b36e, 0x8a9fd9, 0xd17fb5, 0x7fbfbf, 0xf2e8e8, 0x7a5f5f, 0xe87f7f, 0xb8d49a, 0xf2c98e, 0xa9b9ea, 0xe3a0cc, 0x9fd6d4, 0xfff1f1}},
    {"Beirut", false, 0x171118, 0xf0e5d3, 0xe8a63f,
     {0x3e3141, 0xd9744e, 0xa3af62, 0xe8a63f, 0x92a0b9, 0xcd87a2, 0x88ada2, 0xcbbfab, 0x6d6478, 0xe88a63, 0xb5c077, 0xf2b855, 0xa5b3ca, 0xdc9bb4, 0x9cbfb4, 0xfff8ea}},
    {"Cobalt2", false, 0x193549, 0xffffff, 0xffc600,
     {0x000000, 0xff628c, 0x3ad900, 0xffc600, 0x0088ff, 0xfb94ff, 0x80fcff, 0xffffff, 0x0050a4, 0xff628c, 0x3ad900, 0xffc600, 0x0088ff, 0xfb94ff, 0x80fcff, 0xffffff}},
    {"Commit", false, 0x0b0f14, 0x7cffb2, 0x5af78e,
     {0x1b2635, 0xff5c57, 0x5af78e, 0xf3f99d, 0x57c7ff, 0xff6ac1, 0x9aedfe, 0xa9ffcd, 0x5c739b, 0xff8a85, 0x8dffb4, 0xfaffc8, 0x8fdbff, 0xff9bd6, 0xc4f5ff, 0xf1f1f0}},
    {"dotrb", false, 0x121212, 0xf5f5f5, 0xb14242,
     {0x121212, 0xd65a4a, 0x8fae6a, 0xf0be66, 0x5a7fb0, 0xb07aa1, 0x5fa8a8, 0xd5d5d5, 0x949494, 0xe07a6a, 0xa8c486, 0xf0be66, 0x7899c4, 0xc896b9, 0x82c0c0, 0xd5d5d5}},
    {"Ethereal", false, 0x060b1e, 0xffcead, 0x7d82d9,
     {0x3c486d, 0xed5b5a, 0x92a593, 0xe9bb4f, 0x7d82d9, 0xc89dc1, 0xa3bfd1, 0xf99957, 0x6d7db6, 0xfaaaa9, 0xc4cfc4, 0xf7dc9c, 0xc2c4f0, 0xead7e7, 0xdfeaf0, 0xffcead}},
    {"Flexoki Light", true, 0xfffcf0, 0x100f0f, 0x205ea6,
     {0xdad8ce, 0xd14d41, 0x879a39, 0xd0a215, 0x205ea6, 0xce5d97, 0x3aa99f, 0xb7b5ac, 0x100f0f, 0xd14d41, 0x879a39, 0xd0a215, 0x4385be, 0xce5d97, 0x3aa99f, 0xcecdc3}},
    {"Hackerman", false, 0x0b0c16, 0xddf7ff, 0x82fb9c,
     {0x3e4058, 0xff5c7a, 0x4fe88f, 0xe8e26a, 0x829dd4, 0xc78bf2, 0x7cf8f7, 0x85e1fb, 0x6a6e95, 0xff8599, 0x9cf7c2, 0xf2ee9c, 0xc4d2ed, 0xdbb3fa, 0xd1fffe, 0xddf7ff}},
    {"Harbor", true, 0xdfe4c4, 0x1c2d28, 0x5e81ac,
     {0xdfe4c4, 0xb14752, 0x556753, 0xdc8164, 0x4c6c94, 0x8a5b81, 0x3d727d, 0x384f54, 0x7d8794, 0xb14752, 0x556753, 0xdc8164, 0x4c6c94, 0x8a5b81, 0x3d727d, 0x1c2d28}},
    {"Ingolstadt 1792", false, 0x1c1226, 0xcbbfe8, 0xa78bfa,
     {0x1c1226, 0xff6b7f, 0xa0dc7e, 0xf0b45e, 0x86a6f6, 0xc39cf2, 0x76d0ec, 0xcbbfe8, 0x584a7c, 0xff8b9b, 0xbcef9c, 0xffc97a, 0xa3bcff, 0xd6b6ff, 0x9be4f7, 0xebe4fa}},
    {"Kanagawa", false, 0x1f1f28, 0xdcd7ba, 0x7e9cd8,
     {0x090618, 0xc34043, 0x76946a, 0xc0a36e, 0x7e9cd8, 0x957fb8, 0x6a9589, 0xc8c093, 0x727169, 0xe82424, 0x98bb6c, 0xe6c384, 0x7fb4ca, 0x938aa9, 0x7aa89f, 0xdcd7ba}},
    {"Living Ink", true, 0xeee8da, 0x161715, 0xb43e32,
     {0xd3c9b8, 0xb43e32, 0x5f7d54, 0xa67d24, 0x526f8b, 0x7f5a75, 0x4e807a, 0x3d3e39, 0x77766f, 0xcb5548, 0x76936b, 0xbb9137, 0x6a87a2, 0x96708b, 0x669892, 0x050605}},
    {"Lumon", false, 0x16242d, 0xd6e2ee, 0x8bc9eb,
     {0x1b2d40, 0xd9707a, 0x7fc4a0, 0xd9c27a, 0x6fb8e3, 0xa99be0, 0x6fd0d6, 0xd6e2ee, 0x304860, 0xe8939b, 0xa3d9bc, 0xe8d6a0, 0x9ccfee, 0xc4b9ee, 0xa0e2e6, 0xffffff}},
    {"Miasma", false, 0x222222, 0xc2c2b0, 0x78824b,
     {0x000000, 0xa65d4b, 0x5f875f, 0xc9a554, 0x6f8794, 0xa06a7e, 0x7a9a86, 0xd7c483, 0x666666, 0xbf7360, 0x76a076, 0xd7b96a, 0x8aa0ab, 0xb8879a, 0x95b3a0, 0xd7c483}},
    {"Munch Solen Light", true, 0xf7eed7, 0x1a1e32, 0xc44838,
     {0xf7eed7, 0xb84838, 0x5e7241, 0x7a6e3a, 0x4f5a72, 0x795669, 0x5e6778, 0x1a1e32, 0x7c6c5b, 0xc44838, 0x6a8144, 0x94843c, 0x6a7a92, 0x795669, 0x6f798a, 0x0e101c}},
    {"Neon Dusk", false, 0x16122a, 0xcfc7e8, 0xe85faf,
     {0x38265c, 0xf2596c, 0x4be09a, 0xeec06a, 0x7b8ff2, 0xc77df5, 0x5cc8f5, 0xb3a9d2, 0x7c719c, 0xff7c88, 0x7df0bd, 0xffd894, 0x9dabff, 0xdca5ff, 0x8adcf7, 0xf0eaff}},
    {"Osaka Jade", false, 0x111c18, 0xc1c497, 0x509475,
     {0x23372b, 0xff5345, 0x549e6a, 0xc9a43a, 0x5b8fb5, 0xd2689c, 0x2dd5b7, 0xf6f5dd, 0x53685b, 0xdb9f9c, 0x63b07a, 0xe5c736, 0x8cb4d6, 0xe08ab4, 0x8cd3cb, 0x9eebb3}},
    {"Reds Not Dead", false, 0x000000, 0xf60101, 0xf60101,
     {0x4d0000, 0xf60101, 0x8fce5c, 0xffb02e, 0x6f8dff, 0xff4fa3, 0x45cfd6, 0xf60101, 0x800000, 0xff4a3d, 0xb0e08a, 0xffcb66, 0x9db2ff, 0xff85c0, 0x86e3e8, 0xffffff}},
    {"Retro 82", false, 0x05182e, 0xf6dcac, 0xfaa968,
     {0x303442, 0xf85525, 0x7fb069, 0xe8b04a, 0x5d8fd6, 0xc76a9e, 0x2aa1ad, 0xa7c9c6, 0x134e5a, 0xff7a50, 0x9cc786, 0xf6cc72, 0x85abe6, 0xdb8fb8, 0x8cbfb8, 0xf6dcac}},
    {"Ristretto", false, 0x2c2525, 0xe6d9db, 0xf38d70,
     {0x72696a, 0xfd6883, 0xadda78, 0xf9cc6c, 0xf38d70, 0xa8a9eb, 0x85dacc, 0xe6d9db, 0x948a8b, 0xff8297, 0xc8e292, 0xfcd675, 0xf8a788, 0xbebffd, 0x9bf1e1, 0xf1e5e7}},
    {"Roadster", false, 0x121214, 0xf4f1ec, 0xd4b56e,
     {0x3a2428, 0xff3340, 0x7dbe8a, 0xe7c48a, 0x7f97b8, 0xd08aa0, 0x8ec8c6, 0xe4e0da, 0x9c9894, 0xff5a63, 0x9ad4a4, 0xf3d7a4, 0xa3b8d4, 0xe4b0c0, 0xb4e4e2, 0xfbfbfb}},
    {"Rosé Pine Dawn", true, 0xfaf4ed, 0x575279, 0x56949f,
     {0xf2e9e1, 0xb4637a, 0x286983, 0xea9d34, 0x56949f, 0x907aa9, 0xd7827e, 0x575279, 0x9893a5, 0xb4637a, 0x286983, 0xea9d34, 0x56949f, 0x907aa9, 0xd7827e, 0x575279}},
    {"Sadame", false, 0x181a2f, 0xe6dac6, 0xe8798f,
     {0x2f3263, 0xe5566f, 0xa8c48c, 0xeab56c, 0x8496ec, 0xd683d6, 0x7fc0c8, 0xefe4d1, 0x8e89ad, 0xf27a8d, 0xc0dba5, 0xf6d08f, 0xa6b4f6, 0xeaa3e6, 0xa2d8de, 0xfbefdc}},
    {"TempleOS", true, 0xffffff, 0x0000aa, 0x0000aa,
     {0xe4e4e4, 0xaa0000, 0x00aa00, 0xaa5500, 0x0000aa, 0xaa00aa, 0x00aaaa, 0x000000, 0x555555, 0xff5555, 0x55ff55, 0xffff55, 0x5555ff, 0xff55ff, 0x55ffff, 0x000000}},
    {"Vantablack", false, 0x000000, 0xffffff, 0x8d8d8d,
     {0x404040, 0xd07a7a, 0x8cc08c, 0xd0bf7a, 0x7f9bd0, 0xc28ac2, 0x7fc0c0, 0xececec, 0x5c5c5c, 0xe09a9a, 0xaad4aa, 0xe0d49a, 0xa0b6e0, 0xd6a8d6, 0xa0d6d6, 0xffffff}},
    {"White", true, 0xffffff, 0x000000, 0x6e6e6e,
     {0xc0c0c0, 0xa03434, 0x2f7a34, 0x8a6512, 0x2f55a0, 0x86358a, 0x1f7878, 0x000000, 0xc0c0c0, 0xb84a4a, 0x418f46, 0xa07a20, 0x456bb5, 0x9c4aa0, 0x318d8d, 0x000000}},
};

static const Base16Theme kBase16[] = {
    {"Catppuccin Frappé", false, 0x0E, 0x05,
     {0x303446, 0x414559, 0x51576d, 0x737994, 0xa5adce, 0xc6d0f5, 0xf2d5cf, 0xbabbf1, 0xe78284, 0xef9f76, 0xe5c890, 0xa6d189, 0x81c8be, 0x8caaee, 0xca9ee6, 0xeebebe}},
    {"Catppuccin Macchiato", false, 0x0E, 0x05,
     {0x24273a, 0x363a4f, 0x494d64, 0x6e738d, 0xa5adcb, 0xcad3f5, 0xf4dbd6, 0xb7bdf8, 0xed8796, 0xf5a97f, 0xeed49f, 0xa6da95, 0x8bd5ca, 0x8aadf4, 0xc6a0f6, 0xf0c6c6}},
    {"Tokyo Night Storm", false, 0x0D, 0x06,
     {0x24283b, 0x1a1b26, 0x343a52, 0x444b6a, 0x787c99, 0x787c99, 0xcbccd1, 0xd5d6db, 0xf7768e, 0xff9e64, 0xe0af68, 0x41a6b5, 0x7dcfff, 0x7aa2f7, 0xbb9af7, 0xd18616}},
    {"Tokyo Night Moon", false, 0x0D, 0x05,
     {0x222436, 0x1e2030, 0x2d3f76, 0x3b4261, 0x636da6, 0x828bb8, 0xaeb4d1, 0xc8d3f5, 0xff757f, 0xffc777, 0xffdf77, 0xc3e88d, 0x86e1fc, 0x82aaff, 0xfca7ea, 0xc53b53}},
    {"Tokyo Night Light", true, 0x0D, 0x05,
     {0xd5d6db, 0xcbccd1, 0xdfe0e5, 0x9699a3, 0x4c505e, 0x4c505e, 0x1a1b26, 0x1a1b26, 0x8c4351, 0x965027, 0x8f5e15, 0x33635c, 0x0f4b6e, 0x34548a, 0x5a4a78, 0x655259}},
    {"Nord Claro", true, 0x0D, 0x05,
     {0xe5e9f0, 0xc2d0e7, 0xb8c5db, 0xaebacf, 0x60728c, 0x2e3440, 0x3b4252, 0x29838d, 0x99324b, 0xac4426, 0x9a7500, 0x4f894c, 0x398eac, 0x3b6ea8, 0x97365b, 0x5272af}},
    {"Gruvbox Claro", true, 0x09, 0x05,
     {0xfbf1c7, 0xebdbb2, 0xd5c4a1, 0xbdae93, 0x665c54, 0x504945, 0x3c3836, 0x282828, 0x9d0006, 0xaf3a03, 0xb57614, 0x79740e, 0x427b58, 0x076678, 0x8f3f71, 0xd65d0e}},
    {"Dracula", false, 0x0E, 0x05,
     {0x282a36, 0x363447, 0x44475a, 0x6272a4, 0x9ea8c7, 0xf8f8f2, 0xf0f1f4, 0xffffff, 0xff5555, 0xffb86c, 0xf1fa8c, 0x50fa7b, 0x8be9fd, 0x80bfff, 0xff79c6, 0xbd93f9}},
    {"Solarized Oscuro", false, 0x0D, 0x05,
     {0x002b36, 0x073642, 0x586e75, 0x657b83, 0x839496, 0x93a1a1, 0xeee8d5, 0xfdf6e3, 0xdc322f, 0xcb4b16, 0xb58900, 0x859900, 0x2aa198, 0x268bd2, 0x6c71c4, 0xd33682}},
    {"Solarized Claro", true, 0x0D, 0x05,
     {0xfdf6e3, 0xeee8d5, 0x93a1a1, 0x839496, 0x657b83, 0x586e75, 0x073642, 0x002b36, 0xdc322f, 0xcb4b16, 0xb58900, 0x859900, 0x2aa198, 0x268bd2, 0x6c71c4, 0xd33682}},
    {"Rosé Pine", false, 0x0C, 0x05,
     {0x191724, 0x1f1d2e, 0x26233a, 0x6e6a86, 0x908caa, 0xe0def4, 0xe0def4, 0x524f67, 0xeb6f92, 0xf6c177, 0xebbcba, 0x31748f, 0x9ccfd8, 0xc4a7e7, 0xf6c177, 0x524f67}},
    {"Rosé Pine Moon", false, 0x0C, 0x05,
     {0x232136, 0x2a273f, 0x393552, 0x6e6a86, 0x908caa, 0xe0def4, 0xe0def4, 0x56526e, 0xeb6f92, 0xf6c177, 0xea9a97, 0x3e8fb0, 0x9ccfd8, 0xc4a7e7, 0xf6c177, 0x56526e}},
    {"One Dark", false, 0x0D, 0x05,
     {0x282c34, 0x353b45, 0x3e4451, 0x545862, 0x565c64, 0xabb2bf, 0xb6bdca, 0xc8ccd4, 0xe06c75, 0xd19a66, 0xe5c07b, 0x98c379, 0x56b6c2, 0x61afef, 0xc678dd, 0xbe5046}},
    {"One Light", true, 0x0D, 0x05,
     {0xfafafa, 0xf0f0f1, 0xe5e5e6, 0xa0a1a7, 0x696c77, 0x383a42, 0x202227, 0x090a0b, 0xca1243, 0xd75f00, 0xc18401, 0x50a14f, 0x0184bc, 0x4078f2, 0xa626a4, 0x986801}},
    {"Monokai", false, 0x0B, 0x05,
     {0x272822, 0x383830, 0x49483e, 0x75715e, 0xa59f85, 0xf8f8f2, 0xf5f4f1, 0xf9f8f5, 0xf92672, 0xfd971f, 0xf4bf75, 0xa6e22e, 0xa1efe4, 0x66d9ef, 0xae81ff, 0xcc6633}},
    {"Ayu Oscuro", false, 0x09, 0x05,
     {0x0b0e14, 0x131721, 0x202229, 0x3e4b59, 0xbfbdb6, 0xe6e1cf, 0xece8db, 0xf2f0e7, 0xf07178, 0xff8f40, 0xffb454, 0xaad94c, 0x95e6cb, 0x59c2ff, 0xd2a6ff, 0xe6b450}},
    {"Ayu Mirage", false, 0x09, 0x05,
     {0x1f2430, 0x242936, 0x323844, 0x4a5059, 0x707a8c, 0xcccac2, 0xd9d7ce, 0xf3f4f5, 0xf28779, 0xffad66, 0xffd173, 0xd5ff80, 0x95e6cb, 0x73d0ff, 0xd4bfff, 0xf27983}},
    {"Ayu Claro", true, 0x09, 0x05,
     {0xf8f9fa, 0xedeff1, 0xd2d4d8, 0xa0a6ac, 0x8a9199, 0x5c6166, 0x4e5257, 0x404447, 0xf07171, 0xfa8d3e, 0xf2ae49, 0x6cbf49, 0x4cbf99, 0x399ee6, 0xa37acc, 0xe6ba7e}},
    {"Kanagawa Dragon", false, 0x0D, 0x05,
     {0x181616, 0x282727, 0x393836, 0x625e5a, 0x737c73, 0xc5c9c5, 0xc8c093, 0xc5c9c5, 0xc4746e, 0xb6927b, 0xc4b28a, 0x8a9a7b, 0x8ea4a2, 0x8ba4b0, 0xa292a3, 0xb98d7b}},
};

static QColor rgb(QRgb v) { return QColor::fromRgb(QRgb(0xff000000u | v)); }

QColor mixColor(const QColor &a, const QColor &b, double k)
{
    auto ch = [k](int x, int y) { return int(x + (y - x) * k + 0.5); };
    return QColor(ch(a.red(), b.red()), ch(a.green(), b.green()), ch(a.blue(), b.blue()));
}

static double luminance(const QColor &c)
{
    auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

double contrastRatio(const QColor &a, const QColor &b)
{
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

QColor inkOn(const QColor &c)
{
    return 0.2126 * c.red() + 0.7152 * c.green() + 0.0722 * c.blue() > 150 ? QColor(0x14, 0x18, 0x1a) : QColor(Qt::white);
}

// the theme's background or text over its accent, whichever reads better; black or white if neither does
static QColor overAccent(const QColor &bg, const QColor &fg, const QColor &accent)
{
    const QColor on = contrastRatio(bg, accent) >= contrastRatio(fg, accent) ? bg : fg;
    if (contrastRatio(on, accent) >= 3) return on;
    return contrastRatio(Qt::black, accent) >= contrastRatio(Qt::white, accent) ? QColor(Qt::black) : QColor(Qt::white);
}

static QColor readable(QColor muted, const QColor &fg, const QColor &bg)
{
    for (int i = 0; i < 8 && contrastRatio(muted, bg) < 3; ++i) muted = mixColor(muted, fg, 0.2);
    return muted;
}

static Palette fromSeed(const QString &name, bool light, const QColor &bg, const QColor &fg, const QColor &accent,
                        const std::array<QColor, 16> &a)
{
    Palette p;
    p.name = name;
    p.light = light;
    p.surface = bg;
    p.bg = mixColor(bg, Qt::black, light ? 0.06 : 0.30);
    p.raised = mixColor(bg, fg, 0.08);
    p.border = mixColor(bg, fg, 0.22);
    p.fg = fg;
    p.muted = mixColor(fg, bg, 0.38);
    p.accent = accent;
    p.cyan = a[6];
    p.green = a[2];
    p.warn = a[3];
    p.red = a[1];
    p.blue = a[4];
    p.onAccent = bg;
    p.yellow = a[3];
    p.brightCyan = a[14];
    return p;
}

QVector<Palette> builtinThemes()
{
    QVector<Palette> out;
    for (const TokenTheme &k : kTokens) {
        Palette p;
        p.name = QString::fromUtf8(k.name);
        p.light = k.light;
        QColor *slots_[] = {&p.bg, &p.surface, &p.raised, &p.border, &p.fg, &p.muted, &p.accent, &p.cyan, nullptr,
                            &p.green, &p.warn, &p.red, &p.blue, &p.onAccent};
        for (int i = 0; i < 14; ++i)
            if (slots_[i]) *slots_[i] = rgb(k.t[i]);
        p.yellow = k.hasAnsi ? rgb(k.ansi[3]) : p.warn;
        p.brightCyan = k.hasAnsi ? rgb(k.ansi[14]) : p.cyan;
        if (k.classic) p.classic = rgb(k.classic);
        out << p;
    }
    for (const Base16Theme &k : kBase16) {
        Palette p;
        p.name = QString::fromUtf8(k.name);
        p.light = k.light;
        p.surface = rgb(k.b[0]);
        p.bg = mixColor(p.surface, Qt::black, k.light ? 0.06 : 0.30);
        p.raised = rgb(k.b[1]);
        p.border = rgb(k.b[2]);
        p.fg = rgb(k.b[k.text]);
        p.muted = readable(rgb(k.b[4]), p.fg, p.surface);
        p.accent = rgb(k.b[k.accent]);
        p.cyan = p.brightCyan = rgb(k.b[0x0C]);
        p.green = rgb(k.b[0x0B]);
        p.warn = p.yellow = rgb(k.b[0x0A]);
        p.red = rgb(k.b[8]);
        p.blue = rgb(k.b[0x0D]);
        p.onAccent = overAccent(p.surface, p.fg, p.accent);
        out << p;
    }
    for (const SeedTheme &k : kSeeds) {
        std::array<QColor, 16> a;
        for (int i = 0; i < 16; ++i) a[i] = rgb(k.ansi[i]);
        out << fromSeed(QString::fromUtf8(k.name), k.light, rgb(k.bg), rgb(k.fg), rgb(k.accent), a);
    }
    return out;
}

// ─────────────── Omarchy's ───────────────

// "tokyo-night" → "Tokyo Night"
static QString pretty(const QString &dir)
{
    static const QRegularExpression sep("[-_]");
    QStringList words = dir.split(sep, Qt::SkipEmptyParts);
    for (QString &w : words) w[0] = w[0].toUpper();
    return words.join(' ');
}

// colors.toml is flat (the last value wins); alacritty.toml has [sections]: "colors.normal.red"
static QHash<QString, QColor> readToml(const QString &path, bool sections, bool *lightMode = nullptr)
{
    QHash<QString, QColor> c;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return c;
    static const QRegularExpression head("^\\s*\\[([^\\]]+)\\]");
    static const QRegularExpression pair("^\\s*([A-Za-z_]+)\\s*=\\s*[\"']([^\"']*)[\"']");
    QString prefix;
    for (const QString &line : QString::fromUtf8(f.readAll()).split('\n')) {
        if (const auto m = head.match(line); m.hasMatch()) {
            if (sections) prefix = m.captured(1).trimmed() + '.';
            continue;
        }
        const auto m = pair.match(line);
        if (!m.hasMatch()) continue;
        QString v = m.captured(2).trimmed();
        if (lightMode && m.captured(1) == "mode") *lightMode = v == "light";
        if (v.startsWith("0x")) v = '#' + v.mid(2);
        else if (v.size() == 6) v = '#' + v;
        if (const QColor q(v); v.size() == 7 && q.isValid()) c.insert(prefix + m.captured(1), q);
    }
    return c;
}

std::optional<Palette> omarchyTheme(const QString &dir, const QString &name)
{
    bool light = QFile::exists(dir + "/light.mode"), mode = false;
    const auto c = readToml(dir + "/colors.toml", false, &mode);
    const QColor bg = c.value("background"), fg = c.value("foreground");
    if (bg.isValid() && fg.isValid()) {
        auto g = [&](const char *k, const QColor &d) { return c.value(k, d); };
        Palette p;
        p.name = name;
        p.light = light || mode || luminance(bg) > 0.5;
        p.surface = bg;
        p.bg = g("dark_background", mixColor(bg, Qt::black, p.light ? 0.06 : 0.30));
        p.raised = g("lighter_background", mixColor(bg, fg, 0.08));
        p.border = mixColor(bg, fg, 0.22);
        p.fg = fg;
        p.muted = readable(g("dark_foreground", mixColor(fg, bg, 0.38)), fg, bg);
        p.red = g("red", rgb(0xdc2222));
        p.green = g("green", rgb(0x1db31d));
        p.yellow = g("yellow", rgb(0xe3ea2c));
        p.warn = g("orange", p.yellow);
        p.blue = g("blue", rgb(0x3a7ee6));
        p.cyan = g("cyan", p.blue);
        p.brightCyan = g("bright_cyan", p.cyan);
        p.accent = g("accent", p.blue);
        p.onAccent = overAccent(bg, fg, p.accent);
        return p;
    }
    // only an alacritty.toml: its terminal palette
    const auto a = readToml(dir + "/alacritty.toml", true);
    const QColor abg = a.value("colors.primary.background"), afg = a.value("colors.primary.foreground");
    if (!abg.isValid() || !afg.isValid()) return {};
    std::array<QColor, 16> ansi;
    static const char *const names[] = {"black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"};
    for (int i = 0; i < 16; ++i)
        ansi[i] = a.value(QString(i < 8 ? "colors.normal." : "colors.bright.") + names[i % 8], i % 8 == 7 ? afg : abg);
    return fromSeed(name, light || abg.red() + abg.green() + abg.blue() > 384, abg, afg,
                    a.value("colors.cursor.cursor", ansi[4]), ansi);
}

static QStringList omarchyDirs()
{
    return {QDir::homePath() + "/.config/omarchy/themes", "/usr/share/omarchy/themes", "/usr/local/share/omarchy/themes"};
}

QVector<Palette> allThemes()
{
    QVector<Palette> out = builtinThemes(), theirs;
    auto has = [](const QVector<Palette> &v, const QString &n) {
        return std::any_of(v.begin(), v.end(), [&](const Palette &p) { return p.name.compare(n, Qt::CaseInsensitive) == 0; });
    };
    for (const QString &d : omarchyDirs())
        for (const QString &sub : QDir(d).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString name = pretty(sub);
            if (has(out, name) || has(theirs, name)) continue;
            if (auto p = omarchyTheme(d + '/' + sub, name)) theirs << *p;
        }
    std::sort(theirs.begin(), theirs.end(), [](const Palette &a, const Palette &b) { return a.name.toLower() < b.name.toLower(); });
    return out + theirs;
}

std::optional<Palette> findTheme(const QString &name)
{
    for (const Palette &p : builtinThemes())
        if (p.name.compare(name, Qt::CaseInsensitive) == 0) return p;
    for (const QString &d : omarchyDirs())   // only the one asked for is read
        for (const QString &sub : QDir(d).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
            if (pretty(sub).compare(name, Qt::CaseInsensitive) == 0)
                if (auto p = omarchyTheme(d + '/' + sub, pretty(sub))) return p;
    return {};
}
