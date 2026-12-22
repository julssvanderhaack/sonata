#include "settings.h"
#include "meta.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <algorithm>

Settings &Settings::get()
{
    static Settings s;
    return s;
}

QString Settings::path()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/sonata/settings.json";
}

void Settings::load()
{
    *this = {};
    QFile f(path());
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    theme = o.value("theme").toString();
    uiFont = o.value("ui_font").toString();
    font = o.value("font").toString();
    uiFontSize = std::clamp(o.value("ui_font_size").toInt(kUiSize), 10, 24);
    fontSize = o.value("font_size").toInt();
    if (fontSize != 0) fontSize = std::clamp(fontSize, 8, 40);
    cornerRadius = std::clamp(o.value("corner_radius").toInt(kRadius), 0, 16);
    windowButtons = o.value("window_buttons").toString(windowButtons);
    windowButtonsPosition = o.value("window_buttons_position").toString(windowButtonsPosition);
}

bool Settings::save() const
{
    const QJsonObject o{{"theme", theme}, {"ui_font", uiFont}, {"font", font}, {"ui_font_size", uiFontSize},
                        {"font_size", fontSize}, {"corner_radius", cornerRadius}, {"window_buttons", windowButtons},
                        {"window_buttons_position", windowButtonsPosition}};
    return writeFileAtomic(path(), QJsonDocument(o).toJson());
}
