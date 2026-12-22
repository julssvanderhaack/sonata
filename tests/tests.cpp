// cmake -DSONATA_TESTS=ON … && ctest. Everything happens in a temporary home.
#include "library.h"
#include "lyrics.h"
#include "settings.h"
#include "themes.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QSignalSpy>

Q_DECLARE_METATYPE(Lyrics)

static QJsonObject result(const char *title, const char *artist, double dur, const char *synced = "[00:01.00]hola")
{
    return {{"trackName", title}, {"artistName", artist}, {"duration", dur}, {"syncedLyrics", synced}, {"plainLyrics", "hola"}};
}

// one second of silence
static void writeWav(const QString &path)
{
    QDir().mkpath(QFileInfo(path).path());
    QByteArray d("RIFF");
    auto u32 = [&](quint32 v) { d.append(reinterpret_cast<const char *>(&v), 4); };
    auto u16 = [&](quint16 v) { d.append(reinterpret_cast<const char *>(&v), 2); };
    u32(36 + 16000);
    d += "WAVEfmt ";
    u32(16); u16(1); u16(1); u32(8000); u32(16000); u16(2); u16(16);
    d += "data";
    u32(16000);
    d += QByteArray(16000, 0);
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(d);
}

class Tests : public QObject {
    Q_OBJECT
    QTcpServer server_;
    QByteArray status_ = "404 Not Found", body_ = "{}";
    QList<QByteArray> asked_;

private slots:
    void initTestCase()
    {
        QVERIFY(server_.listen(QHostAddress::LocalHost));
        connect(&server_, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *s = server_.nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, this, [this, s] {
                const QByteArray req = s->readAll();
                asked_ << req.left(req.indexOf('\r'));
                s->write("HTTP/1.1 " + status_ + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                         + QByteArray::number(body_.size()) + "\r\n\r\n" + body_);
                s->disconnectFromHost();
            });
        });
        qputenv("SONATA_LRCLIB", "http://127.0.0.1:" + QByteArray::number(server_.serverPort()));
    }
    void init() { asked_.clear(); }

    void lrc()
    {
        const Lyrics l = parseLyrics("[ti:x]\n[offset:500]\n[00:10.50][00:20]uno\n[00:15.00]<00:15.00>dos <00:15.50>tres");
        QVERIFY(l.synced);
        QCOMPARE(l.lines.size(), 3);
        QCOMPARE(l.lines[0].t, 10.0);
        QCOMPARE(l.lines[1].text, "dos tres");
        QVERIFY(!parseLyrics("uno\ndos").synced);
    }

    void pickWithoutArtist()
    {
        TrackInfo t;
        t.title = "Yesterday";
        t.duration = 125;
        // same title and length by "The Beatles" and "Beatles": the same song
        QCOMPARE(pickLyrics({result("Yesterday", "The Beatles", 125), result("Yesterday", "Beatles", 126), result("Yesterday", "Otra", 180)}, t)
                     .value("artistName").toString(), "The Beatles");
        QVERIFY(pickLyrics({result("Yesterday", "Uno", 125), result("Yesterday", "Otro", 124)}, t).isEmpty());   // which of the two?
        QVERIFY(pickLyrics({result("Yesterday once more", "Uno", 125)}, t).isEmpty());
        QVERIFY(pickLyrics({result("Yesterday", "Uno", 135)}, t).isEmpty());
        // with an artist lrclib has already filtered: the closest one with timings
        t.artist = "The Beatles";
        QCOMPARE(pickLyrics({result("Yesterday", "The Beatles", 125, ""), result("Yesterday", "The Beatles", 129)}, t).value("duration").toDouble(), 129.0);
    }

    void embeddedStays_data()
    {
        QTest::addColumn<QByteArray>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<bool>("replaced");
        QTest::newRow("no results") << QByteArray("404 Not Found") << QByteArray("[]") << false;
        QTest::newRow("error") << QByteArray("400 Bad Request") << QByteArray("{}") << false;
        QTest::newRow("only plain") << QByteArray("200 OK") << QByteArray(R"({"plainLyrics":"otra"})") << false;
        QTest::newRow("synced") << QByteArray("200 OK") << QByteArray(R"({"syncedLyrics":"[00:01.00]otra"})") << true;
    }
    void embeddedStays()
    {
        QFETCH(QByteArray, status);
        QFETCH(QByteArray, body);
        QFETCH(bool, replaced);
        status_ = status;
        body_ = body;
        TrackInfo t;
        t.path = "/nada/x.mp3";
        t.title = QTest::currentDataTag();
        t.artist = "A";
        t.duration = 100;
        t.lyrics = "la mía";
        for (bool again : {false, true}) {   // the second time from the cache
            LyricsFetcher f;
            QVector<Lyrics> got;
            connect(&f, &LyricsFetcher::ready, this, [&](quint64, const Lyrics &l) { got << l; });
            f.request(t, 1);
            QTest::qWait(400);
            QVERIFY(!got.isEmpty());
            QCOMPARE(got.last().networkError, false);
            QCOMPARE(got.last().lines.first().text, replaced ? "otra" : "la mía");
            Q_UNUSED(again);
        }
    }

    void withoutArtistSearches()
    {
        status_ = "200 OK";
        body_ = QJsonDocument(QJsonArray{result("Sin artista", "Alguien", 100)}).toJson();
        TrackInfo t;
        t.path = "/nada/y.mp3";
        t.title = "Sin artista";
        t.duration = 100;
        LyricsFetcher f;
        Lyrics got;
        connect(&f, &LyricsFetcher::ready, this, [&](quint64, const Lyrics &l) { got = l; });
        f.request(t, 1);
        QTRY_VERIFY(got.synced);
        QCOMPARE(asked_.size(), 1);
        QVERIFY(asked_[0].startsWith("GET /api/search?"));   // /api/get answers 400 without an artist
    }

    void offsets()
    {
        TrackInfo a, b;
        a.title = "Una", a.artist = "X", a.duration = 100.2;
        b.path = "/m/sin-titulo.mp3";
        QCOMPARE(lyricsOffset(a), 0.0);
        setLyricsOffset(a, 1.5);
        setLyricsOffset(b, -0.5);
        QCOMPARE(lyricsOffset(a), 1.5);
        QCOMPARE(lyricsOffset(b), -0.5);
        setLyricsOffset(a, 0);
        QCOMPARE(lyricsOffset(a), 0.0);
        QCOMPARE(lyricsOffset(b), -0.5);
    }

    void libraryKeepsAwayDisk()
    {
        QTemporaryDir tmp;
        const QString disk = tmp.path() + "/disco", home = tmp.path() + "/casa";
        writeWav(disk + "/a/1.wav");
        writeWav(disk + "/a/2.wav");
        writeWav(home + "/3.wav");
        Library lib;
        auto scan = [&](bool byHand) {
            QSignalSpy done(&lib, &Library::scanned);
            lib.rescan(byHand);
            return done.wait(10000);
        };
        {
            QSignalSpy done(&lib, &Library::scanned);
            lib.setRoots({disk, home});
            QVERIFY(done.wait(10000));
        }
        QCOMPARE(lib.tracks().size(), 3);
        QVERIFY(QDir().rename(disk, disk + "-fuera"));   // unplugged
        QVERIFY(scan(false));
        QCOMPARE(lib.tracks().size(), 3);
        QVERIFY(scan(true));
        QCOMPARE(lib.tracks().size(), 3);
        QVERIFY(QDir().mkpath(disk));                    // an empty mount point
        QVERIFY(scan(false));
        QCOMPARE(lib.tracks().size(), 3);
        QVERIFY(QFile::remove(home + "/3.wav"));         // the folder that is there does notice
        writeWav(home + "/4.wav");
        QVERIFY(scan(false));
        QCOMPARE(lib.tracks().size(), 3);
        QVERIFY(lib.indexOf(home + "/3.wav") < 0 && lib.indexOf(home + "/4.wav") >= 0);
        QVERIFY(scan(true));                             // asked by hand: it really is empty
        QCOMPARE(lib.tracks().size(), 1);
    }

    void themes()
    {
        const auto all = builtinThemes();
        QCOMPARE(all.size(), 56);   // as many as Cid
        for (const Palette &p : all) {
            for (const QColor &c : {p.bg, p.surface, p.raised, p.border, p.fg, p.muted, p.accent, p.onAccent, p.red, p.green,
                                    p.warn, p.blue, p.cyan, p.yellow, p.brightCyan})
                QVERIFY2(c.isValid(), qPrintable(p.name));
            QVERIFY2(contrastRatio(p.fg, p.surface) >= 3, qPrintable(p.name));
        }
        QCOMPARE(findTheme("roadster")->accent, QColor("#d4b56e"));
        QCOMPARE(findTheme("CWP")->classic, QColor("#c0c0c0"));
        QVERIFY(!findTheme("no existe"));
    }

    void settings()
    {
        Settings &s = Settings::get();
        s.theme = "Nord";
        s.uiFontSize = 99;
        s.fontSize = 0;
        s.windowButtonsPosition = "left";
        QVERIFY(s.save());
        s = {};
        s.load();
        QCOMPARE(s.theme, "Nord");
        QCOMPARE(s.uiFontSize, 24);   // out of range: the nearest
        QCOMPARE(s.fontSize, 0);
        QCOMPARE(s.windowButtonsPosition, "left");
    }
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    for (const char *v : {"XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME"}) qputenv(v, (home.path() + '/' + v).toUtf8());
    QCoreApplication app(argc, argv);
    Tests t;
    return QTest::qExec(&t, argc, argv);
}

#include "tests.moc"
