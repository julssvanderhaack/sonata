#include "theme.h"
#include "themes.h"
#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFontInfo>
#include <QHash>
#include <QPalette>
#include <QRegularExpression>
#include <QTextStream>

Theme &Theme::get()
{
    static Theme t;
    return t;
}

QString Theme::colorsPath()
{
    for (const QString &p : {QDir::homePath() + "/.local/state/omarchy/current/theme/colors.toml",
                             QDir::homePath() + "/.config/omarchy/current/theme/colors.toml"})
        if (QFile::exists(p)) return p;
    return {};
}

static QHash<QString, QString> readColors()
{
    QHash<QString, QString> c;
    QFile f(Theme::colorsPath());
    if (!f.open(QIODevice::ReadOnly)) return c;
    static const QRegularExpression re("^\\s*([A-Za-z_]+)\\s*=\\s*\"([^\"]*)\"");
    QTextStream in(&f);
    while (!in.atEnd()) {
        auto m = re.match(in.readLine());
        if (m.hasMatch()) c.insert(m.captured(1), m.captured(2));
    }
    return c;
}

void Theme::load()
{
    const Settings &set = Settings::get();
    classic = QColor();
    const auto p = set.theme.isEmpty() ? std::nullopt : findTheme(set.theme);
    if (p) {
        bg = p->surface;
        bgDark = p->bg;
        bgLight = p->raised;
        fg = fgLight = p->fg;
        fgDim = p->muted;
        accent = p->accent;
        onAccent = p->onAccent;
        muted = p->border;
        selection = mixColor(p->raised, p->accent, 0.25);
        red = p->red;
        yellow = p->yellow;
        brightCyan = p->brightCyan;
        classic = p->classic;
        dark = !p->light;
    } else {
        loadDesktop();   // also if the chosen theme has been uninstalled
    }
    radius = set.cornerRadius;
    radiusSmall = radius * 2 / 3;
    uiSize = set.uiFontSize;

    if (!iconFont.isEmpty()) return;
    // asked one by one: listing every installed family is slow with many fonts
    for (const char *f : {"Symbols Nerd Font", "JetBrainsMono Nerd Font Propo", "FiraCode Nerd Font Propo", "JetBrainsMono Nerd Font"})
        if (QFontInfo(QFont(QString::fromLatin1(f))).family() == QLatin1String(f)) {
            iconFont = f;
            break;
        }
}

void Theme::loadDesktop()
{
    auto c = readColors();
    auto col = [&](const char *k, const QColor &fallback) {
        QColor q(c.value(k));
        return q.isValid() ? q : fallback;
    };
    bg = col("background", QColor("#1a1b26"));
    bgDark = col("dark_background", bg.darker(120));
    bgLight = col("lighter_background", bg.lighter(140));
    fg = col("foreground", QColor("#c0caf5"));
    fgDim = col("dark_foreground", QColor("#7a7f9a"));
    fgLight = col("light_foreground", fg);
    accent = col("accent", QColor("#7aa2f7"));
    selection = col("selection", bgLight);
    muted = col("muted", bgLight.lighter(130));
    dark = bg.lightness() < 128;
    // fgDim in some themes is nearly the background; keep it readable
    if (std::abs(fgDim.lightness() - bg.lightness()) < 70) {
        fgDim = QColor::fromRgbF((fg.redF() + bg.redF()) / 2, (fg.greenF() + bg.greenF()) / 2, (fg.blueF() + bg.blueF()) / 2);
    }

    red = col("red", QColor("#f7768e"));
    yellow = col("yellow", QColor("#e0af68"));
    brightCyan = col("bright_cyan", col("cyan", QColor("#7dcfff")));
    // by perceived brightness (a pure yellow is HSL-dark but needs dark text), whichever of bg/fg contrasts more
    const auto luma = [](const QColor &q) { return 0.299 * q.red() + 0.587 * q.green() + 0.114 * q.blue(); };
    onAccent = std::abs(luma(accent) - luma(bg)) > std::abs(luma(accent) - luma(fg)) ? bg : fg;
}

// Desktop platform themes (Omarchy's qtengine) put their own font back on the
// application, at startup and when the desktop's look changes: undo that.
class FontKeeper : public QObject {
public:
    QFont wanted;
    explicit FontKeeper(QObject *app) : QObject(app) { app->installEventFilter(this); }
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() == QEvent::ApplicationFontChange && o == qApp && QApplication::font() != wanted)
            QMetaObject::invokeMethod(this, [this] { if (QApplication::font() != wanted) QApplication::setFont(wanted); }, Qt::QueuedConnection);
        return false;
    }
};

