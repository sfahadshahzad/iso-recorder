#include "Markers.h"

#include <QTime>

#include "util/Timecode.h"

QString Markers::resolveEdl(const QString& title, const QList<Marker>& markers, const QTime& start, int fps, bool allowDrop) {
    QString out = QStringLiteral("TITLE: %1\r\nFCM: %2\r\n\r\n")
                      .arg(title, allowDrop && Timecode::dropFrame(fps) ? QStringLiteral("DROP FRAME") : QStringLiteral("NON-DROP FRAME"));
    const qint64 frameNs = qint64(1e9 / FrameRate::value(fps));
    int n = 0;
    for (const Marker& m : markers) {
        const QString in = Timecode::at(start, fps, m.ns, allowDrop), next = Timecode::at(start, fps, m.ns + frameNs, allowDrop);
        QString name = m.name;
        name.replace(QLatin1Char('|'), QLatin1Char('/')).replace(QLatin1Char('\n'), QLatin1Char(' ')).replace(QLatin1Char('\r'), QLatin1Char(' '));
        out += QStringLiteral("%1  001      V     C        %2 %3 %2 %3  \r\n |C:ResolveColorBlue |M:%4 |D:1\r\n\r\n")
                   .arg(++n, 3, 10, QLatin1Char('0'))
                   .arg(in, next, name);
    }
    return out;
}

QString Markers::premiereXml(const QString& title, const QList<Marker>& markers, const QTime& start, int fps, qint64 durationNs,
                             int width, int height, bool allowDrop) {
    const QString rate = QStringLiteral("<rate><timebase>%1</timebase><ntsc>%2</ntsc></rate>")
                             .arg(FrameRate::nominal(fps))
                             .arg(FrameRate::fractional(fps) ? QStringLiteral("TRUE") : QStringLiteral("FALSE"));
    GstVideoTimeCode* tc = Timecode::make(start, fps, 0, allowDrop);
    const QString startText = Timecode::text(tc);
    const qint64 startFrame = qint64(gst_video_time_code_frames_since_daily_jam(tc));
    gst_video_time_code_free(tc);
    QString out = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE xmeml>\n<xmeml version=\"4\">\n<sequence>\n"
                                 "<name>%1</name>\n<duration>%2</duration>\n%3\n"
                                 "<timecode>%3<string>%4</string><frame>%5</frame><displayformat>%6</displayformat></timecode>\n")
                      .arg(title.toHtmlEscaped())
                      .arg(Timecode::frameAt(durationNs, fps))
                      .arg(rate, startText)
                      .arg(startFrame)
                      .arg(allowDrop && Timecode::dropFrame(fps) ? QStringLiteral("DF") : QStringLiteral("NDF"));
    out += QStringLiteral("<media><video><format><samplecharacteristics>%1<width>%2</width><height>%3</height>"
                          "</samplecharacteristics></format><track/></video></media>\n")
               .arg(rate).arg(width).arg(height);
    for (const Marker& m : markers)
        out += QStringLiteral("<marker><name>%1</name><comment></comment><in>%2</in><out>-1</out></marker>\n")
                   .arg(m.name.toHtmlEscaped())
                   .arg(Timecode::frameAt(m.ns, fps));
    return out + QStringLiteral("</sequence>\n</xmeml>\n");
}
