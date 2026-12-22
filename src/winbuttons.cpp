#include "winbuttons.h"
#include "settings.h"
#include "theme.h"
#include "themes.h"
#include <QApplication>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QWindow>
#include <algorithm>

namespace WinButtons {

const QVector<StyleInfo> &styles()
{
    static const QVector<StyleInfo> s = {
        {GnomeBox, "gnome_caja", "GNOME en caja"}, {Cid, "cid", "Cid"},         {Windows, "windows", "Windows"},
        {Classic, "classic", "Windows clásico"},   {MacOs, "macos", "macOS"},   {WinXp, "winxp", "Windows XP"},
        {Gnome, "gnome", "GNOME"},                 {Kde, "kde", "KDE"},         {Omarchy, "omarchy", "Omarchy"},
    };
    return s;
}

Style fromKey(const QString &key)
{
    for (const StyleInfo &i : styles())
        if (key == QLatin1String(i.key)) return i.style;
    return GnomeBox;
}

QVector<Button> order(Style s)
{
    if (s == MacOs) return {Close, Minimize, Maximize};
    return {Minimize, Maximize, Close};
}

double cell(Style s)
{
    switch (s) {
    case Windows: return 40;
    case Classic: return 23;
    case MacOs: return 20;
    case Gnome: return 34;
    case GnomeBox: return 30;
    case Kde: return 28;
    case Cid: return 34;
    case WinXp: return 24;
    case Omarchy: return 32;
    }
    return 30;
}

double margin(Style s)
{
    switch (s) {
    case Windows: return 0;
    case MacOs: return 10;
    case GnomeBox: return 2;
    case Classic:
    case WinXp:
    case Omarchy: return 6;
    default: return 4;
    }
}

double width(Style s) { return 3 * cell(s) + margin(s); }

// ─────────────── drawing (the same geometry as Cid's winbtn.rs) ───────────────

static QPen pen(const QColor &c, double w) { return QPen(c, w, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin); }

static void line(QPainter *p, double x1, double y1, double x2, double y2, double w, const QColor &c)
{
    p->setPen(pen(c, w));
    p->drawLine(QPointF(x1, y1), QPointF(x2, y2));
}

static void poly(QPainter *p, const QPolygonF &pts, double w, const QColor &c, bool closed = false)
{
    p->setPen(pen(c, w));
    p->setBrush(Qt::NoBrush);
    if (closed) p->drawPolygon(pts);
    else p->drawPolyline(pts);
}

static void frame(QPainter *p, const QRectF &r, double radius, double w, const QColor &c)
{
    p->setPen(pen(c, w));
    p->setBrush(Qt::NoBrush);
    if (radius > 0) p->drawRoundedRect(r, radius, radius);
    else p->drawRect(r);
}

static void fill(QPainter *p, const QRectF &r, double radius, const QBrush &b)
{
    p->setPen(Qt::NoPen);
    p->setBrush(b);
    if (radius > 0) p->drawRoundedRect(r, radius, radius);
    else p->drawRect(r);
}

static void disc(QPainter *p, const QPointF &c, double r, const QColor &col)
{
    p->setPen(Qt::NoPen);
    p->setBrush(col);
    p->drawEllipse(c, r, r);
}

static QRectF centered(const QPointF &c, double w, double h) { return QRectF(c.x() - w / 2, c.y() - h / 2, w, h); }

// the plain sign, centred on c, d across
static void glyph(QPainter *p, Button b, bool max, const QPointF &c, double d, double w, const QColor &col)
{
    auto at = [&](double x, double y) { return QPointF(c.x() + x * d / 2, c.y() + y * d / 2); };
    switch (b) {
    case Close:
        poly(p, {at(-1, -1), at(1, 1)}, w, col);
        poly(p, {at(-1, 1), at(1, -1)}, w, col);
        break;
    case Minimize: poly(p, {at(-1, 0), at(1, 0)}, w, col); break;
    case Maximize:
        if (max) {
            frame(p, QRectF(at(-1, -0.5), at(0.5, 1)), 1, w, col);
            poly(p, {at(-0.5, -0.5), at(-0.5, -1), at(1, -1), at(1, 0.5), at(0.5, 0.5)}, w, col);
        } else frame(p, QRectF(at(-1, -1), at(1, 1)), 1, w, col);
        break;
    }
}

static void gnomeSign(QPainter *p, const QPointF &c, Button b, bool max, const QColor &col)
{
    const double x = c.x(), y = c.y();
    switch (b) {
    case Minimize: line(p, x - 4, y + 3, x + 4, y + 3, 1.5, col); break;
    case Maximize:
        if (max) {
            frame(p, QRectF(x - 4.5, y - 2, 6.5, 6.5), 1.2, 1.4, col);
            poly(p, {{x - 2, y - 4.5}, {x + 4.5, y - 4.5}, {x + 4.5, y + 2}}, 1.4, col);
        } else frame(p, QRectF(x - 4, y - 4, 8, 8), 0.8, 1.5, col);
        break;
    case Close:
        line(p, x - 3.6, y - 3.6, x + 3.6, y + 3.6, 1.5, col);
        line(p, x + 3.6, y - 3.6, x - 3.6, y + 3.6, 1.5, col);
        break;
    }
}

static void drawWindows(QPainter *p, const QRectF &r, Button b, bool hover, bool max)
{
    const Theme &t = Theme::get();
    if (hover) fill(p, r, 0, b == Close ? t.red : t.bgLight);
    const QColor col = hover && b == Close ? t.onAccent : t.fg;
    const double x = r.center().x(), y = r.center().y();
    switch (b) {
    case Minimize: line(p, x - 5, y, x + 5, y, 1.2, col); break;
    case Maximize:
        if (max) {
            frame(p, QRectF(x - 5, y - 3, 8, 8), 1, 1.2, col);
            poly(p, {{x - 3, y - 5}, {x + 5, y - 5}, {x + 5, y + 3}}, 1.2, col);
        } else frame(p, QRectF(x - 5, y - 5, 10, 10), 1, 1.2, col);
        break;
    case Close:
        line(p, x - 5, y - 5, x + 5, y + 5, 1.2, col);
        line(p, x + 5, y - 5, x - 5, y + 5, 1.2, col);
        break;
    }
}

static void classicWindow(QPainter *p, double x, double y, double w, double h, const QColor &c)
{
    frame(p, QRectF(x, y, w, h), 0, 1.2, c);
    fill(p, QRectF(x - 0.6, y - 0.6, w + 1.2, 2.6), 0, c);
}

static void drawClassic(QPainter *p, const QRectF &rect, Button b, bool hover, bool max)
{
    const Theme &t = Theme::get();
    QColor base = b == Close ? t.red : t.classic.isValid() ? t.classic : t.accent;
    if (hover) base = mixColor(base, Qt::white, 0.18);
    const QRectF r = centered(rect.center(), 21, 21);
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, mixColor(base, Qt::white, 0.35));
    g.setColorAt(0.5, base);
    g.setColorAt(1, mixColor(base, Qt::black, 0.22));
    fill(p, r, 3, g);
    frame(p, r, 3, 1, mixColor(base, Qt::white, 0.6));
    const QColor s = inkOn(base);
    const double x = r.x(), y = r.y();
    switch (b) {
    case Minimize: fill(p, QRectF(x + 5.5, y + 13.5, 7, 2.6), 0, s); break;
    case Maximize:
        if (max) {   // the window behind, only what the one in front leaves in sight
            fill(p, QRectF(x + 7.4, y + 4.4, 9.2, 2.6), 0, s);
            line(p, x + 16, y + 5, x + 16, y + 12, 1.2, s);
            line(p, x + 13, y + 12, x + 16.6, y + 12, 1.2, s);
            line(p, x + 8, y + 5, x + 8, y + 8, 1.2, s);
            classicWindow(p, x + 4.5, y + 8.5, 8.5, 7.5, s);
        } else classicWindow(p, x + 5, y + 5, 11, 11, s);
        break;
    case Close:
        line(p, x + 6, y + 6, x + 15, y + 15, 2.4, s);
        line(p, x + 15, y + 6, x + 6, y + 15, 2.4, s);
        break;
    }
}

