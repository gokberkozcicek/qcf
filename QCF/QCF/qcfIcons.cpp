#define _USE_MATH_DEFINES
#include "qcfIcons.h"
#include "qcfTorxSection.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

#include <map>
#include <cmath>
#include <algorithm>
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

        if (typeKey == "dCylinder")
        {
            // Cylinder with a flat on the right: the flat face lit, the
            // top a "D".
            const double e = size * 0.10;
            const double fx = r - w * 0.22;          // the flat
            const double cx = (l + r) * 0.5;
            const double a = w * 0.5;
            const double dy = e * std::sqrt(std::max(0.0, 1.0 - std::pow((fx - cx) / a, 2.0)));
            path.moveTo(l, t + e);
            path.lineTo(l, b);
            path.arcTo(QRectF(l, b - e, w, 2.0 * e), 180.0, 90.0 + std::asin((fx - cx) / a) * 180.0 / M_PI);
            path.lineTo(fx, t + e + dy);
            path.closeSubpath();
            QPainterPath flatFace;
            flatFace.addRect(QRectF(fx - w * 0.06, t + e - dy, w * 0.06, b - t - 2.0 * e + 2.0 * dy));
            QPainterPath top;
            const double start = std::acos((fx - cx) / a) * 180.0 / M_PI;
            top.moveTo(fx, t + e - dy);
            top.arcTo(QRectF(l, t, w, 2.0 * e), start, 360.0 - 2.0 * start);
            top.closeSubpath();
            return { path, top };
        }
        else if (typeKey == "sphere")
        {
            // Dome on an elliptic flat face.
            const double e = size * 0.10;
            path.moveTo(l, b - e);
            path.arcTo(QRectF(l, t, w, 2.0 * (b - e - t)), 180.0, -180.0);
            path.arcTo(QRectF(l, b - 2.0 * e, w, 2.0 * e), 0.0, -180.0);
            path.closeSubpath();
            // Shine.
            QPainterPath shine;
            shine.addEllipse(QRectF(l + w * 0.24, t + w * 0.14, w * 0.18, w * 0.13));
            return { path, shine };
        }
        else if (typeKey == "torx")
        {
            // Hexalobular outline seen from above.
            const double cx = size * 0.5, cy = size * 0.5, scale = (w * 0.5) / 6.0;
            QPolygonF polygon;
            for (const auto& point : qcfTorxSection::Outline(12.0, qcfTorxSection::DoubleHexagonInner(12.0)))
                polygon << QPointF(cx + point.first * scale, cy - point.second * scale);
            path.addPolygon(polygon);
            path.closeSubpath();
            return { path };
        }
        else if (typeKey == "rectangle")
        {
            // Box in an oblique view: front, top and right faces.
            const double d = w * 0.28;               // depth offset
            const double fr = r - d, ft = t + d;     // front face
            QPolygonF front;
            front << QPointF(l, ft) << QPointF(fr, ft) << QPointF(fr, b) << QPointF(l, b);
            QPolygonF top;
            top << QPointF(l, ft) << QPointF(l + d, t) << QPointF(r, t) << QPointF(fr, ft);
            QPolygonF side;
            side << QPointF(fr, ft) << QPointF(r, t) << QPointF(r, b - d) << QPointF(fr, b);
            QPainterPath sidePath, topPath;
            path.addPolygon(front);
            path.closeSubpath();
            sidePath.addPolygon(side);
            sidePath.closeSubpath();
            topPath.addPolygon(top);
            topPath.closeSubpath();
            return { path, sidePath, topPath };
        }
        else if (typeKey == "tippedCone")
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
            // Truncated cone: narrow end at the bottom (D1), wide end at the
            // top (D2), both ends elliptic like the cylinder.
            const double e = size * 0.10;
            const double nl = l + w * 0.22, nr = r - w * 0.22;
            path.moveTo(l, t + e);
            path.lineTo(nl, b);
            path.arcTo(QRectF(nl, b - e * 0.7, nr - nl, 1.4 * e), 180.0, 180.0);
            path.lineTo(r, t + e);
            path.closeSubpath();
            QPainterPath top;
            top.addEllipse(QRectF(l, t, w, 2.0 * e));
            return { path, top };
        }
        else if (typeKey == "hexagon")
        {
            // Hexagonal prism in an oblique view: the hexagonal top face and
            // the three side faces in front, split by the vertical edges.
            const double e = size * 0.11;            // half depth of the top face
            const double cx = (l + r) * 0.5, cy = t + e;
            const double a = w * 0.5, q = w * 0.25;
            QPolygonF topFace;
            topFace << QPointF(l, cy) << QPointF(cx - q, cy - e) << QPointF(cx + q, cy - e)
                    << QPointF(r, cy) << QPointF(cx + q, cy + e) << QPointF(cx - q, cy + e);
            const double h = b - cy - e;             // height of the side faces
            QPolygonF sides;
            sides << QPointF(l, cy) << QPointF(cx - q, cy + e) << QPointF(cx + q, cy + e)
                  << QPointF(r, cy) << QPointF(r, cy + h) << QPointF(cx + q, cy + e + h)
                  << QPointF(cx - q, cy + e + h) << QPointF(l, cy + h);
            path.addPolygon(sides);
            path.closeSubpath();
            path.moveTo(cx - q, cy + e);
            path.lineTo(cx - q, cy + e + h);
            path.moveTo(cx + q, cy + e);
            path.lineTo(cx + q, cy + e + h);
            (void)a;
            QPainterPath top;
            top.addPolygon(topFace);
            top.closeSubpath();
            return { path, top };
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

QIcon qcfIcons::RenumberStations()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        // Three green flags numbered 0, 1, 2.
        const double s = size;
        QFont font = painter.font();
        font.setBold(true);
        font.setPixelSize(std::max(6, int(s * 0.30)));
        painter.setFont(font);
        for (int i = 0; i < 3; ++i)
        {
            const double x = s * (0.04 + 0.33 * i);
            painter.setPen(QPen(QColor(60, 70, 80), std::max(1.0, s / 24.0)));
            painter.drawLine(QPointF(x + s * 0.03, s * 0.12), QPointF(x + s * 0.03, s * 0.55));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(40, 170, 70));
            painter.drawPolygon(QPolygonF{ QPointF(x + s * 0.04, s * 0.12), QPointF(x + s * 0.27, s * 0.22),
                                           QPointF(x + s * 0.04, s * 0.32) });
            painter.setPen(QColor(40, 110, 190));
            painter.drawText(QRectF(x - s * 0.02, s * 0.58, s * 0.30, s * 0.40), Qt::AlignCenter, QString::number(i));
        }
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

