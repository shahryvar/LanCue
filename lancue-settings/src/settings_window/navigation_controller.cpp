#include "settings_window/navigation_controller.h"

#include <QStringList>

namespace lancue::settings_ui {

void NavigationController::navigate(const QString& pageId, const QString& controlId) {
    m_current = {pageId, controlId};
    m_hasCurrent = true;
    // Emitted even for the place we are already at: a second search hit on
    // the same control should flash it again.
    emit locationChanged(m_current);
}

bool NavigationController::canGoUp() const {
    return m_hasCurrent && (!m_current.controlId.isEmpty() || !parentOf(m_current.pageId).isEmpty());
}

void NavigationController::up() {
    if (!canGoUp()) {
        return;
    }
    if (!m_current.controlId.isEmpty()) {
        navigate(m_current.pageId);
    } else {
        navigate(parentOf(m_current.pageId));
    }
}

QString NavigationController::sectionOf(const QString& pageId) const {
    const QString parent = parentOf(pageId);
    return parent.isEmpty() ? pageId : parent;
}

QStringList NavigationController::pageChain(const QString& pageId) const {
    const QString parent = parentOf(pageId);
    return parent.isEmpty() ? QStringList{pageId} : QStringList{parent, pageId};
}

} // namespace lancue::settings_ui
