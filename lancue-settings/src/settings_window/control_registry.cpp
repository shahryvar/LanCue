#include "settings_window/control_registry.h"

namespace lancue::settings_ui {

void ControlRegistry::add(ControlDef def) {
    m_defs.push_back(std::move(def));
}

const ControlDef* ControlRegistry::find(const QString& pageId, const QString& controlId) const {
    for (const ControlDef& def : m_defs) {
        if (def.pageId == pageId && def.controlId == controlId) {
            return &def;
        }
    }
    return nullptr;
}

} // namespace lancue::settings_ui
