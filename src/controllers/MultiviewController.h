#pragma once

#include "Multiview.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
struct Input;
class MultiviewModel;
class SwitcherController;
struct MultiviewCell;

// Multiview: layout, o que cada quadro mostra e o que aparece por cima (relógio, tally, nomes).
// O tally segue o switcher: borda vermelha no que está no ar, verde no que está no preview.
class MultiviewController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("MultiviewModel.h")

    Q_PROPERTY(QString layout READ layout NOTIFY layoutChanged) // "2x2" | "3x3" | "1+7"
    Q_PROPERTY(int gridSize READ gridSize NOTIFY layoutChanged)
    Q_PROPERTY(fourclip::MultiviewModel *cells READ cells CONSTANT)
    // Chave da fonte de cada quadro (OutputSource::key()), na ordem dos quadros.
    Q_PROPERTY(QStringList cellSources READ cellSources NOTIFY cellSourcesChanged)
    // Fontes de um quadro (sem o próprio multiview): ver OutputSourceChoices.
    Q_PROPERTY(QVariantList sources READ sources NOTIFY sourcesChanged)
    Q_PROPERTY(bool clock READ clock NOTIFY optionsChanged)
    Q_PROPERTY(bool tally READ tally NOTIFY optionsChanged)
    Q_PROPERTY(bool names READ names NOTIFY optionsChanged)
    Q_PROPERTY(bool meters READ meters NOTIFY optionsChanged)

public:
    MultiviewController(const InputModel *inputs, const SwitcherController *switcher, QObject *parent = nullptr);

    void reset(const MultiviewSettings &settings);
    const MultiviewSettings &settings() const { return m_settings; }

    QString layout() const { return MultiviewSettings::layoutKey(m_settings.layout); }
    int gridSize() const { return MultiviewSettings::gridSize(m_settings.layout); }
    MultiviewModel *cells() const { return m_model; }
    QStringList cellSources() const { return m_cellSources; }
    QVariantList sources() const;
    bool clock() const { return m_settings.clock; }
    bool tally() const { return m_settings.tally; }
    bool names() const { return m_settings.names; }
    bool meters() const { return m_settings.meters; }

    // Chave ou índice inválidos são ignorados.
    Q_INVOKABLE void setLayout(const QString &key);
    Q_INVOKABLE void setCellSource(int index, const QString &key);
    // option: "clock" | "tally" | "names" | "meters".
    Q_INVOKABLE void setOption(const QString &option, bool on);
    Q_INVOKABLE void restoreDefaults();

signals:
    void layoutChanged();
    void sourcesChanged();
    void cellSourcesChanged();
    void optionsChanged();

private:
    QList<InputId> inputIds() const;
    void dropMissingInputs();
    void refresh();
    MultiviewCell cellFor(const OutputSource &source, int index) const;
    void applyMeter(MultiviewCell &cell, const Input *input) const;

    const InputModel *m_inputs = nullptr;
    QPointer<const SwitcherController> m_switcher;
    MultiviewModel *m_model = nullptr;
    MultiviewSettings m_settings;
    QStringList m_cellSources;
};

} // namespace fourclip
