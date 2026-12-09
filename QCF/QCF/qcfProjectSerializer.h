#pragma once

#include <QByteArray>
#include <QString>
#include <memory>

#include "qcfProject.h"

// Reads and writes .qcf project files (JSON). Only parameters are stored;
// shapes are rebuilt from them on load.
//
// Versions ("version", with "savedWith" for information):
//   1  cylinder, truncated cone, pointed cone, cone with tip, hexagonal
//      prism; end taper / fillet.
//   2  sphere, torx, rectangular prism, D-cut cylinder; "overlap" on every
//      section, "rotation" on prisms.
//   3  stack order per station and stack: "sectionsOrder", "punchOrder",
//      "dieOrder" = "bottomUp" | "topDown" (missing: the default).
//   4  pointed cone: "diameter" (base diameter) in place of "baseRadius".
// Older files open with the new values at their defaults (Migrate brings a
// file up to the current version step by step). A file of a newer version
// opens with a warning; values it has that this version does not know are
// kept and written back on save, a section type it does not know stops
// the load.
//
// {
//   "format": "qcf", "version": 1,
//   "name": "...", "distanceBetweenStations": 20,
//   "stations": [ { "name": "...", "transfer": "direct",
//       "sections": [ { "type": "cylinder", "name": "...",
//                       "parameters": { "diameter": 10, "height": 15 } } ] } ]
// }
class qcfProjectSerializer
{
public:
    static constexpr int Version = 4;
    static constexpr const char* SavedWith = "QCF 1.3";

    static QByteArray ToJson(const qcfProject& project);
    // nullptr on error, with the reason in error.
    // warning, if given, says what the user should know (e.g. a newer file).
    static std::shared_ptr<qcfProject> FromJson(const QByteArray& json, QString* error = nullptr,
                                                QString* warning = nullptr);

    static bool Save(const qcfProject& project, const QString& fileName, QString* error = nullptr);
    static std::shared_ptr<qcfProject> Load(const QString& fileName, QString* error = nullptr,
                                            QString* warning = nullptr);
};
