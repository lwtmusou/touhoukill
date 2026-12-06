#ifndef RECORDCARDTABLES_H
#define RECORDCARDTABLES_H

#include <QStringList>

// Card tables of past builds, used when replaying a record whose version tag
// does not match this client.  A table entry is "class|suit|number|objectName".
namespace RecordCardTables {

// Build dates ("20250705") that have a table, in ascending order.
QStringList versions();

// Newest table whose date is not later than \a version.  Empty if \a version
// is not an eight digit date.
QStringList tableFor(const QString &version);

}

#endif
