#include "qcfIcons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

#include <map>
#include <vector>
#include <utility>

namespace
{
    QColor RoleColor(qcfSectionRole role)
    {
        switch (role)
        {
        case qcfSectionRole::Punch: return QColor(214, 72, 64);
        case qcfSectionRole::Die: return QColor(96, 125, 150);
        default: return QColor(240, 180, 60);
        }
    }

    // Side view of the section in a size x size box.
    std::vector<QPainterPath> Outline(const std::string& typeKey, double size)
    {
        const double m = size * 0.12;          // margin
        const double l = m, r = size - m, t = m + size * 0.06, b = size - m - size * 0.06;
        const double w = r - l;
        QPainterPath path;

        if (typeKey == "cone")
        {
            // Narrow end at the bottom (D1), wide end at the top (D2).
            QPolygonF polygon;
            polygon << QPointF(l + w * 0.22, b) << QPointF(r - w * 0.22, b)
                    << QPointF(r, t) << QPointF(l, t);
            path.addPolygon(polygon);
            path.closeSubpath();
        }
        else if (typeKey == "hexagon")
        {
            // Hexagonal prism seen across the corners: three faces.
            path.addRect(QRectF(l, t, w, b - t));
            path.moveTo(l + w / 3.0, t);
            path.lineTo(l + w / 3.0, b);
            path.moveTo(l + 2.0 * w / 3.0, t);
            path.lineTo(l + 2.0 * w / 3.0, b);
        }
        else
        {
            // Cylinder: rectangle with an elliptic top.
            const double e = size * 0.10;
            path.moveTo(l, t + e);
            path.lineTo(l, b);
            path.arcTo(QRectF(l, b - e, w, 2.0 * e), 180.0, 180.0);
            path.lineTo(r, t + e);
            path.closeSubpath();
            QPainterPath top;
            top.addEllipse(QRectF(l, t, w, 2.0 * e));
            return { path, top };
        }
        return { path };
    }

    QPixmap Draw(const std::string& typeKey, qcfSectionRole role, int size)
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor color = RoleColor(role);
        painter.setPen(QPen(color.darker(170), size / 16.0));
        painter.setBrush(color);
        for (const QPainterPath& path : Outline(typeKey, size))
            painter.drawPath(path);
        return pixmap;
    }
}

QIcon qcfIcons::Section(const std::string& typeKey, qcfSectionRole role)
{
    static std::map<std::pair<std::string, int>, QIcon> cache;
    const auto key = std::make_pair(typeKey, static_cast<int>(role));
    auto it = cache.find(key);
    if (it != cache.end())
        return it->second;

    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
        icon.addPixmap(Draw(typeKey, role, size));
    cache[key] = icon;
    return icon;
}

QIcon qcfIcons::Group(qcfSectionRole role)
{
    switch (role)
    {
    case qcfSectionRole::Punch: return QIcon(":/QCF/icons/hammer.png");
    case qcfSectionRole::Die: return QIcon(":/QCF/icons/anvil.png");
    default: return QIcon(":/QCF/icons/workPiece.png");
    }
}
