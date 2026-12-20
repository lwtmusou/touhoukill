#include "generalsearch.h"
#include "engine.h"

#include <QHash>
#include <QRegExp>
#include <QVector>

namespace {

// The translation of a key, or an empty string when the language files do not
// carry it (Engine::translate returns the key itself in that case).
QString translatedOrEmpty(const QString &key)
{
    const QString value = Sanguosha->translate(key);
    return value == key ? QString() : value;
}

} // namespace

namespace GeneralNameSearch {

// A term matches when it is contained in the text, so an incomplete name still
// finds the general; "?" and "*" keep their wildcard meaning, which then has to
// cover the whole text
bool matchesTerm(const QString &term, const QString &text)
{
    if (term.isEmpty())
        return true;
    if (text.isEmpty())
        return false;
    if (term.contains('?') || term.contains('*'))
        return QRegExp(term, Qt::CaseInsensitive, QRegExp::Wildcard).exactMatch(text);
    return text.contains(term, Qt::CaseInsensitive);
}

bool matchesAnyTerm(const QString &term, const QStringList &candidates)
{
    foreach (const QString &candidate, candidates) {
        if (matchesTerm(term, candidate))
            return true;
    }
    return false;
}

// ==== Pinyin search ========================================================
// Same rule as the wiki tool: inside a run of Chinese characters a query matches
// from any character on, either covering the readings as a whole spelling or
// through their initials, and a query that only begins a reading counts too
// (search while typing). A character with several readings matches through any
// of them.

static QStringList pinyinReadings(QChar character)
{
    static QHash<QChar, QStringList> cache;
    QHash<QChar, QStringList>::const_iterator found = cache.constFind(character);
    if (found != cache.constEnd())
        return found.value();

    QStringList readings;
    const QString key = QString("py:") + character;
    const QString value = Sanguosha->translate(key);
    if (value != key) {
        foreach (const QString &reading, value.split(" ", QString::SkipEmptyParts))
            readings << reading;
    }
    cache.insert(character, readings);
    return readings;
}

struct PinyinOverride
{
    QString word;
    QVector<QStringList> readings;
};

static QList<PinyinOverride> pinyinOverrides()
{
    static QList<PinyinOverride> overrides;
    static bool loaded = false;
    if (loaded)
        return overrides;
    loaded = true;

    const QString raw = Sanguosha->translate("pyovr");
    if (raw == "pyovr")
        return overrides;
    foreach (const QString &entry, raw.split(";", QString::SkipEmptyParts)) {
        const int bar = entry.indexOf('|');
        if (bar <= 0)
            continue;
        PinyinOverride item;
        item.word = entry.left(bar);
        foreach (const QString &group, entry.mid(bar + 1).split(",", QString::SkipEmptyParts)) {
            QStringList readings;
            foreach (const QString &reading, group.split("/", QString::SkipEmptyParts))
                readings << reading;
            item.readings << readings;
        }
        if (item.readings.size() == item.word.length())
            overrides << item;
    }
    return overrides;
}

static QVector<QVector<QStringList> > pinyinRuns(const QString &text, bool use_overrides)
{
    const QList<PinyinOverride> overrides = use_overrides ? pinyinOverrides() : QList<PinyinOverride>();
    QVector<QVector<QStringList> > runs;
    QVector<QStringList> current;

    int i = 0;
    while (i < text.length()) {
        bool consumed = false;
        foreach (const PinyinOverride &item, overrides) {
            if (i + item.word.length() <= text.length() && text.midRef(i).startsWith(item.word)) {
                for (int k = 0; k < item.readings.size(); k++)
                    current << item.readings.at(k);
                i += item.word.length();
                consumed = true;
                break;
            }
        }
        if (consumed)
            continue;

        const QStringList readings = pinyinReadings(text.at(i));
        if (readings.isEmpty()) {
            if (!current.isEmpty()) {
                runs << current;
                current.clear();
            }
        } else
            current << readings;
        i++;
    }
    if (!current.isEmpty())
        runs << current;
    return runs;
}

static bool pinyinSpellingMatch(const QVector<QStringList> &run, int start, const QString &query, int position)
{
    if (position >= query.length())
        return true;
    if (start >= run.size())
        return false;

    const QStringList readings = run.at(start);
    const QString rest = query.mid(position);
    foreach (const QString &reading, readings) {
        if (query.midRef(position).startsWith(reading)
            && pinyinSpellingMatch(run, start + 1, query, position + reading.length()))
            return true;
        if (reading.startsWith(rest))
            return true;
    }
    return false;
}

static bool pinyinInitialMatch(const QVector<QStringList> &run, int start, const QString &query, int position)
{
    if (position >= query.length())
        return true;
    if (start >= run.size())
        return false;

    const QStringList readings = run.at(start);
    foreach (const QString &reading, readings) {
        if (!reading.isEmpty() && reading.at(0) == query.at(position)
            && pinyinInitialMatch(run, start + 1, query, position + 1))
            return true;
    }
    return false;
}

bool pinyinMatches(const QString &text, const QString &query, bool use_overrides)
{
    if (text.isEmpty() || query.isEmpty())
        return false;
    const QVector<QVector<QStringList> > runs = pinyinRuns(text, use_overrides);
    for (int i = 0; i < runs.size(); i++) {
        const QVector<QStringList> &run = runs.at(i);
        for (int start = 0; start < run.size(); start++) {
            if (pinyinSpellingMatch(run, start, query, 0) || pinyinInitialMatch(run, start, query, 0))
                return true;
        }
    }
    return false;
}

bool isLatinQuery(const QString &query)
{
    if (query.isEmpty())
        return false;
    foreach (const QChar &character, query) {
        if (character.unicode() > 0x7f)
            return false;
    }
    return true;
}

QStringList candidates(const QString &general_name)
{
    QStringList candidates;

    // Hegemony generals are stored with a mode suffix (cirno_hegemony); the
    // ordinary general shares the title, the full name and the aliases.
    const QString suffix = "_hegemony";
    const bool hegemony = general_name.endsWith(suffix);
    const QString base = hegemony ? general_name.left(general_name.length() - suffix.length()) : general_name;

    // The title shown under the general's name; names with an underscore fall
    // back to the part before it, which is how the long object names are built
    QString nickname = translatedOrEmpty("#" + general_name);
    if (nickname.isEmpty() && general_name.contains("_"))
        nickname = translatedOrEmpty("#" + general_name.split("_").first());
    if (!nickname.isEmpty())
        candidates << nickname;

    // The short name shown in game
    QString short_name = translatedOrEmpty(general_name);
    if (short_name.isEmpty() && base != general_name)
        short_name = translatedOrEmpty(base);
    if (!short_name.isEmpty())
        candidates << short_name;

    // The full name, e.g. the full spelling of the character
    QString full_name = translatedOrEmpty("!" + general_name);
    if (full_name.isEmpty() && base != general_name)
        full_name = translatedOrEmpty("!" + base);
    if (!full_name.isEmpty())
        candidates << full_name;

    // The ordinary general may carry spellings the hegemony entry does not
    if (base != general_name) {
        const QString base_nickname = translatedOrEmpty("#" + base);
        if (!base_nickname.isEmpty() && !candidates.contains(base_nickname))
            candidates << base_nickname;
        const QString base_short_name = translatedOrEmpty(base);
        if (!base_short_name.isEmpty() && !candidates.contains(base_short_name))
            candidates << base_short_name;
    }

    // Aliases collected from moegirl / THBWiki; empty when the lang file does not carry them
    QString aliases = translatedOrEmpty("alias:" + general_name);
    if (aliases.isEmpty() && base != general_name)
        aliases = translatedOrEmpty("alias:" + base);
    if (!aliases.isEmpty())
        candidates << aliases;

    // The object name is the romaji spelling, which is what an English search types
    candidates << general_name << QString(general_name).replace("_", " ");
    if (base != general_name)
        candidates << base << QString(base).replace("_", " ");

    candidates.removeDuplicates();
    return candidates;
}

bool matches(const QString &general_name, const QString &keyword)
{
    if (keyword.isEmpty())
        return true;

    const QStringList all = candidates(general_name);
    if (matchesAnyTerm(keyword, all))
        return true;
    if (!isLatinQuery(keyword))
        return false;

    // Pinyin is typed in latin letters; an uppercase query is folded so "Ci"
    // finds 琪露诺 just like "ci" does
    const QString latin = keyword.toLower();
    foreach (const QString &candidate, all) {
        if (pinyinMatches(candidate, latin, true))
            return true;
    }
    return false;
}

} // namespace GeneralNameSearch
