#include "settingsdialog.h"
#include "settings.h"
#include "theme.h"
#include "themes.h"
#include "winbuttons.h"
#include <QButtonGroup>
#include <QComboBox>
#include <QCompleter>
#include <QFontDatabase>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QStylePainter>
#include <QTimer>
#include <QWheelEvent>
#include <functional>

namespace {

// Draws its rows, and the closed box, with a sample of what each one looks like.
class SampleCombo : public QComboBox {
public:
    using Paint = std::function<void(QPainter *, const QRect &, int row, bool hot, bool closed)>;
    explicit SampleCombo(Paint paint) : paint_(std::move(paint))
    {
        setItemDelegate(new Rows(this));
        setMaxVisibleItems(14);
        setFocusPolicy(Qt::StrongFocus);
    }

protected:
    void wheelEvent(QWheelEvent *e) override { e->ignore(); }   // scrolling past must not change it
    void paintEvent(QPaintEvent *) override
    {
        QStylePainter p(this);
        QStyleOptionComboBox o;
        initStyleOption(&o);
        o.currentText.clear();
        p.drawComplexControl(QStyle::CC_ComboBox, o);
        if (currentIndex() >= 0) paint_(&p, rect().adjusted(4, 3, -24, -3), currentIndex(), false, true);
    }

private:
    class Rows : public QStyledItemDelegate {
    public:
        explicit Rows(SampleCombo *c) : QStyledItemDelegate(c), combo_(c) {}
        QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return {200, Theme::get().px(30)}; }
        void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override
        {
            combo_->paint_(p, o.rect.adjusted(2, 1, -2, -1), i.row(), o.state & (QStyle::State_Selected | QStyle::State_MouseOver), false);
        }

    private:
        SampleCombo *combo_;
    };
    Paint paint_;
};

