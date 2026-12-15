#pragma once
#include <QList>
#include <QString>
#include <QStringList>

typedef struct _GstStructure GstStructure;

// Urzadzenia wejsciowe widziane przez GStreamera: ekrany (d3d11screencapturesrc), kamery (mfvideosrc)
// i urzadzenia dzwiekowe WASAPI (wejscia oraz wyjscia w trybie loopback = "dzwiek systemowy").
namespace Devices {
struct Info {
    QString name;
    QString id;         // kamera: device-path; dzwiek: device id; ekran: numer (monitor-index) jako tekst
    QString detail;     // ekran: rozdzielczosc
    QStringList modes;  // kamera: dostepne rozmiary obrazu "WxH", od najwiekszego
};
struct All {
    QList<Info> screens, cameras, audioInputs, audioLoopbacks, audioOutputs;
};
// Wynik jest pamietany; refresh = true wymusza ponowne przeszukanie (trwa do kilkuset ms).
const All& list(bool refresh = false);
// Okna programow nadajace sie do przechwytywania (widoczne, z tytulem). id = uchwyt okna jako liczba.
QList<Info> windows();
// Uchwyt okna o danym tytule (dokladnie, a gdy takiego nie ma - zawierajacego ten tekst); 0 = nie znaleziono.
quint64 findWindow(const QString& title);
// Zrodla NDI widoczne w sieci (name = id = "KOMPUTER (nazwa)"). Pierwsze wywolanie uruchamia wyszukiwanie w tle;
// zrodla pojawiaja sie po kilku sekundach, wiec liste trzeba odpytywac ponownie.
QList<Info> ndiSources();
// Wejscie karty Blackmagic DeckLink. Staly identyfikator (persistent-id) wskazuje wejscie niezaleznie od kolejnosci;
// gdy sterownik go nie podaje (-1), zostaje numer urzadzenia (device-number).
struct DeckInput {
    QString name;                   // np. "DeckLink Duo (2) (Video Capture)"
    qint64 persistentId = -1;
    int number = 0;
};
// Opis wejscia z wlasciwosci GstDevice (typy pol jak we wtyczce decklink: device-number guint, persistent-id gint64).
DeckInput deckInput(const QString& name, const GstStructure* properties);
// Wejscia posortowane po nazwie. Pusta lista = brak kart albo sterownika Desktop Video.
// Zmienna ISOREC_FAKE_DECKLINK=N udaje karte z N wejsciami (test interfejsu bez sprzetu).
QList<DeckInput> decklinks();
// Pozycja zapamietanego wejscia na liscie albo -1. Kolejno: po persistent-id, po nazwie; bez obu - numer urzadzenia
// (lista z wersji 3.x ma tylko nazwe i numer, ktory zawsze byl zerem, dlatego nazwa ma pierwszenstwo przed numerem).
int findDeck(const QList<DeckInput>& inputs, qint64 persistentId, const QString& name, int number);
// Wlasciwosc dla decklinkvideosrc i decklinkaudiosrc: "persistent-id=X" albo "device-number=N".
QString deckSelector(const QList<DeckInput>& inputs, qint64 persistentId, const QString& name, int number);
// Pola wejscia DeckLink wybierane w interfejsie (nazwy wartosci wlasciwosci wtyczki decklink; pierwsza = auto).
QStringList deckModes();             // tryb obrazu: "auto", "ntsc", "720p50", "1080p25", ...
QStringList deckConnections();       // zlacze obrazu: "auto", "sdi", "hdmi", ...
QStringList deckVideoFormats();      // format pikseli: "auto", "8bit-yuv", "10bit-yuv", ...
QStringList deckAudioChannels();     // liczba kanalow dzwieku: "2", "8", "16", "max"
QStringList deckAudioConnections();  // zlacze dzwieku: "auto", "embedded", ...
// Wartosc pola z listy; nieznana (np. z recznie edytowanej listy kanalow) wraca do pierwszej pozycji listy.
QString deckField(const QStringList& values, const QString& value);
// Sprawdzenie odczytu i wyboru wejsc bez karty; failed = liczba bledow.
QString decklinkSelfTest(int* failed);
}
