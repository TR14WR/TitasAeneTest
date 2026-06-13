#include "Renderer.h"
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "AndroidOut.h"
#include "NativeConfig.h"
#include "RendererShaders.h"
#include "Shader.h"
#include "Utility.h"

#define PRINT_GL_STRING(s) {aout << #s": "<< glGetString(s) << std::endl;}
#define PRINT_GL_STRING_AS_LIST(s) { \
std::istringstream extensionStream((const char *) glGetString(s));\
std::vector<std::string> extensionList(\
        std::istream_iterator<std::string>{extensionStream},\
        std::istream_iterator<std::string>());\
aout << #s":\n";\
for (auto& extension: extensionList) {\
    aout << extension << "\n";\
}\
aout << std::endl;\
}

Renderer::Renderer(android_app *pApp)
        : app_(pApp),
          display_(EGL_NO_DISPLAY),
          surface_(EGL_NO_SURFACE),
          context_(EGL_NO_CONTEXT),
          width_(0),
          height_(0),
          shaderNeedsNewProjectionMatrix_(true)
{
    initRenderer();
}
Renderer::~Renderer() {
    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (context_ != EGL_NO_CONTEXT) {
            eglDestroyContext(display_, context_);
            context_ = EGL_NO_CONTEXT;
        }
        if (surface_ != EGL_NO_SURFACE) {
            eglDestroySurface(display_, surface_);
            surface_ = EGL_NO_SURFACE;
        }
        eglTerminate(display_);
        display_ = EGL_NO_DISPLAY;
    }
}

void Renderer::render() {
    // РљР°РґСЂ РЅРµ СЂРёСЃСѓРµРј, РїРѕРєР° РєРѕРЅС‚РµРєСЃС‚ РЅРµ РіРѕС‚РѕРІ (РЅР°РїСЂРёРјРµСЂ, РїСЂРё СЃРІРѕСЂР°С‡РёРІР°РЅРёРё РїСЂРёР»РѕР¶РµРЅРёСЏ).
    if (display_ == EGL_NO_DISPLAY || surface_ == EGL_NO_SURFACE || context_ == EGL_NO_CONTEXT) {
        return;
    }
    if (!shader_) return;

    updateRenderArea();

    if (shaderNeedsNewProjectionMatrix_) {
        float projectionMatrix[16] = {0};
        const float safeHeight = (height_ > 0) ? float(height_) : 1.f;
        const float aspect = float(width_) / safeHeight;

        Utility::buildOrthographicMatrix(
                projectionMatrix,
                kProjectionHalfHeight,
                aspect,
                kProjectionNearPlane,
                kProjectionFarPlane);

        shader_->setProjectionMatrix(projectionMatrix);
        shaderNeedsNewProjectionMatrix_ = false;
    }

    glClear(GL_COLOR_BUFFER_BIT);

    {
        auto cfg = NativeConfigStore::get();
        if (cfg.lightTheme) {
            glClearColor(0.92f, 0.94f, 0.97f, 1.f);
        } else {
            glClearColor(7 / 255.f, 10 / 255.f, 18 / 255.f, 1.f);
        }
    }

    if (!isGameOver_) {
        handleInput();
    } else {
        syncInputGate();
    }
    createModels();

    for (const auto& item : models_) {
        shader_->setTint(item.tint[0], item.tint[1], item.tint[2], item.tint[3]);
        shader_->drawModel(item.model);
    }

    auto swapResult = eglSwapBuffers(display_, surface_);
    assert(swapResult == EGL_TRUE);
}

void Renderer::initRenderer() {
    constexpr EGLint attribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_BLUE_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_RED_SIZE, 8,
            EGL_DEPTH_SIZE, 24,
            EGL_NONE
    };

    auto display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);

    EGLint numConfigs;
    eglChooseConfig(display, attribs, nullptr, 0, &numConfigs);

    std::unique_ptr<EGLConfig[]> supportedConfigs(new EGLConfig[numConfigs]);
    eglChooseConfig(display, attribs, supportedConfigs.get(), numConfigs, &numConfigs);

    auto config = *std::find_if(
            supportedConfigs.get(),
            supportedConfigs.get() + numConfigs,
            [&display](const EGLConfig& cfg) {
                EGLint red, green, blue, depth;
                if (eglGetConfigAttrib(display, cfg, EGL_RED_SIZE, &red)
                    && eglGetConfigAttrib(display, cfg, EGL_GREEN_SIZE, &green)
                    && eglGetConfigAttrib(display, cfg, EGL_BLUE_SIZE, &blue)
                    && eglGetConfigAttrib(display, cfg, EGL_DEPTH_SIZE, &depth)) {
                    return red == 8 && green == 8 && blue == 8 && depth == 24;
                }
                return false;
            });

    EGLint format;
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
    EGLSurface surface = eglCreateWindowSurface(display, config, app_->window, nullptr);

    EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, nullptr, contextAttribs);

    auto madeCurrent = eglMakeCurrent(display, surface, surface, context);
    assert(madeCurrent);

    display_ = display;
    surface_ = surface;
    context_ = context;
    width_ = -1;
    height_ = -1;

    PRINT_GL_STRING(GL_VENDOR);
    PRINT_GL_STRING(GL_RENDERER);
    PRINT_GL_STRING(GL_VERSION);
    PRINT_GL_STRING_AS_LIST(GL_EXTENSIONS);

    shader_ = std::unique_ptr<Shader>(Shader::loadShader(
            kVertexShaderGlsl, kFragmentShaderGlsl,
            "inPosition", "inUV", "uProjection", "uTint"));
    assert(shader_);
    shader_->activate();

    glClearColor(7 / 255.f, 10 / 255.f, 18 / 255.f, 1.f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    resetGame();
    createModels();
}

void Renderer::updateRenderArea() {
    if (display_ == EGL_NO_DISPLAY || surface_ == EGL_NO_SURFACE) return;

    EGLint width;
    eglQuerySurface(display_, surface_, EGL_WIDTH, &width);
    EGLint height;
    eglQuerySurface(display_, surface_, EGL_HEIGHT, &height);

    if (width != width_ || height != height_) {
        width_ = width;
        height_ = height;
        glViewport(0, 0, width, height);
        shaderNeedsNewProjectionMatrix_ = true;
    }
}
