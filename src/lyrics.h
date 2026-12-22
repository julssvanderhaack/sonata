// Lyrics: .lrc next to the file → embedded tag → disk cache → lrclib.net.
#pragma once
#include "meta.h"
#include <QObject>
#include <QVector>

class QNetworkAccessManager;

struct LyricLine {
    double t = 0;
    QString text;
};

struct Lyrics {
    QVector<LyricLine> lines;
    bool synced = false;
    bool instrumental = false;
    QString source;
    bool networkError = false;
    bool isEmpty() const { return lines.isEmpty() && !instrumental; }
};

Lyrics parseLyrics(const QString &text);   // LRC if it has timestamps, plain otherwise

class QJsonArray;
class QJsonObject;
// The best of lrclib's search results for this song, empty if none is surely
// it. Without an artist in the tags the title alone isn't enough: it must be
// the same title, last the same, and every such result be by one artist.
QJsonObject pickLyrics(const QJsonArray &results, const TrackInfo &t);

// Which song a cached lyric or a timing correction belongs to.
QString lyricsKey(const TrackInfo &t);

// The ± corrections of the synced lyrics, one per song (~/.local/share/sonata/lyrics-offsets.json)
double lyricsOffset(const TrackInfo &t);
void setLyricsOffset(const TrackInfo &t, double seconds);   // 0 forgets it

class LyricsFetcher : public QObject {
    Q_OBJECT
public:
    explicit LyricsFetcher(QObject *parent = nullptr);
    void request(const TrackInfo &t, quint64 token, bool skipCache = false);

signals:
    void searching(quint64 token);
    void ready(quint64 token, const Lyrics &lyrics);

private:
    // `shown`: the file's own lyrics are already on screen; only a synced copy replaces them
    void fetchOnline(const TrackInfo &t, quint64 token, const QString &cacheFile, bool shown, int attempt = 0);
    void search(const TrackInfo &t, quint64 token, const QString &cacheFile, bool shown, int attempt = 0);
    void finish(quint64 token, const QString &cacheFile, bool shown, const QString &synced, const QString &plain, bool instrumental);
    QNetworkAccessManager *net_;
};
