// How Sonata looks, chosen in Ajustes (Ctrl+,). The same options, names and
// ranges as Cid's; kept in ~/.config/sonata/settings.json.
#pragma once
#include <QString>

struct Settings {
    static constexpr int kUiSize = 13, kRadius = 6;
    QString theme;                      // empty = the desktop's (Omarchy's active theme)
    QString uiFont, font;               // interface and lyrics; empty = the system's
    int uiFontSize = kUiSize;           // px, 10–24
    int fontSize = 0;                   // lyrics, px, 8–40; 0 = by the width of the window
    int cornerRadius = kRadius;         // px, 0–16
    QString windowButtons = "gnome_caja";
    QString windowButtonsPosition = "right";   // left, right, hidden

    static Settings &get();
    static QString path();
    void load();
    bool save() const;
};
