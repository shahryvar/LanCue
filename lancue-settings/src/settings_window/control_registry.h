#pragma once

#include <vector>

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QWidget>

#include "app/view_strings.h"

namespace lancue::settings_ui {

// What one setting looks like to search and navigation. `pageId` + `controlId`
// is the control's permanent address: history, search results and Overview
// links all use it, so renaming a label never breaks them.
struct ControlDef {
    QString pageId;
    QString controlId;
    Str title;
    Str description = Str::Count_; // Count_ = none
    // Extra search words in both languages (English always included), so a
    // Persian-UI user can type "follower" and an English-UI user "فالوور".
    QStringList keywords;
    QPointer<QWidget> row;
};

class ControlRegistry : public QObject {
    Q_OBJECT

public:
    explicit ControlRegistry(QObject* parent = nullptr) : QObject(parent) {}

    void add(ControlDef def);
    const std::vector<ControlDef>& all() const { return m_defs; }
    const ControlDef* find(const QString& pageId, const QString& controlId) const;

private:
    std::vector<ControlDef> m_defs;
};

} // namespace lancue::settings_ui
