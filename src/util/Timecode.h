#pragma once
#include <QString>
#include <QTime>

#include <gst/video/video.h>

#include "FrameRate.h"

// Timecode nagrania: poczatek = godzina (zegar komputera) pierwszej klatki, dalej liczy klatki pliku (record run: pauza
// nie robi przerwy w timecode). Dla 29,97 i 59,94 drop-frame, zeby timecode trzymal sie zegara.
namespace Timecode {
inline bool dropFrame(int fps) { return fps == 29970 || fps == 59940; }

// Timecode klatki numer `frame` nagrania, ktore zaczelo sie o `start`. Wynik zwalnia sie gst_video_time_code_free.
// allowDrop = false: zrodlo (LTC) liczy bez drop-frame, wiec nagranie tez.
inline GstVideoTimeCode* make(const QTime& start, int fps, qint64 frame, bool allowDrop = true) {
    const int nominal = FrameRate::nominal(fps);
    const bool drop = allowDrop && dropFrame(fps);
    int ff = qBound(0, int(start.msec() * FrameRate::value(fps) / 1000.0), nominal - 1);
    // drop-frame nie ma numerow 0 i 1 (dla 60: 0-3) na poczatku minut niepodzielnych przez 10
    if (drop && start.second() == 0 && start.minute() % 10 != 0 && ff < nominal / 15) ff = nominal / 15;
    GstVideoTimeCode* tc = gst_video_time_code_new(guint(FrameRate::num(fps)), guint(FrameRate::den(fps)), nullptr,
                                                   drop ? GST_VIDEO_TIME_CODE_FLAGS_DROP_FRAME : GST_VIDEO_TIME_CODE_FLAGS_NONE,
                                                   guint(start.hour()), guint(start.minute()), guint(start.second()), guint(ff), 0);
    if (frame > 0) gst_video_time_code_add_frames(tc, frame);
    return tc;
}

inline QString text(const GstVideoTimeCode* tc) {
    return QStringLiteral("%1:%2:%3%4%5")
        .arg(tc->hours, 2, 10, QLatin1Char('0'))
        .arg(tc->minutes, 2, 10, QLatin1Char('0'))
        .arg(tc->seconds, 2, 10, QLatin1Char('0'))
        .arg(tc->config.flags & GST_VIDEO_TIME_CODE_FLAGS_DROP_FRAME ? QLatin1Char(';') : QLatin1Char(':'))
        .arg(tc->frames, 2, 10, QLatin1Char('0'));
}

// Numer klatki nagrania dla polozenia w nanosekundach.
inline qint64 frameAt(qint64 ns, int fps) { return ns <= 0 ? 0 : qint64(double(ns) * FrameRate::value(fps) / 1e9 + 0.5); }

inline QString at(const QTime& start, int fps, qint64 ns, bool allowDrop = true) {
    GstVideoTimeCode* tc = make(start, fps, frameAt(ns, fps), allowDrop);
    const QString s = text(tc);
    gst_video_time_code_free(tc);
    return s;
}
}  // namespace Timecode
