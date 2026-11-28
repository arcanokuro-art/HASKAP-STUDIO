#include "ArrangementPreview.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

ArrangementPreview::ArrangementPreview(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ArrangementPreview::showPattern(const haskap::Pattern &pattern)
{
    wave_ = false;
    lanes_.clear();
    for (const auto &channel : pattern.channels) {
        auto &lane = lanes_.emplace_back();
        for (const auto &note : channel.notes) {
            if (note.step >= channel.cycleLength)
                continue;
            for (int step = note.step; step < haskap::stepsPerBar; step += channel.cycleLength)
                lane.push_back({step, note.pitch, note.length, note.velocity});
        }
    }
    update();
}

void ArrangementPreview::showAudio(const haskap::Audio &audio)
{
    wave_ = true;
    peaks_.assign(std::min<std::size_t>(512, audio.frames.size()), 0.0f);
    for (std::size_t index = 0; index < peaks_.size(); ++index) {
        const auto first = index * audio.frames.size() / peaks_.size();
        const auto end = (index + 1) * audio.frames.size() / peaks_.size();
        for (std::size_t frame = first; frame < end; ++frame) {
            const auto sample = audio.frames[frame];
            peaks_[index] = std::max({peaks_[index], std::abs(sample.left), std::abs(sample.right)});
        }
    }
    update();
}

void ArrangementPreview::setPosition(float value)
{
    if (position_ != value) {
        position_ = std::clamp(value, 0.0f, 1.0f);
        update();
    }
}

void ArrangementPreview::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const auto area = rect().adjusted(1, 1, -1, -1);
    const qreal stepWidth = qreal(area.width()) / haskap::stepsPerBar;
    painter.fillRect(area, QColor(QStringLiteral("#181c25")));
    painter.setPen(QColor(QStringLiteral("#292e39")));
    for (int step = 0; step <= haskap::stepsPerBar; ++step) {
        const auto x = int(area.left() + step * stepWidth);
        painter.drawLine(x, area.top(), x, area.bottom());
    }
    if (wave_) {
        painter.setPen(QColor(QStringLiteral("#536dfe")));
        const auto middle = area.center().y();
        for (std::size_t index = 0; index < peaks_.size(); ++index) {
            const int x = area.left() + int(index * area.width() / peaks_.size());
            const auto amplitude = int(peaks_[index] * area.height() * 0.42);
            painter.drawLine(x, middle - amplitude, x, middle + amplitude);
        }
    } else {
        const int laneHeight = std::clamp(area.height() / std::max(1, int(lanes_.size())), 9, 36);
        for (std::size_t index = 0; index < lanes_.size(); ++index) {
            const auto top = area.top() + int(index) * laneHeight;
            if (top + laneHeight > area.bottom())
                break;
            painter.setPen(QColor(QStringLiteral("#292e39")));
            painter.drawLine(area.left(), top + laneHeight, area.right(), top + laneHeight);
            for (const auto &note : lanes_[index]) {
                const auto length = std::min(haskap::stepsPerBar - note.step, note.length);
                QRectF block(area.left() + note.step * stepWidth + 1, top + 4,
                    std::max(1.0, length * stepWidth - 2), laneHeight - 5);
                painter.fillRect(block, QColor(QStringLiteral("#7c3aed")));
            }
        }
    }
    const auto playHead = area.left() + int(position_ * area.width());
    painter.setPen(QColor(QStringLiteral("#22c55e")));
    painter.drawLine(playHead, area.top(), playHead, area.bottom());
}
