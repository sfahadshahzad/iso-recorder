#include "UpdateChecker.h"

#include <QDesktopServices>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

#include <utility>

#include "Channel.h"
#include "ChannelManager.h"
#include "EventLog.h"
#include "Lang.h"

namespace {
const char* const kFeed = "https://api.github.com/repos/studiokrause/iso-recorder/releases?per_page=20";
const char* const kPage = "https://github.com/studiokrause/iso-recorder/releases/tag/v";
constexpr int FirstMs = 15'000, TickMs = 600'000;       // pierwsze sprawdzenie po starcie, potem co 10 min pytanie "czy juz pora"
constexpr qint64 DaySec = 24 * 3600, RetrySec = 3600;
constexpr qint64 BeforeScheduleSec = 300;

UpdateChecker* g_self = nullptr;

QSettings store() { return QSettings(ChannelManager::settingsOrg(), QStringLiteral("IsoRecorder")); }

// "4.2" -> {4, 2}; cokolwiek innego -> {-1, -1}. Numer trafia do adresu strony, wiec przechodza tylko cyfry.
std::pair<int, int> parse(const QString& version) {
    static const QRegularExpression re(QStringLiteral("^(\\d{1,4})\\.(\\d{1,4})$"));
    const auto m = re.match(version);
    return m.hasMatch() ? std::pair{m.captured(1).toInt(), m.captured(2).toInt()} : std::pair{-1, -1};
}
}  // namespace

UpdateChecker::UpdateChecker(ChannelManager* mgr) : m_mgr(mgr) {
    g_self = this;
    connect(&m_timer, &QTimer::timeout, this, &UpdateChecker::tick);
}

UpdateChecker::~UpdateChecker() { g_self = nullptr; }

UpdateChecker* UpdateChecker::instance() { return g_self; }

QString UpdateChecker::mode() {
    const QString m = store().value(QStringLiteral("update/mode")).toString();
    return m == QLatin1String("all") || m == QLatin1String("off") ? m : QStringLiteral("stable");
}

void UpdateChecker::setMode(const QString& mode) {
    if (mode == UpdateChecker::mode()) return;
    QSettings s = store();
    s.setValue(QStringLiteral("update/mode"), mode);
    s.remove(QStringLiteral("update/found"));
    s.remove(QStringLiteral("update/checkedUtc"));
}

void UpdateChecker::start(const QString& feed) {
    m_forced = !feed.isEmpty();
    m_feed = m_forced ? feed : QString::fromLatin1(kFeed);
    m_timer.start(TickMs);
    QTimer::singleShot(m_forced ? 0 : FirstMs, this, &UpdateChecker::tick);
}

void UpdateChecker::settingsChanged() {
    emit changed();
    if (!m_timer.isActive()) return;        // tryby testowe: sprawdzanie nie zostalo uruchomione
    m_lastTry = {};
    tick();
}

bool UpdateChecker::quietMoment() const {
    if (m_mgr->recordingCount() > 0) return false;
    const QDateTime soon = QDateTime::currentDateTime().addSecs(BeforeScheduleSec);
    for (const Channel* ch : m_mgr->channels())
        if (ch->scheduleNext().isValid() && ch->scheduleNext() <= soon) return false;
    return true;
}

void UpdateChecker::tick() {
    if (m_busy || mode() == QLatin1String("off") || !quietMoment()) return;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (!std::exchange(m_forced, false)) {
        const QDateTime done = store().value(QStringLiteral("update/checkedUtc")).toDateTime();
        // data z przyszlosci (przestawiony zegar) nie moze wylaczyc sprawdzania
        if (done.isValid() && done <= now && done.secsTo(now) < DaySec) return;
        if (m_lastTry.isValid() && m_lastTry <= now && m_lastTry.secsTo(now) < RetrySec) return;
    }
    m_lastTry = now;
    check();
}

