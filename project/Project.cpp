#include "Project.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <stdexcept>

namespace {
constexpr qint64 maxProjectBytes = 4 * 1024 * 1024;
int integer(const QJsonObject &object, const char *key, int first, int last)
{
    const auto value = object.value(QLatin1StringView(key)).toInt(first - 1);
    if (value < first || value > last)
        throw std::runtime_error(key);
    return value;
}
}

Project openProject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > maxProjectBytes)
        throw std::runtime_error("project file");
    const auto object = QJsonDocument::fromJson(file.readAll()).object();
    integer(object, "version", 1, 1);
    Project project;
    project.bpm = integer(object, "bpm", 30, 300);
    project.beats = integer(object, "beats", 1, 16);
    project.denominator = integer(object, "denominator", 2, 16);
    if (project.denominator & (project.denominator - 1))
        throw std::runtime_error("meter");
    project.gain = integer(object, "gain", 0, 100);
    project.wave = object.value(QStringLiteral("wave")).toString();
    if (!project.wave.isEmpty())
        project.wave = QFileInfo(path).dir().absoluteFilePath(project.wave);
    const auto patterns = object.value(QStringLiteral("patterns")).toArray();
    if (patterns.empty() || patterns.size() > 64)
        throw std::runtime_error("patterns");
    project.patterns.clear();
    for (const auto value : patterns) {
        const auto form = value.toObject();
        haskap::Pattern pattern;
        pattern.swing = integer(form, "swing", 0, 100);
        const auto channels = form.value(QStringLiteral("channels")).toArray();
        if (channels.empty() || channels.size() > 32)
            throw std::runtime_error("channels");
        pattern.channels.clear();
        for (const auto entry : channels) {
            const auto row = entry.toObject();
            haskap::Channel channel;
            channel.name = row.value(QStringLiteral("name")).toString().left(80).toStdString();
            channel.voice = haskap::Voice(integer(row, "voice", 0, 3));
            channel.gain = integer(row, "gain", 0, 100);
            channel.pan = integer(row, "pan", -100, 100);
            channel.probability = integer(row, "probability", 0, 100);
            if (row.contains(QStringLiteral("cycleLength")))
                channel.cycleLength = integer(row, "cycleLength", 1, haskap::stepsPerBar);
            channel.mute = row.value(QStringLiteral("mute")).toBool();
            channel.solo = row.value(QStringLiteral("solo")).toBool();
            const auto notes = row.value(QStringLiteral("notes")).toArray();
            if (notes.size() > 128 * haskap::stepsPerBar)
                throw std::runtime_error("notes");
            for (const auto event : notes) {
                const auto note = event.toObject();
                haskap::Note eventNote{integer(note, "step", 0, haskap::stepsPerBar - 1),
                    integer(note, "pitch", 0, 127), integer(note, "length", 1, haskap::stepsPerBar),
                    integer(note, "velocity", 1, 127)};
                if (note.contains(QStringLiteral("probability")))
                    eventNote.probability = integer(note, "probability", 0, 100);
                if (note.contains(QStringLiteral("offset")))
                    eventNote.offset = integer(note, "offset", -40, 40);
                channel.notes.push_back(eventNote);
            }
            pattern.channels.push_back(std::move(channel));
        }
        project.patterns.push_back(std::move(pattern));
    }
    return project;
}

void saveProject(const QString &path, const Project &project)
{
    QJsonArray patterns;
    for (const auto &pattern : project.patterns) {
        QJsonArray channels;
        for (const auto &channel : pattern.channels) {
            QJsonArray notes;
            for (const auto &note : channel.notes)
                notes.append(QJsonObject{{"step", note.step}, {"pitch", note.pitch},
                    {"length", note.length}, {"velocity", note.velocity},
                    {"probability", note.probability}, {"offset", note.offset}});
            channels.append(QJsonObject{{"name", QString::fromStdString(channel.name)},
                {"voice", int(channel.voice)}, {"gain", channel.gain}, {"pan", channel.pan},
                {"probability", channel.probability}, {"cycleLength", channel.cycleLength},
                {"mute", channel.mute}, {"solo", channel.solo},
                {"notes", notes}});
        }
        patterns.append(QJsonObject{{"swing", pattern.swing}, {"channels", channels}});
    }
    const auto wave = project.wave.isEmpty() ? QString{} : QFileInfo(path).dir().relativeFilePath(project.wave);
    const QJsonObject data{{"version", 1}, {"bpm", project.bpm}, {"beats", project.beats},
        {"denominator", project.denominator}, {"gain", project.gain}, {"patterns", patterns}, {"wave", wave}};
    QSaveFile file(path);
    const auto bytes = QJsonDocument(data).toJson(QJsonDocument::Compact);
    if (bytes.size() > maxProjectBytes || !file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        throw std::runtime_error("project write");
}