static void drawWinXp(QPainter *p, const QRectF &rect, Button b, bool hover, bool max)
{
    const QRectF r = centered(rect.center(), 21, 21);
    auto lift = [hover](QRgb v) { return hover ? mixColor(QColor(v), Qt::white, 0.18) : QColor(v); };
    const bool c = b == Close;
    const QColor top = lift(c ? 0xf0a085 : 0x8cb8ff), mid = lift(c ? 0xe05a32 : 0x3d7df0), bottom = lift(c ? 0xc23512 : 0x1f52d6);
    fill(p, r, 3, mid);
    const QRectF in = r.adjusted(1.5, 1.5, -1.5, -1.5);
    QLinearGradient g(in.topLeft(), in.bottomLeft());
    g.setColorAt(0, top);
    g.setColorAt(0.45, mid);
    g.setColorAt(1, bottom);
    fill(p, in, 0, g);
    frame(p, r.adjusted(0.5, 0.5, -0.5, -0.5), 3, 1, Qt::white);
    const double d = 9;
    const QPointF o = r.center();
    auto at = [&](double x, double y) { return QPointF(o.x() + x * d / 2, o.y() + y * d / 2); };
    const QColor w = Qt::white;
    switch (b) {
    case Minimize: poly(p, {at(-0.8, 0.75), at(0.1, 0.75)}, 2.6, w); break;
    case Maximize:
        if (max) {
            frame(p, QRectF(at(-0.9, -0.2), at(0.4, 0.95)), 0, 1.2, w);
            poly(p, {at(-0.9, -0.1), at(0.4, -0.1)}, 2, w);
            poly(p, {at(-0.4, -0.2), at(-0.4, -0.9), at(0.95, -0.9), at(0.95, 0.35), at(0.4, 0.35)}, 1.2, w);
        } else {
            frame(p, QRectF(at(-0.9, -0.9), at(0.9, 0.9)), 0, 1.2, w);
            poly(p, {at(-0.9, -0.75), at(0.9, -0.75)}, 2.4, w);
        }
        break;
    case Close: glyph(p, b, false, o, d * 0.9, 2.2, w); break;
    }
}

