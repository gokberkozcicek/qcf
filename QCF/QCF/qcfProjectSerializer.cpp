#include <cmath>
#include <set>
#include "qcfProjectSerializer.h"
#include "qcfSectionFactory.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace
{
    void SetError(QString* error, const QString& text)
    {
        if (error)
            *error = text;
    }

    QJsonArray SectionsToJson(const std::vector<std::shared_ptr<qcfSection>>& list)
    {
        QJsonArray sections;
        for (const auto& section : list)
        {
            QJsonObject parameters;
            for (const auto& [key, value] : section->UnknownParameters())
                parameters.insert(QString::fromStdString(key), value);
            for (const qcfSectionParameter& parameter : section->Parameters())
                parameters.insert(QString::fromStdString(parameter.key), parameter.value);

            QJsonObject s;
            s.insert("type", QString::fromStdString(section->TypeKey()));
            s.insert("name", QString::fromStdString(section->Name()));
            s.insert("parameters", parameters);
            sections.append(s);
        }
        return sections;
    }

    // Reads one section stack into the station; false on an unknown type.
    bool SectionsFromJson(const QJsonArray& array, qcfStation& station, qcfSectionRole role, QString* error)
    {
        for (const QJsonValue& sectionValue : array)
        {
            const QJsonObject s = sectionValue.toObject();
            const std::string type = s.value("type").toString().toStdString();
            std::shared_ptr<qcfSection> section = qcfSectionFactory::Create(type);
            if (!section)
            {
                SetError(error, QStringLiteral("Unknown section type \"%1\".").arg(QString::fromStdString(type)));
                return false;
            }
            // Default names of older files ("Hexagon", "Cone") follow the
            // new type names; names the user gave stay.
            const QString name = s.value("name").toString();
            const bool oldDefault = (type == "hexagon" && name == "Hexagon") || (type == "cone" && name == "Cone");
            if (s.contains("name") && !oldDefault)
                section->SetName(name.toStdString());

            const QJsonObject parameters = s.value("parameters").toObject();
            // In the section's own order (JSON keys come sorted): a value may
            // be limited by one before it, e.g. the edge radius by SW.
            // Out-of-range values keep the default; unknown keys are ignored.
            // A check box (e.g. a taper) adds rows: read the list again
            // after each value until every row has been read.
            std::set<std::string> read;
            for (bool more = true; more;)
            {
                more = false;
                for (const qcfSectionParameter& parameter : section->Parameters())
                {
                    if (!read.insert(parameter.key).second)
                        continue;
                    const QString key = QString::fromStdString(parameter.key);
                    if (parameters.contains(key))
                        section->SetParameter(parameter.key, parameters.value(key).toDouble());
                    more = true;
                    break;
                }
            }
            // A value refused because of one read after it (e.g. a small
            // sphere diameter before its height) gets another try.
            for (int pass = 0; pass < 3; ++pass)
            {
                bool changed = false;
                for (const qcfSectionParameter& parameter : section->Parameters())
                {
                    const QString key = QString::fromStdString(parameter.key);
                    if (!parameters.contains(key))
                        continue;
                    const double value = parameters.value(key).toDouble();
                    if (std::abs(parameter.value - value) > 1e-12 && section->SetParameter(parameter.key, value))
                        changed = true;
                }
                if (!changed)
                    break;
            }
            // Values this version does not know (a newer file): keep them.
            std::set<std::string> known;
            for (const qcfSectionParameter& parameter : section->Parameters())
                known.insert(parameter.key);
            // Keys a migration replaced are not "unknown".
            for (const char* end : { "bottom", "top" })
                known.insert(std::string(end) + "BaseRadius");
            for (auto it = parameters.begin(); it != parameters.end(); ++it)
            {
                const std::string key = it.key().toStdString();
                if (!known.count(key) && it.value().isDouble())
                    section->UnknownParameters()[key] = it.value().toDouble();
            }
            station.AddSection(section, role);
        }
        return true;
    }

    // Brings an older file up to the current version, one step at a time.
    // A new version adds its step here; values a version added need no
    // step (they are missing and keep their defaults).
    void Migrate(QJsonObject& root, int version)
    {
        if (version < 2)
        {
            // Version 1 files may give a taper base as a radius.
            QJsonArray stations = root.value("stations").toArray();
            for (int s = 0; s < stations.size(); ++s)
            {
                QJsonObject station = stations[s].toObject();
                for (const char* role : { "sections", "punch", "die" })
                {
                    QJsonArray sections = station.value(role).toArray();
                    for (int i = 0; i < sections.size(); ++i)
                    {
                        QJsonObject section = sections[i].toObject();
                        QJsonObject parameters = section.value("parameters").toObject();
                        for (const char* end : { "bottom", "top" })
                        {
                            const QString radiusKey = QString(end) + "BaseRadius";
                            const QString diameterKey = QString(end) + "BaseDiameter";
                            if (parameters.contains(radiusKey))
                            {
                                if (!parameters.contains(diameterKey))
                                    parameters.insert(diameterKey, parameters.value(radiusKey).toDouble() * 2.0);
                                parameters.remove(radiusKey);
                            }
                        }
                        section.insert("parameters", parameters);
                        sections[i] = section;
                    }
                    if (station.contains(role))
                        station.insert(role, sections);
                }
                stations[s] = station;
            }
            root.insert("stations", stations);
        }
        if (version < 4)
        {
            // The pointed cone was given by its base radius.
            QJsonArray stations = root.value("stations").toArray();
            for (int s = 0; s < stations.size(); ++s)
            {
                QJsonObject station = stations[s].toObject();
                for (const char* role : { "sections", "punch", "die" })
                {
                    if (!station.contains(role))
                        continue;
                    QJsonArray sections = station.value(role).toArray();
                    for (int i = 0; i < sections.size(); ++i)
                    {
                        QJsonObject section = sections[i].toObject();
                        QJsonObject parameters = section.value("parameters").toObject();
                        if (section.value("type").toString() == "pointedCone" && parameters.contains("baseRadius"))
                        {
                            if (!parameters.contains("diameter"))
                                parameters.insert("diameter", parameters.value("baseRadius").toDouble() * 2.0);
                            parameters.remove("baseRadius");
                            section.insert("parameters", parameters);
                            sections[i] = section;
                        }
                    }
                    station.insert(role, sections);
                }
                stations[s] = station;
            }
            root.insert("stations", stations);
        }
    }

    QString TransferKey(qcfTransferType transfer)
    {
        return transfer == qcfTransferType::Rotate ? QStringLiteral("rotate") : QStringLiteral("direct");
    }
}

