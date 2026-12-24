#pragma once

#include <functional>

#include <QObject>
#include <QString>

namespace lancue::settings_ui {

// A place in the settings window: a page (a section or one of its submenus),
// and optionally one control on it.
struct NavEntry {
    QString pageId;
    QString controlId;

    bool operator==(const NavEntry& other) const { return pageId == other.pageId && controlId == other.controlId; }
};

// The one place that decides which page (and control) the window shows: the
// rail, Overview tiles, submenu rows, search results and the breadcrumb all
// go through here. There is no Back/Forward history; the way back is up the
// breadcrumb, from a control to its page and from a submenu to its section.
class NavigationController : public QObject {
    Q_OBJECT

public:
    explicit NavigationController(QObject* parent = nullptr) : QObject(parent) {}

    // Tells the controller how pages nest: pageId -> its section's id ("" for
    // a section itself). Set once the pages are known.
    void setParentLookup(std::function<QString(const QString&)> parentOf) { m_parentOf = std::move(parentOf); }

    // Show a page, or a control on a page.
    void navigate(const QString& pageId, const QString& controlId = {});
    // One level up: control -> its page, submenu -> its section.
    void up();
    bool canGoUp() const;
    // The section a page belongs to (itself for a top-level page).
    QString sectionOf(const QString& pageId) const;
    // Ancestors first, ending with `pageId` itself.
    QStringList pageChain(const QString& pageId) const;
    const NavEntry* current() const { return m_hasCurrent ? &m_current : nullptr; }

signals:
    void locationChanged(const lancue::settings_ui::NavEntry& entry);

private:
    QString parentOf(const QString& pageId) const { return m_parentOf ? m_parentOf(pageId) : QString(); }

    std::function<QString(const QString&)> m_parentOf;
    NavEntry m_current;
    bool m_hasCurrent = false;
};

} // namespace lancue::settings_ui
