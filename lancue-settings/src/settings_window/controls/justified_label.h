#pragma once

#include <QLabel>

namespace lancue::settings_ui {

// A wrapping label whose text is justified: every line but the last reaches
// both edges of the label, by widening the gaps between words equally (the
// last line starts on the start side, whichever way the app runs). Lines
// break exactly where a QLabel breaks them, across the label's full width, so
// the size and height-for-width are the ordinary QLabel's and only the
// painting differs.
//
// A line whose gaps would have to grow by more than about a character's width
// is left as it is: stretching it that far makes holes in the text.
//
// Done by hand rather than with QTextOption::AlignJustify: that put all the
// extra space of a line that mixes Persian and a Latin word ("LanCue ...")
// in one gap.
class JustifiedLabel : public QLabel {
public:
    explicit JustifiedLabel(QWidget* parent = nullptr) : QLabel(parent) {}

protected:
    void paintEvent(QPaintEvent* event) override;
};

} // namespace lancue::settings_ui
