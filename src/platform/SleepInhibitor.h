#pragma once

#include <QString>

#include <memory>

namespace fourclip {

// Porta para impedir que o computador entre em repouso (tela apagando no meio da transmissão).
// macOS: MacSleepInhibitor (asserção do IOKit); outras plataformas e testes: NullSleepInhibitor
// ou um falso.
class SleepInhibitor
{
public:
    virtual ~SleepInhibitor() = default;

    // Impede o repouso até release(). `reason` aparece para o sistema (pmset, Monitor de
    // Atividade). false se o sistema recusou ou a plataforma não sabe fazer.
    virtual bool inhibit(const QString &reason) = 0;
    virtual void release() = 0;
    virtual bool active() const = 0;
};

// Não faz nada: plataformas sem implementação ainda.
class NullSleepInhibitor final : public SleepInhibitor
{
public:
    bool inhibit(const QString &) override { return false; }
    void release() override {}
    bool active() const override { return false; }
};

// A do sistema: IOKit no macOS; a nula nas outras plataformas.
std::unique_ptr<SleepInhibitor> makeSystemSleepInhibitor();

} // namespace fourclip
