#include "corelib/ui/undo_history.h"

#include <limits>

namespace lancue::ui {

void UndoHistory::record(const QString& key, std::function<void()> undo, std::function<void()> redo, qint64 nowMs) {
    m_redo.clear();
    if (!m_undo.empty() && !key.isEmpty()) {
        Step& top = m_undo.back();
        if (top.key == key && nowMs - top.lastMs <= kMergeWindowMs) {
            // Keep the original undo, take the newest redo.
            top.redo = std::move(redo);
            top.lastMs = nowMs;
            return;
        }
    }
    m_undo.push_back({key, std::move(undo), std::move(redo), nowMs});
}

bool UndoHistory::undo() {
    if (m_undo.empty()) {
        return false;
    }
    Step step = std::move(m_undo.back());
    m_undo.pop_back();
    step.undo();
    // A later change must not merge into a step that was just replayed.
    step.lastMs = std::numeric_limits<qint64>::min() / 2;
    m_redo.push_back(std::move(step));
    return true;
}

bool UndoHistory::redo() {
    if (m_redo.empty()) {
        return false;
    }
    Step step = std::move(m_redo.back());
    m_redo.pop_back();
    step.redo();
    m_undo.push_back(std::move(step));
    return true;
}

void UndoHistory::clear() {
    m_undo.clear();
    m_redo.clear();
}

} // namespace lancue::ui
