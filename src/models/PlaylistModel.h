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
        DurationRole, // texto "0:10"
        CurrentRole,  // o item que a Playlist pôs no ar
    };

    explicit PlaylistModel(const InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Outra Playlist inteira (abrir preset): a única troca com reset.
    void setEntries(const QList<PlaylistEntry> &entries);
    void append(const PlaylistEntry &entry);
    void remove(int row);
    void move(int from, int to);
    void setDuration(int row, int durationMs);
    // -1: nenhum (Playlist parada).
    void setCurrent(int row);

private:
    void emitRoles(int row, const QList<int> &roles);
    void refreshInputs();

    const InputModel *m_inputs = nullptr;
    QList<PlaylistEntry> m_entries;
    int m_current = -1;
};

} // namespace fourclip
