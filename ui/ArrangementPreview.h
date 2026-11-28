#pragma once

#include "engine/audio/Audio.h"

#include <QWidget>

class ArrangementPreview final : public QWidget {
    Q_OBJECT
public:
    explicit ArrangementPreview(QWidget *parent = nullptr);
    void showPattern(const haskap::Pattern &pattern);
    void showAudio(const haskap::Audio &audio);
    void setPosition(float value);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<float> peaks_;
    std::vector<std::vector<haskap::Note>> lanes_;
    bool wave_{};
    float position_{};
};
