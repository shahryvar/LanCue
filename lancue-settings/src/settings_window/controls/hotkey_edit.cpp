#include "settings_window/controls/hotkey_edit.h"

#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRegularExpression>

#include "app/view_strings.h"
#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {

constexpr int kRecordingTimeoutMs = 10000;
constexpr int kWidth = 232;
constexpr int kCapGap = 4;

bool isModifierOnly(int key) {
    return key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt || key == Qt::Key_Meta ||
           key == Qt::Key_AltGr || key == Qt::Key_Super_L || key == Qt::Key_Super_R || key == Qt::Key_CapsLock ||
           key == Qt::Key_NumLock || key == Qt::Key_ScrollLock;
}

constexpr Qt::KeyboardModifiers kModifierMask = Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier | Qt::MetaModifier;

} // namespace

HotkeyEdit::HotkeyEdit(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    // Keycaps are physical keys: left-to-right in every language.
    setLayoutDirection(Qt::LeftToRight);
    m_idleTimer.setSingleShot(true);
    m_idleTimer.setInterval(kRecordingTimeoutMs);
    connect(&m_idleTimer, &QTimer::timeout, this, &HotkeyEdit::cancelRecording);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::densityChanged, this, [this]() {
        updateGeometry();
        update();
    });
}

int HotkeyEdit::capHeight() const {
    return m_context.density() == ui::tokens::Density::Tight ? 28 : 32;
}

QSize HotkeyEdit::sizeHint() const {
    return QSize(kWidth, capHeight() + 4);
}

QString HotkeyEdit::recordingHint() const {
    return text(Str::HkRecordHint, m_context.language());
}

void HotkeyEdit::setCombo(const std::optional<platform::HotkeyCombo>& combo) {
    m_combo = combo;
    m_rejected = false;
    const QString name = combo ? combo->toString() : text(Str::HkNotSet, m_context.language());
    setAccessibleDescription(name);
    update();
}

void HotkeyEdit::setChecking(bool checking) {
    // Not disabled: a disabled widget would hand the focus to the next row,
    // and the user, not the app, chooses which shortcut to change next.
    m_checking = checking;
    update();
}

void HotkeyEdit::setRejected(bool rejected) {
    m_rejected = rejected;
    update();
}

void HotkeyEdit::startRecording() {
    if (m_recording || m_checking || !isEnabled()) {
        return;
    }
    m_recording = true;
    m_rejected = false;
    m_held = Qt::NoModifier;
    setFocus(Qt::OtherFocusReason);
    m_idleTimer.start();
    emit recordingChanged(true);
    update();
}

void HotkeyEdit::stopRecording() {
    if (!m_recording) {
        return;
    }
    m_recording = false;
    m_idleTimer.stop();
    m_held = Qt::NoModifier;
    emit recordingChanged(false);
    update();
}

void HotkeyEdit::cancelRecording() {
    stopRecording();
}

bool HotkeyEdit::event(QEvent* event) {
    if (m_recording) {
        // While recording, every key (Ctrl+Z, Ctrl+K, Tab...) belongs to us,
        // not to a window shortcut. Tab is the exception: it leaves the field.
        if (event->type() == QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        if (event->type() == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent*>(event)->key();
            if (key == Qt::Key_Tab || key == Qt::Key_Backtab) {
                stopRecording();
                return QWidget::event(event);
            }
        }
        if (event->type() == QEvent::WindowDeactivate) {
            stopRecording();
        }
    }
    return QWidget::event(event);
}

void HotkeyEdit::keyPressEvent(QKeyEvent* event) {
    if (!m_recording) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
            startRecording();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }
    if (event->isAutoRepeat()) {
        return;
    }
    const int key = event->key();
    if (key == Qt::Key_Escape) {
        stopRecording();
        return;
    }
    if (isModifierOnly(key)) {
        m_held = event->modifiers() & kModifierMask;
        update();
        return;
    }

    const Qt::KeyboardModifiers modifiers = event->modifiers() & kModifierMask;
    const auto physical = ui::physicalKeyFromNative(ui::nativeKeyboardNumbering(), event->nativeVirtualKey(),
                                                    event->nativeScanCode());
    stopRecording();
    if (!physical) {
        emit keyRejected(ui::HotkeyIssue::UnsupportedKey);
        return;
    }
    emit captured(platform::HotkeyCombo{modifiers, *physical});
}

void HotkeyEdit::keyReleaseEvent(QKeyEvent* event) {
    if (m_recording && isModifierOnly(event->key())) {
        m_held = event->modifiers() & kModifierMask;
        update();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void HotkeyEdit::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (m_recording) {
            cancelRecording();
        } else {
            startRecording();
        }
    }
}

void HotkeyEdit::focusOutEvent(QFocusEvent* event) {
    stopRecording();
    update();
    QWidget::focusOutEvent(event);
}

QStringList HotkeyEdit::heldLabels() const {
    return ui::keycapLabels(platform::HotkeyCombo{m_held, Qt::Key_unknown}).filter(QRegularExpression(QStringLiteral("^(Ctrl|Alt|Shift|Meta|Win|Cmd)$")));
}

void HotkeyEdit::drawCaps(QPainter& painter, const QStringList& labels, const QRect& area) const {
    const ui::Palette& p = m_context.palette();
    const QFont font = ui::makeFont(ui::tokens::kCaption, ui::FontWeight::SemiBold, i18n::AppLanguage::English);
    painter.setFont(font);
    const QFontMetrics metrics(font);
    int x = area.left();
    for (const QString& label : labels) {
        const int w = qMax(capHeight(), metrics.horizontalAdvance(label) + 20);
        const QRect cap(x, area.top() + (area.height() - capHeight()) / 2, w, capHeight());
        painter.setPen(QPen(p.borderControl, 1));
        painter.setBrush(p.surfaceKeycap);
        painter.drawRoundedRect(QRectF(cap).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);
        painter.setPen(p.textPrimary);
        painter.drawText(cap, Qt::AlignCenter, label);
        x += w + kCapGap;
    }
}

void HotkeyEdit::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);
    const i18n::AppLanguage lang = m_context.language();

    const QRect frame = rect().adjusted(1, 1, -1, -1);
    if (m_recording || m_rejected || hasFocus()) {
        painter.setPen(QPen(m_rejected ? p.statusDanger : p.accent, 2));
        painter.setBrush(m_recording ? p.surfaceField : Qt::NoBrush);
        painter.drawRoundedRect(QRectF(frame), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
    }
    const QRect inner = frame.adjusted(6, 0, -6, 0);

    if (m_recording) {
        const QStringList held = heldLabels();
        if (held.isEmpty()) {
            painter.setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, lang));
            painter.setPen(p.textSecondary);
            painter.setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
            painter.drawText(inner, Qt::AlignVCenter | Qt::AlignAbsolute | (m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft),
                             text(Str::HkRecording, lang));
        } else {
            drawCaps(painter, held, inner);
        }
        return;
    }
    if (m_checking) {
        painter.setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, lang));
        painter.setPen(p.textSecondary);
        painter.drawText(inner, Qt::AlignVCenter | Qt::AlignAbsolute | (m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft),
                         text(Str::HkChecking, lang));
        return;
    }
    if (!m_combo) {
        painter.setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, lang));
        painter.setPen(p.textSecondary);
        painter.drawText(inner, Qt::AlignVCenter | Qt::AlignAbsolute | (m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft),
                         text(Str::HkNotSet, lang));
        return;
    }
    drawCaps(painter, ui::keycapLabels(*m_combo), inner);
}

} // namespace lancue::settings_ui
