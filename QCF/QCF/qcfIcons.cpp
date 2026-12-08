#include "qcfIcons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

#include <map>
#include <vector>

namespace
{
    // Side view of the section in a size x size box.
    std::vector<QPainterPath> Outline(const std::string& typeKey, double size)
    {
        const double m = size * 0.12;          // margin
        const double l = m, r = size - m, t = m + size * 0.06, b = size - m - size * 0.06;
        const double w = r - l;
        QPainterPath path;

        if (typeKey == "tippedCone")
        {
            // D1 at the bottom, D2 above it, then the tip.
            const double mid = (t + b) * 0.5;
            QPolygonF polygon;
            polygon << QPointF(l, b) << QPointF(r, b) << QPointF(r - w * 0.15, mid)
                    << QPointF((l + r) * 0.5, t - size * 0.04) << QPointF(l + w * 0.15, mid);
            path.addPolygon(polygon);
            path.closeSubpath();
        }
        else if (typeKey == "pointedCone")
        {
            // Base at the bottom, tip at the top.
            QPolygonF polygon;
            polygon << QPointF(l, b) << QPointF(r, b) << QPointF((l + r) * 0.5, t - size * 0.04);
            path.addPolygon(polygon);
            path.closeSubpath();
        }
        else if (typeKey == "cone")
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

    QPixmap Draw(const std::string& typeKey, int size)
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor color(240, 180, 60);
        painter.setPen(QPen(color.darker(170), size / 16.0));
        painter.setBrush(color);
        for (const QPainterPath& path : Outline(typeKey, size))
            painter.drawPath(path);
        return pixmap;
    }
}

QIcon qcfIcons::Section(const std::string& typeKey)
{
    static std::map<std::string, QIcon> cache;
    const std::string& key = typeKey;
    auto it = cache.find(key);
    if (it != cache.end())
        return it->second;

    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
        icon.addPixmap(Draw(typeKey, size));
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

QIcon qcfIcons::SectionView()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        const double m = size * 0.12;
        const QRectF body(m, m, size - 2.0 * m, size - 2.0 * m);
        const double mid = size * 0.5;
        const QPen outline(QColor(60, 70, 80), size / 16.0);

        // Left: the intact half of the part.
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(110, 160, 210));
        painter.drawRect(QRectF(body.left(), body.top(), mid - body.left(), body.height()));

        // Right: the cut face, hatched.
        const QRectF cutFace(mid, body.top(), body.right() - mid, body.height());
        painter.setBrush(QColor(240, 180, 60));
        painter.drawRect(cutFace);
        painter.setBrush(QBrush(QColor(120, 80, 20), Qt::BDiagPattern));
        painter.drawRect(cutFace);

        // Outline and the cutting plane.
        painter.setBrush(Qt::NoBrush);
        painter.setPen(outline);
        painter.drawRect(body);
        painter.setPen(QPen(QColor(214, 72, 64), size / 12.0, Qt::DashLine));
        painter.drawLine(QPointF(mid, 0.0), QPointF(mid, size));
        painter.end();

        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::VolumeText()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        const double m = size * 0.08;
        const QRectF label(m, m, size - 2.0 * m, size - 2.0 * m);
        painter.setPen(QPen(QColor(60, 70, 80), size / 16.0));
        painter.setBrush(QColor(255, 255, 255));
        painter.drawRoundedRect(label, size * 0.15, size * 0.15);

        QFont font = painter.font();
        font.setBold(true);
        font.setPixelSize(static_cast<int>(size * 0.62));
        painter.setFont(font);
        painter.setPen(QColor(40, 110, 190));
        painter.drawText(label, Qt::AlignCenter, QStringLiteral("V"));
        painter.end();

        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::MatchVolume()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        // A short wide part and a tall narrow one of the same volume, with
        // an equals sign between them.
        const double s = size;
        painter.setPen(QPen(QColor(60, 70, 80), s / 16.0));
        painter.setBrush(QColor(180, 192, 205));
        painter.drawRect(QRectF(s * 0.06, s * 0.55, s * 0.36, s * 0.35));
        painter.drawRect(QRectF(s * 0.70, s * 0.18, s * 0.22, s * 0.72));
        painter.setPen(QPen(QColor(40, 110, 190), s / 10.0));
        painter.drawLine(QPointF(s * 0.47, s * 0.50), QPointF(s * 0.64, s * 0.50));
        painter.drawLine(QPointF(s * 0.47, s * 0.64), QPointF(s * 0.64, s * 0.64));
        painter.end();

        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::StandardView(const QString& side)
{
    QIcon icon;
    for (int size : { 16, 24, 32 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        // Oblique cube: front square, top and right faces.
        const double s = size;
        const double d = s * 0.25;
        const QPointF f0(s * 0.08, s * 0.92), f1(s * 0.67, s * 0.92), f2(s * 0.67, s * 0.33), f3(s * 0.08, s * 0.33);
        const QPointF off(d, -d);
        const QPolygonF front({ f0, f1, f2, f3 });
        const QPolygonF top({ f3, f2, f2 + off, f3 + off });
        const QPolygonF right({ f1, f1 + off, f2 + off, f2 });

        const QColor face(225, 230, 236);
        const QColor lit(40, 110, 190);
        painter.setPen(QPen(QColor(60, 70, 80), s / 20.0));
        painter.setBrush(side == "front" || side == "back" ? lit : face);
        painter.drawPolygon(front);
        painter.setBrush(side == "top" || side == "bottom" ? lit : face);
        painter.drawPolygon(top);
        painter.setBrush(side == "right" || side == "left" ? lit : face);
        painter.drawPolygon(right);
        if (side == "iso")
        {
            painter.setBrush(lit);
            painter.drawPolygon(front);
            painter.drawPolygon(top);
            painter.drawPolygon(right);
        }
        // Hidden sides (back, left, bottom): dashed outline marks "far side".
        if (side == "back" || side == "left" || side == "bottom")
        {
            painter.setPen(QPen(QColor(255, 255, 255), s / 14.0, Qt::DotLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawPolygon(side == "back" ? front : side == "left" ? right : top);
        }
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}
