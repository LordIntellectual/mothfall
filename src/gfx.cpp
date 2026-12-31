// SPDX-License-Identifier: MPL-2.0
#ifndef _WIN32
#define GL_GLEXT_PROTOTYPES
#endif
#include "gfx.hpp"
#ifdef __ANDROID__
#include <GLES3/gl3.h>
#include "files.hpp"
#else
#include <SDL_opengl.h>
#endif
#ifdef _WIN32
#include "files.hpp"
#include "gl_loader.hpp"
#endif
#include <ft2build.h>
#include <png.h>
#include FT_FREETYPE_H
#include <cstring>
#include <filesystem>
#include <stdexcept>

namespace mf {
namespace {
[[noreturn]] void fail(string what) {
    throw std::runtime_error(std::move(what));
}
Sprite crop(int tex, Box b, float w, float h) {
    return {tex, {b.x / w, b.y / h, b.w / w, b.h / h}};
}
Sprite tiled(int tex, int cell, int columns, int rows) {
    return {tex, {float(cell % columns) / columns, float(cell / columns) / rows, 1.f / columns, 1.f / rows}};
}
} // namespace
Sprite runner(int i) {
    // The original 4x2 sheet occupies the first 1774 pixels. Packing the
    // standing pose beside it keeps the renderer within 16 texture units.
    if (i == idleFrame)
        return crop(Turns, {1774, 0, 444, 444}, 2218, 887);
    if (i >= 8) {
        auto frame = tiled(Turns, (i - 8) % 8, 4, 2);
        frame.uv.x *= 1774.f / 2218;
        frame.uv.w *= 1774.f / 2218;
        return frame;
    }
    // Root positions keep the torso stable while the silhouette stretches.
    constexpr float x[] = {3, 450, 902, 1341, 12, 462, 920, 1344};
    constexpr float y[] = {1, 4, 2, 3, 445, 448, 441, 444};
    return crop(Runner, {x[i], y[i], 435, 436}, 1774, 887);
}
Sprite blastSprite(int i) {
    return tiled(Burst, clamp(i, 0, 7), 4, 2);
}
Sprite fanSprite(int frame) {
    return tiled(Fans, frame, 6, 6);
}
Sprite weaponSprite(int w) {
    constexpr float ix[] = {0, 405, 812, 1184, 1587, 1983};
    int i = w % 5;
    return crop(Arsenal, {ix[i], w < 5 ? 0.f : 391.f, ix[i + 1] - ix[i], 381}, 1983, 793);
}
Sprite mothSprite(int k) {
    if (k < swarmKinds) {
        constexpr float x[] = {2, 423, 845, 1267};
        constexpr float y[] = {33, 326, 610, 909, 1211};
        int i = k % 3, j = k / 3;
        return crop(Moths, {x[i], y[j], x[i + 1] - x[i], y[j + 1] - y[j]}, 1268, 1241);
    }
    constexpr float x[] = {0, 601, 1175, 1774};
    int i = (k - swarmKinds) % 3;
    return crop(Cryptids, {x[i], k < 15 ? 0.f : 398.f, x[i + 1] - x[i], k < 15 ? 393.f : 489.f}, 1774, 887);
}
Sprite portrait(int i) {
    return crop(Portraits, {12.f + 543 * i, 58, 520, 607}, 2172, 724);
}
Sprite propSprite(int i) {
    return tiled(Props, i, 4, 2);
}

Screen::Screen(bool hidden, bool full, int w, int h, bool vsync) {
#ifdef _WIN32
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#elif defined(__ANDROID__)
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    // Prefer the Java audio queue on Android, retaining native fallbacks.
    SDL_SetHint(SDL_HINT_AUDIODRIVER, "android,aaudio,openslES");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
#else
    SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
#endif
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0)
        fail(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#ifdef __ANDROID__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#ifdef _WIN32
    SDL_Rect desktop{};
    if (!hidden && !full && SDL_GetDisplayUsableBounds(0, &desktop) == 0) {
        // Reserve room for the taskbar, window frame and a scaled title bar.
        int unit = min((desktop.w - 48) / 16, (desktop.h - 96) / 9);
        if (unit > 0 && (w > 16 * unit || h > 9 * unit)) {
            w = 16 * unit;
            h = 9 * unit;
        }
    }
#endif
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE;
    if (hidden)
        flags |= SDL_WINDOW_HIDDEN;
    if (full && !hidden) {
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        fullscreen = true;
    }
    window =
        SDL_CreateWindow("Nightfire - Mothfall", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    if (!window)
        fail(SDL_GetError());
    context = SDL_GL_CreateContext(window);
    if (!context)
        fail(SDL_GetError());
#ifdef _WIN32
    loadGL();
#endif
    if (SDL_GL_SetSwapInterval(vsync ? 1 : 0) < 0 && vsync)
        std::fprintf(stderr, "VSync unavailable, using clock pacing\n");
    resize();
    std::fprintf(stderr, "OpenGL %s | %s | %dx%d\n", glGetString(GL_VERSION), glGetString(GL_RENDERER), viewW,
                 viewH);
}
Screen::~Screen() {
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
void Screen::toggle() {
    bool target = !fullscreen;
    if (!SDL_SetWindowFullscreen(window, target ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0))
        fullscreen = target;
    resize();
}
void Screen::resize() {
    int w = 0, h = 0;
    SDL_GetWindowSize(window, &winW, &winH);
    SDL_GL_GetDrawableSize(window, &w, &h);
    constexpr int units = 9;
    int scale = max(1, min(w / 16, h / units));
    viewW = 16 * scale;
    viewH = units * scale;
    offsetX = (w - viewW) / 2;
    offsetY = (h - viewH) / 2;
}
Vec Screen::mouse(int x, int y) const {
    return {(float(x) * (viewW + 2 * offsetX) / max(1, winW) - offsetX) * width / viewW,
            (float(y) * (viewH + 2 * offsetY) / max(1, winH) - offsetY) * height / viewH};
}
void Screen::grab(vector<unsigned char>& data) const {
    data.resize(size_t(viewW) * viewH * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(offsetX, offsetY, viewW, viewH, GL_RGB, GL_UNSIGNED_BYTE, data.data());
}
bool Screen::saveFrame(const string& path) const {
    vector<unsigned char> bytes;
    grab(bytes);
    int row = viewW * 3;
    for (int y = 0; y < viewH / 2; ++y)
        std::swap_ranges(bytes.begin() + y * row, bytes.begin() + (y + 1) * row,
                         bytes.begin() + (viewH - 1 - y) * row);
    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    png.width = viewW;
    png.height = viewH;
    png.format = PNG_FORMAT_RGB;
    bool ok = png_image_write_to_file(&png, path.c_str(), 0, bytes.data(), row, nullptr) != 0;
    png_image_free(&png);
    return ok;
}
namespace {
GLuint compile(GLenum kind, const char* source) {
#ifdef __ANDROID__
    const string mobile = string("#version 300 es\nprecision highp float;\nprecision highp int;\n"
                                 "precision highp sampler2D;\n") + (std::strchr(source, '\n') + 1);
    source = mobile.c_str();
#endif
    GLuint s = glCreateShader(kind);
    glShaderSource(s, 1, &source, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        fail("Shader compilation failed\n" + string(log));
    }
    return s;
}
GLuint linkGL(const char* vertex, const char* fragment) {
    auto vs = compile(GL_VERTEX_SHADER, vertex), fs = compile(GL_FRAGMENT_SHADER, fragment);
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetProgramInfoLog(program, sizeof log, nullptr, log);
        fail("Shader link failed\n" + string(log));
    }
    return program;
}
const char* drawVS = R"GLSL(#version 330 core
layout(location=0) in vec2 point;
layout(location=1) in vec2 source;
layout(location=2) in vec4 color;
layout(location=3) in vec3 extra;
out vec2 uv;
out vec4 ink;
flat out int sheet;
out vec2 fx;
uniform vec2 projection;
void main(){
    gl_Position=vec4(point.x/640.0-1.0,(1.0-(point.y+projection.y)/360.0)*projection.x,0,1);
    uv=source;
    ink=color;
    sheet=int(extra.x);
    fx=extra.yz;
})GLSL";
string spriteShader() {
    string s = "#version 330 core\n";
    s +=
        fmt("#define GLYPHS %d\n#define RUNNER %d\n#define TURNS %d\n", int(Glyphs), int(Runner), int(Turns));
    s += R"GLSL(
in vec2 uv;
in vec4 ink;
flat in int sheet;
in vec2 fx;
out vec4 frag;
uniform sampler2D art[)GLSL" +
         std::to_string(samplerCount) + R"GLSL(];
void main(){
    vec4 base=vec4(1);
    if(sheet==-2){
        vec2 p=(uv-.5)*2.;
        float d=dot(p,p);
        float r=max(0.,1.-d);
        base.a=r*r/(1.+d*8.);
    }else if(sheet>=0){
        switch(sheet){
)GLSL";
    for (int i = 0; i < samplerCount; ++i)
        s += fmt("case %d:base=texture(art[%d],uv);break;\n", i, i);
    return s + R"GLSL(
        }
    }
    if(sheet==GLYPHS)base.a=smoothstep(.08,.92,base.a);
    if(sheet==RUNNER||sheet==TURNS)base.a=smoothstep(.04,.96,base.a);
    float a=base.a*ink.a;
    frag=vec4(mix(base.rgb,vec3(1),fx.y)*ink.rgb*a,a*(1.-fx.x));
})GLSL";
}
const char* screenVS = R"GLSL(#version 330 core
out vec2 uv;
void main(){
  vec2 p=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
  uv=p;
  gl_Position=vec4(p*2.-1.,0,1);
})GLSL";
const char* glowFS = R"GLSL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D base;
uniform vec2 axis;
void main(){
    vec3 sum=vec3(0.);
    if(axis.x==0.&&axis.y==0.){
        vec2 pixel=1./vec2(textureSize(base,0));
        for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y){
            vec3 f=texture(base,uv+vec2(x,y)*pixel).rgb;
            float b=max(f.r,max(f.g,f.b));
            sum+=f*smoothstep(.64,1.27,b)/max(1.,b*.61);
        }
        sum/=9.;
    }else{
        sum=texture(base,uv).rgb*.227027;
        sum+=(texture(base,uv-axis*1.3846).rgb+texture(base,uv+axis*1.3846).rgb)*.316216;
        sum+=(texture(base,uv-axis*3.2307).rgb+texture(base,uv+axis*3.2307).rgb)*.07027;
    }
    frag=vec4(sum,1.);
})GLSL";
const char* compositeFS = R"GLSL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D scene;
uniform sampler2D bloom;
uniform vec3 params;
void main(){
    vec3 f=texture(scene,uv).rgb;
    vec3 aura=texture(bloom,uv).rgb;
    vec2 p=uv*2.-1.;
    float d=dot(p,p);
    vec3 lit=f+aura*params.z;
    lit*=max(.35,1.-params.x*d*d*.28);
    lit+=params.y*vec3(.68,.014,.032)*d*d*.52;
    float peak=max(lit.r,max(lit.g,lit.b));
    lit/=1.+max(0.,peak-1.05)*.61;
    vec3 hi=max(vec3(0),lit-.86);
    lit=min(lit,vec3(.86))+.14*(1.-exp(-hi*6.8));
    frag=vec4(lit,1.);
})GLSL";

