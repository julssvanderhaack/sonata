// The colours, fonts and corners in use: the theme chosen in Ajustes or, by
// default, the active Omarchy theme (colors.toml), reloaded live when it changes.
#pragma once
#include "settings.h"
#include <QColor>
#include <QString>

struct Theme {
    QColor bg, bgDark, bgLight, fg, fgDim, fgLight, accent, selection, muted;
    QColor onAccent, red, yellow, brightCyan, classic;   // the window buttons (classic invalid = accent)
    bool dark = true;
    // The look shared with Luna, Cid and SkyTermX: rounded cards on a darker
    // window, pill tabs, rounded rows tinted with the accent.
    int radius = 6, radiusSmall = 4;
    int uiSize = Settings::kUiSize;
    // a size designed for the default interface font, in the one chosen
    int px(double v) const { return qRound(v * uiSize / Settings::kUiSize); }
    QColor selectedFill() const { QColor c = accent; c.setAlpha(70); return c; }
    QColor hoverFill() const { QColor c = fg; c.setAlpha(18); return c; }
    QString iconFont;

    static Theme &get();
    static QString colorsPath();
    void load();
    void apply();                  // palette, font and stylesheet on qApp
    QString styleSheet() const;

private:
    void loadDesktop();
};
