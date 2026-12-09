// Colours from the active Omarchy theme (colors.toml), reloaded live when the
// theme changes.
#pragma once
#include <QColor>
#include <QString>

struct Theme {
    QColor bg, bgDark, bgLight, fg, fgDim, fgLight, accent, selection, muted;
    bool dark = true;
    // The look shared with Luna, Cid and SkyTermX: rounded cards on a darker
    // window, pill tabs, rounded rows tinted with the accent.
    static constexpr int radius = 6, radiusSmall = 4;
    QColor selectedFill() const { QColor c = accent; c.setAlpha(70); return c; }
    QColor hoverFill() const { QColor c = fg; c.setAlpha(18); return c; }
    QString iconFont;

    static Theme &get();
    static QString colorsPath();
    void load();
    void apply();                  // palette + stylesheet on qApp
    QString styleSheet() const;
};
