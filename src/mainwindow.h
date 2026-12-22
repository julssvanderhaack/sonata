#pragma once
#include "engine.h"
#include "lyrics.h"
#include <QHash>
#include <QMainWindow>
#include <QPointer>
#include <QSet>

class QJsonObject;
class QLabel;
class QMenu;
class QLineEdit;
class QMimeData;
class QScrollArea;
class PlaylistFilter;
class QHBoxLayout;
class QWindow;
class TitleBar;
class WindowButtons;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QTableView;
class QToolButton;
class Bar;
class Library;
class LibraryView;
class CoverView;
class EqPanel;
class GlyphButton;
class SpectrumView;
class LyricsView;
class Playlist;
struct Item;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum Repeat { RepeatOff, RepeatAll, RepeatOne };

    MainWindow();
    ~MainWindow() override;

    // used by command line / IPC / MPRIS
    void addPaths(const QStringList &paths, bool playNow);
    void play();
    void pause();
    void playPause();
    void stop();
    void next();
    void prev();
    void seekTo(double sec);
    void seekBy(double sec) { seekTo(engine_->position() + sec); }
    void setVolume(double v);
    double volume() const { return engine_->volume(); }
    void setShuffle(bool on);
    bool shuffle() const { return shuffle_; }
    void setRepeat(Repeat r);
    Repeat repeat() const { return repeat_; }
    Engine *engine() const { return engine_; }
    QVariantMap mprisMetadata() const;
    bool hasCurrent() const;
    void raiseWindow();

signals:
    void metadataChanged();
    void optionsChanged();     // shuffle / repeat / volume
    void seeked(double sec);

