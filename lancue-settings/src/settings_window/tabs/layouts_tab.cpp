#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

#include "corelib/ui/layout_color_palette.h"
#include "lancueui/fonts.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/controls/justified_label.h"
#include "settings_window/controls/swatch_row.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("layouts");

// One installed layout: its badge and name, and the color picker.
class LayoutRow : public QWidget {
    Q_OBJECT

public:
    LayoutRow(UiContext& context, const QString& layoutId, QWidget* parent = nullptr)
        : QWidget(parent), m_context(context), m_layoutId(layoutId), m_name(new QLabel(this)), m_swatches(new SwatchRow(context, this)) {
        auto* layout = new QHBoxLayout(this);
        layout->setSpacing(ui::tokens::kSpace3);
        layout->addSpacing(kBadgeWidth + 8); // the badge is painted here
        layout->addWidget(m_name, 1);
        layout->addWidget(m_swatches, 0, Qt::AlignVCenter);
        m_name->setWordWrap(true);
        connect(m_swatches, &SwatchRow::swatchChosen, this, [this](int swatch) { emit colorChosen(m_layoutId, swatch); });
        connect(&m_context, &UiContext::languageChanged, this, &LayoutRow::applyStyle);
        connect(&m_context, &UiContext::themeChanged, this, &LayoutRow::applyStyle);
        connect(&m_context, &UiContext::densityChanged, this, &LayoutRow::applyStyle);
        applyStyle();
    }

    void setSwatch(int swatch) {
        m_swatches->setSelected(swatch);
        update();
    }
    void setRowHeight(int h) {
        setFixedHeight(h);
    }

signals:
    void colorChosen(const QString& layoutId, int swatch);

protected:
    void paintEvent(QPaintEvent*) override {
        const ui::Palette& p = m_context.palette();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const int color = m_swatches->selected();
        painter.setPen(Qt::NoPen);
        painter.setBrush(color > 0 ? QColor(ui::layoutColorSwatchHex(color)) : p.surfaceSunken);
        const QRect badge(isRightToLeft() ? width() - ui::tokens::kSpace4 - kBadgeWidth : ui::tokens::kSpace4,
                          (height() - 26) / 2, kBadgeWidth, 26);
        painter.drawRoundedRect(badge, ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);
        painter.setFont(ui::makeFont(ui::tokens::kCaption, ui::FontWeight::SemiBold, i18n::AppLanguage::English));
        painter.setPen(color > 0 ? QColor(Qt::white) : p.textPrimary);
        painter.drawText(badge, Qt::AlignCenter, i18n::layoutBadgeCode(m_layoutId));
    }

private:
    static constexpr int kBadgeWidth = 40;

    void applyStyle() {
        layout()->setContentsMargins(ui::tokens::kSpace4, 0, ui::tokens::kSpace4, 0);
        m_name->setText(i18n::layoutDisplayName(m_layoutId, m_context.language()));
        m_name->setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::Medium, m_context.language()));
        QPalette palette = m_name->palette();
        palette.setColor(QPalette::WindowText, m_context.palette().textPrimary);
        m_name->setPalette(palette);
        m_name->setAlignment((m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter | Qt::AlignAbsolute);
        m_swatches->setAccessibleName(i18n::layoutDisplayName(m_layoutId, m_context.language()) + QStringLiteral(", ") +
                                      text(Str::LayoutColor, m_context.language()));
        update();
    }

    UiContext& m_context;
    QString m_layoutId;
    QLabel* m_name;
    SwatchRow* m_swatches;
};

class LayoutsPage : public QWidget {
public:
    explicit LayoutsPage(PageContext& context) : m_context(context), m_note(new JustifiedLabel(this)) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        m_note->setWordWrap(true);
        layout->addWidget(m_note);

        m_card = new SettingsCard(m_context.ui, this);
        layout->addWidget(m_card);
        layout->addStretch(1);

