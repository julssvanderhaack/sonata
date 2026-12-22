// The themes to choose from: Cid's own and every Omarchy theme installed.
#pragma once
#include <QColor>
#include <QString>
#include <QVector>
#include <array>
#include <optional>

struct Palette {
    QString name;
    bool light = false;
    QColor bg, surface, raised, border, fg, muted;   // window, cards, raised controls…
    QColor accent, onAccent, red, green, warn, blue, cyan;
    QColor yellow, brightCyan;   // terminal colours the window buttons use
    QColor classic;              // of the "Windows clásico" buttons; invalid = the accent
};

QVector<Palette> builtinThemes();
QVector<Palette> allThemes();
std::optional<Palette> findTheme(const QString &name);
std::optional<Palette> omarchyTheme(const QString &dir, const QString &name);

QColor mixColor(const QColor &from, const QColor &to, double amount);
double contrastRatio(const QColor &a, const QColor &b);   // WCAG, 1 to 21
QColor inkOn(const QColor &c);                            // near black or white, what reads on it