QIcon qcfIcons::Dimensions()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const double s = size;
        const QColor blue(40, 90, 170);

        // Extension lines, dimension line, arrowheads.
        painter.setPen(QPen(blue, s / 16.0));
        painter.drawLine(QPointF(s * 0.12, s * 0.30), QPointF(s * 0.12, s * 0.90));
        painter.drawLine(QPointF(s * 0.88, s * 0.30), QPointF(s * 0.88, s * 0.90));
        painter.drawLine(QPointF(s * 0.12, s * 0.70), QPointF(s * 0.88, s * 0.70));
        painter.setPen(Qt::NoPen);
        painter.setBrush(blue);
        const double a = s * 0.16, w = s * 0.08;
        painter.drawPolygon(QPolygonF({ QPointF(s * 0.12, s * 0.70), QPointF(s * 0.12 + a, s * 0.70 - w), QPointF(s * 0.12 + a, s * 0.70 + w) }));
        painter.drawPolygon(QPolygonF({ QPointF(s * 0.88, s * 0.70), QPointF(s * 0.88 - a, s * 0.70 - w), QPointF(s * 0.88 - a, s * 0.70 + w) }));

        // Value above the line.
        QFont font = painter.font();
        font.setPixelSize(static_cast<int>(s * 0.38));
        font.setBold(true);
        painter.setFont(font);
        painter.setPen(QColor(40, 45, 55));
        painter.drawText(QRectF(0.0, 0.0, s, s * 0.62), Qt::AlignCenter, "25");
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::Charts()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const double s = size;

        painter.setPen(QPen(QColor(60, 70, 80), s / 16.0));
        painter.drawLine(QPointF(s * 0.08, s * 0.08), QPointF(s * 0.08, s * 0.92));
        painter.drawLine(QPointF(s * 0.08, s * 0.92), QPointF(s * 0.94, s * 0.92));

        painter.setPen(QPen(QColor(50, 75, 110), s / 24.0));
        const double heights[] = { 0.45, 0.70, 0.55, 0.80 };
        for (int i = 0; i < 4; ++i)
        {
            const double x = s * (0.16 + i * 0.20);
            painter.setBrush(i % 2 ? QColor(205, 120, 60) : QColor(95, 130, 175));
            painter.drawRect(QRectF(x, s * (0.90 - heights[i]), s * 0.14, s * heights[i]));
        }
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::ExportStep()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const double s = size;

        // Sheet with a folded corner.
        painter.setPen(QPen(QColor(70, 80, 95), s / 20.0));
        painter.setBrush(QColor(245, 247, 250));
        QPolygonF sheet({ QPointF(s * 0.14, s * 0.06), QPointF(s * 0.62, s * 0.06), QPointF(s * 0.80, s * 0.24),
                          QPointF(s * 0.80, s * 0.94), QPointF(s * 0.14, s * 0.94) });
        painter.drawPolygon(sheet);

        // A small box (the assembly) on it.
        painter.setPen(QPen(QColor(40, 70, 120), s / 24.0));
        painter.setBrush(QColor(120, 160, 215));
        painter.drawRect(QRectF(s * 0.24, s * 0.46, s * 0.26, s * 0.26));
        painter.setBrush(QColor(170, 200, 240));
        painter.drawPolygon(QPolygonF({ QPointF(s * 0.24, s * 0.46), QPointF(s * 0.34, s * 0.36),
                                        QPointF(s * 0.60, s * 0.36), QPointF(s * 0.50, s * 0.46) }));

        // Arrow out to the right.
        painter.setPen(QPen(QColor(30, 140, 70), s / 10.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(s * 0.56, s * 0.70), QPointF(s * 0.92, s * 0.70));
        painter.drawLine(QPointF(s * 0.92, s * 0.70), QPointF(s * 0.80, s * 0.58));
        painter.drawLine(QPointF(s * 0.92, s * 0.70), QPointF(s * 0.80, s * 0.82));
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon qcfIcons::Examples()
{
    QIcon icon;
    for (int size : { 16, 24, 32, 48 })
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const double s = size;

        // Folder.
        painter.setPen(QPen(QColor(150, 110, 30), s / 20.0));
        painter.setBrush(QColor(240, 200, 90));
        QPolygonF folder({ QPointF(s * 0.06, s * 0.30), QPointF(s * 0.36, s * 0.30), QPointF(s * 0.44, s * 0.40),
                           QPointF(s * 0.94, s * 0.40), QPointF(s * 0.94, s * 0.90), QPointF(s * 0.06, s * 0.90) });
        painter.drawPolygon(folder);

        // A bolt on it: hex head and shank.
        painter.setPen(QPen(QColor(50, 60, 75), s / 24.0));
        painter.setBrush(QColor(185, 195, 208));
        painter.drawRect(QRectF(s * 0.54, s * 0.06, s * 0.30, s * 0.16));
        painter.drawRect(QRectF(s * 0.62, s * 0.22, s * 0.14, s * 0.56));
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

namespace
{
    // A small bolt blank: shank with a head on top, or below when flipped.
    void DrawPart(QPainter& painter, double x, double y, double s, bool flipped)
    {
        painter.setPen(QPen(QColor(50, 60, 75), s / 24.0));
        painter.setBrush(QColor(185, 195, 208));
        const double w = s * 0.12, h = s * 0.36, hw = s * 0.24, hh = s * 0.10;
        painter.drawRect(QRectF(x - w / 2, y, w, h));
        painter.setBrush(QColor(240, 160, 60));
        painter.drawRect(QRectF(x - hw / 2, flipped ? y + h : y - hh, hw, hh));
    }

    void ArrowHead(QPainter& painter, QPointF tip, QPointF from, double size)
    {
        QPointF d = tip - from;
        const double length = std::sqrt(d.x() * d.x() + d.y() * d.y());
        if (length <= 0.0)
            return;
        d /= length;
        const QPointF n(-d.y(), d.x());
        const QPointF base = tip - d * size;
        painter.drawPolygon(QPolygonF({ tip, base + n * size * 0.5, base - n * size * 0.5 }));
    }

    QIcon TransferIcon(bool rotate)
    {
        QIcon icon;
        for (int size : { 16, 24, 32, 48 })
        {
            QPixmap pixmap(size, size);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing);
            const double s = size;
            DrawPart(painter, s * 0.17, s * 0.50, s, false);
            DrawPart(painter, s * 0.83, s * 0.50, s, rotate);

            const QColor blue(40, 90, 170);
            painter.setPen(QPen(blue, s / 12.0, Qt::SolidLine, Qt::RoundCap));
            painter.setBrush(Qt::NoBrush);
            QPointF tip, from;
            if (rotate)
            {
                // Arc over the top, from left to right.
                QPainterPath arc;
                arc.moveTo(s * 0.30, s * 0.38);
                arc.cubicTo(s * 0.34, s * 0.02, s * 0.66, s * 0.02, s * 0.68, s * 0.34);
                painter.drawPath(arc);
                tip = QPointF(s * 0.69, s * 0.40);
                from = QPointF(s * 0.67, s * 0.20);
            }
            else
            {
                painter.drawLine(QPointF(s * 0.30, s * 0.30), QPointF(s * 0.62, s * 0.30));
                tip = QPointF(s * 0.72, s * 0.30);
                from = QPointF(s * 0.30, s * 0.30);
            }
            painter.setPen(Qt::NoPen);
            painter.setBrush(blue);
            ArrowHead(painter, tip, from, s * 0.22);
            painter.end();
            icon.addPixmap(pixmap);
        }
        return icon;
    }
}

QIcon qcfIcons::TransferDirect() { return TransferIcon(false); }
QIcon qcfIcons::TransferRotate() { return TransferIcon(true); }
