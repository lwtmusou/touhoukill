#ifndef _GENERAL_SEARCH_H
#define _GENERAL_SEARCH_H

#include <QString>
#include <QStringList>

// Keyword matching shared by the general overview search dialog and the win
// rate tables: a keyword may be part of a name, a title, the romaji object
// name, a wiki alias, or pinyin typed in latin letters.
namespace GeneralNameSearch {

// Every spelling a player may know a general by: the title (#name), the name
// shown in game, the full name (!name), the romaji object name and the
// aliases. A hegemony general also borrows the spellings of its ordinary
// counterpart, so "cirno" finds cirno_hegemony as well.
QStringList candidates(const QString &general_name);

// Whether the general matches the keyword; an empty keyword matches everything.
bool matches(const QString &general_name, const QString &keyword);

// Plain substring match against one candidate text, with '?' and '*' as
// wildcards covering the whole text.
bool matchesTerm(const QString &term, const QString &text);
bool matchesAnyTerm(const QString &term, const QStringList &candidates);

// Pinyin matching: inside a run of Chinese characters a query matches from any
// character on, either covering the readings as a whole spelling or through
// their initials, and a query that only begins a reading counts too (search
// while typing). A character with several readings matches through any of them.
bool pinyinMatches(const QString &text, const QString &query, bool use_overrides = true);

// Pinyin only makes sense for plain latin input; anything else is matched as text.
bool isLatinQuery(const QString &query);

} // namespace GeneralNameSearch

#endif
