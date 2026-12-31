// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"
#include <SDL.h>
#include <memory>

namespace mf {
struct Box {
    float x = 0, y = 0, w = 0, h = 0;
    Vec mid() const { return {x + w * .5f, y + h * .5f}; }
    bool has(Vec p) const { return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h; }
};
struct Ink {
    float r, g, b, a;
    constexpr Ink(u32 hex = 0xffffff, float alpha = 1.f)
        : r((hex >> 16 & 255) / 255.f), g((hex >> 8 & 255) / 255.f), b((hex & 255) / 255.f), a(alpha) {}
    constexpr Ink(float R, float G, float B, float A) : r(R), g(G), b(B), a(A) {}
    constexpr Ink lit(float t) const { return {r * t, g * t, b * t, a}; }
    constexpr Ink fade(float t) const { return {r, g, b, t * a}; }
};
inline Ink blend(Ink a, Ink b, float t) {
    return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)};
}
enum Texture : int {
    Plain = -1,
    Light = -2,
    KeyArt = 0,
    Runner = 1,
    Moths,
    Cryptids,
    Fans,
    Arsenal,
    Deck,
    Burst,
    Props,
    Portraits,
    City,
    Glyphs,
    Turns,
    Sectors,
    Crown,
    Interceptor,
    JujuBanner, JujuTeam, JujuLoot,
    PowdurBanner, PowdurTeam,
    EmberBanner, EmberTeam, EmberStrays,
    RexworthBanner, RexworthTeam, RexworthAim,
    ArtCount
};
// The last hardware sampler is shared by infrequently used atlases.
constexpr int samplerCount = Interceptor + 1;
enum Face : int { Heavy, Bold, Mono };
enum Align { Left, Center, Right };
struct Sprite {
    int tex;
    Box uv{0, 0, 1, 1};
};
Sprite runner(int frame);
Sprite mothSprite(int k);
Sprite weaponSprite(int w);
Sprite fanSprite(int frame);
Sprite blastSprite(int frame);
Sprite portrait(int index);
Sprite propSprite(int index);

struct Screen {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    int winW = 0, winH = 0, viewW = 0, viewH = 0, offsetX = 0, offsetY = 0;
    bool fullscreen = false;
    explicit Screen(bool hidden, bool full, int w, int h, bool vsync);
    ~Screen();
    void resize();
    void toggle();
    Vec mouse(int x, int y) const;
    bool saveFrame(const string& path) const;
    void grab(vector<unsigned char>& data) const;
};

class Draw {
    struct Impl;
    std::unique_ptr<Impl> g;

  public:
    bool low = false;
    float intensity = 1;
    explicit Draw(const string& root, bool lite, SDL_Window* window = nullptr);
    ~Draw();
    void start();
    void offset(float y);
    void composite(const Screen& screen, float vignette, float pain, float glow);
    void finish();
    // Textured and untextured paths share one ordered draw list.
    void quad(Vec a, Vec b, Vec c, Vec d, Ink tint, Sprite sprite = {Plain}, float add = 0, float flash = 0);
    void tri(Vec a, Vec b, Vec c, Ink color, float add = 0);
    void block(float x, float y, float w, float h, Ink color, float add = 0);
    void gradient(float x, float y, float w, float h, Ink top, Ink bottom, bool horizontal = false);
    void cut(float x, float y, float w, float h, float bevel, Ink color, float lean = 0);
    void line(Vec a, Vec b, float weight, Ink color, float add = 0);
    void ring(Vec p, float r, float weight, Ink color, float frac = 1, float from = -pi / 2, float squash = 1,
              float add = 0, int n = 0);
    void disk(Vec p, float r, Ink color, float squash = 1, int n = 0, float add = 0);
    void diamond(Vec p, float r, Ink color, float squash = 1, float add = 0);
    void glow(Vec p, float radius, Ink color, float squash = 1);
    void sprite(Sprite s, Vec p, float w, float h, float angle = 0, Ink tint = {}, float flash = 0,
                float add = 0);
    float measure(string_view str, float size, Face face = Bold, float space = 0) const;
    // y is the line's visual centre. Size is in virtual screen pixels.
    void text(string_view str, float x, float y, float size, Ink col, Face face = Bold, Align align = Left,
              float space = 0, float maxW = 0);
    void shadowText(string_view str, float x, float y, float size, Ink col, Face face = Bold,
                    Align align = Left, float space = 0, float maxW = 0);
    void wrapped(string_view str, float x, float y, float size, float spacing, float w, Ink col,
                 Face face = Bold, Align align = Left);
};
} // namespace mf
