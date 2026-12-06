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
        QJsonArray sections;
        for (const auto& section : station->Sections())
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

        QJsonObject st;
        st.insert("name", QString::fromStdString(station->Name()));
        st.insert("transfer", TransferKey(station->Transfer()));
        st.insert("sections", sections);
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

        for (const QJsonValue& sectionValue : st.value("sections").toArray())
        {
            const QJsonObject s = sectionValue.toObject();
            const std::string type = s.value("type").toString().toStdString();
            std::shared_ptr<qcfSection> section = qcfSectionFactory::Create(type);
            if (!section)
            {
                SetError(error, QStringLiteral("Unknown section type \"%1\".").arg(QString::fromStdString(type)));
                return nullptr;
            }
            if (s.contains("name"))
                section->SetName(s.value("name").toString().toStdString());

            const QJsonObject parameters = s.value("parameters").toObject();
            for (auto it = parameters.begin(); it != parameters.end(); ++it)
            {
                // Out-of-range or unknown values keep the default.
                section->SetParameter(it.key().toStdString(), it.value().toDouble());
            }
            station->AddSection(section);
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
