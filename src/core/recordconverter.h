#ifndef RECORDCONVERTER_H
#define RECORDCONVERTER_H

#include <QString>

// Rewrites an old replay so that it can be played by this build.
//
// A replay stores card ids as indexes into the engine card table, which is
// built from the package list in lua/config.lua.  Older builds had shorter or
// differently ordered tables, so replaying them here either crashes (id out of
// range) or silently shows the wrong card.  Several packet payloads also grew
// extra fields over the years, and the current client reads them positionally
// without bounds checks.
//
// Everything below only touches the replay data, never the engine.
class RecordConverter
{
public:
    // Build date stored in the first CHECK_VERSION packet ("20180415").
    // Returns an empty string when the file has no such packet.
    static QString recordVersion(const QString &filename);

    // Build date of this client ("20250705").
    static QString clientVersion();

    // True when the record names a room mode this build cannot lay out.  Such a
    // record has to be rewritten even when the build dates match.
    static bool needsModeRewrite(const QString &filename);

    // Returns the file to replay.  When the record was written by another
    // build, it is converted into a temporary file and that path is returned;
    // otherwise (or on any failure) the original path comes back unchanged.
    // 'converted' tells the caller whether a rewrite happened, 'summary' gets
    // a one line description for the UI.
    static QString prepare(const QString &filename, bool *converted, QString *summary);
};

#endif
