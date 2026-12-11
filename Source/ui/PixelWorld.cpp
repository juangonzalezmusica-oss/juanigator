#include "PixelWorld.h"
#include <cmath>
#include <cstring>
#include <algorithm>

using namespace juce;

//==============================================================================
// Lienzo de píxeles muy simple (enteros, colores 0xAARRGGBB opacos).
struct PixelWorld::Canvas
{
    int w, h;
    uint32_t* px;

    void set (int x, int y, uint32_t c) noexcept
    {
        if (x >= 0 && y >= 0 && x < w && y < h)
            px[y * w + x] = c;
    }

    void fill (int x, int y, int fw, int fh, uint32_t c) noexcept
    {
        const int x0 = jmax (0, x), y0 = jmax (0, y), x1 = jmin (w, x + fw), y1 = jmin (h, y + fh);
        for (int yy = y0; yy < y1; ++yy)
            for (int xx = x0; xx < x1; ++xx)
                px[yy * w + xx] = c;
    }

    void disc (int cx, int cy, int r, uint32_t c) noexcept
    {
        for (int y = -r; y <= r; ++y)
            for (int x = -r; x <= r; ++x)
                if (x * x + y * y <= r * r + r / 2)
                    set (cx + x, cy + y, c);
    }

    void ring (int cx, int cy, int r, uint32_t c) noexcept
    {
        for (int y = -r; y <= r; ++y)
            for (int x = -r; x <= r; ++x)
            {
                const int d = x * x + y * y;
                if (d <= r * r + r && d >= (r - 1) * (r - 1))
                    set (cx + x, cy + y, c);
            }
    }

