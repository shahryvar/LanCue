#include "settings_window/controls/justified_label.h"

#include <QPainter>
#include <QPaintEvent>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

namespace lancue::settings_ui {

namespace {

QString withoutTrailingSpaces(QString s) {
    while (!s.isEmpty() && s.back().isSpace()) {
        s.chop(1);
    }
    return s;
}

// One line of text laid out on its own, as wide as it naturally is.
struct SingleLine {
    SingleLine(const QString& text, const QFont& font, Qt::LayoutDirection direction) : layout(text, font) {
        QTextOption option;
        option.setTextDirection(direction);
        option.setWrapMode(QTextOption::NoWrap);
        layout.setTextOption(option);
        layout.beginLayout();
        line = layout.createLine();
        line.setLineWidth(1.0e6);
        layout.endLayout();
        width = line.naturalTextWidth();
    }
    QTextLayout layout;
    QTextLine line;
    qreal width = 0;
};

} // namespace

void JustifiedLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setPen(palette().color(foregroundRole()));

    const QRect area = contentsRect();
    const qreal width = area.width();
    const Qt::LayoutDirection direction = layoutDirection();
    const bool rtl = direction == Qt::RightToLeft;

    // 1. Where the lines break: an ordinary wrapped layout.
    QTextOption wrapOption;
    wrapOption.setTextDirection(direction);
    wrapOption.setWrapMode(QTextOption::WordWrap);
    QTextLayout wrapped(text(), font());
    wrapped.setTextOption(wrapOption);
    wrapped.beginLayout();
    while (true) {
        QTextLine line = wrapped.createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(width);
    }
    wrapped.endLayout();

    // 2. Each line drawn on its own, its word gaps widened to fill the width.
    const int count = wrapped.lineCount();
    qreal textHeight = 0;
    for (int i = 0; i < count; ++i) {
        textHeight += wrapped.lineAt(i).height();
    }
    qreal top = area.top();
    if (alignment() & Qt::AlignVCenter) {
        top += (area.height() - textHeight) / 2.0;
    } else if (alignment() & Qt::AlignBottom) {
        top += area.height() - textHeight;
    }

    const qreal maxGap = QFontMetricsF(font()).horizontalAdvance(QLatin1Char('m')); // widest extra gap allowed
    qreal y = top;
    for (int i = 0; i < count; ++i) {
        const QTextLine source = wrapped.lineAt(i);
        const QString lineText = withoutTrailingSpaces(text().mid(source.textStart(), source.textLength()));

        QFont lineFont = font();
        SingleLine single(lineText, lineFont, direction);
        const bool last = i == count - 1;
        const int gaps = static_cast<int>(lineText.count(QLatin1Char(' ')));
        const qreal extra = width - single.width;
        if (!last && gaps > 0 && extra > 0.5 && extra / gaps <= maxGap) {
            lineFont.setWordSpacing(extra / gaps);
            const SingleLine stretched(lineText, lineFont, direction);
            stretched.layout.draw(&painter, QPointF(area.left() + (rtl ? width - stretched.width : 0.0), y));
        } else {
            single.layout.draw(&painter, QPointF(area.left() + (rtl ? width - single.width : 0.0), y));
        }
        y += source.height();
    }
}

} // namespace lancue::settings_ui
