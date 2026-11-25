#include "LayerRules.h"

#include <QTest>

using namespace fourclip;

// LayerRules (aba Camadas): limite, input inexistente, o próprio input, repetido e ciclos.
class TestLayerRules : public QObject
{
    Q_OBJECT

private:
    static Input inputWith(InputId id, const QList<InputId> &layers = {})
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Input %1").arg(id);
        for (InputId layer : layers)
            input.layers.append(InputLayer{layer, {}});
        return input;
    }

    // Projeto com os inputs 1..count, sem camadas.
    static QList<Input> project(int count)
    {
        QList<Input> all;
        for (InputId id = 1; id <= count; ++id)
            all.append(inputWith(id));
        return all;
    }

private slots:
    void acceptsNoLayers()
    {
        QVERIFY(LayerRules::validate(inputWith(1), project(3)).isEmpty());
    }

    void acceptsValidLayers()
    {
        QVERIFY(LayerRules::validate(inputWith(1, {2, 3}), project(3)).isEmpty());
    }

    void acceptsUpToTheLimit()
    {
        QList<InputId> layers;
        for (InputId id = 2; id < 2 + InputLayer::MaxPerInput; ++id)
            layers.append(id);
        QVERIFY(LayerRules::validate(inputWith(1, layers), project(20)).isEmpty());
    }

    void rejectsMoreThanTheLimit()
    {
        QList<InputId> layers;
        for (InputId id = 2; id < 3 + InputLayer::MaxPerInput; ++id)
            layers.append(id);
        QVERIFY(!LayerRules::validate(inputWith(1, layers), project(20)).isEmpty());
    }

    void rejectsMissingInput()
    {
        QVERIFY(!LayerRules::validate(inputWith(1, {7}), project(3)).isEmpty());
    }

    void rejectsItself()
    {
        QVERIFY(!LayerRules::validate(inputWith(1, {1}), project(3)).isEmpty());
    }

    void rejectsRepeatedInput()
    {
        QVERIFY(!LayerRules::validate(inputWith(1, {2, 2}), project(3)).isEmpty());
    }

    void rejectsDirectCycle()
    {
        QList<Input> all = project(3);
        all[1] = inputWith(2, {1}); // 2 já tem 1 como camada
        QVERIFY(!LayerRules::validate(inputWith(1, {2}), all).isEmpty());
    }

    void rejectsDeepCycle()
    {
        QList<Input> all = project(4);
        all[1] = inputWith(2, {3});
        all[2] = inputWith(3, {4});
        all[3] = inputWith(4, {1}); // 1 -> 2 -> 3 -> 4 -> 1
        QVERIFY(!LayerRules::validate(inputWith(1, {2}), all).isEmpty());
    }

    void acceptsSharedLayerWithoutCycle()
    {
        QList<Input> all = project(4);
        all[1] = inputWith(2, {4});
        all[2] = inputWith(3, {4}); // 4 aparece em dois ramos, sem voltar a 1
        QVERIFY(LayerRules::validate(inputWith(1, {2, 3}), all).isEmpty());
    }

    // A versão nova de `input` substitui a antiga: tirar a camada que fechava o ciclo libera.
    void usesNewVersionOfInput()
    {
        QList<Input> all = project(2);
        all[0] = inputWith(1, {2}); // versão antiga: 1 tem 2
        QVERIFY(LayerRules::validate(inputWith(2, {1}), all).size() > 0);

        all[0] = inputWith(1); // agora 1 não tem camadas
        QVERIFY(LayerRules::validate(inputWith(2, {1}), all).isEmpty());

        // E a versão nova de 1 (com 2) não vê a antiga, que não tinha camadas.
        all[1] = inputWith(2, {1});
        QVERIFY(!LayerRules::validate(inputWith(1, {2}), all).isEmpty());
        QVERIFY(LayerRules::validate(inputWith(1), all).isEmpty());
    }

    // Um ciclo antigo entre outros inputs não trava a validação nem culpa este input.
    void ignoresCycleElsewhere()
    {
        QList<Input> all = project(3);
        all[1] = inputWith(2, {3});
        all[2] = inputWith(3, {2});
        QVERIFY(LayerRules::validate(inputWith(1, {2}), all).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestLayerRules)
#include "tst_layerrules.moc"