    void line (int x0, int y0, int x1, int y1, uint32_t c) noexcept
    {
        const int dx = std::abs (x1 - x0), dy = -std::abs (y1 - y0);
        const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        for (;;)
        {
            set (x0, y0, c);
            if (x0 == x1 && y0 == y1) break;
            const int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    // Triángulo "tejado" con la punta arriba.
    void roof (int cx, int top, int halfW, int height, uint32_t c) noexcept
    {
        for (int y = 0; y < height; ++y)
        {
            const int half = (halfW * (y + 1)) / height;
            fill (cx - half, top + y, half * 2 + 1, 1, c);
        }
    }

    // Degradado vertical por bandas (aspecto 8 bits).
    void skyBands (uint32_t top, uint32_t bottom, int rows, int bands) noexcept
    {
        for (int y = 0; y < h; ++y)
        {
            const float k = jlimit (0.0f, 1.0f, (float) y / (float) rows);
            const float q = std::floor (k * (float) bands) / (float) (bands - 1);
            const auto c = Colour (top).interpolatedWith (Colour (bottom), jmin (1.0f, q));
            fill (0, y, w, 1, c.getARGB());
        }
    }
};

namespace
{
    // Recorre las repeticiones de un elemento que se desplaza hacia la izquierda.
    template <typename Fn>
    void repeat (double scroll, int period, int width, Fn&& fn)
    {
        const double s = std::fmod (scroll, (double) period);
        const int first = (int) std::floor (scroll / period);
        for (int k = -1; k * period - (int) s < width + period; ++k)
            fn ((int) std::floor (k * period - s), first + k);
    }

    uint32_t hash (int a, int b) noexcept
    {
        uint32_t h = (uint32_t) a * 374761393u + (uint32_t) b * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }
}

namespace { using Cv = PixelWorld::Canvas; }

namespace
{
    void cloud (Cv& c, int x, int y, uint32_t col, uint32_t shade)
    {
        c.disc (x + 4, y + 4, 4, shade);
        c.disc (x + 10, y + 2, 5, shade);
        c.disc (x + 16, y + 4, 4, shade);
        c.disc (x + 4, y + 3, 4, col);
        c.disc (x + 10, y + 1, 5, col);
        c.disc (x + 16, y + 3, 4, col);
        c.fill (x + 1, y + 4, 19, 4, col);
    }

    void heart (Cv& c, int x, int y, uint32_t col)
    {
        static const char* rows[] = { ".X.X.", "XXXXX", "XXXXX", ".XXX.", "..X.." };
        for (int r = 0; r < 5; ++r)
            for (int k = 0; k < 5; ++k)
                if (rows[r][k] == 'X') c.set (x + k, y + r, col);
    }

    void flower (Cv& c, int x, int y, uint32_t petal)
    {
        c.fill (x, y + 2, 1, 4, 0xff3fa05a);
        c.set (x - 1, y + 1, petal); c.set (x + 1, y + 1, petal);
        c.set (x, y, petal);         c.set (x, y + 2, petal);
        c.set (x, y + 1, 0xffffe066);
    }

    void star (Cv& c, int x, int y, uint32_t col)
    {
        c.set (x, y, col); c.set (x - 1, y, col); c.set (x + 1, y, col); c.set (x, y - 1, col); c.set (x, y + 1, col);
    }
}

//==============================================================================
PixelWorld::PixelWorld (int width, int height)
    : w (width), h (height), image (Image::ARGB, width, height, true),
      bufA ((size_t) (width * height)), bufB ((size_t) (width * height))
{
    groundRow = h - 9;
}

String PixelWorld::sceneName (int i)
{
    static const char* names[] = { "PARQUE", "PLAYA", "PUEBLO", "CARAMELO", "CIUDAD", "NUBES" };
    return names[jlimit (0, numScenes - 1, i)];
}

String PixelWorld::sceneGreeting (int i)
{
    static const char* g[] = {
        "Al parque de atracciones!",
        "Nos vamos a la playa!",
        "Vuelta por el pueblo!",
        "Bosque de caramelo, que rico!",
        "La ciudad de noche brilla!",
        "Encima de las nubes!",
    };
    return String::fromUTF8 (g[jlimit (0, numScenes - 1, i)]);
}

void PixelWorld::update (double t)
{
    const double dt = lastT < 0.0 ? 0.0 : jlimit (0.0, 0.2, t - lastT);
    lastT = t;

    // Rotacion normal de escenarios (en pausa mientras hay uno forzado)
    if (overrideScene >= 0)
        sceneStart += dt;
    else if (t - sceneStart >= sceneSeconds)
    {
        // Si ha pasado mucho tiempo (p. ej. ventana cerrada) se salta las escenas necesarias
        const int steps = (int) std::floor ((t - sceneStart) / sceneSeconds);
        scene = (scene + steps) % numScenes;
        sceneStart += steps * sceneSeconds;
        changedFlag = true;
    }

    // Lo que se ve: el forzado o el de la rotacion. Cada cambio se funde pixel a pixel.
    const int want = overrideScene >= 0 ? overrideScene : scene;
    if (want != shown)
    {
        previousScene = shown;
        shown = want;
        transitionStart = t;
        transitionLen = (want >= 100 || previousScene >= 100) ? 2.6 : transitionSeconds;
    }
    transition = jmin (1.0, (t - transitionStart) / transitionLen);

    updateWalkers (t, dt);

    Canvas a { w, h, bufA.data() };
    drawScene (a, shown, t);
    drawWalkers (a, t);

    if (transition < 1.0)
    {
        // Disolucion pixelada entre escenarios
        Canvas b { w, h, bufB.data() };
        drawScene (b, previousScene, t);
        const uint32_t threshold = (uint32_t) (transition * 65535.0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if ((hash (x / 2, y / 2) & 0xffff) > threshold)
                    bufA[(size_t) (y * w + x)] = bufB[(size_t) (y * w + x)];
    }

    Image::BitmapData bd (image, Image::BitmapData::writeOnly);
    for (int y = 0; y < h; ++y)
    {
        auto* line = reinterpret_cast<uint32_t*> (bd.getLinePointer (y));
        std::memcpy (line, bufA.data() + (size_t) (y * w), sizeof (uint32_t) * (size_t) w);
    }
}

//==============================================================================
// Sprites (miran a la derecha). Cada caracter es un color de la paleta del sprite; '.' = vacio.
namespace
{
    struct Sprite
    {
        const char* const* rowsA;    // fotograma A
        const char* const* rowsB;    // fotograma B (o nullptr)
        int numRows;
        const char* keys;            // caracteres de la paleta
        const uint32_t* colours;
    };

    void drawSprite (Cv& c, const Sprite& sp, int x, int bottom, bool frameB, bool flip)
    {
        const auto* rows = (frameB && sp.rowsB != nullptr) ? sp.rowsB : sp.rowsA;
        int width = 0;
        for (int r = 0; r < sp.numRows; ++r)
            width = jmax (width, (int) std::strlen (rows[r]));
        for (int r = 0; r < sp.numRows; ++r)
        {
            const char* row = rows[r];
            const int len = (int) std::strlen (row);
            for (int k = 0; k < len; ++k)
            {
                if (row[k] == '.') continue;
                const char* found = std::strchr (sp.keys, row[k]);
                if (found == nullptr) continue;
                const int px = flip ? x + (width - 1 - k) : x + k;
                c.set (px, bottom - sp.numRows + r, sp.colours[found - sp.keys]);
            }
        }
    }

    #define ROWS(name, ...) const char* const name[] = { __VA_ARGS__ }

    // --- Mundo normal
    ROWS (girlA, "..HHHH..", ".HHHHHH.", ".HSSSSH.", ".HSESEH.", "..SSSS..", "..DDDD..", ".SDDDDS.", "..DDDD..", ".DDDDDD.", "..L..L..", "..L..L..");
    ROWS (girlB, "..HHHH..", ".HHHHHH.", ".HSSSSH.", ".HSESEH.", "..SSSS..", "..DDDD..", ".SDDDDS.", "..DDDD..", ".DDDDDD.", "...LL...", "...LL...");
    const uint32_t girlC[] { 0xffff5fa8, 0xffffd8c0, 0xff2a1a26, 0xffb77bff, 0xffffffff };

    ROWS (boyA, "..CCCC..", ".CCCCCCC", "..SSSS..", "..SESE..", "..SSSS..", ".TTTTTT.", "STTTTTTS", "..TTTT..", "..PPPP..", "..P..P..", "..B..B..");
    ROWS (boyB, "..CCCC..", ".CCCCCCC", "..SSSS..", "..SESE..", "..SSSS..", ".TTTTTT.", "STTTTTTS", "..TTTT..", "..PPPP..", "...PP...", "...BB...");
    const uint32_t boyC[] { 0xff5fbcff, 0xffffd8c0, 0xff2a1a26, 0xffffe066, 0xff4a5aa0, 0xff3a2a2a };

    ROWS (dogA, "........BB..", ".......BBBB.", "T......BBEBN", ".T.....BBBB.", "..BBBBBBBB..", "..BBBBBBBB..", "..B.B..B.B..", "..B.B..B.B..");
    ROWS (dogB, "........BB..", ".......BBBB.", "T......BBEBN", "T......BBBB.", "..BBBBBBBB..", "..BBBBBBBB..", "...BB..BB...", "...B....B...");
    const uint32_t dogC[] { 0xffd9a066, 0xff2a1a26, 0xff2a1a26, 0xffb07040 };

    ROWS (catA, "........K.K.", "........KKKK", "K.......KEKE", "K.......KKKK", ".KKKKKKKKKK.", "..KKKKKKKK..", "..K.K..K.K..");
    ROWS (catB, "........K.K.", "........KKKK", ".K......KEKE", ".K......KKKK", ".KKKKKKKKKK.", "..KKKKKKKK..", "...KK..KK...");
    const uint32_t catC[] { 0xffa0a0b0, 0xff3fd06a };
    const uint32_t blackCatC[] { 0xff101014, 0xffffe020 };

    ROWS (bunnyA, "......W.W.", "......W.W.", "......WWW.", ".....WWEWN", "..WWWWWWW.", ".WWWWWWWW.", "WWWWWWWW..", ".WW...WW..");
    const uint32_t bunnyC[] { 0xffffffff, 0xff2a1a26, 0xffff8fb8 };

    ROWS (carA, ".....GGGGG......", "....GwwGwwG.....", "...GwwwGwwwG....", ".GGGGGGGGGGGGGG.", "GGGGGGGGGGGGGGGY", "GGGGGGGGGGGGGGGG", "..XXX......XXX..", "..XXX......XXX..");
    ROWS (carB, ".....GGGGG......", "....GwwGwwG.....", "...GwwwGwwwG....", ".GGGGGGGGGGGGGG.", "GGGGGGGGGGGGGGGY", "GGGGGGGGGGGGGGGG", "..X.X......X.X..", "..XXX......XXX..");
    const uint32_t carC[] { 0xffff6fb4, 0xffc8ecff, 0xfffff2a8, 0xff2a2a35 };
    const uint32_t carC2[] { 0xff5fbcff, 0xffe8f6ff, 0xfffff2a8, 0xff2a2a35 };

    ROWS (skaterA, "..HHH...", "..SSS...", "..SES...", ".TTTT...", "S.TT.S..", "..PP....", ".P..P...", "KKKKKKKK", ".O....O.");
    const uint32_t skaterC[] { 0xff3a2a2a, 0xffffd8c0, 0xff2a1a26, 0xffff6f8f, 0xff4a5aa0, 0xffb77bff, 0xffffffff };

    ROWS (duckA, "....YYY..", "...YYEYO.", "....YYYOO", "YYYYYYY..", ".YYYYYY..", "..YYYY...", "...O.O...");
    const uint32_t duckC[] { 0xfffff0a0, 0xff2a1a26, 0xffff9f40 };
    ROWS (chickA, ".yy.", "yyEo", "yyy.", ".o..");
    const uint32_t chickC[] { 0xffffe066, 0xff2a1a26, 0xffff9f40 };

    ROWS (snailA, "...PPP.....", "..PPPPP....", "..PPMPP.E.E", "..PPPPP.S.S", ".SSSSSSSSSS");
    const uint32_t snailC[] { 0xffff8cc0, 0xffb77bff, 0xff2a1a26, 0xffd8f0b0 };

    ROWS (unicornA, "............Y.", "...........Y..", "..........WWW.", ".........RWEWW", ".........GWWWW", "..BWWWWWWWWW..", ".BWWWWWWWWWW..", "B.WWWWWWWWW...", "..W.W...W.W...", "..W.W...W.W...");
    ROWS (unicornB, "............Y.", "...........Y..", "..........WWW.", ".........RWEWW", ".........GWWWW", "..BWWWWWWWWW..", ".BWWWWWWWWWW..", "B.WWWWWWWWW...", "...WW...WW....", "...W.....W....");
    const uint32_t unicornC[] { 0xffffe066, 0xffffffff, 0xffff5f7a, 0xff2a1a26, 0xff7ddc8a, 0xff5fbcff };

    ROWS (dinoA, ".......DDDD.", "......DDEDDD", "......DDDDDD", "......DDD...", "D....DDDDD..", "DD..DDDDDDD.", ".DDDDDDDDD..", "..DDDDDDD...", "...D...D....", "...D...D....");
    ROWS (dinoB, ".......DDDD.", "......DDEDDD", "......DDDDDD", "......DDD...", "D....DDDDD..", "DD..DDDDDDD.", ".DDDDDDDDD..", "..DDDDDDD...", "....D.D.....", "....D.D.....");
    const uint32_t dinoC[] { 0xff7ddc8a, 0xff2a1a26 };

    // --- Bajo el mar
    ROWS (fishA, "...FFF..", "T.FFFFF.", "TTFFFEFF", "T.FFFFF.", "...FFF..");
    ROWS (fishB, "...FFF..", ".TFFFFF.", ".TFFFEFF", ".TFFFFF.", "...FFF..");
    const uint32_t fishC1[] { 0xffff9f40, 0xffffffff, 0xff2a1a26 };
    const uint32_t fishC2[] { 0xffffe066, 0xff5fbcff, 0xff2a1a26 };
    const uint32_t fishC3[] { 0xffff6fb4, 0xffb77bff, 0xff2a1a26 };

    ROWS (turtleA, "....SSSS....", "...SSDSSSHH.", "..SSSSDSSHEH", "..SSSSSSSHHH", ".SSSSSSSS...", "..H.H..H.H..");
    ROWS (turtleB, "....SSSS....", "...SSDSSSHH.", "..SSSSDSSHEH", "..SSSSSSSHHH", ".SSSSSSSS...", "...HH..HH...");
    const uint32_t turtleC[] { 0xff4a9a5a, 0xff2a6a3a, 0xff9fe0a0, 0xff2a1a26 };

    ROWS (octoA, "..OOOOO..", ".OOOOOOO.", ".OEOOOEO.", ".OOOOOOO.", "..OOOOO..", ".O.O.O.O.", "O.O.O.O.O");
    ROWS (octoB, "..OOOOO..", ".OOOOOOO.", ".OEOOOEO.", ".OOOOOOO.", "..OOOOO..", "O.O.O.O.O", ".O.O.O.O.");
    const uint32_t octoC[] { 0xffff6fb4, 0xff2a1a26 };

    ROWS (subA, "......YY........", "......YY........", "...YYYYYYYYYY...", "..YYwYYwYYwYYY..", ".YYYYYYYYYYYYYYP", "..YYYYYYYYYYYY.P", "...YYYYYYYYYY...");
    const uint32_t subC[] { 0xffffd34d, 0xffc8ecff, 0xff8a8a9a };

    ROWS (jellyA, ".JJJJJ.", "JJJJJJJ", "JEJJJEJ", "JJJJJJJ", ".t.t.t.", "t.t.t.t", ".t.t.t.");
    ROWS (jellyB, ".JJJJJ.", "JJJJJJJ", "JEJJJEJ", "JJJJJJJ", "t.t.t.t", ".t.t.t.", "t.t.t.t");
    const uint32_t jellyC[] { 0xffe0b0ff, 0xff2a1a26, 0xffc890f0 };

    // --- Terror
    ROWS (zombieA, "..ZZZZ.....", "..ZRZZR....", "..ZZZZ.....", "..TTTTZZZZ.", ".TTTTT.....", "..TTTT.....", "..PPPP.....", "..P..P.....", "..P..P.....");
    ROWS (zombieB, "..ZZZZ.....", "..ZRZZR....", "..ZZZZ.....", "..TTTTZZZZ.", ".TTTTT.....", "..TTTT.....", "..PPPP.....", "...PP......", "...PP......");
    const uint32_t zombieC[] { 0xff6a8a5a, 0xffff2020, 0xff5a4a6a, 0xff3a3040 };

    ROWS (skelA, "..WWW..", "..KWK..", "..WWW..", "...W...", ".WWWWW.", "W.WWW.W", "..WWW..", "..W.W..", "..W.W..");
    ROWS (skelB, "..WWW..", "..KWK..", "..WWW..", "...W...", ".WWWWW.", "W.WWW.W", "..WWW..", "...W...", "...W...");
    const uint32_t skelC[] { 0xffe8e8d8, 0xff000000 };

    ROWS (ghostA, "..GGGG..", ".GGGGGG.", "GGKGGKGG", "GGGGGGGG", "GGGKKGGG", "GGGGGGGG", "G.GG.GG.");
    ROWS (ghostB, "..GGGG..", ".GGGGGG.", "GGKGGKGG", "GGGGGGGG", "GGGKKGGG", "GGGGGGGG", ".GG.GG.G");
    const uint32_t ghostC[] { 0xffd8dcf0, 0xff101018 };

    #undef ROWS

    #define SPR(a, b, keys, col) Sprite { a, b, (int) std::size (a), keys, col }
    const Sprite sprites[] = {
        SPR (girlA, girlB, "HSEDL", girlC),           // 0
        SPR (boyA, boyB, "CSETPB", boyC),              // 1
        SPR (dogA, dogB, "BENT", dogC),                // 2
        SPR (catA, catB, "KE", catC),                  // 3
        SPR (bunnyA, nullptr, "WEN", bunnyC),          // 4 (salta)
        SPR (carA, carB, "GwYX", carC),                // 5
        SPR (carA, carB, "GwYX", carC2),               // 6
        SPR (skaterA, nullptr, "HSETPKO", skaterC),    // 7
        SPR (duckA, nullptr, "YEO", duckC),            // 8 (con patitos)
        SPR (snailA, nullptr, "PMES", snailC),         // 9
        SPR (unicornA, unicornB, "YWRGEB", unicornC),  // 10
        SPR (dinoA, dinoB, "DE", dinoC),               // 11
        SPR (fishA, fishB, "FTE", fishC1),             // 12
        SPR (fishA, fishB, "FTE", fishC2),             // 13
        SPR (fishA, fishB, "FTE", fishC3),             // 14
        SPR (turtleA, turtleB, "SDHE", turtleC),       // 15
        SPR (octoA, octoB, "OE", octoC),               // 16
        SPR (subA, nullptr, "YwP", subC),              // 17
        SPR (jellyA, jellyB, "JEt", jellyC),           // 18
        SPR (zombieA, zombieB, "ZRTP", zombieC),       // 19
        SPR (skelA, skelB, "WK", skelC),               // 20
        SPR (ghostA, ghostB, "GK", ghostC),            // 21
        SPR (catA, catB, "KE", blackCatC),             // 22
    };
    const Sprite chick = SPR (chickA, nullptr, "yEo", chickC);
    #undef SPR

    // Velocidad (pixeles del mundo por segundo) y si flota/nada
    struct KindInfo { float minSpeed, maxSpeed; bool floats; };
    const KindInfo kindInfo[] = {
        { 9, 13, false }, { 9, 13, false }, { 15, 22, false }, { 14, 20, false }, { 12, 16, false },
        { 40, 60, false }, { 40, 60, false }, { 24, 30, false }, { 8, 10, false }, { 2.5f, 3.5f, false },
        { 20, 26, false }, { 10, 14, false },
        { 10, 18, true }, { 10, 18, true }, { 10, 18, true }, { 5, 7, true }, { 6, 9, true }, { 10, 13, true }, { 3, 5, true },
        { 4, 6, false }, { 8, 11, false }, { 9, 12, true }, { 16, 22, false },
    };

    const int normalKinds[] { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    const int waterKinds[]  { 12, 13, 14, 12, 13, 14, 15, 16, 17, 18 };
    const int horrorKinds[] { 19, 20, 21, 22, 19 };
}

PixelWorld::Theme PixelWorld::themeFor (int s) noexcept
{
    if (s == sceneUnderwater) return Theme::water;
    if (s == sceneHaunted || s == sceneCemetery) return Theme::horror;
    return Theme::normal;
}

void PixelWorld::updateWalkers (double t, double dt)
{
    const auto theme = themeFor (shown);
    if (theme != walkerTheme)
    {
        walkerTheme = theme;
        walkers.clear();
        nextSpawn = t + 1.0;
    }

    for (auto& wk : walkers)
        wk.x += (double) wk.speed * wk.dir * dt;
    walkers.erase (std::remove_if (walkers.begin(), walkers.end(),
                                   [this] (const Walker& wk) { return wk.x < -40.0 || wk.x > (double) w + 40.0; }),
                   walkers.end());

    if (t >= nextSpawn)
    {
        nextSpawn = t + 2.0 + rng.nextDouble() * 5.0;
        if (walkers.size() < 4)
        {
            int kind = 0;
            if (theme == Theme::water)       kind = waterKinds[rng.nextInt ((int) std::size (waterKinds))];
            else if (theme == Theme::horror) kind = horrorKinds[rng.nextInt ((int) std::size (horrorKinds))];
            else                             kind = normalKinds[rng.nextInt ((int) std::size (normalKinds))];

            Walker wk;
            wk.kind = kind;
            wk.dir = rng.nextBool() ? 1 : -1;
            wk.x = wk.dir > 0 ? -30.0 : (double) w + 10.0;
            const auto& info = kindInfo[kind];
            wk.speed = info.minSpeed + rng.nextFloat() * (info.maxSpeed - info.minSpeed);
            wk.born = t;
            wk.yOffset = info.floats ? (float) (2 + rng.nextInt (10)) : 0.0f;
            walkers.push_back (wk);
        }
    }
}

void PixelWorld::drawWalkers (Canvas& c, double t) const
{
    for (const auto& wk : walkers)
    {
        const auto& sp = sprites[wk.kind];
        const auto& info = kindInfo[wk.kind];
        const bool frameB = std::fmod ((t - wk.born) * (2.0 + wk.speed * 0.25), 2.0) >= 1.0;
        const bool flip = wk.dir < 0;
        int bottom = groundRow;
        if (info.floats)
            bottom = groundRow - (int) wk.yOffset + (int) std::lround (std::sin ((t - wk.born) * 2.0) * 1.5);
        if (wk.kind == 4)   // el conejito va dando saltitos
            bottom -= (int) std::lround (std::abs (std::sin ((t - wk.born) * 7.0)) * 4.0);

        drawSprite (c, sp, (int) std::floor (wk.x), bottom, frameB, flip);

        if (wk.kind == 8)   // mama pato con dos patitos detras
            for (int k = 1; k <= 2; ++k)
                drawSprite (c, chick, (int) std::floor (wk.x) - wk.dir * (6 * k + 2) + (flip ? 5 : 0), bottom, false, flip);
    }
}

//==============================================================================
void PixelWorld::drawScene (Canvas& c, int s, double t) const
{
    const int gy = groundRow;          // superficie del suelo
    const double far = t * 3.0, near = t * 16.0;

    switch (s)
    {
        //----------------------------------------------------------------------
        case 0: // PARQUE DE ATRACCIONES
        {
            c.skyBands (0xff7fd3ff, 0xffffd6ec, 40, 6);
            repeat (t * 1.5, 110, w, [&] (int x, int) { cloud (c, x + 10, 4, 0xffffffff, 0xffdbeeff); });

            repeat (far, 220, w, [&] (int x, int k)
            {
                // Noria girando
                const int cx = x + 60, cy = 30, r = 20;
                c.ring (cx, cy, r, 0xffff5fa2);
                c.ring (cx, cy, r - 1, 0xffff8cc0);
                for (int i = 0; i < 8; ++i)
                {
                    const double a = t * 0.35 + i * MathConstants<double>::twoPi / 8.0;
                    const int ex = cx + (int) std::round (std::cos (a) * r), ey = cy + (int) std::round (std::sin (a) * r);
                    c.line (cx, cy, ex, ey, 0xffffb3d6);
                    static const uint32_t cab[] { 0xffff4f9e, 0xffb77bff, 0xff5fbcff, 0xffffd34d };
                    c.fill (ex - 2, ey, 5, 4, cab[(i + k) % 4]);
                }
                c.disc (cx, cy, 2, 0xffffffff);

                // Montaña rusa
                for (int i = 0; i < 120; ++i)
                {
                    const int px = x + 95 + i;
                    const int py = 22 + (int) std::round (std::sin (i * 0.09) * 9.0);
                    c.set (px, py, 0xffb77bff);
                    c.set (px, py + 1, 0xff8f55e0);
                    if (i % 10 == 0) c.fill (px, py + 2, 1, 40, 0xffd9c2ff);
                }
                // Vagoncito
                const int vi = (int) std::fmod (t * 30.0, 120.0);
                const int vy = 22 + (int) std::round (std::sin (vi * 0.09) * 9.0);
                c.fill (x + 95 + vi - 3, vy - 3, 7, 3, 0xffff4f9e);

                // Carpa de circo
                const int tx = x + 190;
                for (int y = 0; y < 16; ++y)
                {
                    const int half = y + 1;
                    for (int xx = -half; xx <= half; ++xx)
                        c.set (tx + xx, 18 + y, ((xx + 40) / 3) % 2 ? 0xffff4f9e : 0xffffffff);
                }
                c.fill (tx, 13, 1, 5, 0xff8a1d55);
                c.fill (tx + 1, 13, 3, 2, 0xffffd34d);
            });

            // Suelo: césped a cuadros + camino
            for (int y = gy; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const int sx = x + (int) near;
                    c.set (x, y, ((sx / 4 + y / 4) % 2) ? 0xff7ddc8a : 0xff6ccc7a);
                }
            c.fill (0, gy, w, 1, 0xff4fae64);
            repeat (near, 14, w, [&] (int x, int) { c.fill (x, gy - 5, 1, 5, 0xffffffff); c.fill (x - 6, gy - 4, 14, 1, 0xffffffff); });
            repeat (near, 90, w, [&] (int x, int k)
            {
                // Carrito de helados
                c.fill (x + 30, gy - 6, 10, 5, 0xffff8cc0);
                c.fill (x + 29, gy - 8, 12, 2, 0xffffffff);
                c.disc (x + 32, gy - 1, 1, 0xff8a1d55);
                c.disc (x + 38, gy - 1, 1, 0xff8a1d55);
                flower (c, x + 60, gy - 6, (k % 2) ? 0xffff4f9e : 0xffb77bff);
            });
            break;
        }

        //----------------------------------------------------------------------
        case 1: // PLAYA
        {
            c.skyBands (0xff4ec3ff, 0xfffff1b8, 40, 6);
            // Sol
            c.disc (238, 12, 9, 0xffffd34d);
            c.disc (238, 12, 7, 0xffffe680);
            for (int i = 0; i < 8; ++i)
            {
                const double a = i * MathConstants<double>::twoPi / 8.0 + t * 0.2;
                c.set (238 + (int) std::round (std::cos (a) * 13), 12 + (int) std::round (std::sin (a) * 13), 0xffffd34d);
            }
            // Gaviotas
            repeat (t * 8.0, 140, w, [&] (int x, int k)
            {
                const int y = 8 + (k % 3) * 4 + ((int) (t * 4.0 + k) % 2);
                c.set (x, y, 0xff5a3a5a); c.set (x + 1, y - 1, 0xff5a3a5a); c.set (x + 2, y, 0xff5a3a5a);
                c.set (x + 3, y - 1, 0xff5a3a5a); c.set (x + 4, y, 0xff5a3a5a);
            });
            // Mar al fondo
            c.fill (0, 28, w, 50, 0xff3fb6e8);
            for (int x = 0; x < w; ++x)
                if ((x + (int) (t * 6.0)) % 9 < 3) c.set (x, 28, 0xffffffff);
            // Palmeras
            repeat (far * 1.6, 120, w, [&] (int x, int)
            {
                for (int y = 0; y < 26; ++y)
                    c.fill (x + 20 + (y * y) / 90, 10 + y, 3, 1, y % 3 ? 0xffb07a4a : 0xff8d5a33);
                for (int i = -2; i <= 2; ++i)
                {
                    c.line (x + 21, 10, x + 21 + i * 7, 15 + std::abs (i) * 2, 0xff3fae5a);
                    c.line (x + 21, 11, x + 21 + i * 7, 16 + std::abs (i) * 2, 0xff2f9a4a);
                }
                c.disc (x + 20, 12, 1, 0xff8d5a33);
                c.disc (x + 23, 12, 1, 0xff8d5a33);
            });
            // Arena + espuma
            for (int y = gy; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const int sx = x + (int) near;
                    c.set (x, y, (hash (sx, y) % 9 == 0) ? 0xffffd08a : 0xffffe3a3);
                }
            repeat (near, 70, w, [&] (int x, int k)
            {
                // Sombrilla de rayas
                for (int i = -6; i <= 6; ++i)
                    c.fill (x + 20 + i, gy - 8 + std::abs (i) / 3, 1, 2, ((i + 6) / 2) % 2 ? 0xffff4f9e : 0xffffffff);
                c.fill (x + 20, gy - 6, 1, 6, 0xff8a1d55);
                // Estrella de mar y concha
                star (c, x + 45, gy + 3, 0xffff6f8f);
                c.fill (x + 58, gy + 4, 3, 2, (k % 2) ? 0xffffc2df : 0xffffffff);
                // Castillo de arena
                if (k % 2 == 0)
                {
                    c.fill (x + 2, gy - 5, 9, 5, 0xffe8b864);
                    c.fill (x + 1, gy - 7, 3, 2, 0xffe8b864);
                    c.fill (x + 9, gy - 7, 3, 2, 0xffe8b864);
                    c.set (x + 6, gy - 9, 0xffff4f9e);
                }
            });
            break;
        }

        //----------------------------------------------------------------------
        case 2: // PUEBLO CON CASITAS
        {
            c.skyBands (0xffffc6d9, 0xfffff0e0, 40, 6);
            repeat (t * 1.2, 120, w, [&] (int x, int) { cloud (c, x + 30, 3, 0xffffffff, 0xffffe0ea); });

            repeat (far * 1.5, 75, w, [&] (int x, int k)
            {
                static const uint32_t walls[] { 0xffffb3d6, 0xffc9b3ff, 0xffb3e3ff, 0xffffe0a3 };
                static const uint32_t roofs[] { 0xffe0457f, 0xff8f55e0, 0xff3f8fe0, 0xffff7a4a };
                const int hx = x + 10, top = 16 + (k % 2) * 3;
                c.fill (hx, top, 26, 30, walls[k % 4]);
                c.roof (hx + 13, top - 10, 16, 11, roofs[k % 4]);
                // Chimenea con humo
                c.fill (hx + 20, top - 12, 3, 6, 0xff8d5a33);
                for (int p = 0; p < 3; ++p)
                {
                    const double ph = std::fmod (t * 0.8 + p * 0.33 + k * 0.17, 1.0);
                    c.disc (hx + 21 + (int) (ph * 4.0), top - 14 - (int) (ph * 12.0), 1 + (int) (ph * 2.0), 0xffffffff);
                }
                // Ventanas con corazón
                c.fill (hx + 4, top + 5, 7, 6, 0xfffff6c2);
                c.fill (hx + 15, top + 5, 7, 6, 0xfffff6c2);
                heart (c, hx + 5, top + 6, 0xffff4f9e);
                c.fill (hx + 15, top + 5, 7, 1, 0xff8d5a33);
                c.fill (hx + 4, top + 5, 7, 1, 0xff8d5a33);
                // Árbol
                c.fill (x + 52, 24, 2, 20, 0xff8d5a33);
                c.disc (x + 53, 22, 6, 0xff5fc46e);
                c.disc (x + 51, 20, 3, 0xff7ddc8a);
            });

            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, y == gy ? 0xff4fae64 : (y % 3 ? 0xff7ddc8a : 0xff6ccc7a));
            repeat (near, 8, w, [&] (int x, int)
            {
                c.fill (x, gy - 6, 4, 6, 0xffffffff);
                c.set (x + 1, gy - 7, 0xffffffff); c.set (x + 2, gy - 7, 0xffffffff);
            });
            c.fill (0, gy - 4, w, 1, 0xffffffff);
            repeat (near, 46, w, [&] (int x, int k)
            {
                flower (c, x + 10, gy + 1, (k % 3 == 0) ? 0xffff4f9e : (k % 3 == 1 ? 0xffffd34d : 0xffb77bff));
                if (k % 4 == 0) { c.fill (x + 30, gy - 8, 6, 4, 0xffff6f8f); c.fill (x + 32, gy - 4, 2, 4, 0xff8d5a33); }
            });
            break;
        }

        //----------------------------------------------------------------------
        case 3: // BOSQUE DE CARAMELO
        {
            c.skyBands (0xffe2c4ff, 0xffffd6f0, 40, 6);
            repeat (t * 1.5, 95, w, [&] (int x, int k) { cloud (c, x + 20, 4 + (k % 2) * 4, (k % 2) ? 0xffffc2e0 : 0xffc2e6ff, 0xffffffff); });

            repeat (far * 1.6, 54, w, [&] (int x, int k)
            {
                // Árbol piruleta
                const int cx = x + 20, cy = 16 + (k % 3) * 3;
                c.fill (cx, cy, 2, 30, 0xffffffff);
                static const uint32_t col[] { 0xffff4f9e, 0xff5fbcff, 0xffb77bff, 0xffffd34d };
                c.disc (cx, cy, 8, col[k % 4]);
                for (int i = 0; i < 24; ++i)   // espiral
                {
                    const double a = i * 0.55 + t * 0.6;
                    const double r = i * 0.32;
                    c.set (cx + (int) std::round (std::cos (a) * r), cy + (int) std::round (std::sin (a) * r), 0xffffffff);
                }
                // Bastón de caramelo
                const int bx = x + 44;
                for (int y = 0; y < 22; ++y)
                    c.fill (bx, 22 + y, 3, 1, ((y / 2) % 2) ? 0xffff3f6f : 0xffffffff);
                c.fill (bx + 1, 20, 4, 2, 0xffff3f6f);
                c.fill (bx + 4, 22, 2, 3, 0xffffffff);
            });

            // Suelo de chocolate con glaseado
            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, (y % 4 == 0) ? 0xff7a4a3a : 0xff8d5a43);
            for (int x = 0; x < w; ++x)
            {
                const int sx = x + (int) near;
                const int drip = (hash (sx / 3, 7) % 4 == 0) ? 3 : 1;
                c.fill (x, gy, 1, drip, 0xffffb3d6);
            }
            repeat (near, 40, w, [&] (int x, int k)
            {
                static const uint32_t gum[] { 0xffff4f9e, 0xff5fbcff, 0xffffd34d, 0xff7ddc8a };
                c.disc (x + 12, gy - 2, 3, gum[k % 4]);
                c.fill (x + 9, gy - 1, 7, 2, gum[k % 4]);
                c.set (x + 11, gy - 4, 0xffffffff);
            });
            break;
        }

        //----------------------------------------------------------------------
        case 4: // CIUDAD DE NOCHE
        {
            c.skyBands (0xff241245, 0xff7a2f7a, 40, 6);
            for (int i = 0; i < 40; ++i)
            {
                const int sx = (int) (hash (i, 1) % (uint32_t) w), sy = (int) (hash (i, 2) % 30u);
                const bool on = ((hash (i, 3) + (uint32_t) (t * 3.0)) % 5) != 0;
                if (on) c.set (sx, sy, 0xffffffff);
            }
            // Luna
            c.disc (40, 10, 7, 0xfffff2b3);
            c.disc (43, 8, 6, 0xff2a1550);

            repeat (far * 1.6, 36, w, [&] (int x, int k)
            {
                const int bh = 14 + (int) (hash (k, 9) % 16u);
                const int top = 34 - bh + 10;
                static const uint32_t bcol[] { 0xff3a2060, 0xff4a2470, 0xff32205a };
                c.fill (x, top, 30, 60, bcol[k % 3]);
                for (int wy = top + 3; wy < 60; wy += 5)
                    for (int wx = x + 3; wx < x + 27; wx += 6)
                        if (hash (wx + k * 31, wy) % 3 != 0)
                            c.fill (wx, wy, 3, 2, (hash (wx, wy) % 4 == 0) ? 0xffff8cc0 : 0xffffe680);
                if (k % 4 == 0 && std::fmod (t, 1.0) < 0.7)
                    heart (c, x + 12, top - 7, 0xffff3f9e);   // neón
            });

            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, y == gy ? 0xff8a6aa0 : 0xff3a2a4a);
            repeat (near, 24, w, [&] (int x, int) { c.fill (x, gy + 5, 10, 1, 0xffffe680); });
            repeat (near, 64, w, [&] (int x, int)
            {
                c.fill (x + 20, gy - 9, 1, 9, 0xffc0a0d0);
                c.fill (x + 18, gy - 10, 5, 2, 0xfffff2b3);
                c.set (x + 20, gy - 8, 0xfffff2b3);
            });
            break;
        }


        //----------------------------------------------------------------------
        case sceneHaunted: // BOSQUE MALDITO (modo terror)
        {
            c.skyBands (0xff050208, 0xff2a0610, 60, 6);
            // Luna de sangre
            c.disc (220, 22, 13, 0xff8a0a10);
            c.disc (220, 22, 11, 0xffb3141c);
            c.set (215, 18, 0xffd03030); c.set (224, 25, 0xff700008);
            // Murciélagos
            for (int i = 0; i < 6; ++i)
            {
                const int bx = (int) (std::fmod (t * (10.0 + i * 3.0) + i * 53.0, (double) w + 20.0)) - 10;
                const int by = 12 + (int) (hash (i, 4) % 30u) + (int) (std::sin (t * 4.0 + i) * 3.0);
                const bool up = std::fmod (t * 8.0 + i, 2.0) < 1.0;
                c.set (bx, by, 0xff000000);
                c.set (bx - 1, by + (up ? -1 : 1), 0xff000000); c.set (bx + 1, by + (up ? -1 : 1), 0xff000000);
                c.set (bx - 2, by + (up ? -2 : 1), 0xff000000); c.set (bx + 2, by + (up ? -2 : 1), 0xff000000);
            }
            // Árboles muertos (lejos y cerca)
            auto deadTree = [&c, gy] (int x, int hgt, uint32_t col)
            {
                c.fill (x, gy - hgt, 3, hgt, col);
                c.line (x + 1, gy - hgt + 6, x - 7, gy - hgt - 2, col);
                c.line (x + 1, gy - hgt + 10, x + 9, gy - hgt + 1, col);
                c.line (x - 4, gy - hgt + 2, x - 6, gy - hgt - 6, col);
                c.line (x + 6, gy - hgt + 4, x + 10, gy - hgt - 3, col);
            };
            repeat (far * 1.5, 40, w, [&] (int x, int k) { deadTree (x + 10, 34 + (int) (hash (k, 5) % 14u), 0xff1a0a12); });
            // Ojos que parpadean entre los árboles
            repeat (far * 1.5, 70, w, [&] (int x, int k)
            {
                if (((int) (t * 1.3) + k) % 4 == 0) return;
                const int ey = gy - 12 - (int) (hash (k, 6) % 22u);
                c.set (x + 30, ey, 0xffff2020); c.set (x + 33, ey, 0xffff2020);
            });
            repeat (near, 90, w, [&] (int x, int k) { deadTree (x + 40, 50 + (int) (hash (k, 7) % 12u), 0xff070305); });
            // Suelo
            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, y == gy ? 0xff2a1018 : 0xff12070a);
            repeat (near, 30, w, [&] (int x, int k) { if (k % 2) c.fill (x + 5, gy - 2, 1, 2, 0xff3a1a20); });
            break;
        }

        //----------------------------------------------------------------------
        case sceneCemetery: // CEMENTERIO
        {
            c.skyBands (0xff0a0c18, 0xff3a3550, 60, 6);
            for (int i = 0; i < 30; ++i)
                c.set ((int) (hash (i, 11) % (uint32_t) w), (int) (hash (i, 12) % 40u), 0xffb0b0c0);
            c.disc (60, 20, 10, 0xffe8e8d0);
            c.disc (64, 18, 9, 0xff16182a);
            // Verja
            repeat (far * 1.2, 6, w, [&] (int x, int) { c.fill (x, gy - 20, 1, 20, 0xff202030); c.set (x, gy - 21, 0xff303045); });
            c.fill (0, gy - 18, w, 1, 0xff202030);
            // Lápidas
            repeat (near * 0.6, 46, w, [&] (int x, int k)
            {
                const int hgt = 12 + (int) (hash (k, 13) % 6u);
                const int lx = x + 12;
                c.fill (lx, gy - hgt, 12, hgt, 0xff6a6a78);
                c.disc (lx + 6, gy - hgt, 6, 0xff6a6a78);
                c.fill (lx + 1, gy - hgt, 1, hgt, 0xff8a8a98);
                // "RIP"
                c.fill (lx + 3, gy - hgt + 1, 1, 4, 0xff30303a);
                c.fill (lx + 5, gy - hgt + 1, 1, 4, 0xff30303a);
                c.fill (lx + 7, gy - hgt + 1, 1, 4, 0xff30303a);
                c.set (lx + 8, gy - hgt + 1, 0xff30303a);
                if (k % 3 == 0) // cruz
                {
                    c.fill (x + 36, gy - 18, 2, 18, 0xff4a4a58);
                    c.fill (x + 33, gy - 14, 8, 2, 0xff4a4a58);
                }
            });
            // Cuervo
            const int cx = (int) std::fmod (t * 6.0, (double) w + 40.0) - 20;
            c.fill (cx, 30, 4, 2, 0xff000000); c.set (cx + 4, 30, 0xff000000); c.set (cx + 5, 31, 0xffd0a020);
            // Suelo
            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, y == gy ? 0xff2a3a24 : 0xff141a12);
            repeat (near * 0.6, 14, w, [&] (int x, int k) { if (k % 3) c.set (x + 3, gy - 1, 0xff3a4a30); });
            break;
        }


