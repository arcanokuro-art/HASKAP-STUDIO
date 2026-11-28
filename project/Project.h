#pragma once

#include "composition/Pattern.h"

#include <QString>

struct Project {
    int bpm{120};
    int beats{4};
    int denominator{4};
    int gain{75};
    std::vector<haskap::Pattern> patterns{haskap::Pattern{}};
    QString wave;
};

Project openProject(const QString &path);
void saveProject(const QString &path, const Project &project);
