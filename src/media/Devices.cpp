#include "Devices.h"

#include <gst/gst.h>
#include <QCollator>
#include <windows.h>
#include <dwmapi.h>

#include <algorithm>

namespace {
QString str(const GstStructure* s, const char* field) {
    const gchar* v = s ? gst_structure_get_string(s, field) : nullptr;
    return v ? QString::fromUtf8(v) : QString();
}

// Czy enumeracja wlasciwosci elementu wtyczki zna wszystkie nazwy z listy (te same nazwy co w gst-inspect-1.0).
bool enumHas(GstElement* e, const char* property, const QStringList& values) {
    GParamSpec* ps = g_object_class_find_property(G_OBJECT_GET_CLASS(e), property);
    if (!G_IS_PARAM_SPEC_ENUM(ps)) return false;
    GEnumClass* ec = G_PARAM_SPEC_ENUM(ps)->enum_class;
    for (const QString& v : values)
        if (!g_enum_get_value_by_nick(ec, v.toLatin1().constData())) return false;
    return true;
}

Devices::All scan() {
    Devices::All out;
    GstDeviceMonitor* mon = gst_device_monitor_new();
    gst_device_monitor_add_filter(mon, "Source/Monitor", nullptr);
    gst_device_monitor_add_filter(mon, "Video/Source", nullptr);
    gst_device_monitor_add_filter(mon, "Source/Video", nullptr);
    gst_device_monitor_add_filter(mon, "Audio/Source", nullptr);
    gst_device_monitor_add_filter(mon, "Audio/Sink", nullptr);
    GList* devices = gst_device_monitor_get_devices(mon);
    for (GList* l = devices; l; l = l->next) {
        GstDevice* d = GST_DEVICE(l->data);
        gchar* nameC = gst_device_get_display_name(d);
        gchar* klassC = gst_device_get_device_class(d);
        const QString name = QString::fromUtf8(nameC), klass = QString::fromUtf8(klassC);
        g_free(nameC);
        g_free(klassC);
        GstStructure* p = gst_device_get_properties(d);
        if (klass.contains(QLatin1String("Monitor"))) {
            // tylko dostawca d3d11; kolejnosc na liscie = monitor-index
            if (str(p, "device.api") == QLatin1String("d3d11")) {
                int l0 = 0, t0 = 0, r0 = 0, b0 = 0;
                gst_structure_get_int(p, "display.coordinates.left", &l0);
                gst_structure_get_int(p, "display.coordinates.top", &t0);
                gst_structure_get_int(p, "display.coordinates.right", &r0);
                gst_structure_get_int(p, "display.coordinates.bottom", &b0);
                out.screens.append({name, QString::number(out.screens.size()), QStringLiteral("%1×%2").arg(r0 - l0).arg(b0 - t0)});
            }
        } else if (klass.contains(QLatin1String("Video"))) {
            // kamery wystepuja podwojnie (Kernel Streaming i Media Foundation) - bierzemy te z Media Foundation
            const QString path = str(p, "device.path");
            if (!path.isEmpty()) {
                // rozmiary obrazu, ktore kamera podaje (surowy obraz albo MJPEG)
                // Tryb = rozmiar + klatkaz ("1920x1080@30/1"); klatkaz bywa podany jako ulamek, lista albo zakres (wtedy gorna granica).
                struct Mode { int w, h, num, den; };
                QList<Mode> found;
                auto add = [&found](int w, int h, int num, int den) {
                    for (const Mode& m : found)
                        if (m.w == w && m.h == h && m.num == num && m.den == den) return;
                    found.append({w, h, num, den});
                };
                if (GstCaps* caps = gst_device_get_caps(d)) {
                    for (guint i = 0; i < gst_caps_get_size(caps); ++i) {
                        const GstStructure* st = gst_caps_get_structure(caps, i);
                        int w = 0, h = 0;
                        if (!gst_structure_get_int(st, "width", &w) || !gst_structure_get_int(st, "height", &h) || w <= 0 || h <= 0) continue;
                        const GValue* fr = gst_structure_get_value(st, "framerate");
                        const int before = int(found.size());
                        auto one = [&](const GValue* v) {
                            if (v && GST_VALUE_HOLDS_FRACTION(v) && gst_value_get_fraction_numerator(v) > 0 && gst_value_get_fraction_denominator(v) > 0)
                                add(w, h, gst_value_get_fraction_numerator(v), gst_value_get_fraction_denominator(v));
                        };
                        if (fr && GST_VALUE_HOLDS_LIST(fr)) {
                            for (guint k = 0; k < gst_value_list_get_size(fr); ++k) one(gst_value_list_get_value(fr, k));
                        } else if (fr && GST_VALUE_HOLDS_FRACTION_RANGE(fr)) {
                            one(gst_value_get_fraction_range_max(fr));
                        } else {
                            one(fr);
                        }
                        if (int(found.size()) == before && !fr) add(w, h, 0, 1);      // sterownik nie podaje klatkazu
                    }
                    gst_caps_unref(caps);
                }
                std::sort(found.begin(), found.end(), [](const Mode& a, const Mode& b) {
                    if (a.w * a.h != b.w * b.h) return a.w * a.h > b.w * b.h;
                    return qint64(a.num) * b.den > qint64(b.num) * a.den;
                });
                QStringList modes;
                for (const Mode& m : found)
                    modes << (m.num > 0 ? QStringLiteral("%1x%2@%3/%4").arg(m.w).arg(m.h).arg(m.num).arg(m.den) : QStringLiteral("%1x%2").arg(m.w).arg(m.h));
                out.cameras.append({name, path, {}, modes});
            }
        } else if (klass == QLatin1String("Audio/Sink")) {
            // wyjscia dzwieku (odsluch); urzadzenie domyslne ma w ustawieniach wlasna pozycje
            gboolean def = FALSE;
            gst_structure_get_boolean(p, "device.default", &def);
            const QString id = str(p, "device.id");
            if (!def && !id.isEmpty()) out.audioOutputs.append({name, id, {}, {}});
        } else if (klass.contains(QLatin1String("Audio")) && p && gst_structure_has_field(p, "wasapi2.device.loopback")) {
            gboolean loopback = FALSE, def = FALSE;
            gst_structure_get_boolean(p, "wasapi2.device.loopback", &loopback);
            gst_structure_get_boolean(p, "device.default", &def);
            if (!def) (loopback ? out.audioLoopbacks : out.audioInputs).append({name, str(p, "device.id"), {}});   // domyslne maja wlasna pozycje
        }
        if (p) gst_structure_free(p);
    }
    g_list_free_full(devices, gst_object_unref);
    gst_object_unref(mon);
    return out;
}
}  // namespace

