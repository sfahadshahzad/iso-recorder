#pragma once
#include <QElapsedTimer>
#include <QString>
#include <QTime>

#include <atomic>
#include <mutex>

typedef struct _GstElement GstElement;
typedef struct _GstAppSink GstAppSink;
typedef struct LTCDecoder LTCDecoder;

// Odczyt LTC (timecode liniowy) z wejscia dzwieku. Jeden czytnik na caly program, bo timecode jest jeden dla
// wszystkich kanalow. Wlasny maly pipeline (wasapi2src -> appsink) na zegarze systemowym, dekoduje libltc.
class LtcReader {
public:
    struct Reading {
        int hours = 0, minutes = 0, seconds = 0, frames = 0;
        bool drop = false;
        int fps = 0;                 // nominalny: 24, 25 albo 30 (z dlugosci ramki)
        quint64 clockNs = 0;         // chwila poczatku ramki na zegarze systemowym GStreamera
    };
    enum class State { Off, NoSignal, Ok, Error };

    static LtcReader& instance();
    ~LtcReader();

    // device = id urzadzenia WASAPI (puste = wylaczony), loopback = dzwiek wyjscia, channel: 0 lewy, 1 prawy.
    void start(const QString& device, bool loopback, int channel);
    void stop();
    // Stan i ostatnia odczytana ramka; po bledzie urzadzenia co 5 s probuje otworzyc je ponownie.
    State poll(Reading* last = nullptr);
    quint64 frameCount() const { return m_count.load(); }
    // Czy nagrania biora timecode z LTC (ustawienie programu).
    void setRecordSource(bool on) { m_record = on; }
    bool recordSource() const { return m_record; }
    // Ostatnia ramka z tego wejscia, takze po zaniku sygnalu (stale = true). false = nic jeszcze nie przyszlo.
    bool lastReading(Reading* r, bool* stale);
    // Godzina pierwszej klatki nagrania zaczetego w chwili clockNs, liczona od ramki r. Milisekundy sa dobrane tak,
    // zeby Timecode::make dla klatkazu kanalu (kod FrameRate) dalo wlasciwy numer klatki.
    static QTime startTime(const Reading& r, quint64 clockNs, int channelFps);
    static QString text(const Reading& r);
    // Samokontrola dekodera bez urzadzenia: koder libltc -> feed(); failed = liczba bledow.
    static QString selfTest(int* failed);

private:
    void open();
    void close();
    void reset();
    // Probki przeplatane stereo S16; clockNs = chwila pierwszej probki.
    void feed(const short* stereo, int samples, quint64 clockNs);
    static int onSample(GstAppSink* sink, void* user);

    QString m_device;
    bool m_loopback = false;
    int m_channel = 0;
    GstElement* m_pipeline = nullptr;
    LTCDecoder* m_decoder = nullptr;
    long long m_position = 0;        // liczba probek podanych dekoderowi
    bool m_failed = false;
    QElapsedTimer m_failedSince;

    bool m_record = false;
    std::mutex m_mutex;              // m_last, m_lastSeen, m_haveLast
    bool m_haveLast = false;
    Reading m_last;
    QElapsedTimer m_lastSeen;
    std::atomic<quint64> m_count{0};
};