void UpdateChecker::check() {
    if (!m_net) m_net = new QNetworkAccessManager(this);
    QNetworkRequest req{QUrl(m_feed)};
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("IsoRecorder"));     // GitHub wymaga nazwy; nic wiecej nie wysylamy
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setTransferTimeout(15'000);
    m_busy = true;
    const QString asked = mode();
    QNetworkReply* reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, asked] {
        reply->deleteLater();
        m_busy = false;
        if (reply->error() != QNetworkReply::NoError || mode() != asked) return;        // bez sieci: cicho, ponowienie pozniej
        const QString version = newest(reply->readAll(), asked == QLatin1String("all"));
        if (version.isEmpty()) return;
        const QString before = available();
        {
            QSettings s = store();
            s.setValue(QStringLiteral("update/found"), version);
            s.setValue(QStringLiteral("update/checkedUtc"), QDateTime::currentDateTimeUtc());
        }
        if (const QString now = available(); !now.isEmpty() && now != before) EventLog::add(T("Version %1 is available").arg(now));
        emit changed();
    });
}

QString UpdateChecker::available() const {
    if (mode() == QLatin1String("off")) return {};
    const QString found = store().value(QStringLiteral("update/found")).toString();
    return newer(found, QStringLiteral(APP_VERSION)) ? found : QString();
}

bool UpdateChecker::notify() const {
    const QString v = available();
    return !v.isEmpty() && v != store().value(QStringLiteral("update/skipped")).toString();
}

void UpdateChecker::skip() {
    store().setValue(QStringLiteral("update/skipped"), available());
    emit changed();
}

void UpdateChecker::openPage() const {
    if (const QString v = available(); !v.isEmpty()) QDesktopServices::openUrl(QUrl(QString::fromLatin1(kPage) + v));
}

bool UpdateChecker::newer(const QString& version, const QString& than) {
    const auto a = parse(version);
    return a.first >= 0 && a > parse(than);
}

QString UpdateChecker::newest(const QByteArray& json, bool testReleases) {
    QString best;
    for (const QJsonValue& v : QJsonDocument::fromJson(json).array()) {
        const QJsonObject r = v.toObject();
        if (r.value(QStringLiteral("draft")).toBool() || (r.value(QStringLiteral("prerelease")).toBool() && !testReleases)) continue;
        const QString tag = r.value(QStringLiteral("tag_name")).toString();
        if (tag.startsWith(QLatin1Char('v')) && newer(tag.mid(1), best)) best = tag.mid(1);
    }
    return best;
}

QString UpdateChecker::selfTest(int* failed) {
    QString report;
    int bad = 0;
    auto expect = [&](const char* name, bool ok) {
        if (!ok) ++bad;
        report += QStringLiteral("%1 %2\n").arg(QLatin1String(ok ? "OK " : "BAD"), QLatin1String(name));
    };
    expect("4.2 is newer than 4.1", newer(QStringLiteral("4.2"), QStringLiteral("4.1")));
    expect("4.10 is newer than 4.9", newer(QStringLiteral("4.10"), QStringLiteral("4.9")));
    expect("5.0 is newer than 4.9", newer(QStringLiteral("5.0"), QStringLiteral("4.9")));
    expect("the same version is not newer", !newer(QStringLiteral("4.1"), QStringLiteral("4.1")));
    expect("3.9 is not newer than 4.1", !newer(QStringLiteral("3.9"), QStringLiteral("4.1")));
    expect("text is not a version", !newer(QStringLiteral("9.9/../x"), QStringLiteral("4.1")) && !newer(QString(), QStringLiteral("4.1")));
    const QByteArray list = R"([{"tag_name":"v4.3","prerelease":true},{"tag_name":"v9.0","draft":true},{"tag_name":"v4.2"},
                                {"tag_name":"v4.10-beta"},{"tag_name":"nightly"},{"tag_name":"v3.9"}])";
    expect("stable: test releases and drafts are skipped", newest(list, false) == QLatin1String("4.2"));
    expect("all: test releases count, drafts do not", newest(list, true) == QLatin1String("4.3"));
    expect("an error page or an object gives nothing",
           newest("<html>", true).isEmpty() && newest(R"({"message":"rate limit"})", true).isEmpty() && newest("", true).isEmpty());
    if (failed) *failed = bad;
    return report;
}
