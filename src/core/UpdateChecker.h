#pragma once
#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QTimer>

class ChannelManager;
class QNetworkAccessManager;

// Informacja o nowej wersji bez przeszkadzania: lista wydan z GitHuba jest pobierana w tle, najwyzej raz na dobe i nigdy
// podczas nagrywania ani tuz przed startem z harmonogramu. Okno pokazuje tylko kropke na przycisku menu. Program niczego nie
// pobiera ani nie instaluje. Brak sieci nie jest zglaszany.
class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(ChannelManager* mgr);
    ~UpdateChecker() override;
    static UpdateChecker* instance();       // nullptr przed utworzeniem w main()

    // Tryb: "stable" (domyslnie), "all" (takze wydania testowe), "off".
    static QString mode();
    static void setMode(const QString& mode);       // zmiana trybu kasuje poprzedni wynik

    // feed: adres listy wydan; puste = GitHub. Podany (--update-feed) sprawdza od razu, bez dobowego odstepu.
    void start(const QString& feed = {});
    void settingsChanged();
    QString available() const;              // "4.2", gdy jest wersja nowsza od dzialajacej; inaczej puste
    bool notify() const;                    // czy pokazac kropke (jest nowsza i nie zostala pominieta)
    void skip();                            // bez kropki az do nastepnego wydania
    void openPage() const;                  // strona wydania w przegladarce

    // Najnowsza wersja z odpowiedzi API; puste = brak albo niezrozumiala odpowiedz.
    static QString newest(const QByteArray& json, bool testReleases);
    static bool newer(const QString& version, const QString& than);
    static QString selfTest(int* failed);

signals:
    void changed();

private:
    void tick();
    bool quietMoment() const;
    void check();

    ChannelManager* m_mgr;
    QNetworkAccessManager* m_net = nullptr;
    QTimer m_timer;
    QString m_feed;
    QDateTime m_lastTry;
    bool m_forced = false, m_busy = false;
};
