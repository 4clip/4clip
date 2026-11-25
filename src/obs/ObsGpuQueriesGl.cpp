// Consultas de tempo do OpenGL no contexto da libobs (libobs-opengl no macOS e no Linux).
// Compilado como Objective-C++ no macOS, como o resto de src/obs.
#include "ObsGpuQueries.h"

#if defined(__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

namespace fourclip::ObsGpuQueries {

unsigned create()
{
    GLuint query = 0;
    glGenQueries(1, &query);
    return query;
}

void destroy(unsigned query)
{
    const GLuint id = query;
    glDeleteQueries(1, &id);
}

void begin(unsigned query)
{
    glBeginQuery(GL_TIME_ELAPSED, query);
}

void end()
{
    glEndQuery(GL_TIME_ELAPSED);
}

quint64 elapsedNs(unsigned query)
{
    GLint available = 0;
    glGetQueryObjectiv(query, GL_QUERY_RESULT_AVAILABLE, &available);
    if (!available)
        return 0;
    GLuint64 ns = 0;
    glGetQueryObjectui64v(query, GL_QUERY_RESULT, &ns);
    return ns;
}

} // namespace fourclip::ObsGpuQueries
