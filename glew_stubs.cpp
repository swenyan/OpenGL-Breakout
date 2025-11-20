// Minimal GLEW stubs for environments without the GLEW library.
// This allows the project to link on macOS using the system OpenGL
// framework without depending on an external GLEW binary.

#include <GL/glew.h>

GLboolean glewExperimental = GL_TRUE;

GLenum glewInit(void)
{
    // On macOS, OpenGL functions are provided by the system
    // framework, so we can safely treat initialization as a no-op.
    return GLEW_OK;
}


