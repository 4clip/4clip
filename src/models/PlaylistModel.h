#pragma once

#include "Playlist.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// Itens da Playlist em ordem, com o que o painel desenha: número e nome do input, tempo e
// qual item a Playlist está mostrando agora. Quem decide as mudanças é o PlaylistController;
// aqui cada edição sai com os sinais exatos (inserção, remoção, movimento, papéis).
class PlaylistModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo PlaylistController")

public:
    enum Role {
        InputIdRole = Qt::UserRole + 1,
        NumberRole,   // número do input na grade
        NameRole,
        DurationRole, // texto "0:10" (o tempo do item; em Auto vale sem a duração do vídeo)
        CurrentRole,  // o item que a Playlist pôs no ar
        AutoRole,     // fica o tempo do vídeo
        VideoRole,    // o input é um vídeo (pode ficar em Auto)
        MediaDurationRole, // duração do vídeo, "2:14"; vazio enquanto o motor não informa
        DurationMsRole,    // o tempo do item em ms, para marcar o tempo escolhido no menu
    };

    explicit PlaylistModel(const InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Outra Playlist inteira (abrir preset): a única troca com reset.
    void setEntries(const QList<PlaylistEntry> &entries);
    void insert(int row, const PlaylistEntry &entry);
    void remove(int row);
    void move(int from, int to);
    // Tempo e Auto do item `row` (o input não muda).
    void setEntry(int row, const PlaylistEntry &entry);
    // -1: nenhum (Playlist parada).
    void setCurrent(int row);

private:
    void emitRoles(int row, const QList<int> &roles);
    void refreshInputs();
    void refreshMedia();

    const InputModel *m_inputs = nullptr;
    QList<PlaylistEntry> m_entries;
    int m_current = -1;
};

} // namespace fourclip