        // A registry entry so search finds the colors; it points at the page.
        registerSearchEntry();

        connect(&m_context.ui, &UiContext::languageChanged, this, &LayoutsPage::refresh);
        connect(&m_context.ui, &UiContext::themeChanged, this, &LayoutsPage::refresh);
        connect(&m_context.ui, &UiContext::densityChanged, this, &LayoutsPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &LayoutsPage::refreshColors);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, [this]() {
            if (m_context.client.connectionState() == ConnectionState::Connected) {
                requestLayouts();
            }
            refresh();
        });
        requestLayouts();
        refresh();
    }

private:
    // A hidden stand-in row so the controls registry knows about this page's
    // one setting; search jumps to the page and the row is not shown.
    void registerSearchEntry() {
        auto* stand = new QWidget(this);
        stand->hide();
        stand->setProperty("searchOnly", true);
        m_context.controls.add({kPage, QStringLiteral("colors"), Str::LayoutColor, Str::LayoutsIntro,
                                {QStringLiteral("layout keyboard language color colour swatch badge persian english رنگ چیدمان کیبورد زبان")},
                                stand});
    }

    void requestLayouts() {
        m_loading = true;
        m_context.client.requestInstalledLayouts([this](const QStringList& layouts) {
            m_loading = false;
            m_layouts = layouts;
            m_loaded = true;
            refresh();
        });
    }

    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        m_note->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, lang));
        QPalette palette = m_note->palette();
        palette.setColor(QPalette::WindowText, m_context.ui.palette().textSecondary);
        m_note->setPalette(palette);
        m_note->setAlignment((m_context.ui.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop | Qt::AlignAbsolute);

        qDeleteAll(m_rows);
        m_rows.clear();

        if (!m_loaded) {
            m_note->setText(text(Str::LayoutsLoading, lang));
            m_card->hide();
            return;
        }
        if (m_layouts.isEmpty()) {
            m_note->setText(text(Str::LayoutsUnavailable, lang));
            m_card->hide();
            return;
        }
        m_note->setText(m_layouts.size() == 1 ? text(Str::LayoutsOne, lang) : text(Str::LayoutsIntro, lang));
        m_card->show();

        // Many layouts get slimmer rows, as the design spec asks.
        int rowHeight = 56;
        if (m_context.ui.density() == ui::tokens::Density::Compact) {
            rowHeight = 48;
        } else if (m_context.ui.density() == ui::tokens::Density::Tight) {
            rowHeight = 44;
        }
        if (m_layouts.size() >= 5) {
            rowHeight = qMin(rowHeight, 44);
        }
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;
        for (const QString& id : m_layouts) {
            auto* row = new LayoutRow(m_context.ui, id, m_card);
            row->setRowHeight(rowHeight);
            row->setEnabled(online);
            connect(row, &LayoutRow::colorChosen, this, [this](const QString& layoutId, int swatch) {
                m_context.client.setLayoutColor(layoutId, swatch);
            });
            m_card->addRow(row);
            m_rows.append(row);
        }
        refreshColors();
    }

    void refreshColors() {
        const auto& assignments = m_context.client.settings().layoutColorAssignments;
        for (int i = 0; i < m_rows.size() && i < m_layouts.size(); ++i) {
            m_rows.at(i)->setSwatch(assignments.value(m_layouts.at(i), 0));
        }
    }

    PageContext& m_context;
    QLabel* m_note;
    SettingsCard* m_card = nullptr;
    QList<LayoutRow*> m_rows;
    QStringList m_layouts;
    bool m_loading = false;
    bool m_loaded = false;
};

const PageRegistrar kLayouts{{kPage, Str::RailLayouts, ui::IconId::Palette, 50, false,
                              [](PageContext& context) -> QWidget* { return new LayoutsPage(context); }}};

} // namespace

} // namespace lancue::settings_ui

#include "layouts_tab.moc"
