#include "lancueui/icons.h"

#include <cmath>

#include <QPainterPath>
#include <QPen>

namespace lancue::ui {

namespace {

constexpr double kGrid = 20.0;
constexpr double kStroke = 1.75;

QPainterPath homePath() {
    QPainterPath path;
    path.moveTo(3, 9.5);
    path.lineTo(10, 3.5);
    path.lineTo(17, 9.5);
    path.moveTo(5, 8.2);
    path.lineTo(5, 16.5);
    path.lineTo(15, 16.5);
    path.lineTo(15, 8.2);
    path.moveTo(8.5, 16.5);
    path.lineTo(8.5, 12);
    path.lineTo(11.5, 12);
    path.lineTo(11.5, 16.5);
    return path;
}

QPainterPath gearPath() {
    QPainterPath path;
    path.addEllipse(QPointF(10, 10), 2.6, 2.6);
    path.addEllipse(QPointF(10, 10), 5.4, 5.4);
    for (int i = 0; i < 8; ++i) {
        const double angle = i * M_PI / 4.0;
        const double c = std::cos(angle);
        const double s = std::sin(angle);
        path.moveTo(10 + 5.4 * c, 10 + 5.4 * s);
        path.lineTo(10 + 7.8 * c, 10 + 7.8 * s);
    }
    return path;
}

QPainterPath bellPath() {
    QPainterPath path;
    path.moveTo(4.5, 14);
    path.cubicTo(6, 12.8, 6.2, 11, 6.2, 8.5);
    path.cubicTo(6.2, 5.8, 8, 4.2, 10, 4.2);
    path.cubicTo(12, 4.2, 13.8, 5.8, 13.8, 8.5);
    path.cubicTo(13.8, 11, 14, 12.8, 15.5, 14);
    path.closeSubpath();
    path.moveTo(8.3, 16.5);
    path.cubicTo(8.8, 17.6, 11.2, 17.6, 11.7, 16.5);
    return path;
}

QPainterPath cursorPath() {
    QPainterPath path;
    path.moveTo(5, 3.5);
    path.lineTo(5, 15.5);
    path.lineTo(8.3, 12.6);
    path.lineTo(10.6, 17);
    path.lineTo(12.6, 16);
    path.lineTo(10.3, 11.6);
    path.lineTo(14.8, 11.4);
    path.closeSubpath();
    return path;
}

QPainterPath keyPath() {
    QPainterPath path;
    path.addRoundedRect(QRectF(3, 5, 14, 10), 2.5, 2.5);
    path.moveTo(7, 12.2);
    path.lineTo(13, 12.2);
    return path;
}

} // namespace

void paintIcon(QPainter& painter, IconId id, const QRectF& rect, const QColor& color) {
    const double side = std::min(rect.width(), rect.height());
    const double scale = side / kGrid;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0);
    painter.scale(scale, scale);

    QPen pen(color, kStroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    const auto fillDot = [&](double x, double y, double r) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(x, y), r, r);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
    };

    switch (id) {
        case IconId::Home:
            painter.drawPath(homePath());
            break;
        case IconId::Gear:
            painter.drawPath(gearPath());
            break;
        case IconId::Bell:
            painter.drawPath(bellPath());
            break;
        case IconId::Cursor:
            painter.drawPath(cursorPath());
            break;
        case IconId::Palette:
            painter.drawEllipse(QPointF(10, 10), 7, 7);
            fillDot(7.2, 8.6, 1.15);
            fillDot(10, 6.6, 1.15);
            fillDot(12.8, 8.6, 1.15);
            fillDot(7.8, 12.2, 1.15);
            break;
        case IconId::Key:
            painter.drawPath(keyPath());
            fillDot(7, 8.4, 1.0);
            fillDot(10, 8.4, 1.0);
            fillDot(13, 8.4, 1.0);
            break;
        case IconId::Info:
            painter.drawEllipse(QPointF(10, 10), 7.2, 7.2);
            painter.drawLine(QPointF(10, 9.2), QPointF(10, 13.8));
            fillDot(10, 6.7, 1.05);
            break;
        case IconId::Back: {
            QPainterPath path;
            path.moveTo(12, 4.5);
            path.lineTo(6.5, 10);
            path.lineTo(12, 15.5);
            painter.drawPath(path);
            break;
        }
        case IconId::Forward: {
            QPainterPath path;
            path.moveTo(8, 4.5);
            path.lineTo(13.5, 10);
            path.lineTo(8, 15.5);
            painter.drawPath(path);
            break;
        }
        case IconId::Search:
            painter.drawEllipse(QPointF(8.6, 8.6), 5.2, 5.2);
            painter.drawLine(QPointF(12.4, 12.4), QPointF(16.5, 16.5));
            break;
        case IconId::Close:
            painter.drawLine(QPointF(5, 5), QPointF(15, 15));
            painter.drawLine(QPointF(15, 5), QPointF(5, 15));
            break;
        case IconId::Menu:
            painter.drawLine(QPointF(4, 5.5), QPointF(16, 5.5));
            painter.drawLine(QPointF(4, 10), QPointF(16, 10));
            painter.drawLine(QPointF(4, 14.5), QPointF(16, 14.5));
            break;
        case IconId::Minimize:
            painter.drawLine(QPointF(5, 10), QPointF(15, 10));
            break;
        case IconId::Copy:
            painter.drawRoundedRect(QRectF(7.5, 7.5, 8, 8), 1.6, 1.6);
            painter.drawRoundedRect(QRectF(4.5, 4.5, 8, 8), 1.6, 1.6);
            break;
        case IconId::External: {
            QPainterPath box;
            box.moveTo(8.5, 5);
            box.lineTo(5.5, 5);
            box.lineTo(5.5, 14.5);
            box.lineTo(15, 14.5);
            box.lineTo(15, 11.5);
            painter.drawPath(box);
            painter.drawLine(QPointF(10, 10), QPointF(15, 5));
            painter.drawLine(QPointF(11, 5), QPointF(15, 5));
            painter.drawLine(QPointF(15, 5), QPointF(15, 9));
            break;
        }
        case IconId::Check: {
            QPainterPath path;
            path.moveTo(4.5, 10.5);
            path.lineTo(8.5, 14.5);
            path.lineTo(15.5, 6);
            painter.drawPath(path);
            break;
        }
    }

    painter.restore();
}

} // namespace lancue::ui
