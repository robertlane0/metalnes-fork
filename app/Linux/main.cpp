#include <assert.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <vector>
#include <string>

#if __linux__ || __APPLE__
#include <pthread.h>
#endif

#include <GL/glew.h>
#include <SDL.h>

#include "Core/File.h"
#include "Core/Path.h"
#include "Application.h"
#include "imgui_support.h"
#include "imgui.h"
#include "render/context.h"
#include "render/gles/context_gles.h"


void SetCurrentThreadName(const char* threadName)
{
#if __linux__
    pthread_setname_np(pthread_self(), threadName); // For GDB.
#elif __APPLE__
    pthread_setname_np(threadName); // For GDB.
#endif
}


static bool s_quit = false;
static int s_mouse_wheel = 0;
static int s_mouse_wheel_h = 0;


static bool LoadTexture(const char *path, render::gles::GLTextureInfo &info)
{
    return false;
}


static void UpdateImGuiInput()
{
    ImGuiIO &io = ImGui::GetIO();

    int mx = 0;
    int my = 0;
    Uint32 buttons = SDL_GetMouseState(&mx, &my);

    io.MousePos = ImVec2((float)mx, (float)my);
    io.MouseDown[0] = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
    io.MouseDown[1] = (buttons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
    io.MouseDown[2] = (buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE)) != 0;
    io.MouseWheel += (float)s_mouse_wheel;
    io.MouseWheelH += (float)s_mouse_wheel_h;
    s_mouse_wheel = 0;
    s_mouse_wheel_h = 0;
}


static void ProcessEvent(const SDL_Event &event)
{
    ImGuiIO &io = ImGui::GetIO();

    switch (event.type)
    {
        case SDL_QUIT:
            s_quit = true;
            break;

        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                s_quit = true;
            break;

        case SDL_KEYDOWN:
        case SDL_KEYUP:
        {
            int key = event.key.keysym.scancode;
            if (key > 0 && key < IM_ARRAYSIZE(io.KeysDown))
                io.KeysDown[key] = (event.type == SDL_KEYDOWN);

            SDL_Keymod mod = SDL_GetModState();
            io.KeyShift = (mod & KMOD_SHIFT) != 0;
            io.KeyCtrl = (mod & KMOD_CTRL) != 0;
            io.KeyAlt = (mod & KMOD_ALT) != 0;
            io.KeySuper = (mod & KMOD_GUI) != 0;
            break;
        }

        case SDL_TEXTINPUT:
            io.AddInputCharactersUTF8(event.text.text);
            break;

        case SDL_MOUSEWHEEL:
            s_mouse_wheel += event.wheel.y;
            s_mouse_wheel_h += event.wheel.x;
            break;

        default:
            break;
    }
}


static void UpdateDisplayInfo(render::ContextPtr context, SDL_Window *window)
{
    int window_width = 0;
    int window_height = 0;
    int drawable_width = 0;
    int drawable_height = 0;

    SDL_GetWindowSize(window, &window_width, &window_height);
    SDL_GL_GetDrawableSize(window, &drawable_width, &drawable_height);

    if (window_width <= 0 || window_height <= 0)
        return;

    render::DisplayInfo info;
    info.size = Size2D(drawable_width, drawable_height);
    info.format = render::PixelFormat::RGBA8Unorm;
    info.refreshRate = 60.0f;
    info.scale = (float)drawable_width / (float)window_width;
    info.samples = 1;
    info.maxEDR = 1.0f;

    context->SetDisplayInfo(info);
}


int main(int argc, const char *argv[])
{
    std::string resource_dir = "./";
    std::string user_dir = ".metalnes/";
    render::ContextPtr context = nullptr;

    Core::Directory::Create(user_dir);

    std::vector<std::string> args;
    for (int i = 1; i < argc; i++)
        args.push_back(std::string(argv[i]));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
    {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    SDL_Window *window = SDL_CreateWindow("MetalNES",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          1024, 768,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window)
    {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    if (!gl_context)
    {
        printf("SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    glewExperimental = GL_TRUE;
    GLenum glew_result = glewInit();
    if (glew_result != GLEW_OK)
    {
        printf("glewInit failed: %s\n", glewGetErrorString(glew_result));
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    glGetError(); // clear the error GLEW can generate on some drivers

    context = render::gles::GLCreateContext(LoadTexture);
    context->SetAssetDir(resource_dir);

    UpdateDisplayInfo(context, window);

    AppInit(context, resource_dir, user_dir, args);

    while (!s_quit && !AppShouldQuit())
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            ProcessEvent(event);

        UpdateImGuiInput();
        UpdateDisplayInfo(context, window);

        context->NextFrame();
        AppRender(context);
        SDL_GL_SwapWindow(window);
    }

    AppShutdown();

    context = nullptr;
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
