#include "LtcReader.h"

#include <QList>

#include <cmath>
#include <vector>

#include <gst/app/gstappsink.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <ltc.h>

#include "util/FrameRate.h"
#include "util/Timecode.h"

namespace {
constexpr int Rate = 48000;
constexpr qint64 SignalTimeoutMs = 500;     // bez nowej ramki dluzej = brak sygnalu
constexpr qint64 RetryMs = 5000;
}

LtcReader& LtcReader::instance() {
    static LtcReader reader;
    return reader;
}

// Przy zamykaniu programu GStreamer jest juz zwijany - stop() wola sie wczesniej (MainWindow), tu tylko zabezpieczenie.
LtcReader::~LtcReader() {
    if (m_pipeline) close();
}

void LtcReader::start(const QString& device, bool loopback, int channel) {
    if (device == m_device && loopback == m_loopback && channel == m_channel && (m_pipeline || m_failed)) return;
    close();
    m_haveLast = false;         // inne wejscie - stary odczyt juz nie obowiazuje
    m_device = device;
    m_loopback = loopback;
    m_channel = channel == 1 ? 1 : 0;
    if (!m_device.isEmpty()) open();
}

void LtcReader::stop() {
    close();
    m_haveLast = false;
    m_device.clear();
}

void LtcReader::reset() {
    if (m_decoder) ltc_decoder_free(m_decoder);
    m_decoder = ltc_decoder_create(Rate / 25, 32);
    m_position = 0;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_lastSeen.invalidate();
    m_count = 0;
}

void LtcReader::open() {
    reset();
    m_failed = false;
    GError* err = nullptr;
    m_pipeline = gst_parse_launch("wasapi2src name=src ! audioconvert ! audioresample "
                                  "! audio/x-raw,format=S16LE,rate=48000,channels=2 ! appsink name=sink sync=false",
                                  &err);
    if (err) g_clear_error(&err);
    GstElement* src = m_pipeline ? gst_bin_get_by_name(GST_BIN(m_pipeline), "src") : nullptr;
    GstElement* sink = m_pipeline ? gst_bin_get_by_name(GST_BIN(m_pipeline), "sink") : nullptr;
    bool ok = src && sink;
    if (ok) {
        g_object_set(src, "device", m_device.toUtf8().constData(), "loopback", gboolean(m_loopback), nullptr);
        GstAppSinkCallbacks callbacks{};
        callbacks.new_sample = [](GstAppSink* s, gpointer user) { return GstFlowReturn(onSample(s, user)); };
        gst_app_sink_set_callbacks(GST_APP_SINK(sink), &callbacks, this, nullptr);
        GstClock* clock = gst_system_clock_obtain();        // ten sam zegar co pipeline'y kanalow
        gst_pipeline_use_clock(GST_PIPELINE(m_pipeline), clock);
        gst_object_unref(clock);
        ok = gst_element_set_state(m_pipeline, GST_STATE_PLAYING) != GST_STATE_CHANGE_FAILURE;
    }
    if (src) gst_object_unref(src);
    if (sink) gst_object_unref(sink);
    if (!ok) {
        close();
        m_failed = true;
        m_failedSince.start();
    }
}

void LtcReader::close() {
    if (m_pipeline) {
        gst_element_set_state(m_pipeline, GST_STATE_NULL);  // konczy watek dzwieku przed zwolnieniem dekodera
        gst_object_unref(m_pipeline);
        m_pipeline = nullptr;
    }
    if (m_decoder) {
        ltc_decoder_free(m_decoder);
        m_decoder = nullptr;
    }
    m_failed = false;
}

LtcReader::State LtcReader::poll(Reading* last) {
    if (m_device.isEmpty()) return State::Off;
    if (m_pipeline) {
        GstBus* bus = gst_element_get_bus(m_pipeline);
        GstMessage* msg = gst_bus_pop_filtered(bus, GstMessageType(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));
        gst_object_unref(bus);
        if (msg) {
            gst_message_unref(msg);
            close();
            m_failed = true;
            m_failedSince.start();
        }
    }
    if (m_failed) {
        if (m_failedSince.elapsed() < RetryMs) return State::Error;
        open();
        if (m_failed) return State::Error;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_lastSeen.isValid() || m_lastSeen.elapsed() > SignalTimeoutMs) return State::NoSignal;
    if (last) *last = m_last;
    return State::Ok;
}

