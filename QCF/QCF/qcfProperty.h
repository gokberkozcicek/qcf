#pragma once

#include <QString>
#include <QStringList>
#include <QVariant>
#include <string>
#include <vector>

// One row of the property grid. Tree items describe themselves with a list
// of these; the window turns them into QtPropertyBrowser rows and sends edits
// back through qcfViewItem::SetProperty(key, value).
struct qcfProperty
{
    std::string key;      // identifies editable rows, e.g. "diameter"
    QString group;        // group heading in the grid
    QString name;         // label shown to the user
    QVariant value;       // double, int, bool or QString
    bool editable = false;

    // Numeric rows (value is a double)
    double minimum = 0.0;
    double maximum = 1e6;
    int decimals = 3;
    double step = 1.0;

    QStringList choices;  // not empty: a drop-down, value is the index (int)

    static qcfProperty Text(std::string key, QString group, QString name, QString value, bool editable)
    {
        qcfProperty p;
        p.key = std::move(key);
        p.group = std::move(group);
        p.name = std::move(name);
        p.value = value;
        p.editable = editable;
        return p;
    }

    static qcfProperty Number(std::string key, QString group, QString name, double value,
                              bool editable, double minimum = 0.0, double maximum = 1e6, int decimals = 3)
    {
        qcfProperty p;
        p.key = std::move(key);
        p.group = std::move(group);
        p.name = std::move(name);
        p.value = value;
        p.editable = editable;
        p.minimum = minimum;
        p.maximum = maximum;
        p.decimals = decimals;
        return p;
    }
};

using qcfPropertyList = std::vector<qcfProperty>;