QList<Devices::Info> Devices::windows() {
    QList<Info> out;
    EnumWindows([](HWND hwnd, LPARAM param) -> BOOL {
        auto* list = reinterpret_cast<QList<Info>*>(param);
        if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
        if (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
        BOOL cloaked = FALSE;       // okna ukryte przez system (np. na innym pulpicie wirtualnym)
        if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked) return TRUE;
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId()) return TRUE;      // wlasnych okien nie przechwytujemy
        wchar_t title[512];
        const int n = GetWindowTextW(hwnd, title, 512);
        if (n <= 0) return TRUE;
        list->append({QString::fromWCharArray(title, n), QString::number(quint64(reinterpret_cast<quintptr>(hwnd))), {}, {}});
        return TRUE;
    }, reinterpret_cast<LPARAM>(&out));
    return out;
}

quint64 Devices::findWindow(const QString& title) {
    if (title.trimmed().isEmpty()) return 0;
    const QList<Info> all = windows();
    for (const Info& w : all)
        if (w.name == title) return w.id.toULongLong();
    for (const Info& w : all)
        if (w.name.contains(title, Qt::CaseInsensitive)) return w.id.toULongLong();
    return 0;
}

QList<Devices::Info> Devices::ndiSources() {
    static GstDeviceMonitor* mon = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        mon = gst_device_monitor_new();
        gst_device_monitor_add_filter(mon, "Source/Network", nullptr);
        if (!gst_device_monitor_start(mon)) {       // brak wtyczki NDI albo bibliotek NDI
            gst_object_unref(mon);
            mon = nullptr;
        }
    }
    QList<Info> out;
    if (!mon) return out;
    GList* devices = gst_device_monitor_get_devices(mon);
    for (GList* l = devices; l; l = l->next) {
        GstDevice* d = GST_DEVICE(l->data);
        GstStructure* p = gst_device_get_properties(d);
        gchar* nameC = gst_device_get_display_name(d);
        QString name = str(p, "ndi-name");
        if (name.isEmpty()) name = QString::fromUtf8(nameC);
        g_free(nameC);
        if (p) gst_structure_free(p);
        bool have = false;
        for (const Info& i : out) have = have || i.id == name;
        if (!name.isEmpty() && !have) out.append({name, name, {}, {}});
    }
    g_list_free_full(devices, gst_object_unref);
    std::sort(out.begin(), out.end(), [](const Info& a, const Info& b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    return out;
}

Devices::DeckInput Devices::deckInput(const QString& name, const GstStructure* properties) {
    DeckInput in;
    in.name = name;
    if (!properties) return in;
    guint number = 0;       // guint we wtyczce: gst_structure_get_int zawsze tu zawodzi (issue #1)
    if (gst_structure_get_uint(properties, "device-number", &number)) in.number = int(number);
    gint64 id = 0;          // wtyczka pomija pole, gdy identyfikator to 0
    if (gst_structure_get_int64(properties, "persistent-id", &id)) in.persistentId = id;
    return in;
}

int Devices::findDeck(const QList<DeckInput>& inputs, qint64 persistentId, const QString& name, int number) {
    if (persistentId >= 0)
        for (int i = 0; i < inputs.size(); ++i)
            if (inputs.at(i).persistentId == persistentId) return i;
    if (!name.isEmpty()) {
        for (int i = 0; i < inputs.size(); ++i)
            if (inputs.at(i).name == name) return i;
        return -1;
    }
    if (persistentId >= 0) return -1;
    // bez identyfikatora i nazwy: to samo wejscie, ktore otwiera "device-number" - wtyczka numeruje je wg persistent-id
    QList<std::pair<qint64, int>> order;
    for (int i = 0; i < inputs.size(); ++i)
        order.append({inputs.at(i).persistentId >= 0 ? inputs.at(i).persistentId : inputs.at(i).number, i});
    std::sort(order.begin(), order.end());
    return number >= 0 && number < order.size() ? order.at(number).second : -1;
}

QString Devices::deckSelector(const QList<DeckInput>& inputs, qint64 persistentId, const QString& name, int number) {
    const int at = findDeck(inputs, persistentId, name, number);
    const qint64 id = at >= 0 ? inputs.at(at).persistentId : persistentId;      // zapamietane wejscie zniklo: blad, nie inne wejscie
    if (id >= 0) return QStringLiteral("persistent-id=%1").arg(id);
    return QStringLiteral("device-number=%1").arg(at >= 0 ? inputs.at(at).number : number);
}

// Nazwy wartosci sa takie same jak we wtyczce decklink (gst-inspect-1.0 decklinkvideosrc / decklinkaudiosrc).
// Tryby obrazu: wszystkie formaty wejscia karty oprocz rozdzielczosci komputerowych (VESA) z tej samej enumeracji,
// ktore sa trybami wyjscia decklinkvideosink. Zgodnosc nazw z wtyczka sprawdza decklinkSelfTest.
QStringList Devices::deckModes() {
    static const QStringList values{QStringLiteral("auto"), QStringLiteral("ntsc"), QStringLiteral("ntsc2398"),
                                    QStringLiteral("pal"), QStringLiteral("ntsc-p"), QStringLiteral("pal-p"),
                                    QStringLiteral("1080p2398"), QStringLiteral("1080p24"), QStringLiteral("1080p25"),
                                    QStringLiteral("1080p2997"), QStringLiteral("1080p30"), QStringLiteral("1080i50"),
                                    QStringLiteral("1080i5994"), QStringLiteral("1080i60"), QStringLiteral("1080p50"),
                                    QStringLiteral("1080p5994"), QStringLiteral("1080p60"), QStringLiteral("720p50"),
                                    QStringLiteral("720p5994"), QStringLiteral("720p60"), QStringLiteral("1556p2398"),
                                    QStringLiteral("1556p24"), QStringLiteral("1556p25"), QStringLiteral("2kdcip2398"),
                                    QStringLiteral("2kdcip24"), QStringLiteral("2kdcip25"), QStringLiteral("2kdcip2997"),
                                    QStringLiteral("2kdcip30"), QStringLiteral("2kdcip50"), QStringLiteral("2kdcip5994"),
                                    QStringLiteral("2kdcip60"), QStringLiteral("2160p2398"), QStringLiteral("2160p24"),
                                    QStringLiteral("2160p25"), QStringLiteral("2160p2997"), QStringLiteral("2160p30"),
                                    QStringLiteral("2160p50"), QStringLiteral("2160p5994"), QStringLiteral("2160p60"),
                                    QStringLiteral("ntsc-widescreen"), QStringLiteral("ntsc2398-widescreen"),
                                    QStringLiteral("pal-widescreen"), QStringLiteral("ntsc-p-widescreen"),
                                    QStringLiteral("pal-p-widescreen"), QStringLiteral("4kdcip2398"),
                                    QStringLiteral("4kdcip24"), QStringLiteral("4kdcip25"), QStringLiteral("4kdcip2997"),
                                    QStringLiteral("4kdcip30"), QStringLiteral("4kdcip50"), QStringLiteral("4kdcip5994"),
                                    QStringLiteral("4kdcip60"), QStringLiteral("8kp2398"), QStringLiteral("8kp24"),
                                    QStringLiteral("8kp25"), QStringLiteral("8kp2997"), QStringLiteral("8kp30"),
                                    QStringLiteral("8kp50"), QStringLiteral("8kp5994"), QStringLiteral("8kp60"),
                                    QStringLiteral("8kdcip2398"), QStringLiteral("8kdcip24"), QStringLiteral("8kdcip25"),
                                    QStringLiteral("8kdcip2997"), QStringLiteral("8kdcip30"), QStringLiteral("8kdcip50"),
                                    QStringLiteral("8kdcip5994"), QStringLiteral("8kdcip60")};
    return values;
}

QStringList Devices::deckConnections() {
    static const QStringList values{QStringLiteral("auto"), QStringLiteral("sdi"), QStringLiteral("hdmi"), QStringLiteral("optical-sdi"),
                                    QStringLiteral("component"), QStringLiteral("composite"), QStringLiteral("svideo")};
    return values;
}

QStringList Devices::deckVideoFormats() {
    static const QStringList values{QStringLiteral("auto"), QStringLiteral("8bit-yuv"), QStringLiteral("10bit-yuv"),
                                    QStringLiteral("8bit-argb"), QStringLiteral("8bit-bgra"), QStringLiteral("10bit-rgb")};
    return values;
}

QStringList Devices::deckAudioChannels() {
    static const QStringList values{QStringLiteral("2"), QStringLiteral("8"), QStringLiteral("16"), QStringLiteral("max")};
    return values;
}

QStringList Devices::deckAudioConnections() {
    static const QStringList values{QStringLiteral("auto"), QStringLiteral("embedded"), QStringLiteral("aes"),
                                    QStringLiteral("analog"), QStringLiteral("analog-xlr"), QStringLiteral("analog-rca")};
    return values;
}

QString Devices::deckField(const QStringList& values, const QString& value) {
    return values.contains(value) ? value : values.value(0);
}

QList<Devices::DeckInput> Devices::decklinks() {
    QList<DeckInput> out;
    if (const int fake = qEnvironmentVariableIntValue("ISOREC_FAKE_DECKLINK"); fake > 0) {
        for (int i = 0; i < fake; ++i)
            out.append({QStringLiteral("DeckLink Duo (%1) (Video Capture)").arg(i + 1), 1000 + i, i});
        return out;
    }
    GstDeviceMonitor* mon = gst_device_monitor_new();
    gst_device_monitor_add_filter(mon, "Video/Source/Hardware", nullptr);
    GList* devices = gst_device_monitor_get_devices(mon);
    for (GList* l = devices; l; l = l->next) {
        GstDevice* d = GST_DEVICE(l->data);
        // rodzaj urzadzenia (DeckLink czy kamera) pokazuje dopiero element zrodla utworzony przez urzadzenie
        GstElement* el = gst_device_create_element(d, nullptr);
        if (!el) continue;
        GstElementFactory* f = gst_element_get_factory(el);
        if (f && g_strcmp0(GST_OBJECT_NAME(f), "decklinkvideosrc") == 0) {
            // Identyfikatory wejscia sa we wlasciwosciach urzadzenia (na utworzonym elemencie "device-number" to zawsze 0).
            GstStructure* p = gst_device_get_properties(d);
            gchar* nameC = gst_device_get_display_name(d);
            out.append(deckInput(QString::fromUtf8(nameC), p));
            g_free(nameC);
            if (p) gst_structure_free(p);
        }
        gst_object_ref_sink(el);
        gst_object_unref(el);
    }
    g_list_free_full(devices, gst_object_unref);
    gst_object_unref(mon);
    QCollator order;
    order.setNumericMode(true);
    std::sort(out.begin(), out.end(), [&order](const DeckInput& a, const DeckInput& b) { return order.compare(a.name, b.name) < 0; });
    return out;
}

QString Devices::decklinkSelfTest(int* failed) {
    QString report;
    int bad = 0;
    auto check = [&](const char* what, bool ok) {
        report += QStringLiteral("%1 %2\n").arg(QLatin1String(ok ? "ok  " : "FAIL"), QLatin1String(what));
        if (!ok) ++bad;
    };
    // Cztery wejscia jak z wtyczki; kolejnosc identyfikatorow celowo inna niz numerow urzadzen.
    const qint64 ids[] = {2100000003, 2100000001, 2100000004, 2100000002};
    QList<DeckInput> cards, plain;
    for (guint i = 0; i < 4; ++i) {
        const QString name = QStringLiteral("DeckLink Duo (%1) (Video Capture)").arg(i + 1);
        GstStructure* s = gst_structure_new("properties", "device-number", G_TYPE_UINT, i, "persistent-id", G_TYPE_INT64, gint64(ids[i]), nullptr);
        cards.append(deckInput(name, s));
        gst_structure_free(s);
        s = gst_structure_new("properties", "device-number", G_TYPE_UINT, i, nullptr);
        plain.append(deckInput(name, s));
        gst_structure_free(s);
    }
    bool numbers = true, idsOk = true, byChoice = true, byNumber = true;
    for (int i = 0; i < 4; ++i) {
        numbers = numbers && cards.at(i).number == i && plain.at(i).number == i;
        idsOk = idsOk && cards.at(i).persistentId == ids[i] && plain.at(i).persistentId == -1;
        byChoice = byChoice && deckSelector(cards, ids[i], cards.at(i).name, i) == QStringLiteral("persistent-id=%1").arg(ids[i]);
        byNumber = byNumber && deckSelector(plain, -1, plain.at(i).name, i) == QStringLiteral("device-number=%1").arg(i);
    }
    check("device-number is read for all four inputs", numbers);
    check("persistent-id is read, -1 when missing", idsOk);
    check("each selected input gets its own persistent-id", byChoice);
    check("without persistent-id each input gets its own device-number", byNumber);
    check("3.x list: the name wins over device-number 0", deckSelector(cards, -1, cards.at(2).name, 0) == QStringLiteral("persistent-id=2100000004"));
    check("unnamed input: same as device-number (persistent-id order)", findDeck(cards, -1, {}, 0) == 1 && findDeck(cards, -1, {}, 3) == 2);
    check("saved persistent-id wins over the name", findDeck(cards, ids[3], cards.at(0).name, 0) == 3);
    check("missing card: not replaced by another input", deckSelector(cards, 7, QStringLiteral("DeckLink Mini"), 0) == QStringLiteral("persistent-id=7"));
    check("no cards: device-number is kept", deckSelector({}, -1, QStringLiteral("DeckLink 3"), 2) == QStringLiteral("device-number=2"));
    // Pola wybierane w interfejsie: nazwy musza byc zgodne z wtyczka, a nieznana wartosc (z listy kanalow) nie moze trafic do potoku.
    check("mode list: auto and HD/UHD modes", deckModes().value(0) == QStringLiteral("auto") && deckModes().contains(QStringLiteral("1080p25")) &&
                                                    deckModes().contains(QStringLiteral("2160p50")));
    check("connection and pixel format lists: auto first", deckConnections().value(0) == QStringLiteral("auto") &&
                                                               deckVideoFormats().value(0) == QStringLiteral("auto") &&
                                                               deckConnections().contains(QStringLiteral("hdmi")) &&
                                                               deckVideoFormats().contains(QStringLiteral("10bit-yuv")));
    check("audio fields: channels and connection", deckAudioChannels().contains(QStringLiteral("max")) &&
                                                       deckAudioConnections().contains(QStringLiteral("embedded")));
    check("unknown value falls back to auto", deckField(deckModes(), QStringLiteral("bogus")) == QStringLiteral("auto") &&
                                                  deckField(deckConnections(), QString()) == QStringLiteral("auto") &&
                                                  deckField(deckVideoFormats(), QStringLiteral("10bit-yuv")) == QStringLiteral("10bit-yuv"));
    // Nazwy pol musza istniec w enumeracjach wtyczki decklink; bez wtyczki (brak sterownika Desktop Video) sprawdzenie jest pomijane.
    GstElement* vsrc = gst_element_factory_make("decklinkvideosrc", nullptr);
    GstElement* asrc = gst_element_factory_make("decklinkaudiosrc", nullptr);
    if (vsrc && asrc) {
        check("plugin: video fields match decklinkvideosrc", enumHas(vsrc, "mode", deckModes()) &&
                                                                 enumHas(vsrc, "connection", deckConnections()) &&
                                                                 enumHas(vsrc, "video-format", deckVideoFormats()));
        check("plugin: audio fields match decklinkaudiosrc", enumHas(asrc, "channels", deckAudioChannels()) &&
                                                                 enumHas(asrc, "connection", deckAudioConnections()));
    } else {
        report += QStringLiteral("skip decklink plugin not available\n");
    }
    if (vsrc) gst_object_unref(vsrc);
    if (asrc) gst_object_unref(asrc);
    if (failed) *failed = bad;
    return report + QStringLiteral("errors=%1\n").arg(bad);
}

const Devices::All& Devices::list(bool refresh) {
    static Devices::All cache;
    static bool have = false;
    if (!have || refresh) {
        cache = scan();
        have = true;
    }
    return cache;
}