int LtcReader::onSample(GstAppSink* sink, void* user) {
    auto* self = static_cast<LtcReader*>(user);
    GstSample* sample = gst_app_sink_pull_sample(sink);
    if (!sample) return GST_FLOW_OK;
    GstBuffer* buf = gst_sample_get_buffer(sample);
    const GstSegment* seg = gst_sample_get_segment(sample);
    GstMapInfo map;
    if (buf && gst_buffer_map(buf, &map, GST_MAP_READ)) {
        quint64 clockNs = 0;
        if (seg && GST_BUFFER_PTS_IS_VALID(buf)) {
            const GstClockTime running = gst_segment_to_running_time(seg, GST_FORMAT_TIME, GST_BUFFER_PTS(buf));
            if (GST_CLOCK_TIME_IS_VALID(running))
                clockNs = gst_element_get_base_time(GST_ELEMENT(sink)) + running;
        }
        self->feed(reinterpret_cast<const short*>(map.data), int(map.size / (2 * sizeof(short))), clockNs);
        gst_buffer_unmap(buf, &map);
    }
    gst_sample_unref(sample);
    return GST_FLOW_OK;
}

void LtcReader::feed(const short* stereo, int samples, quint64 clockNs) {
    if (samples <= 0 || !m_decoder) return;
    std::vector<short> mono(static_cast<size_t>(samples));
    for (int i = 0; i < samples; ++i) mono[size_t(i)] = stereo[2 * i + m_channel];
    ltc_decoder_write_s16(m_decoder, mono.data(), mono.size(), m_position);
    LTCFrameExt frame;
    while (ltc_decoder_read(m_decoder, &frame)) {
        const LTCFrame& f = frame.ltc;
        Reading r;
        r.hours = f.hours_units + 10 * f.hours_tens;
        r.minutes = f.mins_units + 10 * f.mins_tens;
        r.seconds = f.secs_units + 10 * f.secs_tens;
        r.frames = f.frame_units + 10 * f.frame_tens;
        r.drop = f.dfbit;
        const long long length = frame.off_end - frame.off_start + 1;
        const double rate = length > 0 ? double(Rate) / double(length) : 0.0;
        r.fps = rate < 24.5 ? 24 : rate < 27.5 ? 25 : 30;
        if (frame.reverse || r.hours > 23 || r.minutes > 59 || r.seconds > 59 || r.frames >= 30) continue;
        const long long offset = frame.off_start - m_position;       // ujemny, gdy ramka zaczela sie w poprzednim buforze
        r.clockNs = clockNs ? quint64(qint64(clockNs) + offset * 1'000'000'000LL / Rate) : 0;
        std::lock_guard<std::mutex> lock(m_mutex);
        m_last = r;
        m_lastSeen.start();
        if (r.clockNs) m_haveLast = true;
        ++m_count;
    }
    m_position += samples;
}

bool LtcReader::lastReading(Reading* r, bool* stale) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_haveLast) return false;
    *r = m_last;
    *stale = !m_lastSeen.isValid() || m_lastSeen.elapsed() > SignalTimeoutMs;
    return true;
}

QTime LtcReader::startTime(const Reading& r, quint64 clockNs, int channelFps) {
    const bool drop = r.drop && r.fps == 30;
    const double rate = drop ? 30000.0 / 1001.0 : r.fps;
    GstVideoTimeCode* tc = gst_video_time_code_new(drop ? 30000 : guint(r.fps), drop ? 1001 : 1, nullptr,
                                                   drop ? GST_VIDEO_TIME_CODE_FLAGS_DROP_FRAME : GST_VIDEO_TIME_CODE_FLAGS_NONE,
                                                   guint(r.hours), guint(r.minutes), guint(r.seconds), guint(r.frames), 0);
    // ile ramek LTC (z ulamkiem) minelo od poczatku ramki r do startu nagrania
    const double position = double(qint64(clockNs) - qint64(r.clockNs)) * 1e-9 * rate;
    const double whole = std::floor(position);
    gst_video_time_code_add_frames(tc, qint64(whole));
    const int nominal = FrameRate::nominal(channelFps);
    int frame = qRound((double(tc->frames) + position - whole) * nominal / r.fps);   // najblizsza klatka kanalu
    if (frame >= nominal) {                                                          // wypadla nastepna sekunda
        gst_video_time_code_add_frames(tc, qint64(r.fps) - qint64(tc->frames));
        frame = int(tc->frames) * nominal / r.fps;
    }
    const int ms = int(std::ceil(frame * 1000.0 / FrameRate::value(channelFps) - 1e-6));
    const QTime time(int(tc->hours), int(tc->minutes), int(tc->seconds), qBound(0, ms, 999));
    gst_video_time_code_free(tc);
    return time;
}

QString LtcReader::text(const Reading& r) {
    return QStringLiteral("%1:%2:%3%4%5")
        .arg(r.hours, 2, 10, QLatin1Char('0'))
        .arg(r.minutes, 2, 10, QLatin1Char('0'))
        .arg(r.seconds, 2, 10, QLatin1Char('0'))
        .arg(r.drop ? QLatin1Char(';') : QLatin1Char(':'))
        .arg(r.frames, 2, 10, QLatin1Char('0'));
}