protected:
    void closeEvent(QCloseEvent *) override;
    void changeEvent(QEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void showEvent(QShowEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    bool eventFilter(QObject *o, QEvent *e) override;
    void dragEnterEvent(QDragEnterEvent *) override;
    void dragMoveEvent(QDragMoveEvent *) override;
    void dropEvent(QDropEvent *) override;

private:
    QWidget *buildTitleBar();       // logo and menu, "Biblioteca | Listas", window buttons; moves the window
    QWidget *buildListPane();
    void placeWindowButtons();
    Q_INVOKABLE void openSettings();
    void applyAppearance();         // sizes that depend on the fonts chosen
    void updateExposed();           // nothing moves while the window can't be seen
    void nudgeLyrics(double seconds);
    void showLyricsCaption();
    QToolButton *buildLogoButton();   // Sonata's icon and name: the application menu
    void jumpToPlaying();
    QWidget *buildPlaylistPane();
    void setLibraryShown(bool on);
    void songMenu(Playlist *pl, const QList<int> &rows, const QPoint &global, bool inList);
    QWidget *buildNowPane();
    QWidget *buildTransport();

    Playlist *currentList() const;
    QVector<Playlist *> allLists() const;   // tabs and the library's views
    void setExtrasVisible(bool on);
    void fitCover();
    void updateModeRow();
    void elideLyricsCaption();
    void setLyricsCaption(const QString &text);
    void setTitleText(const QString &text);
    bool dropFiles(const QMimeData *m, int row);   // from the file manager: add, never move/play
    Playlist *addList(Playlist *pl, bool select);
    void closeList(int idx);
    void renameList(int idx);
    struct Entry {
        QPointer<Playlist> list;
        quint64 uid = 0;
        bool operator==(const Entry &o) const;
    };
    void playItem(Playlist *pl, quint64 uid, double start = 0, bool paused = false, bool fromQueue = false);
    void planNext();
    Entry nextTrack(bool manual);
    void enqueue(Playlist *pl, const QList<int> &rows, bool front);
    void dequeue(Playlist *pl, const QList<int> &rows);
    void queueChanged();
    void setSleep(int minutes);   // 0 off, -1 at the end of this song
    void cancelSleepFade();
    void addPlaybackMenu(QMenu &m);
    quint64 pickNext(Playlist *pl, quint64 from, bool manual);
    void onTrackStarted(quint64 token);
    void onFailed(quint64 token, const QString &path, const QString &msg);
    void showTrack(const Item *it);
    void showTags(const TrackInfo &t);
    void editTags(Playlist *pl, const QList<int> &rows);
    void editPlayingTags();
    void updatePlayButton();
    void updateVolumeIcon();
    void updateStatus();
    void showContextMenu(const QPoint &pos);
    void openFilesDialog(bool folder);
    void loadState();
    bool resumeFromLibrary(const QJsonObject &playing);
    void saveState();
    void scheduleSave();
    void reloadTheme();

    Engine *engine_;
    LyricsFetcher *fetcher_;
    Library *lib_;
    LibraryView *libView_;
    QStackedWidget *listStack_;
    QToolButton *modeLib_, *modeLists_, *logoBtn_ = nullptr;
    TitleBar *titleBar_ = nullptr;
    QHBoxLayout *titleRow_ = nullptr;
    WindowButtons *winButtons_ = nullptr;
    QWindow *watchedWindow_ = nullptr;
    TrackInfo lyricsTrack_;   // whose lyrics are on screen, with the ones in its tags

    // widgets
    QTabBar *tabs_ = nullptr;
    QTableView *table_ = nullptr;
    PlaylistFilter *proxy_ = nullptr;
    QLineEdit *search_;
    QLabel *status_;
    QSplitter *split_;
    CoverView *cover_ = nullptr;
    QLabel *title_, *artist_, *album_, *format_;
    QWidget *extras_;   // lyrics / EQ: mode row + pages
    QStackedWidget *pages_;
    QScrollArea *eqScroll_ = nullptr;
    QList<QWidget *> lyricsTools_;
    QToolButton *lyricsMore_ = nullptr;
    QString fullTitle_;
    QString lyricsCaption_;
    bool extrasWanted_ = true;   // lyrics/EQ button state; fitCover() shows them when they fit
    QByteArray splitV_, splitH_;   // splitter state stacked (half screen) and side by side
    QToolButton *lyricsTab_, *eqTab_, *specTab_;
    SpectrumView *spectrum_;
    LyricsView *lyrics_;
    QLabel *lyricsSource_;
    EqPanel *eq_;
    GlyphButton *playBtn_, *prevBtn_, *nextBtn_, *shuffleBtn_, *repeatBtn_, *volBtn_, *extrasBtn_;
    Bar *seek_, *vol_;
    QLabel *elapsed_, *total_;
    QWidget *nowPane_ = nullptr;
    QWidget *listPane_ = nullptr;

    // playlists & playback
    QVector<Playlist *> lists_;
    QPointer<Playlist> playingList_;
    quint64 playingUid_ = 0;
    QHash<quint64, QPair<QPointer<Playlist>, quint64>> tokens_;   // engine token → (list, uid)
    quint64 nextToken_ = 1;
    quint64 lastStartToken_ = 0;
    int failStreak_ = 0;
    bool shuffle_ = false;
    Repeat repeat_ = RepeatOff;
    QVector<quint64> history_;            // for "previous" in shuffle mode
    QSet<quint64> shufflePlayed_;
    QVector<Entry> queue_;        // "play next" / "add to queue", before the list goes on
    Entry returnTo_;              // where the list goes on once the queue is played
    QSet<quint64> queueTokens_;   // engine tokens of queued songs
    QTimer *sleepTimer_, *sleepFade_, *sleepTick_;
    qint64 sleepAt_ = 0;          // msecs since epoch; 0 = no timer
    bool stopAfterTrack_ = false;
    int fadeStep_ = 0;
    float fadeFrom_ = 1;
    GlyphButton *sideBtn_ = nullptr;
    GlyphButton *sleepBtn_;
    quint64 shufflePlanned_ = 0;
    qint64 lastRefresh_ = 0;   // msecs: tags re-checked when the window comes back
    double resumePos_ = -1;
    float preMute_ = 0.8f;
    QString artFile_;
    quint64 lyricsToken_ = 0;
    QTimer *saveTimer_;
    bool loading_ = false;
};
