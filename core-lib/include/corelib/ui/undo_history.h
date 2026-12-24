#pragma once

#include <functional>
#include <vector>

#include <QString>

namespace lancue::ui {

// Session undo/redo. A step is a pair of closures that re-apply the old or
// the new value through the normal setters, so undo never needs its own
// protocol. Changes to the same `key` within kMergeWindowMs become one step
// (a slider drag is one undo, not fifty).
class UndoHistory {
public:
    static constexpr qint64 kMergeWindowMs = 1500;

    // `nowMs` is any monotonic millisecond clock; tests pass their own.
    void record(const QString& key, std::function<void()> undo, std::function<void()> redo, qint64 nowMs);

    bool canUndo() const { return !m_undo.empty(); }
    bool canRedo() const { return !m_redo.empty(); }
    // Run the step's closure; the closure must not call record().
    bool undo();
    bool redo();
    void clear();

private:
    struct Step {
        QString key;
        std::function<void()> undo;
        std::function<void()> redo;
        qint64 lastMs = 0;
    };
    std::vector<Step> m_undo;
    std::vector<Step> m_redo;
};

} // namespace lancue::ui
