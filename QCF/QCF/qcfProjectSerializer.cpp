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

            QJsonObject parameters = s.value("parameters").toObject();
            // Taper base given as a radius before it became a diameter.
            for (const char* end : { "bottom", "top" })
            {
                const QString radiusKey = QString(end) + "BaseRadius";
                const QString diameterKey = QString(end) + "BaseDiameter";
                if (parameters.contains(radiusKey) && !parameters.contains(diameterKey))
                    parameters.insert(diameterKey, parameters.value(radiusKey).toDouble() * 2.0);
            }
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
            station.AddSection(section, role);
        }
        return true;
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
            st.insert(qcfSectionRoleKey(role), SectionsToJson(station->Sections(role)));
        stations.append(st);
    }

    QJsonObject root;
    root.insert("format", "qcf");
    root.insert("version", Version);
    root.insert("name", QString::fromStdString(project.Name()));
    root.insert("distanceBetweenStations", project.DistanceBetweenStations());
    root.insert("stations", stations);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

std::shared_ptr<qcfProject> qcfProjectSerializer::FromJson(const QByteArray& json, QString* error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        SetError(error, QStringLiteral("Not a valid JSON file: %1").arg(parseError.errorString()));
        return nullptr;
    }

    const QJsonObject root = document.object();
    if (root.value("format").toString() != "qcf")
    {
        SetError(error, QStringLiteral("Not a QCF project file."));
        return nullptr;
    }
    const int version = root.value("version").toInt();
    if (version < 1 || version > Version)
    {
        SetError(error, QStringLiteral("Unsupported project version %1.").arg(version));
        return nullptr;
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

std::shared_ptr<qcfProject> qcfProjectSerializer::Load(const QString& fileName, QString* error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        SetError(error, file.errorString());
        return nullptr;
    }
    return FromJson(file.readAll(), error);
}
