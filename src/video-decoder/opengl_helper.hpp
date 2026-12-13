#pragma once

#include <memory>
#include <windows.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

namespace VideoDecoder {
    namespace OpenGlHelper {
        GLuint CreateTexture(int width, int height);
        GLuint CreateSimpleShader();

        struct GLBufferDeleter{
            void operator()(GLuint *buffer){
                glDeleteBuffers(1,buffer);
            }
        };
        using SP_GLBuffer = std::unique_ptr<GLuint,GLBufferDeleter>;
        struct GLVertexArrayDeleter{
            void operator()(GLuint *array){
                glDeleteVertexArrays(1,array);
            }
        };
        using SP_GLVertexArray = std::unique_ptr<GLuint,GLVertexArrayDeleter>;
        struct GLProgramDeleter{
            void operator()(GLuint *program){
                glDeleteProgram(*program);
            }
        };
        using SP_GLProgram = std::unique_ptr<GLuint,GLProgramDeleter>;
        struct GLTextureDeleter{
            void operator()(GLuint *texture){
                glDeleteTextures(1, texture);
            }
        };
        using SP_GLTexture = std::unique_ptr<GLuint,GLTextureDeleter>;
    }
}