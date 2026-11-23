#pragma once

#include <QLibrary>
#include <QString>

namespace take::test {

// Configura e inspeciona o runtime falso do NDI (FakeNdiRuntime.cpp) pelas funções
// take_fake_ndi_*. Abre a mesma biblioteca que o NdiRuntime abre (mesmo caminho: o dlopen devolve
// a imagem já carregada), então os dois veem o mesmo estado. Enquanto este objeto vive, a
// biblioteca fica carregada.
class FakeNdiControl
{
public:
    explicit FakeNdiControl(const QString &path)
        : m_library(path)
    {
        m_loaded = m_library.load();
    }

    bool loaded() const { return m_loaded; }
    void reset() { call<void (*)()>("take_fake_ndi_reset"); }
    void setCpuSupported(bool supported) { call<void (*)(bool)>("take_fake_ndi_set_cpu_supported", supported); }
    int initializeCalls() { return call<int (*)()>("take_fake_ndi_initialize_calls"); }
    int destroyCalls() { return call<int (*)()>("take_fake_ndi_destroy_calls"); }

private:
    template<typename Fn, typename... Args>
    auto call(const char *name, Args... args)
    {
        const auto function = reinterpret_cast<Fn>(m_library.resolve(name));
        Q_ASSERT(function);
        return function(args...);
    }

    QLibrary m_library;
    bool m_loaded = false;
};

} // namespace take::test
