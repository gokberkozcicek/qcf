#pragma once

#include <QByteArray>
#include <QString>
#include <memory>

#include "qcfProject.h"

// Reads and writes .qcf project files (JSON). Only parameters are stored;
// shapes are rebuilt from them on load.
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
    static constexpr int Version = 1;

    static QByteArray ToJson(const qcfProject& project);
    // nullptr on error, with the reason in error.
    static std::shared_ptr<qcfProject> FromJson(const QByteArray& json, QString* error = nullptr);

    static bool Save(const qcfProject& project, const QString& fileName, QString* error = nullptr);
    static std::shared_ptr<qcfProject> Load(const QString& fileName, QString* error = nullptr);
};