void Theme::apply()
{
    QPalette pal;
    pal.setColor(QPalette::Window, bg);
    pal.setColor(QPalette::WindowText, fg);
    pal.setColor(QPalette::Base, bg);
    pal.setColor(QPalette::AlternateBase, bgDark);
    pal.setColor(QPalette::Text, fg);
    pal.setColor(QPalette::Button, bgLight);
    pal.setColor(QPalette::ButtonText, fg);
    pal.setColor(QPalette::Highlight, selection);
    pal.setColor(QPalette::HighlightedText, fg);
    pal.setColor(QPalette::PlaceholderText, fgDim);
    pal.setColor(QPalette::ToolTipBase, bgLight);
    pal.setColor(QPalette::ToolTipText, fg);
    pal.setColor(QPalette::Link, accent);
    pal.setColor(QPalette::Accent, accent);
    qApp->setPalette(pal);
    static const QFont system = QApplication::font();
    QFont f = system;
    if (const QString &fam = Settings::get().uiFont; !fam.isEmpty()) f.setFamily(fam);
    f.setPixelSize(uiSize);
    static FontKeeper *keeper = new FontKeeper(qApp);
    keeper->wanted = f;
    if (f != QApplication::font()) QApplication::setFont(f);
    qApp->setStyleSheet(styleSheet());
}

