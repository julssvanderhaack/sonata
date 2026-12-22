// The window has no system title bar: Sonata's own top bar moves it, its edges
// resize it, and minimise / maximise / close come in the same styles as Cid's.
#pragma once
#include <QString>
#include <QVector>
#include <QWidget>

class QPainter;

namespace WinButtons {
enum Style { Windows, Classic, MacOs, Gnome, GnomeBox, Kde, Cid, WinXp, Omarchy };
enum Button { Minimize, Maximize, Close };
struct StyleInfo {
    Style style;
    const char *key, *name;
};
const QVector<StyleInfo> &styles();
Style fromKey(const QString &key);      // unknown = the default, "GNOME en caja"
QVector<Button> order(Style s);         // left to right
double cell(Style s);                   // width of each button
double margin(Style s);                 // free space at the end of the bar
double width(Style s);
// the three as they look without the mouse over them (Ajustes)
void preview(QPainter *p, const QRectF &bar, Style s);
}

class WindowButtons : public QWidget {
    Q_OBJECT
public:
    explicit WindowButtons(QWidget *parent = nullptr);
    void restyle();   // style and position from the settings
    QSize sizeHint() const override;

signals:
    void pressed(WinButtons::Button b);

protected:
    bool event(QEvent *e) override;
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;

private:
    int at(const QPointF &p) const;   // index in order(), -1 = none
    WinButtons::Style style_ = WinButtons::GnomeBox;
    int hover_ = -1, down_ = -1;
};

// Dragging it moves the window, a double click maximises it.
class TitleBar : public QWidget {
    Q_OBJECT
public:
    using QWidget::QWidget;

protected:
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;

private:
    QPoint from_;
    bool armed_ = false;
};

void toggleMaximized(QWidget *window);

// Thin strips along the borders of a frameless window that resize it.
class EdgeGrips : public QObject {
    Q_OBJECT
public:
    explicit EdgeGrips(QWidget *window);

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void place();
    QWidget *window_;
    QVector<QWidget *> grips_;
};
