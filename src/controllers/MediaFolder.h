#pragma once

#include <QString>

namespace fourclip {

// Pasta padrão de mídia (Configurações › Geral): de onde os seletores de vídeo, imagem, lista e
// slides abrem. Guarda a escolha do operador e cai na pasta do sistema quando ela não existe
// mais (disco externo desconectado, pasta apagada). Sem QObject: o AppPreferencesController
// mostra e guarda.
class MediaFolder
{
public:
    // `fallback`: a pasta do sistema (Filmes, ou Documentos). Os testes passam uma temporária.
    explicit MediaFolder(QString fallback);

    // Filmes do usuário; sem ela, Documentos.
    static QString systemDefault();

    // Escolha do operador (vazio = a do sistema).
    void choose(const QString &path) { m_chosen = path; }
    QString chosen() const { return m_chosen; }

    // Pasta que dá para listar e abrir (existe, com permissão de leitura e de entrada).
    static bool isUsable(const QString &path);

    // A que vale agora: a escolhida, se dá para usar; senão a do sistema. Lida na hora: um disco
    // externo que saiu ou voltou já conta.
    QString path() const;
    // Escolhida e não dá mais para usar (o operador precisa saber que caiu na do sistema).
    bool missing() const;
    // Escolhida, existe, mas sem permissão (chmod, volume de rede montado com outra conta).
    bool unreadable() const;
    // Para mostrar: a pasta pessoal vira "~" ("~/Movies/4clip").
    QString label() const;
    // Espaço livre no disco da pasta, em GB (1000³, como o Finder); -1 se não dá para ler.
    int freeGigabytes() const;

private:
    QString m_fallback;
    QString m_chosen;
};

} // namespace fourclip
