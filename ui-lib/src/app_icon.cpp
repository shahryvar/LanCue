#include "lancueui/app_icon.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include "corelib/ui/design_tokens.h"
#include "lancueui/icons.h"
#include "lancueui/theme.h"

namespace lancue::ui {

namespace {

QPixmap render(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const double radius = size * 0.22;
    painter.setPen(Qt::NoPen);
    painter.setBrush(toQColor(tokens::kLight.accent));
    painter.drawRoundedRect(QRectF(0, 0, size, size), radius, radius);

    const double inset = size * 0.16;
    paintIcon(painter, IconId::Key, QRectF(inset, inset, size - 2 * inset, size - 2 * inset), Qt::white);
    return pixmap;
}

} // namespace

QIcon makeAppIcon() {
    QIcon icon;
    for (const int size : {16, 20, 24, 32, 48, 64, 128}) {
        icon.addPixmap(render(size));
    }
    return icon;
}

} // namespace lancue::ui