struct Target {
    GLuint texture = 0, buffer = 0;
    int w = 0, h = 0;
    void make(int x, int y) {
        w = x;
        h = y;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
#ifdef __ANDROID__
        // RGBA8 remains blendable on ES 3 without half-float render targets.
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
#else
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
#endif
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &buffer);
        glBindFramebuffer(GL_FRAMEBUFFER, buffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            fail("Framebuffer unavailable");
    }
    void use() const {
        glBindFramebuffer(GL_FRAMEBUFFER, buffer);
        glViewport(0, 0, w, h);
    }
    ~Target() {
        glDeleteFramebuffers(1, &buffer);
        glDeleteTextures(1, &texture);
    }
};
struct Glyph {
    Box uv;
    float x = 0, y = 0, w = 0, h = 0, advance = 0;
};
struct Vertex {
    Vec p, uv;
    Ink ink;
    float texture, add, flash;
};
constexpr int facePixels = 64;
void upload(GLuint texture, int w, int h, const void* bytes, bool smoothMag) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, bytes);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smoothMag ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
}
} // namespace
struct Draw::Impl {
    Target scene, small, blur;
    GLuint program = 0, glow = 0, post = 0, vao = 0, vbo = 0;
    array<GLuint, ArtCount> textures{};
    Glyph glyphs[3][128]{};
    vector<Vertex> list;
    float yScale = 1, yOffset = 0;
    void writeFonts(const string& root) {
        FT_Library lib{};
        if (FT_Init_FreeType(&lib))
            fail("FreeType unavailable");
        const char* files[] = {"Inter-BlackItalic.ttf", "Inter-Bold.ttf", "JetBrainsMono-Bold.ttf"};
        constexpr int side = 2048;
        vector<unsigned char> pixels(side * side * 4, 255);
        for (size_t i = 3; i < pixels.size(); i += 4)
            pixels[i] = 0;
        int x = 6, y = 6, shelf = 0;
        for (int k = 0; k < 3; ++k) {
            FT_Face face{};
#if defined(_WIN32) || defined(__ANDROID__)
            auto bytes = readAsset(root + "/fonts/" + files[k]);
            if (bytes.empty() || FT_New_Memory_Face(lib, bytes.data(), FT_Long(bytes.size()), 0, &face))
#else
            if (FT_New_Face(lib, (root + "/fonts/" + files[k]).c_str(), 0, &face))
#endif
                fail("Missing font " + string(files[k]));
            FT_Set_Pixel_Sizes(face, 0, facePixels);
            for (int ch = 32; ch < 127; ++ch) {
                if (FT_Load_Char(face, ch, FT_LOAD_RENDER))
                    fail("Font rasterization failed");
                auto& f = *face->glyph;
                auto& b = f.bitmap;
                if (x + int(b.width) + 7 >= side) {
                    y += shelf + 11;
                    x = 6;
                    shelf = 0;
                }
                if (y + int(b.rows) + 7 >= side)
                    fail("Glyph atlas overflow");
                for (unsigned j = 0; j < b.rows; ++j)
                    for (unsigned i = 0; i < b.width; ++i) {
                        pixels[((y + j) * side + (x + i)) * 4 + 3] = b.buffer[b.pitch * j + i];
                    }
                auto& g = glyphs[k][ch];
                g.uv = {float(x - 2) / side, float(y - 2) / side, (b.width + 4.f) / side,
                        (b.rows + 4.f) / side};
                g.w = b.width + 4;
                g.h = b.rows + 4;
                g.x = f.bitmap_left - 2;
                g.y = -f.bitmap_top - 2;
                g.advance = f.advance.x / 64.f;
                x += int(b.width) + 12;
                shelf = max(shelf, int(b.rows));
            }
            FT_Done_Face(face);
        }
        FT_Done_FreeType(lib);
        upload(textures[Glyphs], side, side, pixels.data(), true);
    }
    void init(const string& root, bool lite, SDL_Window* window) {
        const char* path[] = {"key-art",        "nightfire", "swarm", "cryptids",
                              "heat-seekers",   "arsenal",   "deck",  "burst",
                              "deck-props",     "portraits", "city",  nullptr,
                              "nightfire-turn", "sectors",   "crown", "interceptor",
                              "juju-banner", "juju-team", "juju-loot", "powdur-banner", "powdur-team",
                              "ember-banner", "ember-team", "ember-strays",
                              "rexworth-banner", "rexworth-team", "rexworth-aim"};
        static_assert(std::size(path) == ArtCount);
        static_assert(samplerCount <= 16, "OpenGL 3.3 guarantees 16 fragment texture units");
        glGenTextures(ArtCount, textures.data());
        for (int i = 0; i < ArtCount; ++i) {
            if (!path[i])
                continue;
            auto file = root + "/art/" + path[i] + ".png";
            struct Image : png_image {
                Image() : png_image{} { version = PNG_IMAGE_VERSION; }
                ~Image() { png_image_free(this); }
            } img;
#if defined(_WIN32) || defined(__ANDROID__)
            auto bytes = readAsset(file);
            if (bytes.empty() || !png_image_begin_read_from_memory(&img, bytes.data(), bytes.size()))
#else
            if (!png_image_begin_read_from_file(&img, file.c_str()))
#endif
                fail("Missing sprite " + string(path[i]) + "  " + img.message);
            if (img.width > 8192 || img.height > 8192)
                fail("Sprite exceeds the texture limit");
            if (i == Turns && (img.width != 2218 || img.height != 887))
                fail("Use the updated Nightfire sprite sheet from Mothfall 1.0.2");
            img.format = PNG_FORMAT_RGBA;
            vector<unsigned char> rgba(PNG_IMAGE_SIZE(img));
            if (!png_image_finish_read(&img, nullptr, rgba.data(), 0, nullptr))
                fail("Invalid sprite " + string(path[i]) + "  " + img.message);
            upload(textures[i], img.width, img.height, rgba.data(), false);
            if (i == Portraits && window) {
                auto* icon = SDL_CreateRGBSurfaceWithFormatFrom(rgba.data(), img.width, img.height, 32,
                                                                int(img.width * 4), SDL_PIXELFORMAT_RGBA32);
                auto* square = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_RGBA32);
                if (icon && square) {
                    SDL_Rect region{12, 58, 520, 520};
                    SDL_BlitScaled(icon, &region, square, nullptr);
                    SDL_SetWindowIcon(window, square);
                }
                SDL_FreeSurface(square);
                SDL_FreeSurface(icon);
            }
        }
        writeFonts(root);
        program = linkGL(drawVS, spriteShader().c_str());
        glow = linkGL(screenVS, glowFS);
        post = linkGL(screenVS, compositeFS);
        glUseProgram(program);
        for (int i = 0; i < samplerCount; ++i)
            glUniform1i(glGetUniformLocation(program, fmt("art[%d]", i).c_str()), i);
        glUseProgram(post);
        glUniform1i(glGetUniformLocation(post, "bloom"), 1);
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        int counts[] = {2, 2, 4, 3};
        size_t offset = 0;
        for (int k = 0; k < 4; ++k) {
            glEnableVertexAttribArray(k);
            glVertexAttribPointer(k, counts[k], GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void*>(offset));
            offset += counts[k] * sizeof(float);
        }
        list.reserve(88000);
        scene.make(lite ? 960 : width, lite ? 540 : height);
        small.make(lite ? 240 : 426, lite ? 135 : 240);
        blur.make(small.w, small.h);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glClearColor(0, 0, 0, 1);
    }
    ~Impl() {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
        glDeleteTextures(ArtCount, textures.data());
        glDeleteProgram(program);
        glDeleteProgram(glow);
        glDeleteProgram(post);
    }
    int lastArt = Interceptor;
    void push(Vec p, float u, float v, Ink ink, int tex, float add, float flash) {
        if (tex >= Interceptor) {
            if (tex != lastArt) {
                flush();
                lastArt = tex;
            }
            tex = Interceptor;
        }
        list.push_back({p, {u, v}, ink, float(tex), add, flash});
    }
    void flush() {
        if (list.empty())
            return;
        glUseProgram(program);
        glUniform2f(glGetUniformLocation(program, "projection"), yScale, yOffset);
        for (int i = 0; i < samplerCount; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, textures[i == Interceptor ? lastArt : i]);
        }
        glActiveTexture(GL_TEXTURE0);
        glEnable(GL_BLEND);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(list.size() * sizeof(Vertex)), list.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(list.size()));
        list.clear();
    }
};
Draw::Draw(const string& root, bool lite, SDL_Window* window) : g(std::make_unique<Impl>()), low(lite) {
    g->init(root, lite, window);
}
Draw::~Draw() = default;
void Draw::offset(float y) {
    finish();
    g->yOffset = y;
}
void Draw::start() {
    g->yScale = 1.f;
    g->yOffset = 0;
    g->scene.use();
    glClear(GL_COLOR_BUFFER_BIT);
}
void Draw::finish() {
    g->flush();
}
void Draw::composite(const Screen& screen, float vignette, float pain, float amount) {
    finish();
    glDisable(GL_BLEND);
    glUseProgram(g->glow);
    auto pass = [&](const Target& to, const Target& from, float x, float y) {
        to.use();
        glBindTexture(GL_TEXTURE_2D, from.texture);
        glUniform2f(glGetUniformLocation(g->glow, "axis"), x / from.w, y / from.h);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    };
    pass(g->small, g->scene, 0, 0);
    pass(g->blur, g->small, 1.4f, 0);
    pass(g->small, g->blur, 0, 1.4f);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(screen.offsetX, screen.offsetY, screen.viewW, screen.viewH);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(g->post);
    glUniform3f(glGetUniformLocation(g->post, "params"), vignette, pain * intensity, amount * intensity);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, g->small.texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g->scene.texture);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace mf