static void drawMacOs(QPainter *p, const QRectF &rect, Button b, bool signs, bool max)
{
    static const QRgb kFill[] = {0xFEBC2E, 0x28C840, 0xFF5F57}, kEdge[] = {0xE1A116, 0x1AAB29, 0xE2463F},
                      kSign[] = {0x9A5A00, 0x0B6518, 0x8C1A10};   // by Button
    const QPointF c = rect.center();
    const double x = c.x(), y = c.y();
    p->setPen(pen(QColor(kEdge[b]), 0.7));
    p->setBrush(QColor(kFill[b]));
    p->drawEllipse(c, 6, 6);
    if (!signs) return;
    const QColor s(kSign[b]);
    auto tri = [&](const QPolygonF &pts) {
        p->setPen(Qt::NoPen);
        p->setBrush(s);
        p->drawPolygon(pts);
    };
    switch (b) {
    case Close:
        line(p, x - 2.8, y - 2.8, x + 2.8, y + 2.8, 1.3, s);
        line(p, x + 2.8, y - 2.8, x - 2.8, y + 2.8, 1.3, s);
        break;
    case Minimize: line(p, x - 3.6, y, x + 3.6, y, 1.4, s); break;
    case Maximize:
        if (max) {
            tri({{x - 1, y - 1}, {x - 4.4, y - 1}, {x - 1, y - 4.4}});
            tri({{x + 1, y + 1}, {x + 4.4, y + 1}, {x + 1, y + 4.4}});
        } else {
            tri({{x - 3.4, y - 3.4}, {x + 0.2, y - 3.4}, {x - 3.4, y + 0.2}});
            tri({{x + 3.4, y + 3.4}, {x - 0.2, y + 3.4}, {x + 3.4, y - 0.2}});
        }
        break;
    }
}

static void drawKde(QPainter *p, const QRectF &rect, Button b, bool hover, bool max)
{
    const Theme &t = Theme::get();
    const double x = rect.center().x(), y = rect.center().y();
    QColor col = t.fg;
    if (hover) {
        disc(p, rect.center(), 10, b == Close ? t.red : t.fg);
        col = b == Close ? QColor(Qt::white) : t.bg;
    }
    switch (b) {
    case Minimize: poly(p, {{x - 4, y - 2}, {x, y + 2}, {x + 4, y - 2}}, 1.5, col); break;
    case Maximize:
        if (max) poly(p, {{x, y - 4.5}, {x + 4.5, y}, {x, y + 4.5}, {x - 4.5, y}}, 1.5, col, true);
        else poly(p, {{x - 4, y + 2}, {x, y - 2}, {x + 4, y + 2}}, 1.5, col);
        break;
    case Close:
        line(p, x - 4, y - 4, x + 4, y + 4, 1.5, col);
        line(p, x + 4, y - 4, x - 4, y + 4, 1.5, col);
        break;
    }
}

