/* This code is from a github repostory called VideoPlayer-BackendProcessing-OpenGL (author @feritiro)
 * https://github.com/feritiro/VideoPlayer-BackendProcessing-OpenGL/blob/master/main.cpp
 */

#include "opengl_helper.hpp"
#include "center_logger.hpp"

#include <memory>
#include <windows.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// #include <iostream>
#include <spdlog/spdlog.h>

namespace VideoDecoder {
    namespace OpenGlHelper {
        static auto logger = CenterLogger::getLogger("OpenGlHelper");

        GLuint CreateTexture(int width, int height) {
            GLuint texID;
            glGenTextures(1, &texID);
            if (texID == 0) {
                logger->error("Error while generating gl textures");
                return 0;
            }
            glBindTexture(GL_TEXTURE_2D, texID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            GLenum glErr = glGetError();
            if (glErr != GL_NO_ERROR) {
                logger->error("Error from opengl : {}",glErr);
                glDeleteTextures(1, &texID);
                return 0;
            }
            return texID;
        }

        GLuint CreateSimpleShader() {
            const char* vs = R"(#version 330
            layout(location = 0) in vec2 pos;
            layout(location = 1) in vec2 texCoord;
            out vec2 TexCoord;
            void main() {
                TexCoord = texCoord;
                gl_Position = vec4(pos, 0.0, 1.0);
            })";

            const char* fs = R"(#version 330
            in vec2 TexCoord;
            out vec4 FragColor;
            uniform sampler2D tex;
            void main() {
                FragColor = texture(tex, TexCoord);
            })";

            auto compile = [](GLenum type, const char* src) -> GLuint {
                GLuint shader = glCreateShader(type);
                glShaderSource(shader, 1, &src, nullptr);
                glCompileShader(shader);
                GLint success;
                glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
                if (!success) {
                    char log[512];
                    glGetShaderInfoLog(shader, 512, nullptr, log);
                    logger->error("Error while compiling shader : {}",log);
                    glDeleteShader(shader);
                    return 0;
                }
                return shader;
                };

            GLuint vsID = compile(GL_VERTEX_SHADER, vs);
            if (vsID == 0) return 0;
            GLuint fsID = compile(GL_FRAGMENT_SHADER, fs);
            if (fsID == 0) {
                glDeleteShader(vsID);
                return 0;
            }
            GLuint program = glCreateProgram();
            glAttachShader(program, vsID);
            glAttachShader(program, fsID);
            glLinkProgram(program);

            GLint linkStatus;
            glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);
            if (!linkStatus) {
                char log[512];
                glGetProgramInfoLog(program, 512, nullptr, log);
                logger->error("Error while linking shader : {}",log);
                glDeleteShader(vsID);
                glDeleteShader(fsID);
                glDeleteProgram(program);
                return 0;
            }

            glDeleteShader(vsID);
            glDeleteShader(fsID);
            return program;
        }
    }
}