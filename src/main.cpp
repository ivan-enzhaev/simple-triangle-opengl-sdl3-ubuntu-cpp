#define SDL_MAIN_USE_CALLBACKS 1

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <glad/glad.h>

#include <array>
#include <iostream>

struct AppState
{
    SDL_Window *window = nullptr;
    SDL_GLContext gl_context = nullptr;
    GLuint shader_program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
};

constexpr int WIN_WIDTH = 280;
constexpr int WIN_HEIGHT = 280;

static const char *vertex_shader_source =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "}\n";

static const char *fragment_shader_source =
    "#version 330 core\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "    FragColor = vec4(1.0, 0.5, 0.0, 1.0); // Orange color\n"
    "}\n";

static GLuint CompileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        std::array<char, 512> info_log {};
        glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
        std::cerr << "SHADER COMPILATION ERROR:\n"
                  << info_log.data() << '\n';
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static GLuint CreateShaderProgram(const char *vs_src, const char *fs_src)
{
    GLuint vs = CompileShader(GL_VERTEX_SHADER, vs_src);
    if (!vs)
        return 0;

    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fs_src);
    if (!fs)
    {
        glDeleteShader(vs);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        std::array<char, 512> info_log {};
        glGetProgramInfoLog(program, static_cast<GLsizei>(info_log.size()), nullptr, info_log.data());
        std::cerr << "PROGRAM LINKING ERROR:\n"
                  << info_log.data() << '\n';
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

SDL_AppResult SDL_AppInit(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[])
{
    auto *state = new AppState {};
    *appstate = state;

    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, "60");

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return SDL_APP_FAILURE;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    state->window = SDL_CreateWindow("OpenGL 3.3 Triangle", WIN_WIDTH, WIN_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!state->window)
    {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        return SDL_APP_FAILURE;
    }

    state->gl_context = SDL_GL_CreateContext(state->window);
    if (!state->gl_context)
    {
        std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << '\n';
        return SDL_APP_FAILURE;
    }

    if (!SDL_GL_MakeCurrent(state->window, state->gl_context))
    {
        std::cerr << "SDL_GL_MakeCurrent failed: " << SDL_GetError() << '\n';
        return SDL_APP_FAILURE;
    }

    if (!SDL_GL_SetSwapInterval(0))
    {
        std::cerr << "SDL_GL_SetSwapInterval failed: " << SDL_GetError() << '\n';
    }

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        return SDL_APP_FAILURE;
    }

    std::cout << "OpenGL Context ready: "
              << reinterpret_cast<const char *>(glGetString(GL_VERSION)) << '\n';

    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(state->window, &w, &h);
    if (w > 0 && h > 0)
    {
        glViewport(0, 0, w, h);
    }

    state->shader_program = CreateShaderProgram(vertex_shader_source, fragment_shader_source);
    if (!state->shader_program)
        return SDL_APP_FAILURE;

    constexpr std::array<float, 6> vertices = {
        0.0f, 0.5f,
        -0.5f, -0.5f,
        0.5f, -0.5f
    };

    glGenVertexArrays(1, &state->vao);
    glGenBuffers(1, &state->vbo);

    glBindVertexArray(state->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent([[maybe_unused]] void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }

    if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
    {
        if (event->window.data1 > 0 && event->window.data2 > 0)
        {
            glViewport(0, 0, event->window.data1, event->window.data2);
        }
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    auto *state = static_cast<AppState *>(appstate);
    if (!state || !state->gl_context)
    {
        return SDL_APP_CONTINUE;
    }

    if (SDL_GetWindowFlags(state->window) & SDL_WINDOW_MINIMIZED)
    {
        SDL_Delay(16);
        return SDL_APP_CONTINUE;
    }

    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(state->shader_program);
    glBindVertexArray(state->vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    SDL_GL_SwapWindow(state->window);

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, [[maybe_unused]] SDL_AppResult result)
{
    if (auto *state = static_cast<AppState *>(appstate))
    {
        if (state->gl_context)
        {
            if (state->vao)
                glDeleteVertexArrays(1, &state->vao);
            if (state->vbo)
                glDeleteBuffers(1, &state->vbo);
            if (state->shader_program)
                glDeleteProgram(state->shader_program);

            SDL_GL_DestroyContext(state->gl_context);
        }

        if (state->window)
            SDL_DestroyWindow(state->window);

        delete state;
    }

    SDL_Quit();
}
