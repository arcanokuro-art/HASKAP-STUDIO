#pragma once

#include "composition/Pattern.h"

#include <QWidget>
#include <deque>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTableWidget;

class PatternEditor final : public QWidget {
    Q_OBJECT
public:
    PatternEditor(std::vector<haskap::Pattern> &patterns, QWidget *pianoHost, QWidget *parent = nullptr);
    int currentPattern() const;
    int currentChannel() const;
    void reset();
    void replaceChannelNotes(std::vector<haskap::Note> notes);
    void retranslate();

signals:
    void edited();

private:
    void remember();
    void applyHistory(bool undo);
    void refresh();
    void refreshPiano();
    void transformSelection(int semitones);
    void channelMenu(const QPoint &position);
    void pianoMenu(const QPoint &position);
    void setPianoCell(int row, int column, bool erase);
    haskap::Pattern &pattern();
    haskap::Channel &channel();

    struct Snapshot {
        std::vector<haskap::Pattern> patterns;
        int pattern;
        int channel;
    };

    std::vector<haskap::Pattern> &patterns_;
    std::deque<Snapshot> undo_;
    std::deque<Snapshot> redo_;
    QComboBox *patternsBox_{};
    QComboBox *voices_{};
    QComboBox *tool_{};
    QLineEdit *name_{};
    QSpinBox *gain_{};
    QSpinBox *pan_{};
    QSpinBox *probability_{};
    QSpinBox *swing_{};
    QSpinBox *velocity_{};
    QSpinBox *length_{};
    QCheckBox *mute_{};
    QCheckBox *solo_{};
    QTableWidget *steps_{};
    QTableWidget *piano_{};
    bool refreshing_{};
};