QByteArray qcfProjectSerializer::ToJson(const qcfProject& project)
{
    QJsonArray stations;
    for (const auto& station : project.Stations())
    {
        QJsonObject st;
        st.insert("name", QString::fromStdString(station->Name()));
        st.insert("transfer", TransferKey(station->Transfer()));
        for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        {
            st.insert(qcfSectionRoleKey(role), SectionsToJson(station->Sections(role)));
            st.insert(QString(qcfSectionRoleKey(role)) + "Order",
                      station->Order(role) == qcfStackOrder::TopDown ? "topDown" : "bottomUp");
        }
        stations.append(st);
    }

    QJsonObject root;
    root.insert("format", "qcf");
    root.insert("version", Version);
    root.insert("savedWith", SavedWith);
    root.insert("name", QString::fromStdString(project.Name()));
    root.insert("distanceBetweenStations", project.DistanceBetweenStations());
    root.insert("stations", stations);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

std::shared_ptr<qcfProject> qcfProjectSerializer::FromJson(const QByteArray& json, QString* error, QString* warning)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        SetError(error, QStringLiteral("Not a valid JSON file: %1").arg(parseError.errorString()));
        return nullptr;
    }

    QJsonObject root = document.object();
    if (root.value("format").toString() != "qcf")
    {
        SetError(error, QStringLiteral("Not a QCF project file."));
        return nullptr;
    }
    const int version = root.value("version").toInt();
    if (version < 1)
    {
        SetError(error, QStringLiteral("Unsupported project version %1.").arg(version));
        return nullptr;
    }
    if (version > Version)
    {
        if (warning)
            *warning = QStringLiteral("This file was saved with a newer QCF (%1, file version %2; this QCF reads up to %3). "
                                      "Values this version does not know are kept, but it may not show everything in the file.")
                           .arg(root.value("savedWith").toString("unknown"))
                           .arg(version)
                           .arg(Version);
    }
    else if (version < Version)
    {
        Migrate(root, version);
    }

    auto project = std::make_shared<qcfProject>();
    project->SetName(root.value("name").toString("Untitled Project").toStdString());
    const double distance = root.value("distanceBetweenStations").toDouble(project->DistanceBetweenStations());
    if (distance >= 0.0)
        project->SetDistanceBetweenStations(distance);

    for (const QJsonValue& stationValue : root.value("stations").toArray())
    {
        const QJsonObject st = stationValue.toObject();
        auto station = std::make_shared<qcfStation>();
        station->SetName(st.value("name").toString("Station").toStdString());
        station->SetTransfer(st.value("transfer").toString() == "rotate" ? qcfTransferType::Rotate : qcfTransferType::Direct);

        for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        {
            if (!SectionsFromJson(st.value(qcfSectionRoleKey(role)).toArray(), *station, role, error))
                return nullptr;
            const QString order = st.value(QString(qcfSectionRoleKey(role)) + "Order").toString();
            if (order == "topDown")
                station->SetOrder(role, qcfStackOrder::TopDown);
            else if (order == "bottomUp")
                station->SetOrder(role, qcfStackOrder::BottomUp);
        }
        project->AddStation(station);
    }

    project->Layout();
    return project;
}

bool qcfProjectSerializer::Save(const qcfProject& project, const QString& fileName, QString* error)
{
    // QSaveFile writes to a temporary file and renames it on commit, so a
    // failed save never leaves a half-written project behind.
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        SetError(error, file.errorString());
        return false;
    }
    file.write(ToJson(project));
    if (!file.commit())
    {
        SetError(error, file.errorString());
        return false;
    }
    return true;
}

std::shared_ptr<qcfProject> qcfProjectSerializer::Load(const QString& fileName, QString* error, QString* warning)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        SetError(error, file.errorString());
        return nullptr;
    }
    return FromJson(file.readAll(), error, warning);
}