static void draw(QPainter *p, Style s, const QRectF &rect, Button b, bool hover, bool group, bool max)
{
    const Theme &t = Theme::get();
    switch (s) {
    case Windows: drawWindows(p, rect, b, hover, max); break;
    case Classic: drawClassic(p, rect, b, hover, max); break;
    case MacOs: drawMacOs(p, rect, b, group, max); break;
    case Gnome: {
        QColor back = t.fg;
        back.setAlpha(hover ? 56 : 28);
        disc(p, rect.center(), 12, back);
        gnomeSign(p, rect.center(), b, max, t.fg);
        break;
    }
    case GnomeBox: {
        QColor sign = t.fg;
        if (hover) {
            const QColor f = b == Close ? t.red : b == Minimize ? t.brightCyan : max ? mixColor(t.red, t.yellow, 0.5) : t.yellow;
            const double side = std::min(rect.height() - 8, rect.width());
            fill(p, centered(rect.center(), side, side), 4, f);
            sign = inkOn(f);
        }
        gnomeSign(p, rect.center(), b, max, sign);
        break;
    }
    case Kde: drawKde(p, rect, b, hover, max); break;
    case Cid: {
        const QRectF r = centered(rect.center(), rect.width() - 4, std::min(rect.height() - 8, 28.0));
        if (hover) fill(p, r, 6, b == Close ? t.red : t.bgLight);
        glyph(p, b, max, r.center(), 10, 1.5, hover && b == Close ? QColor(Qt::white) : t.fg);
        break;
    }
    case WinXp: drawWinXp(p, rect, b, hover, max); break;
    case Omarchy: {
        const QRectF r = centered(rect.center(), rect.width() - 4, std::min(rect.height() - 8, 28.0));
        const QColor c = b == Close ? t.red : t.accent;
        if (hover) frame(p, r.adjusted(1, 1, -1, -1), 0, 2, c);
        glyph(p, b, max, r.center(), std::round(r.height() * 0.32), 1.6, hover ? c : t.fgDim);
        break;
    }
    }
}

void preview(QPainter *p, const QRectF &bar, Style s)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const auto o = order(s);
    for (int i = 0; i < 3; ++i) draw(p, s, QRectF(bar.x() + i * cell(s), bar.y(), cell(s), bar.height()), o[i], false, s == MacOs, false);
    p->restore();
}

}   // namespace WinButtons

// ─────────────────────────── the widget ───────────────────────────

WindowButtons::WindowButtons(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    restyle();
}

void WindowButtons::restyle()
{
    style_ = WinButtons::fromKey(Settings::get().windowButtons);
    setFixedWidth(int(3 * WinButtons::cell(style_)));
    hover_ = down_ = -1;
    update();
}

QSize WindowButtons::sizeHint() const { return {int(3 * WinButtons::cell(style_)), 34}; }

int WindowButtons::at(const QPointF &p) const
{
    if (!QRectF(rect()).contains(p)) return -1;
    return std::clamp(int(p.x() / WinButtons::cell(style_)), 0, 2);
}

void WindowButtons::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto o = WinButtons::order(style_);
    const double w = WinButtons::cell(style_);
    for (int i = 0; i < 3; ++i)
        WinButtons::draw(&p, style_, QRectF(i * w, 0, w, height()), o[i], hover_ == i, hover_ >= 0, window()->isMaximized());
}

void WindowButtons::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) down_ = at(e->position());
}

void WindowButtons::mouseMoveEvent(QMouseEvent *e)
{
    const int h = at(e->position());
    if (h == hover_) return;
    hover_ = h;
    update();
}

void WindowButtons::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    const int i = at(e->position());
    if (i >= 0 && i == std::exchange(down_, -1)) emit pressed(WinButtons::order(style_)[i]);
}

