// Teste de desempenho do ObsEngine (a peça fica em ObsPerformanceTest; aqui só a ligação, fora de
// ObsEngine.cpp para não crescer o motor).
#include "ObsEngine.h"
#include "ObsPerformanceTest.h"

namespace fourclip {

void ObsEngine::startPerformanceTest(const PerformanceTestRequest &request)
{
    if (!m_benchmark) {
        m_benchmark = {new ObsPerformanceTest(ObsPerformanceTest::reportingTo(this)),
                       [](ObsPerformanceTest *test) { delete test; }};
    }
    m_benchmark->start(request);
}

void ObsEngine::cancelPerformanceTest()
{
    if (m_benchmark)
        m_benchmark->cancel();
}

} // namespace fourclip
