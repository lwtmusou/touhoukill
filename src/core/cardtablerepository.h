#ifndef CARDTABLEREPOSITORY_H
#define CARDTABLEREPOSITORY_H

#include <QString>
#include <QStringList>

// Supplies the card tables of past builds while a replay is converted.
//
// The tables compiled into the client are the baseline.  A table pack named
// cardtables.json next to the executable takes precedence, so a machine that
// tracks the upstream repository can refresh the tables without rebuilding the
// client.  The pack is only read when its size or timestamp changed, and the
// rows of a single table are split only when a record actually asks for that
// build.
class CardTableRepository
{
public:
    // Build dates that have a table, ascending.
    static QStringList versions();

    // Newest build date, empty when no table is available at all.
    static QString newestVersion();

    // Rows of the table for \a date, each "class|suit|number|objectName".
    // Empty when the date does not name a table.
    static QStringList tableFor(const QString &date);

    // Build dates worth trying for \a version, closest match first and the
    // oldest table last.  Dates that share a table are collapsed, so a record
    // older than every table is converted once, not once per date.
    static QStringList candidatesFor(const QString &version);

    // Re-reads the pack when it changed on disk.  Returns true when the tables
    // in memory were actually rebuilt.
    static bool refresh();
};

#endif
