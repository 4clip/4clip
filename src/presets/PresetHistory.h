#pragma once

#include <QString>
#include <QStringList>

class QSettings;

namespace fourclip {

// O que o 4clip lembra entre execuções sobre presets: os abertos recentemente, qual
// abre sozinho ao iniciar (PC fixo da igreja) e se o salvamento automático está ligado.
// Guardado em QSettings; os testes passam um QSettings próprio.
class PresetHistory
{
public:
    static constexpr int MaxRecent = 12;

    explicit PresetHistory(QSettings *settings);

    QStringList recent() const;
    // Põe o caminho no topo dos recentes.
    void touch(const QString &path);
    void forget(const QString &path);

    QString autoOpen() const;
    void setAutoOpen(const QString &path); // vazio desliga

    bool autosave() const;
    void setAutosave(bool on);

private:
    QSettings *m_settings = nullptr;
};

} // namespace fourclip