void WindowButtons::leaveEvent(QEvent *)
{
    hover_ = -1;
    update();
}

bool WindowButtons::event(QEvent *e)
{
    if (e->type() == QEvent::ToolTip) {
        auto *h = static_cast<QHelpEvent *>(e);
        const int i = at(h->pos());
        if (i < 0) return true;
        const auto b = WinButtons::order(style_)[i];
        QToolTip::showText(h->globalPos(), b == WinButtons::Minimize ? "Minimizar" : b == WinButtons::Close ? "Cerrar la ventana"
                                           : window()->isMaximized() ? "Restaurar" : "Maximizar", this);
        return true;
    }
    return QWidget::event(e);
}

// ─────────────────────────── moving and resizing ───────────────────────────

void toggleMaximized(QWidget *w)
{
    if (w->isMaximized()) w->showNormal();
    else w->showMaximized();
}

void TitleBar::mousePressEvent(QMouseEvent *e)
{
    armed_ = e->button() == Qt::LeftButton;
    from_ = e->position().toPoint();
}

void TitleBar::mouseMoveEvent(QMouseEvent *e)
{
    if (!armed_ || !(e->buttons() & Qt::LeftButton)
        || (e->position().toPoint() - from_).manhattanLength() < QApplication::startDragDistance()) return;
    armed_ = false;
    if (QWindow *w = window()->windowHandle()) w->startSystemMove();
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *e)
{
    armed_ = false;
    if (e->button() == Qt::LeftButton) toggleMaximized(window());
}

namespace {
class Grip : public QWidget {
public:
    Grip(QWidget *parent, Qt::Edges edges) : QWidget(parent), edges_(edges)
    {
        const bool h = edges & (Qt::LeftEdge | Qt::RightEdge), v = edges & (Qt::TopEdge | Qt::BottomEdge);
        const bool main = edges == (Qt::TopEdge | Qt::LeftEdge) || edges == (Qt::BottomEdge | Qt::RightEdge);
        setCursor(h && v ? (main ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor) : h ? Qt::SizeHorCursor : Qt::SizeVerCursor);
        setAttribute(Qt::WA_NoSystemBackground);
        setStyleSheet("background: transparent;");
    }
    Qt::Edges edges() const { return edges_; }

protected:
    void paintEvent(QPaintEvent *) override {}
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() != Qt::LeftButton) return;
        if (QWindow *w = window()->windowHandle()) w->startSystemResize(edges_);
    }

private:
    Qt::Edges edges_;
};
}

EdgeGrips::EdgeGrips(QWidget *window) : QObject(window), window_(window)
{
    for (Qt::Edges e : {Qt::Edges(Qt::LeftEdge), Qt::Edges(Qt::RightEdge), Qt::Edges(Qt::TopEdge), Qt::Edges(Qt::BottomEdge),
                        Qt::TopEdge | Qt::LeftEdge, Qt::TopEdge | Qt::RightEdge, Qt::BottomEdge | Qt::LeftEdge, Qt::BottomEdge | Qt::RightEdge})
        grips_ << new Grip(window, e);
    window->installEventFilter(this);
}

bool EdgeGrips::eventFilter(QObject *o, QEvent *e)
{
    if (o == window_ && (e->type() == QEvent::Resize || e->type() == QEvent::WindowStateChange || e->type() == QEvent::Show)) place();
    return false;
}

void EdgeGrips::place()
{
    constexpr int m = 5, corner = 10;
    const bool on = !window_->isMaximized() && !window_->isFullScreen();
    const int w = window_->width(), h = window_->height();
    for (QWidget *g : grips_) {
        const Qt::Edges e = static_cast<Grip *>(g)->edges();
        const bool l = e & Qt::LeftEdge, r = e & Qt::RightEdge, t = e & Qt::TopEdge, b = e & Qt::BottomEdge;
        QRect q(l ? 0 : r ? w - m : 0, t ? 0 : b ? h - m : 0, l || r ? m : w, t || b ? m : h);
        if ((l || r) && (t || b)) q = QRect(l ? 0 : w - corner, t ? 0 : h - m, corner, m);
        g->setGeometry(q);
        g->setVisible(on);
        g->raise();
    }
}