// Samokontrola bez urzadzenia: sygnal LTC (biphase mark, 80 bitow na ramke) liczony tutaj. Kodera z libltc nie mozna
// uzyc: w paczce GStreamera dla MSVC zapisuje on slowo synchronizacji z zamienionymi bajtami i nic go nie odczyta.
QString LtcReader::selfTest(int* failed) {
    QString report;
    int bad = 0;
    for (int fps : {24, 25, 30}) {
        for (int channel : {0, 1}) {
            LtcReader reader;
            reader.m_channel = channel;
            reader.reset();
            const int perBit = Rate / (fps * 80), half = perBit / 2;
            std::vector<short> stereo;
            short level = -16000;
            for (int n = 0; n < 100; ++n) {                     // od 10:00:00:00
                bool bits[80] = {};
                auto put = [&bits](int pos, int width, int value) {
                    for (int i = 0; i < width; ++i) bits[pos + i] = (value >> i) & 1;
                };
                put(0, 4, n % fps % 10);
                put(8, 2, n % fps / 10);
                put(16, 4, n / fps % 10);
                put(24, 3, n / fps / 10);
                put(56, 2, 1);                                  // dziesiatki godzin
                for (int i = 66; i < 78; ++i) bits[i] = true;   // slowo synchronizacji 0011 1111 1111 1101
                bits[79] = true;
                for (bool bit : bits) {
                    level = short(-level);                      // zbocze na poczatku kazdego bitu
                    for (int i = 0; i < perBit; ++i) {
                        if (bit && i == half) level = short(-level);   // zbocze w polowie = jedynka
                        stereo.push_back(channel == 0 ? level : short(0));
                        stereo.push_back(channel == 1 ? level : short(0));
                    }
                }
            }
            for (size_t at = 0; at < stereo.size(); at += 960)  // porcje po 10 ms, jak z karty
                reader.feed(stereo.data() + at, int(qMin<size_t>(960, stereo.size() - at) / 2), 1'000'000'000ULL);
            const Reading r = reader.m_last;
            const quint64 count = reader.frameCount();
            // dekoder moze zgubic pierwsza i ostatnia ramke (brak zbocza zamykajacego)
            const bool ok = count >= 98 && r.hours == 10 && r.fps == fps && r.seconds * fps + r.frames >= 98;
            if (!ok) ++bad;
            report += QStringLiteral("%1 %2 fps, channel %3: %4 frames, last %5\n")
                          .arg(ok ? "OK " : "BAD").arg(fps).arg(channel).arg(count).arg(text(r));
            ltc_decoder_free(reader.m_decoder);
            reader.m_decoder = nullptr;
        }
    }
    // przeliczenie odczytu na poczatek nagrania (klatkaz kanalu, przesuniecie w czasie, drop-frame)
    struct Start { int fps; bool drop; int s, f; int ms; int channelFps; const char* expected; };
    for (const Start& c : {Start{25, false, 0, 10, 2000, 25, "10:00:02:10"}, Start{25, false, 0, 10, 0, 50, "10:00:00:20"},
                           Start{30, false, 0, 12, 0, 25, "10:00:00:10"}, Start{25, false, 0, 24, 19, 25, "10:00:00:24"},
                           Start{25, false, 0, 24, 39, 25, "10:00:01:00"}, Start{25, false, 0, 10, -1000, 25, "09:59:59:10"},
                           Start{30, true, 59, 29, 34, 29970, "10:01:00;02"}, Start{30, false, 59, 29, 0, 29970, "10:00:59:29"}}) {
        Reading r;
        r.hours = 10;
        r.seconds = c.s;
        r.frames = c.f;
        r.drop = c.drop;
        r.fps = c.fps;
        r.clockNs = 5'000'000'000ULL;
        const QTime time = startTime(r, quint64(qint64(r.clockNs) + c.ms * 1'000'000LL), c.channelFps);
        const bool allowDrop = c.drop || c.fps != 30 || c.channelFps != 29970;
        const QString got = Timecode::at(time, c.channelFps, 0, allowDrop);
        const bool ok = got == QLatin1String(c.expected);
        if (!ok) ++bad;
        report += QStringLiteral("%1 LTC %2 fps + %3 ms -> channel %4: %5 (expected %6)\n")
                      .arg(ok ? "OK " : "BAD").arg(c.fps).arg(c.ms).arg(FrameRate::label(c.channelFps), got, c.expected);
    }
    // kazdy numer klatki kazdego klatkazu kanalu musi przetrwac zapis w milisekundach
    int lost = 0;
    for (int code : FrameRate::kChoices)
        for (int frame = 0; frame < FrameRate::nominal(code); ++frame) {
            const int ms = int(std::ceil(frame * 1000.0 / FrameRate::value(code) - 1e-6));
            GstVideoTimeCode* tc = Timecode::make(QTime(10, 0, 5, ms), code, 0);
            if (int(tc->frames) != frame) ++lost;
            gst_video_time_code_free(tc);
        }
    if (lost) ++bad;
    report += QStringLiteral("%1 frame numbers kept for every channel rate (%2 lost)\n").arg(lost ? "BAD" : "OK ").arg(lost);
    if (failed) *failed = bad;
    return report;
}
