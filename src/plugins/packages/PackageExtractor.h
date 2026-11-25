#pragma once

#include <QString>

namespace fourclip::plugin::packages {

class PluginPackage;

// Grava os arquivos de um pacote aberto numa pasta nova e vazia. Confere que cada caminho fica
// dentro dela, nunca sobrescreve nada e deixa executável (só para o dono) apenas o que o
// manifesto declara como executável; o resto fica legível só pelo dono.
class PackageExtractor
{
public:
    // Devolve o erro (traduzido) ou vazio se deu certo.
    static QString extract(const PluginPackage &package, const QString &directory);

private:
    PackageExtractor(const PluginPackage &package, const QString &root);

    QString run();
    QString writeFile(const QString &path, const QByteArray &data);
    QString targetFor(const QString &path) const;

    const PluginPackage &m_package;
    QString m_root;
};

} // namespace fourclip::plugin::packages
