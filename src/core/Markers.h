#pragma once
#include <QList>
#include <QString>
#include <QTime>

// Markery nagrania i ich eksport do programow montazowych.
struct Marker {
    qint64 ns = 0;          // polozenie na osi nagrania (pliki zaczynaja sie od zera, bez pauz)
    QString name;
};

namespace Markers {
// DaVinci Resolve: Timeline -> Import -> Timeline Markers from EDL.
QString resolveEdl(const QString& title, const QList<Marker>& markers, const QTime& start, int fps, bool allowDrop = true);
// Premiere Pro (i inne programy czytajace Final Cut Pro 7 XML): sekwencja o dlugosci nagrania z markerami.
QString premiereXml(const QString& title, const QList<Marker>& markers, const QTime& start, int fps, qint64 durationNs, int width, int height,
                   bool allowDrop = true);
}  // namespace Markers
