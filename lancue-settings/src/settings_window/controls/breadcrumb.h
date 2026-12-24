#pragma once

#include <vector>

#include <QStringList>
#include <QWidget>

#include "app/view_context.h"

namespace lancue::settings_ui {

// "Notifications › Opacity": the last segment is where you are; earlier ones
// can be clicked to go there. Reads in the app direction (chevron mirrored).
class Breadcrumb : public QWidget {
    Q_OBJECT

public:
    explicit Breadcrumb(UiContext& context, QWidget* parent = nullptr);

    void setSegments(const QStringList& segments);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return QSize(40, sizeHint().height()); }

signals:
    void segmentClicked(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    struct Part {
        QRect rect;
        QString text;
    };
    QFont font() const;
    std::vector<Part> layoutParts() const;
    QString accessibleText() const;

    UiContext& m_context;
    QStringList m_segments;
};

} // namespace lancue::settings_ui
