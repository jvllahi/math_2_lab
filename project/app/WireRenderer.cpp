#include "WireRenderer.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <limits>
#include <stdexcept>
#include <string>

namespace cube_project {
namespace {

template <typename Function>
Function load(const char* name) {
    auto entry = SDL_GL_GetProcAddress(name);
    if (!entry) {
        throw std::runtime_error(std::string("OpenGL function unavailable: ") + name);
    }
    return reinterpret_cast<Function>(entry);
}

constexpr char vertexShader[] = R"(
#version 330 core
layout(location = 0) in vec4 clipPosition;
void main() {
    gl_Position = clipPosition;
}
)";

constexpr char fragmentShader[] = R"(
#version 330 core
out vec4 color;
void main() {
    color = vec4(0.47, 0.84, 0.97, 1.0);
}
)";

} // namespace

struct WireRenderer::Resources {
    PFNGLCREATESHADERPROC createShader = load<PFNGLCREATESHADERPROC>("glCreateShader");
    PFNGLSHADERSOURCEPROC shaderSource = load<PFNGLSHADERSOURCEPROC>("glShaderSource");
    PFNGLCOMPILESHADERPROC compileShader = load<PFNGLCOMPILESHADERPROC>("glCompileShader");
    PFNGLGETSHADERIVPROC getShader = load<PFNGLGETSHADERIVPROC>("glGetShaderiv");
    PFNGLGETSHADERINFOLOGPROC shaderLog = load<PFNGLGETSHADERINFOLOGPROC>("glGetShaderInfoLog");
    PFNGLDELETESHADERPROC deleteShader = load<PFNGLDELETESHADERPROC>("glDeleteShader");
    PFNGLCREATEPROGRAMPROC createProgram = load<PFNGLCREATEPROGRAMPROC>("glCreateProgram");
    PFNGLATTACHSHADERPROC attachShader = load<PFNGLATTACHSHADERPROC>("glAttachShader");
    PFNGLLINKPROGRAMPROC linkProgram = load<PFNGLLINKPROGRAMPROC>("glLinkProgram");
    PFNGLGETPROGRAMIVPROC getProgram = load<PFNGLGETPROGRAMIVPROC>("glGetProgramiv");
    PFNGLGETPROGRAMINFOLOGPROC programLog = load<PFNGLGETPROGRAMINFOLOGPROC>("glGetProgramInfoLog");
    PFNGLDELETEPROGRAMPROC deleteProgram = load<PFNGLDELETEPROGRAMPROC>("glDeleteProgram");
    PFNGLUSEPROGRAMPROC useProgram = load<PFNGLUSEPROGRAMPROC>("glUseProgram");
    PFNGLGENVERTEXARRAYSPROC genVertexArrays = load<PFNGLGENVERTEXARRAYSPROC>("glGenVertexArrays");
    PFNGLBINDVERTEXARRAYPROC bindVertexArray = load<PFNGLBINDVERTEXARRAYPROC>("glBindVertexArray");
    PFNGLDELETEVERTEXARRAYSPROC deleteVertexArrays = load<PFNGLDELETEVERTEXARRAYSPROC>("glDeleteVertexArrays");
    PFNGLGENBUFFERSPROC genBuffers = load<PFNGLGENBUFFERSPROC>("glGenBuffers");
    PFNGLBINDBUFFERPROC bindBuffer = load<PFNGLBINDBUFFERPROC>("glBindBuffer");
    PFNGLBUFFERDATAPROC bufferData = load<PFNGLBUFFERDATAPROC>("glBufferData");
    PFNGLDELETEBUFFERSPROC deleteBuffers = load<PFNGLDELETEBUFFERSPROC>("glDeleteBuffers");
    PFNGLVERTEXATTRIBPOINTERPROC vertexAttribPointer = load<PFNGLVERTEXATTRIBPOINTERPROC>("glVertexAttribPointer");
    PFNGLENABLEVERTEXATTRIBARRAYPROC enableVertexAttribArray =
        load<PFNGLENABLEVERTEXATTRIBARRAYPROC>("glEnableVertexAttribArray");

    GLuint program = 0, vertexArray = 0, buffer = 0;
    std::vector<GLfloat> lineVertices;

    ~Resources() {
        deleteBuffers(1, &buffer);
        deleteVertexArrays(1, &vertexArray);
        if (program) {
            deleteProgram(program);
        }
    }

    GLuint compile(GLenum type, const char* source) const {
        const GLuint shader = createShader(type);
        if (!shader) {
            throw std::runtime_error("Could not create an OpenGL shader.");
        }
        shaderSource(shader, 1, &source, nullptr);
        compileShader(shader);
        GLint compiled = 0;
        getShader(shader, GL_COMPILE_STATUS, &compiled);
        if (!compiled) {
            GLchar log[1024]{};
            shaderLog(shader, static_cast<GLsizei>(sizeof(log)), nullptr, log);
            deleteShader(shader);
            throw std::runtime_error(std::string("Shader compilation failed: ") + log);
        }
        return shader;
    }

    void init() {
        const GLuint vertex = compile(GL_VERTEX_SHADER, vertexShader);
        GLuint fragment = 0;
        try {
            fragment = compile(GL_FRAGMENT_SHADER, fragmentShader);
        } catch (...) {
            deleteShader(vertex);
            throw;
        }

        program = createProgram();
        if (program) {
            attachShader(program, vertex);
            attachShader(program, fragment);
            linkProgram(program);
        }
        deleteShader(vertex);
        deleteShader(fragment);
        if (!program) {
            throw std::runtime_error("Could not create an OpenGL program.");
        }
        GLint linked = 0;
        getProgram(program, GL_LINK_STATUS, &linked);
        if (!linked) {
            GLchar log[1024]{};
            programLog(program, static_cast<GLsizei>(sizeof(log)), nullptr, log);
            throw std::runtime_error(std::string("Shader linking failed: ") + log);
        }

        genVertexArrays(1, &vertexArray);
        genBuffers(1, &buffer);
        if (!vertexArray || !buffer) {
            throw std::runtime_error("Could not allocate the OpenGL line buffer.");
        }
        bindVertexArray(vertexArray);
        bindBuffer(GL_ARRAY_BUFFER, buffer);
        vertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
        enableVertexAttribArray(0);
        bindVertexArray(0);
        bindBuffer(GL_ARRAY_BUFFER, 0);
    }
};

WireRenderer::WireRenderer() : resources_(std::make_unique<Resources>()) {
    resources_->init();
}

WireRenderer::~WireRenderer() = default;

void WireRenderer::draw(const WireMesh& mesh, const std::vector<VertexStages>& frame) {
    if (mesh.edges.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) / 2) {
        throw std::length_error("Too many edges for one OpenGL draw.");
    }

    auto& gl = *resources_;
    gl.lineVertices.clear();
    for (const auto& edge : mesh.edges) {
        for (const std::size_t index : edge) {
            const Vec4& clip = frame.at(index).clip;
            for (std::size_t component = 0; component < 4; ++component) {
                gl.lineVertices.push_back(static_cast<GLfloat>(clip[component]));
            }
        }
    }

    gl.useProgram(gl.program);
    gl.bindVertexArray(gl.vertexArray);
    gl.bindBuffer(GL_ARRAY_BUFFER, gl.buffer);
    gl.bufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(gl.lineVertices.size() * sizeof(GLfloat)),
                  gl.lineVertices.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(gl.lineVertices.size() / 4));
    gl.bindVertexArray(0);
    gl.bindBuffer(GL_ARRAY_BUFFER, 0);
    gl.useProgram(0);
}

} // namespace cube_project
