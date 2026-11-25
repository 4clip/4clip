#pragma once

#include <QObject>

namespace fourclip::biblia {

// O que o QML do plugin Bíblia recebe como `controller`: as versões em memória (para o
// BiblePicker e o VerseFinder), o painel de versões (downloads) e a leitura do preset.
class BibleController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *library READ library CONSTANT)  // LoadedVersions
    Q_PROPERTY(QObject *versions READ versions CONSTANT) // VersionsPanel
    Q_PROPERTY(QObject *hub READ hub CONSTANT)           // ReadingHub

public:
    // Os objetos que o QML lê; todos do plugin, vivos enquanto ele está ativo.
    struct Parts
    {
        QObject *library = nullptr;
        QObject *versions = nullptr;
        QObject *hub = nullptr;
    };

    explicit BibleController(const Parts &parts, QObject *parent = nullptr);

    QObject *library() const { return m_parts.library; }
    QObject *versions() const { return m_parts.versions; }
    QObject *hub() const { return m_parts.hub; }

private:
    Parts m_parts;
};

} // namespace fourclip::biblia