QString Theme::styleSheet() const
{
    auto n = [](const QColor &c) { return c.name(QColor::HexArgb); };
    QColor hover = bgLight.lighter(dark ? 130 : 95);
    QString s = R"(
QWidget { background: %BG%; color: %FG%; }
/* the window is the darker shade; list, now playing and transport sit on it as rounded cards */
QWidget#root, QWidget#titlebar, QWidget#titlebar QWidget, QSplitter#split { background: %BGD%; }
QSplitter#split::handle { background: %BGD%; }
QFrame[role="card"] { background: %BG%; border: 1px solid %MUTED%; border-radius: %RC%px; }
QToolTip { background: %BGL%; color: %FG%; border: 1px solid %MUTED%; padding: 4px; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit {
  background: %BGD%; border: 1px solid %MUTED%; border-radius: %R%px; padding: 4px 8px;
  selection-background-color: %SEL%; selection-color: %FG%;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QPlainTextEdit:focus { border-color: %ACC%; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox::down-arrow { image: url(%ARROW%); width: 10px; height: 10px; }
QComboBox QAbstractItemView { background: %BGL%; border: 1px solid %MUTED%; selection-background-color: %SEL%; outline: 0; }
QPushButton { background: %BGL%; border: 1px solid transparent; border-radius: %RS%px; padding: 5px 12px; }
QPushButton:hover { background: %HOVER%; }
QPushButton:pressed { background: %SEL%; }
QPushButton:disabled { color: %DIM%; background: transparent; border-color: %MUTED%; }
QPushButton:checked { background: %SEL%; border-color: %ACC%; }
QPushButton[role="primary"] { background: %ACC%; color: %ACCT%; font-weight: bold; }
QToolButton { background: transparent; border: none; border-radius: %RS%px; padding: 4px; color: %FG%; }
QToolButton:hover { color: %ACC%; }
QToolButton:checked { color: %ACC%; }
QToolButton:disabled { color: %MUTED%; }
QToolButton::menu-indicator { image: none; width: 0; }
QToolButton[role="text"] { color: %DIM%; padding: 4px 8px; }
QToolButton[role="text"]:hover { color: %FG%; background: %BGL%; }
QToolButton[role="text"]:checked { color: %FG%; background: %BGL%; }
QWidget#titlebar QToolButton[role="segment"] { background: %BGL%; }
QWidget#titlebar QToolButton[role="segment"]:hover:!checked { background: %HOVER%; }
QWidget#titlebar QToolButton[role="segment"]:checked { background: %ACC%; }
QLabel[role="bigicon"] { color: %ACC%; }
/* the app's name and icon open its menu, as in Luna, Cid and SkyTermX */
QToolButton[role="logo"] { color: %FG%; font-size: 13px; font-weight: bold; padding: 3px 9px 3px 5px; }
QToolButton[role="logo"]:hover, QToolButton[role="logo"]:pressed { color: %FG%; background: %HOVER%; }
/* every tab is a pill; the current one is filled with the accent */
QToolButton[role="pagetab"] { color: %DIM%; background: %BGL%; font-size: 12px; padding: 4px 10px; border-radius: %R%px; }
QToolButton[role="pagetab"]:hover:!checked { color: %FG%; background: %HOVER%; }
QToolButton[role="pagetab"]:checked { color: %ACCT%; background: %ACC%; }
QToolButton[role="segment"] { color: %FG%; background: %BGL%; font-size: 12px; font-weight: bold; padding: 4px 12px; border-radius: %R%px; }
QToolButton[role="segment"]:hover:!checked { background: %HOVER%; }
QToolButton[role="segment"]:pressed { background: %SEL%; }
QToolButton[role="segment"]:checked { color: %ACCT%; background: %ACC%; }
QTabBar { background: transparent; }
QTabBar::tab { background: %BGL%; color: %DIM%; padding: 4px 12px; margin: 4px 2px; border: none; border-radius: %R%px; min-width: 50px; }
QTabBar::tab:first { margin-left: 4px; }
QTabBar::tab:selected { color: %ACCT%; background: %ACC%; font-weight: bold; }
QTabBar::tab:hover:!selected { color: %FG%; background: %HOVER%; }
QTabBar::close-button { image: none; }
QTableView, QListView, QTreeView {
  background: %BG%; alternate-background-color: %BGD%; border: none; outline: 0;
  selection-background-color: %SELA%; selection-color: %FG%; gridline-color: transparent;
}
QTableView, QTreeView { font-size: 12px; }   /* kept in step with Playlist's bold title font */
QTreeView::item { padding: 3px 0; border-radius: %RS%px; }
QTreeView::item:hover { background: %HOVERA%; }
QTreeView::item:selected { background: %SELA%; color: %FG%; }
QTableView::item { padding: 0 6px; border: none; }
QTableView::item:selected { background: %SELA%; color: %FG%; }
QHeaderView { background: %BG%; border: none; }
QHeaderView::section { background: %BG%; color: %DIM%; border: none; border-bottom: 1px solid %MUTED%; padding: 5px 6px; }
QScrollBar:vertical { background: transparent; width: 6px; margin: 1px; }
QScrollBar::handle:vertical { background: %MUTED%; border-radius: 2px; min-height: 28px; }
QScrollBar:horizontal { background: transparent; height: 6px; margin: 1px; }
QScrollBar::handle:horizontal { background: %MUTED%; border-radius: 2px; min-width: 28px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QSplitter::handle { background: %MUTED%; }
QMenu { background: %BGL%; border: 1px solid %MUTED%; padding: 4px; }
QMenu::item { padding: 5px 18px; border-radius: %RS%px; }
QMenu::item:selected { background: %SEL%; color: %ACC%; }
QMenu::item:disabled { color: %DIM%; }
QMenu::separator { height: 1px; background: %MUTED%; margin: 4px 6px; }
QLabel { background: transparent; }
QLabel[role="dim"] { color: %DIM%; }
QLabel[role="title"] { font-size: 19px; font-weight: bold; }
QLabel[role="artist"] { color: %ACC%; font-size: 14px; }
QLabel[role="caption"] { color: %DIM%; font-size: 11px; }
QLabel[role="eqval"] { color: %DIM%; font-size: 10px; }
QFrame[role="bar"] { background: %BG%; border: 1px solid %MUTED%; border-radius: %RC%px; }
QFrame[role="panel"] { background: transparent; }
QFrame[role="panel"] QComboBox, QFrame[role="panel"] QLineEdit { background: %BGD%; }
QSlider::groove:vertical { background: %MUTED%; width: 3px; }
QSlider::add-page:vertical { background: %ACC%; width: 3px; }
QSlider::sub-page:vertical { background: %MUTED%; width: 3px; }
QSlider::handle:vertical { background: %FG%; height: 8px; width: 16px; margin: 0 -7px; border-radius: 3px; }
QSlider::handle:vertical:hover { background: %ACC%; }
QCheckBox { background: transparent; spacing: 6px; }
QCheckBox::indicator { width: 13px; height: 13px; border: 1px solid %MUTED%; border-radius: 3px; background: %BG%; }
QCheckBox::indicator:checked { background: %ACC%; border-color: %ACC%; }
)";
    s.replace("%SELA%", n(selectedFill())).replace("%HOVERA%", n(hoverFill()));
    // Qt drops the rounding altogether when it is more than half the height of a
    // control, so only the cards take the larger ones
    s.replace("%RS%", QString::number(std::min(radiusSmall, 8))).replace("%RC%", QString::number(radius));
    s.replace("%R%", QString::number(std::min(radius, 10)));
    s.replace("%BGD%", n(bgDark)).replace("%BGL%", n(bgLight)).replace("%BG%", n(bg));
    s.replace("%FG%", n(fg)).replace("%DIM%", n(fgDim)).replace("%MUTED%", n(muted));
    s.replace("%SEL%", n(selection)).replace("%ACCT%", n(onAccent));
    s.replace("%ACC%", n(accent)).replace("%HOVER%", n(hover));
    // the combo arrow has to be an image; draw one in the theme colour
    const QString arrow = QDir::tempPath() + "/sonata-arrow.svg";
    QFile af(arrow);
    if (af.open(QIODevice::WriteOnly | QIODevice::Truncate))
        af.write(QString("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 10 10'><path d='M1 3 L5 7 L9 3' fill='none' stroke='%1' stroke-width='1.6'/></svg>")
                     .arg(fgDim.name()).toUtf8());
    s.replace("%ARROW%", arrow);
    if (uiSize != Settings::kUiSize) {   // every font size follows the one chosen
        static const QRegularExpression size("font-size: (\\d+)px");
        QString out;
        qsizetype from = 0;
        for (auto it = size.globalMatch(s); it.hasNext();) {
            const auto m = it.next();
            out += QStringView(s).mid(from, m.capturedStart() - from);
            out += QString("font-size: %1px").arg(px(m.captured(1).toInt()));
            from = m.capturedEnd();
        }
        s = out + s.mid(from);
    }
    return s;
}
