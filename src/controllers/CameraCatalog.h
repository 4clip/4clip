#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// As câmeras do sistema para o "Adicionar input" e as propriedades. Regras:
//   - a lista é a da última leitura do motor (Engine::scanCameras; no ObsEngine, fora da thread
//     da interface, porque enumerar o DirectShow leva centenas de ms): ler `devices` nunca
//     enumera nada;
//   - refresh() pede outra leitura (o App pede ao iniciar, o diálogo ao abrir): uma placa ligada
//     depois aparece sem reiniciar o 4clip, e o diálogo abre na hora com a lista anterior;
//   - até a primeira leitura chegar, `scanned` é falso: lista vazia ainda não quer dizer
//     "nenhuma câmera";
//   - aparelhos com o mesmo nome (duas placas do mesmo modelo) aparecem numerados
//     ("USB Video (2)", DeviceLabels). O id é o do motor, que já diferencia os dois (no Windows,
//     "nome:caminho do aparelho"), então o preset grava o mesmo id de sempre;
//   - `changed` só sai quando a lista ou `scanned` mudam (ou o idioma, que muda o número).
class CameraCatalog : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo InputsController")

    // [{id, name}] na ordem do motor, com os nomes repetidos numerados.
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(bool scanned READ scanned NOTIFY changed)

public:
    explicit CameraCatalog(Engine *engine, QObject *parent = nullptr);

    QVariantList devices() const;
    // O mesmo que `devices`, para o C++.
    QList<DeviceInfo> list() const;
    bool scanned() const { return m_scanned; }
    // A câmera que o formulário escolhe sozinho: a primeira que nenhum id de `used` ocupa; todas
    // ocupadas, a primeira; sem câmeras, vazio. "default" (a câmera padrão do sistema, dos
    // modelos) ocupa a primeira da lista, que é a padrão no Windows e no Linux.
    QString firstFree(const QStringList &used) const;

    Q_INVOKABLE void refresh();
    // Idioma trocado: o número dos nomes repetidos é texto traduzido.
    void retranslate();

signals:
    void changed();

private:
    void take(const QList<DeviceInfo> &cameras);

    QPointer<Engine> m_engine;
    QList<DeviceInfo> m_cameras; // como o motor mandou (nome do aparelho, sem número)
    bool m_scanned = false;
};

} // namespace fourclip