namespace mf {
void Draw::quad(Vec a, Vec b, Vec c, Vec d, Ink ink, Sprite s, float add, float flash) {
    auto [x, y, w, h] = s.uv;
    auto& q = *g;
    q.push(a, x, y, ink, s.tex, add, flash);
    q.push(b, x + w, y, ink, s.tex, add, flash);
    q.push(c, x + w, y + h, ink, s.tex, add, flash);
    q.push(a, x, y, ink, s.tex, add, flash);
    q.push(c, x + w, y + h, ink, s.tex, add, flash);
    q.push(d, x, y + h, ink, s.tex, add, flash);
}
void Draw::tri(Vec a, Vec b, Vec c, Ink col, float add) {
    for (auto p : {a, b, c})
        g->push(p, 0, 0, col, Plain, add, 0);
}
void Draw::block(float x, float y, float w, float h, Ink col, float add) {
    quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, col, {Plain}, add);
}
void Draw::gradient(float x, float y, float w, float h, Ink top, Ink bottom, bool horizontal) {
    auto p = [&](float a, float b, Ink col) { g->push({x + a * w, y + b * h}, 0, 0, col, Plain, 0, 0); };
    p(0, 0, top);
    p(1, 0, horizontal ? bottom : top);
    p(1, 1, bottom);
    p(0, 0, top);
    p(1, 1, bottom);
    p(0, 1, horizontal ? top : bottom);
}
void Draw::cut(float x, float y, float w, float h, float b, Ink col, float lean) {
    b = min(b, .5f * min(w, h));
    float a = lean * b / max(h, 1.f);
    Vec p = {x + lean, y}, q = {x + w + lean, y}, r = {x + w, y + h}, s = {x, y + h};
    quad(p + Vec{b, 0}, q, q + Vec{-a, b}, p + Vec{-a, b}, col);
    quad(p + Vec{-a, b}, q + Vec{-a, b}, r + Vec{a, -b}, s + Vec{a, -b}, col);
    quad(s + Vec{a, -b}, r + Vec{a, -b}, r - Vec{b, 0}, s, col);
}
void Draw::line(Vec a, Vec b, float weight, Ink col, float add) {
    auto n = (b - a).perp().unit() * (weight * .5f);
    quad(a - n, b - n, b + n, a + n, col, {Plain}, add);
}
void Draw::ring(Vec p, float r, float w, Ink col, float frac, float from, float squash, float add, int n) {
    if (frac <= 0 || r <= 0 || w <= 0)
        return;
    if (n == 0)
        n = clamp(int(11 + std::sqrt(r) * 5), 12, 108);
    n = max(2, int(std::ceil(n * frac)));
    Vec d = polar(from);
    float ang = tau * frac / n;
    float ct = std::cos(ang), st = std::sin(ang);
    Vec prev = {d.x, d.y * squash};
    float lo = max(0.f, r - w * .5f), hi = r + w * .5f;
    for (int j = 1; j <= n; ++j) {
        d = d * ct + d.perp() * st;
        Vec next = {d.x, d.y * squash};
        quad(p + prev * lo, p + prev * hi, p + next * hi, p + next * lo, col, {Plain}, add);
        prev = next;
    }
}
void Draw::disk(Vec p, float r, Ink col, float squash, int n, float add) {
    if (n == 0)
        n = clamp(int(6 + std::sqrt(r) * 4), 8, 76);
    Vec v{r, 0};
    float ct = std::cos(tau / n), st = std::sin(tau / n);
    Vec prev = v;
    for (int i = 0; i < n; ++i) {
        v = v * ct + v.perp() * st;
        Vec next{v.x, v.y * squash};
        tri(p, p + prev, p + next, col, add);
        prev = next;
    }
}
void Draw::diamond(Vec p, float r, Ink col, float squash, float add) {
    Vec a = {r, 0}, b = {0, r * squash};
    quad(p - a, p - b, p + a, p + b, col, {Plain}, add);
}
void Draw::glow(Vec p, float radius, Ink col, float squash) {
    if (radius < .75f || col.a < .001f || p.x < -radius || p.x > width + radius || p.y < -radius * squash ||
        p.y > height + radius * squash)
        return;
    sprite({Light}, p, 2 * radius, 2 * radius * squash, 0, col.fade(intensity), 0, 1);
}
void Draw::sprite(Sprite s, Vec p, float w, float h, float angle, Ink tint, float flash, float add) {
    auto d = angle == 0 ? Vec{1, 0} : polar(angle);
    Vec a = d * (.5f * w), b = d.perp() * (.5f * h);
    quad(p - a - b, p + a - b, p + a + b, p - a + b, tint, s, add, flash);
}
float Draw::measure(string_view str, float size, Face face, float space) const {
    float len = 0;
    for (unsigned char c : str)
        if (c >= 32 && c < 127)
            len += g->glyphs[face][c].advance * size / facePixels + space;
    return max(0.f, len - space);
}
void Draw::text(string_view str, float x, float y, float size, Ink col, Face face, Align align, float space,
                float maxW) {
    float len = measure(str, size, face, space);
    float sx = (maxW > 0 && len > maxW) ? maxW / len : 1.f;
    if (align == Center)
        x -= len * sx * .5f;
    if (align == Right)
        x -= len * sx;
    float sc = size / facePixels;
    x = std::round(x);
    y = std::round(y + size * .36f);
    for (unsigned char c : str) {
        if (c < 32 || c >= 127)
            continue;
        auto& m = g->glyphs[face][c];
        if (c != ' ') {
            Vec p = {x + (m.x + m.w * .5f) * sc * sx, y + (m.y + m.h * .5f) * sc};
            sprite({Glyphs, m.uv}, p, m.w * sc * sx, m.h * sc, 0, col);
        }
        x += (m.advance * sc + space) * sx;
    }
}
void Draw::shadowText(string_view str, float x, float y, float size, Ink col, Face face, Align align,
                      float space, float maxW) {
    text(str, x + 1, y + 2, size, Ink(0x020311, col.a * .91f), face, align, space, maxW);
    text(str, x, y, size, col, face, align, space, maxW);
}
void Draw::wrapped(string_view str, float x, float y, float size, float spacing, float w, Ink col, Face face,
                   Align align) {
    size_t start = 0;
    while (start < str.size()) {
        size_t end = str.find(' ', start);
        if (end == string_view::npos)
            end = str.size();
        while (end < str.size()) {
            auto next = str.find(' ', end + 1);
            if (next == string_view::npos)
                next = str.size();
            if (measure(str.substr(start, next - start), size, face) > w)
                break;
            end = next;
        }
        text(str.substr(start, end - start), x, y, size, col, face, align, 0, w);
        y += spacing;
        start = end + 1;
    }
}
} // namespace mf
