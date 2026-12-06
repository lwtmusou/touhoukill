#include "cardtablerepository.h"
#include "recordcardtables.h"

#include <QCryptographicHash>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>

namespace {

// The pack is kept as one string per table and split on demand: turning the
// rows of every dated table into QStringLists up front is pure waste when a
// record only ever needs one of them.
struct Repository
{
    Repository()
        : read(false)
        , from_pack(false)
        , size(-1)
        , msecs(-1)
    {
    }

    bool read;      // a pack has been looked for at least once
    bool from_pack; // the last look found a usable pack
    qint64 size;    // size and timestamp of the file that was read last
    qint64 msecs;

    QStringList dates;                  // ascending
    QHash<QString, QString> blobs;      // date -> raw rows, pack entries only
    QHash<QString, QStringList> split;  // date -> rows, filled on demand
    QStringList recent;                 // least recently used first
};

Repository &repository()
{
    static Repository instance;
    return instance;
}

QString packPath()
{
    const QDir folder(QCoreApplication::applicationDirPath());
    const QString beside = folder.filePath(QStringLiteral("cardtables.json"));
    if (QFileInfo(beside).exists())
        return beside;

    // A build tree keeps the executable in release/, one level under the pack.
    const QDir parent(folder.absolutePath() + QStringLiteral("/.."));
    const QString above = parent.filePath(QStringLiteral("cardtables.json"));
    if (QFileInfo(above).exists())
        return above;

    return beside;
}

// Returns false when there is no pack, or it cannot be read.  Leaving the old
// blobs in place is not an option: a half written file must not keep serving
// tables from a previous run.
bool loadPack(QHash<QString, QString> *blobs)
{
    QFile file(packPath());
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QByteArray data = file.readAll();
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;

    QHash<QString, QString> loaded;
    QHash<QString, QString> aliases;  // version -> version holding the same rows

    const QJsonArray tables = doc.object().value(QStringLiteral("tables")).toArray();
    for (int i = 0; i < tables.size(); i++) {
        const QJsonObject entry = tables.at(i).toObject();
        const QString version = entry.value(QStringLiteral("version")).toString().trimmed();
        if (version.size() != 8 || loaded.contains(version) || aliases.contains(version))
            continue;

        // The pack shares one row list between builds whose tables never moved,
        // so thirty builds do not repeat the same three hundred rows.
        const QString same = entry.value(QStringLiteral("sameAs")).toString().trimmed();
        if (!same.isEmpty()) {
            aliases.insert(version, same);
            continue;
        }

        const QJsonArray cards = entry.value(QStringLiteral("cards")).toArray();
        if (cards.isEmpty())
            continue;

        QStringList rows;
        rows.reserve(cards.size());
        for (int j = 0; j < cards.size(); j++)
            rows.append(cards.at(j).toString());
        loaded.insert(version, rows.join(QLatin1Char('\n')));
    }

    QHash<QString, QString>::const_iterator alias = aliases.constBegin();
    for (; alias != aliases.constEnd(); ++alias) {
        const QString rows = loaded.value(alias.value());
        if (!rows.isEmpty())
            loaded.insert(alias.key(), rows);
    }

    if (loaded.isEmpty())
        return false;
    *blobs = loaded;
    return true;
}

QByteArray packDigest(const QHash<QString, QString> &blobs)
{
    QStringList keys = blobs.keys();
    keys.sort();
    QCryptographicHash hash(QCryptographicHash::Md5);
    for (int i = 0; i < keys.size(); i++) {
        hash.addData(keys.at(i).toUtf8());
        hash.addData(":", 1);
        hash.addData(blobs.value(keys.at(i)).toUtf8());
        hash.addData("\n", 1);
    }
    return hash.result();
}

void rebuildDates(Repository &repo)
{
    QSet<QString> seen;
    QStringList dates;

    const QStringList builtin = RecordCardTables::versions();
    for (int i = 0; i < builtin.size(); i++) {
        if (seen.contains(builtin.at(i)))
            continue;
        seen.insert(builtin.at(i));
        dates.append(builtin.at(i));
    }

    QHash<QString, QString>::const_iterator it = repo.blobs.constBegin();
    for (; it != repo.blobs.constEnd(); ++it) {
        if (seen.contains(it.key()))
            continue;
        seen.insert(it.key());
        dates.append(it.key());
    }

    dates.sort();
    repo.dates = dates;
    repo.split.clear();
    repo.recent.clear();
}

} // namespace