// − value + and back to the default
class Stepper : public QWidget {
public:
    Stepper(int value, int lo, int hi, int def, int first, std::function<QString(int)> text, std::function<void(int)> set)
    {
        auto *h = new QHBoxLayout(this);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(6);
        auto button = [](const QString &t, const QString &tip) {
            auto *b = new QPushButton(t);
            b->setToolTip(tip);
            b->setAutoDefault(false);
            b->setAutoRepeat(true);
            return b;
        };
        auto *less = button("−", "Menos"), *more = button("+", "Más"), *reset = button("De serie", "Volver al valor de serie");
        auto *label = new QLabel;
        label->setAlignment(Qt::AlignCenter);
        label->setMinimumWidth(86);
        h->addWidget(less);
        h->addWidget(label);
        h->addWidget(more);
        h->addWidget(reset);
        h->addStretch();
        auto put = [=, this](int v, bool tell) {
            value_ = v;
            label->setText(text(v));
            // a default below the range ("automático") stands on its own: "+" goes in from it, "De serie" goes back
            less->setEnabled(v > lo);
            more->setEnabled(v < hi);
            reset->setEnabled(v != def);
            if (tell) set(v);
        };
        put(value, false);
        connect(less, &QPushButton::clicked, this, [=, this] { put(std::max(lo, value_ - 1), true); });
        connect(more, &QPushButton::clicked, this, [=, this] { put(value_ < lo ? first : std::min(hi, value_ + 1), true); });
        connect(reset, &QPushButton::clicked, this, [=] { put(def, true); });
    }

private:
    int value_ = 0;
};

}   // namespace

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Ajustes de Sonata");
    setAttribute(Qt::WA_DeleteOnClose);
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(20, 18, 20, 16);
    v->setSpacing(14);
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(10);
    grid->setColumnStretch(1, 1);
    v->addLayout(grid);
    auto row = [grid](const QString &label, QWidget *w) {
        const int r = grid->rowCount();
        grid->addWidget(new QLabel(label), r, 0);
        grid->addWidget(w, r, 1);
    };
    auto section = [grid](const QString &text) {
        auto *l = new QLabel(text);
        l->setProperty("role", "artist");
        const int r = grid->rowCount();
        if (r > 1) grid->setRowMinimumHeight(r - 1, 0);
        grid->addWidget(l, r, 0, 1, 2);
    };
    // after the event that brought it here: applying restyles these very widgets
    auto commit = [this] {
        Settings::get().save();
        QTimer::singleShot(0, this, &SettingsDialog::changed);
    };

    section("Tema");
    // the first row follows the desktop; its sample is what Omarchy has active now
    QVector<Palette> themes = allThemes();
    {
        Palette sys = themes.front();
        if (const QString f = Theme::colorsPath(); !f.isEmpty())
            if (auto p = omarchyTheme(f.left(f.lastIndexOf('/')), {})) sys = *p;
        sys.name = Theme::colorsPath().isEmpty() ? "Sistema" : "Sistema (el de Omarchy)";
        themes.prepend(sys);
    }
    auto *theme = new SampleCombo([themes](QPainter *p, const QRect &r, int i, bool hot, bool closed) {
        const Palette &k = themes[i];
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(hot ? k.accent : k.border, hot ? 2 : 1));
        p->setBrush(k.surface);
        p->drawRoundedRect(QRectF(r).adjusted(1, 1, -1, -1), 4, 4);
        p->setPen(k.fg);
        p->drawText(r.adjusted(12, 0, -84, 0), Qt::AlignVCenter | Qt::AlignLeft, k.name);
        p->setPen(Qt::NoPen);
        int x = r.right() - 78;
        for (const QColor &c : {k.accent, k.red, k.green, k.warn, k.blue, k.cyan}) {
            p->setBrush(c);
            p->drawRoundedRect(QRectF(x, r.center().y() - 4, 8, 8), 2, 2);
            x += 11;
        }
        p->restore();
        Q_UNUSED(closed);
    });
    int current = 0;
    for (int i = 0; i < themes.size(); ++i) {
        theme->addItem(themes[i].name);
        if (i && themes[i].name.compare(Settings::get().theme, Qt::CaseInsensitive) == 0) current = i;
    }
    theme->setCurrentIndex(current);
    theme->setMinimumWidth(320);
    connect(theme, &QComboBox::currentIndexChanged, this, [commit, themes](int i) {
        Settings::get().theme = i > 0 ? themes[i].name : QString();
        commit();
    });
    row("Tema", theme);
    auto *hint = new QLabel(QString("%1 temas, los de Omarchy incluidos").arg(themes.size() - 1));
    hint->setProperty("role", "caption");
    row({}, hint);

    section("Tipografías");
    const QStringList families = [] {
        QStringList out{"La del sistema"};
        for (const QString &f : QFontDatabase::families())
            if (!QFontDatabase::isPrivateFamily(f)) out << f;
        return out;
    }();
    auto fontBox = [&](QString Settings::*which) {
        auto *c = new QComboBox;
        c->setEditable(true);   // type to search
        c->setInsertPolicy(QComboBox::NoInsert);
        c->addItems(families);
        c->setMaxVisibleItems(16);
        c->completer()->setFilterMode(Qt::MatchContains);
        c->completer()->setCompletionMode(QCompleter::PopupCompletion);
        const QString cur = Settings::get().*which;
        const int at = cur.isEmpty() ? 0 : int(families.indexOf(cur));
        c->setCurrentIndex(std::max(0, at));
        connect(c, &QComboBox::activated, this, [commit, families, which](int i) {
            const QString f = i > 0 ? families[i] : QString();
            if (Settings::get().*which == f) return;
            Settings::get().*which = f;
            commit();
        });
        // half a name typed and left there: back to the one in use
        connect(c->lineEdit(), &QLineEdit::editingFinished, c, [c] { c->setEditText(c->itemText(c->currentIndex())); });
        return c;
    };
    auto pixels = [](int n) { return QString("%1 px").arg(n); };
    const Settings &s = Settings::get();
    row("Tipografía de la interfaz", fontBox(&Settings::uiFont));
    row("Tamaño de letra de la interfaz", new Stepper(s.uiFontSize, 10, 24, Settings::kUiSize, 10, pixels, [commit](int n) {
            Settings::get().uiFontSize = n;
            commit();
        }));
    row("Tipografía de las letras", fontBox(&Settings::font));
    row("Tamaño de las letras", new Stepper(s.fontSize, 8, 40, 0, 18, [pixels](int n) { return n ? pixels(n) : QString("Automático"); },
                                            [commit](int n) {
                                                Settings::get().fontSize = n;
                                                commit();
                                            }));

    section("Ventana");
    row("Redondez de las esquinas", new Stepper(s.cornerRadius, 0, 16, Settings::kRadius, 0, pixels, [commit](int n) {
            Settings::get().cornerRadius = n;
            commit();
        }));
    auto *buttons = new SampleCombo([](QPainter *p, const QRect &r, int i, bool hot, bool closed) {
        const Theme &t = Theme::get();
        const auto &st = WinButtons::styles()[i];
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        if (hot && !closed) {
            p->setPen(Qt::NoPen);
            p->setBrush(t.selectedFill());
            p->drawRoundedRect(r, 4, 4);
        }
        p->setPen(t.fg);
        p->drawText(r.adjusted(10, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, QString::fromUtf8(st.name));
        const double w = 3 * WinButtons::cell(st.style) + 8;
        const QRectF strip(r.right() - w - 2, r.y() + 1, w, r.height() - 2);
        p->setPen(Qt::NoPen);
        p->setBrush(t.bgDark);
        p->drawRoundedRect(strip, 3, 3);
        WinButtons::preview(p, strip.adjusted(4, 0, -4, 0), st.style);
        p->restore();
    });
    const auto &styles = WinButtons::styles();
    for (const auto &st : styles) buttons->addItem(QString::fromUtf8(st.name));
    for (int i = 0; i < styles.size(); ++i)
        if (styles[i].style == WinButtons::fromKey(s.windowButtons)) buttons->setCurrentIndex(i);
    buttons->setMinimumHeight(34);
    connect(buttons, &QComboBox::currentIndexChanged, this, [commit](int i) {
        Settings::get().windowButtons = WinButtons::styles()[i].key;
        commit();
    });
    row("Botones de la ventana", buttons);

    auto *where = new QWidget;
    auto *wh = new QHBoxLayout(where);
    wh->setContentsMargins(0, 0, 0, 0);
    wh->setSpacing(6);
    auto *group = new QButtonGroup(this);
    for (auto [key, name] : {std::pair{"left", "Izquierda"}, {"right", "Derecha"}, {"hidden", "Ocultos"}}) {
        auto *b = new QPushButton(name);
        b->setCheckable(true);
        b->setAutoDefault(false);
        b->setChecked(s.windowButtonsPosition == key);
        group->addButton(b);
        wh->addWidget(b);
        connect(b, &QPushButton::clicked, this, [commit, key = QString(key)] {
            Settings::get().windowButtonsPosition = key;
            commit();
        });
    }
    if (!group->checkedButton()) group->buttons().at(1)->setChecked(true);
    wh->addStretch();
    row("Posición de los botones", where);

    v->addStretch();
    auto *close = new QPushButton("Cerrar");
    close->setProperty("role", "primary");
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    v->addWidget(close, 0, Qt::AlignRight);
}