        //----------------------------------------------------------------------
        case sceneUnderwater: // BAJO EL MAR
        {
            c.skyBands (0xff3fb8e8, 0xff0a2a6a, h, 8);
            // Rayos de luz
            for (int k = 0; k < 5; ++k)
            {
                const int x0 = 30 + k * 60 + (int) (std::sin (t * 0.3 + k) * 10.0);
                for (int y = 0; y < 90; ++y)
                    if ((y + k) % 2 == 0)
                    {
                        const int xx = x0 + y / 3;
                        auto col = Colour (c.px[jlimit (0, h - 1, y) * w + jlimit (0, w - 1, xx)]).brighter (0.18f).getARGB();
                        c.fill (xx, y, 4, 1, col);
                    }
            }
            // Peces lejanos (siluetas)
            repeat (far * 2.0, 50, w, [&] (int x, int k)
            {
                const int fy = 20 + (int) (hash (k, 21) % 40u);
                c.fill (x + 10, fy, 4, 2, 0xff2a5a9a);
                c.set (x + 9, fy, 0xff2a5a9a); c.set (x + 9, fy + 1, 0xff2a5a9a);
            });
            // Barco hundido al fondo
            repeat (far * 0.8, 220, w, [&] (int x, int)
            {
                const int bx = x + 60, by = gy - 14;
                c.fill (bx, by, 40, 10, 0xff3a2a3a);
                c.fill (bx + 4, by - 3, 30, 3, 0xff4a3444);
                c.fill (bx + 18, by - 22, 2, 19, 0xff4a3444);
                c.fill (bx + 20, by - 20, 10, 8, 0xff5a8ab0);
                for (int px = bx + 6; px < bx + 36; px += 8) c.disc (px, by + 4, 1, 0xff1a2a4a);
            });
            // Burbujas que suben
            for (int i = 0; i < 26; ++i)
            {
                const int bx = (int) (hash (i, 31) % (uint32_t) w) + (int) (std::sin (t * 2.0 + i) * 2.0);
                const int by = h - (int) std::fmod (t * (10.0 + (double) (hash (i, 32) % 14u)) + (double) (hash (i, 33) % 200u), (double) h + 10.0);
                if (i % 3 == 0) c.ring (bx, by, 2, 0xffc8f0ff);
                else c.set (bx, by, 0xffc8f0ff);
            }
            // Suelo de arena
            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, y == gy ? 0xfff0d890 : ((y + 1) % 3 == 0 ? 0xffd8c078 : 0xffe8cc84));
            // Algas que se mecen y corales
            repeat (near * 0.7, 22, w, [&] (int x, int k)
            {
                const int hgt = 8 + (int) (hash (k, 34) % 14u);
                for (int y = 0; y < hgt; ++y)
                {
                    const int sway = (int) std::lround (std::sin (t * 1.6 + y * 0.4 + k) * (double) y * 0.15);
                    c.set (x + 4 + sway, gy - y, 0xff2fa060);
                    if (y % 3 == 0) c.set (x + 5 + sway, gy - y, 0xff4fc070);
                }
                if (k % 3 == 0)
                {
                    c.fill (x + 12, gy - 6, 2, 6, 0xffff6fb4);
                    c.fill (x + 10, gy - 9, 2, 5, 0xffff6fb4);
                    c.fill (x + 14, gy - 8, 2, 4, 0xffff6fb4);
                }
                if (k % 4 == 1) star (c, x + 16, gy + 3, 0xffff9f40);
            });
            // Cofre del tesoro
            repeat (near * 0.7, 160, w, [&] (int x, int)
            {
                c.fill (x + 80, gy - 6, 10, 6, 0xff8a5a2a);
                c.fill (x + 80, gy - 8, 10, 2, 0xffa06a30);
                c.fill (x + 84, gy - 5, 2, 2, 0xffffd34d);
                if (std::fmod (t, 2.0) < 1.0) c.set (x + 88, gy - 10, 0xffffffff);
            });
            break;
        }

        //----------------------------------------------------------------------
        default: // NUBES Y ARCOÍRIS
        {
            c.skyBands (0xffb8e2ff, 0xffffe0f5, 40, 6);
            static const uint32_t rainbow[] { 0xffff5f7a, 0xffffa64d, 0xffffe066, 0xff7ddc8a, 0xff5fbcff, 0xffb77bff };
            const int cx = w / 2 + (int) (std::sin (t * 0.1) * 20.0), cy = 46;
            for (int b = 0; b < 6; ++b)
            {
                const int r0 = 44 - b * 3;
                for (int y = -r0; y <= 0; ++y)
                    for (int x = -r0; x <= r0; ++x)
                    {
                        const int d = x * x + y * y;
                        if (d <= r0 * r0 && d > (r0 - 3) * (r0 - 3))
                            c.set (cx + x, cy + y, rainbow[b]);
                    }
            }
            repeat (far * 1.4, 130, w, [&] (int x, int)
            {
                // Castillo en las nubes
                const int bx = x + 30;
                c.fill (bx, 18, 24, 20, 0xffffffff);
                c.fill (bx - 3, 12, 6, 26, 0xffffffff);
                c.fill (bx + 21, 12, 6, 26, 0xffffffff);
                c.roof (bx, 6, 4, 6, 0xffff8cc0);
                c.roof (bx + 24, 6, 4, 6, 0xffff8cc0);
                c.roof (bx + 12, 9, 7, 9, 0xffb77bff);
                c.fill (bx + 10, 28, 4, 10, 0xffffc2df);
                heart (c, bx + 10, 21, 0xffff4f9e);
                cloud (c, bx - 12, 30, 0xffffffff, 0xffe0f0ff);
                cloud (c, bx + 18, 32, 0xffffffff, 0xffe0f0ff);
            });
            // Suelo de nubes
            for (int y = gy; y < h; ++y)
                c.fill (0, y, w, 1, (y % 3 == 0) ? 0xffeaf6ff : 0xffffffff);
            repeat (near, 12, w, [&] (int x, int) { c.disc (x + 6, gy, 4, 0xffffffff); c.set (x + 4, gy - 3, 0xffd6ecff); });
            repeat (near, 50, w, [&] (int x, int k)
            {
                const bool on = ((int) (t * 4.0) + k) % 3 != 0;
                if (on) star (c, x + 20, gy - 6, 0xffffd34d);
                heart (c, x + 38, gy - 6, 0xffff8cc0);
            });
            break;
        }
    }
}
