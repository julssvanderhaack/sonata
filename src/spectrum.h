// Live spectrum: a 4096-point FFT of what is playing right now on a logarithmic
// frequency axis that runs up to the track's Nyquist frequency (half its sample
// rate), with slowly falling peaks. Clicking the view cycles through its styles
// (curve, bars, blocks, mirrored bars, line, waveform); right click lists them.
// Runs at ~30 fps and only while it is on screen.
#pragma once
#include <QElapsedTimer>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <vector>

class Engine;

class SpectrumView : public QWidget {
    Q_OBJECT
public:
    enum Style { Curve, Bars, Blocks, Mirror, Line, Wave, StyleCount };
    explicit SpectrumView(Engine *engine, QWidget *parent = nullptr);
    int style() const { return style_; }
    void setStyle(int style, bool announce = false);   // announce: show its name for a moment

protected:
    void paintEvent(QPaintEvent *) override;
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void contextMenuEvent(QContextMenuEvent *) override;

public:
    void setExposed(bool on);   // false: the window can't be seen, so nothing is computed

private:
    void run(bool on);
    bool exposed_ = true;
    void step();
    void analyse(int rate, int points);
    QRect plotArea() const;
    void paintBackground();   // grid + labels, cached: only the curve is drawn each frame
    void paintCurve(QPainter &p, const QRectF &area, bool filled);
    void paintBars(QPainter &p, const QRectF &area);
    void paintWave(QPainter &p, const QRectF &area);

    Engine *engine_;
    QTimer timer_;
    QElapsedTimer clock_;
    std::vector<float> samples_, window_;
    // The FFT of a real signal through one of half the size (even samples as
    // the real part, odd ones as the imaginary), parts in separate arrays so
    // the butterflies vectorise; twiddles laid out stage by stage.
    std::vector<float> re_, im_, twRe_, twIm_, splitRe_, splitIm_, power_;
    std::vector<unsigned> bitrev_;
    // what each point of the curve covers, worked out once per width and sample rate
    struct Slice {
        unsigned k0, k1;   // bins to average; k0 > k1: narrower than a bin, interpolate
        float fr, tilt;    // position between bin k0 and the next, dB to add
    };
    std::vector<Slice> slices_;
    int sliceRate_ = 0;
    void buildSlices(int rate, int points);
    std::vector<float> target_, level_, peak_, peakHold_;
    int rate_ = 44100;
    int style_ = Curve;
    QElapsedTimer announced_;   // running while the style's name is on screen
    QPixmap bg_;
    QString bgKey_;
};