bool CardTableRepository::refresh()
{
    Repository &repo = repository();

    const QFileInfo info(packPath());
    const bool exists = info.exists() && info.isFile();
    const qint64 size = exists ? info.size() : -1;
    const qint64 msecs = exists ? info.lastModified().toMSecsSinceEpoch() : -1;

    // Only an existing file can be skipped: a missing pack has to be looked for
    // again, since the next call may be the one where it appeared.
    if (exists && repo.read && size == repo.size && msecs == repo.msecs)
        return false;

    repo.read = true;
    repo.size = size;
    repo.msecs = msecs;

    if (!exists) {
        const bool had_pack = repo.from_pack;
        repo.from_pack = false;
        repo.blobs.clear();
        if (had_pack || repo.dates.isEmpty())
            rebuildDates(repo);
        return had_pack;
    }

    QHash<QString, QString> blobs;
    if (!loadPack(&blobs)) {
        const bool had_pack = repo.from_pack;
        repo.from_pack = false;
        repo.blobs.clear();
        if (had_pack || repo.dates.isEmpty())
            rebuildDates(repo);
        return had_pack;
    }

    // The script rewrites the whole file even when only one table changed, so
    // the timestamp alone would trigger a pointless rebuild every run.
    if (repo.from_pack && packDigest(blobs) == packDigest(repo.blobs))
        return false;

    repo.blobs = blobs;
    repo.from_pack = true;
    rebuildDates(repo);
    return true;
}

QStringList CardTableRepository::versions()
{
    Repository &repo = repository();
    if (!repo.read)
        refresh();
    return repo.dates;
}

QString CardTableRepository::newestVersion()
{
    const QStringList all = versions();
    return all.isEmpty() ? QString() : all.last();
}

QStringList CardTableRepository::tableFor(const QString &date)
{
    Repository &repo = repository();
    if (!repo.read)
        refresh();

    QHash<QString, QStringList>::const_iterator cached = repo.split.constFind(date);
    if (cached != repo.split.constEnd()) {
        repo.recent.removeAll(date);
        repo.recent.append(date);
        return cached.value();
    }

    QStringList rows;
    const QHash<QString, QString>::const_iterator blob = repo.blobs.constFind(date);
    if (blob != repo.blobs.constEnd())
        rows = blob.value().split(QLatin1Char('\n'), QString::SkipEmptyParts);
    else
        rows = RecordCardTables::tableFor(date);

    if (rows.isEmpty())
        return rows;

    repo.split.insert(date, rows);
    repo.recent.append(date);
    while (repo.recent.size() > 8) {
        const QString stale = repo.recent.takeFirst();
        repo.split.remove(stale);
    }
    return rows;
}

QStringList CardTableRepository::candidatesFor(const QString &version)
{
    const QStringList all = versions();
    if (all.isEmpty())
        return QStringList();

    QString limit = version;
    bool ok = false;
    if (limit.size() == 8)
        limit.toInt(&ok);
    if (!ok)
        limit = all.last();

    QStringList result;
    QSet<uint> seen;
    for (int i = all.size() - 1; i >= 0; i--) {
        const QString date = all.at(i);
        if (date > limit)
            continue;

        const QStringList rows = tableFor(date);
        if (rows.isEmpty())
            continue;

        // Most dates share one table; trying the same rows twice would only
        // repeat the same conversion and reach the same verdict.
        const uint key = qHash(rows.join(QLatin1Char('\n')));
        if (seen.contains(key))
            continue;
        seen.insert(key);
        result.append(date);
    }

    if (result.isEmpty())
        result.append(all.first());
    return result;
}
