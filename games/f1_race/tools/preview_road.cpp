/*
 * Renders the road to a BMP with the code the demo runs.
 *
 * The projection is the whole point of phase F2, and it is a thing you have to
 * look at. Flashing a board for every tweak is not a workflow, so this tool
 * builds the same `Projection`, walks the same curvature table and paints
 * through the same `road::paint` -- only the sink is different: an RGB332 byte
 * buffer instead of a framebuffer, dumped as a 24-bit BMP.
 *
 * Build and run from the demo folder:
 *
 *   c++ -std=c++17 -O2 -I src tools/preview_road.cpp -o /tmp/preview_road
 *   /tmp/preview_road --circuit 0 --z 96 --x 0 -o /tmp/road.bmp
 *
 * `--z` is in segments, `--size WxH` sets the canvas (240x240 and 320x240 are
 * the two real ones) and `--x` is the car's lateral position in -256..256. The
 * eye follows 88 % of that, exactly as the scene does, so the road shears under
 * the car; `--eye` overrides the eye's own position when a frame needs the two
 * separated. `--frame centre|left|right` picks the steering frame. The tiles are
 * blitted from `src/generated/car.h`, the same bytes the demo uploads, with a
 * local colour table because the engine's palette is not available outside the
 * engine.
 *
 * The HUD band is drawn by `hud::paint` -- the very function the demo calls,
 * through the target interface it was written against -- so what this tool shows
 * is the band's real geometry, in the real font metrics, at the real columns.
 * The glyphs are a 5x7 face owned by this file: pulling the engine's font in
 * would drag SDL and the Arduino shim behind it. The letterforms are therefore
 * this tool's, but the cells, the advances and every position are the demo's.
 *
 *   --kmh 137 --gear hi --time 33 --score 420 --state running|timeout|finish
 *   --no-hud
 *
 * Since F4 the traffic is here too, placed by `road::planRivals` and blitted
 * from the same frames and palettes the panel uploads, so a rival that reads
 * wrong at 24 pixels reads wrong here first. The band carries the circuit's
 * minimap, so `--z` moves the dot as well as the camera.
 *
 *   --rivals N | --no-rivals   override the circuit's own field
 *   --ahead N                  draw the car N segments down the road (the
 *                              finish sequence's receding car) instead of at
 *                              the bottom
 *   --screen N                 draw the full-screen circuit presentation for
 *                              circuit N instead of the road
 *   --seed N                   lay the field out from another seed
 *   --tone day|sunset|night|forest  repaint this circuit's sky
 *   --title | --level N        draw the title screen instead of the road
 *
 * The BMP header is written with host integers, so the tool is little-endian
 * only -- it is a development aid, not a shipped asset path.
 */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/render/CircuitScreen.h"
#include "game/render/HudPainter.h"
#include "game/render/TitlePainter.h"
#include "game/rules/Circuit.h"
#include "game/rules/Levels.h"
#include "game/rules/Minimap.h"
#include "game/rules/Palette.h"
#include "game/rules/RoadMath.h"
#include "game/rules/RoadTraffic.h"
#include "game/rules/RoadView.h"
#include "game/rules/Traffic.h"
#include "generated/car.h"
#include "generated/circuits.h"
#include "generated/rivals.h"

namespace {

/// A span sink with the demo's clipping rules, backed by one byte per pixel.
struct Canvas {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;

    Canvas(int w, int h) : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, 0) {}

    void span(int x, int y, int w, f1::palette::Rgb colour) {
        if (y < 0 || y >= height) {
            return;
        }
        if (x < 0) {
            w += x;
            x = 0;
        }
        if (x + w > width) {
            w = width - x;
        }
        if (w <= 0) {
            return;
        }
        std::memset(pixels.data() + static_cast<std::size_t>(y) * width + x,
                    f1::palette::toRgb332(colour), static_cast<std::size_t>(w));
    }

    void fill(int x, int y, int w, int h, f1::palette::Rgb colour) {
        for (int row = 0; row < h; ++row) {
            span(x, y + row, w, colour);
        }
    }

    void set(int x, int y, f1::palette::Rgb colour) {
        span(x, y, 1, colour);
    }
};

/// The car's palette slots with the RGB values the engine's PR32 palette gives
/// the names `assets/Car.h` uses (see `PaletteDefs.h`). The canvas is RGB332, so
/// these narrow exactly the way the demo's own surface narrows them.
constexpr f1::palette::Rgb kCarInks[6] = {
    {0, 0, 0},       // 0 transparent, never drawn
    {193, 18, 31},   // 1 body: Color::Red, PR32 0xB884 (#C1121F)
    {255, 255, 255}, // 2 wing: Color::White, 0xFFFF
    {0, 0, 0},       // 3 tyres and cockpit: Color::Black, 0x0000
    {106, 4, 15},    // 4 body shadow: Color::DarkRed, PR32 0x6822 (#6A040F)
    {141, 141, 141}, // 5 rims: Color::Gray, PR32 0x8C71 (#8D8D8D)
};

/// The rivals' three palettes, in `Traffic::palette` order: the original's set
/// of red, light orange and dark blue, resolved through the engine colours
/// `assets/Rival.h` names.
constexpr f1::palette::Rgb kRivalInks[3][5] = {
    {{0, 0, 0}, {193, 18, 31}, {255, 255, 255}, {0, 0, 0}, {141, 141, 141}},   // red
    {{0, 0, 0}, {255, 159, 28}, {255, 255, 255}, {0, 0, 0}, {141, 141, 141}},  // orange
    {{0, 0, 0}, {0, 71, 255}, {255, 255, 255}, {0, 0, 0}, {141, 141, 141}},   // blue
};

/// Blits one 4bpp frame: two pixels per byte, low nibble is the left pixel.
void blitSprite(Canvas& canvas, const std::uint8_t* data, int width, int height,
                const f1::palette::Rgb* inks, int x, int y) {
    const int stride = (width * 4 + 7) / 8;

    for (int row = 0; row < height; ++row) {
        const std::uint8_t* line = data + row * stride;
        for (int col = 0; col < width; ++col) {
            const std::uint8_t packed = line[col >> 1];
            const int index = (col & 1) != 0 ? (packed >> 4) : (packed & 0x0F);
            if (index == 0) {
                continue;
            }
            canvas.set(x + col, y + row, inks[index]);
        }
    }
}

void blitCar(Canvas& canvas, const std::uint8_t* data, int x, int y) {
    blitSprite(canvas, data, f1::generated::kCarWidth, f1::generated::kCarHeight, kCarInks, x,
               y);
}

/// One glyph of this tool's 5x7 face: five pixels per row, '#' is ink.
struct PreviewGlyph {
    char code;
    char rows[7][6];
};

/// The characters the band can print. The sheet is deliberately small: it holds
/// the five readouts' words and the digits, which is everything `hud::paint`
/// can ask for.
constexpr PreviewGlyph kGlyphs[] = {
    {' ', {".....", ".....", ".....", ".....", ".....", ".....", "....."}},
    {'0', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'2', {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}},
    {'3', {"####.", "....#", "....#", ".###.", "....#", "....#", "####."}},
    {'4', {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}},
    {'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}},
    {'6', {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}},
    {'7', {"#####", "....#", "...#.", "..#..", "..#..", "..#..", "..#.."}},
    {'8', {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}},
    {'9', {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}},
    {'A', {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'D', {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."}},
    {'-', {".....", ".....", ".....", "#####", ".....", ".....", "....."}},
    {'.', {".....", ".....", ".....", ".....", ".....", ".....", "..#.."}},
    {'o', {".....", ".....", ".###.", "#...#", "#...#", "#...#", ".###."}},
    {'/', {"....#", "....#", "...#.", "..#..", ".#...", "#....", "#...."}},
    {'C', {".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."}},
    {'E', {"#####", "#....", "#....", "####.", "#....", "#....", "#####"}},
    {'F', {"#####", "#....", "#....", "####.", "#....", "#....", "#...."}},
    {'H', {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'I', {".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'K', {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"}},
    {'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}},
    {'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "#...#"}},
    {'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"}},
    {'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'P', {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."}},
    {'R', {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"}},
    {'S', {".####", "#....", "#....", ".###.", "....#", "....#", "####."}},
    {'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
    {'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'V', {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."}},
    {'W', {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"}},
};

const PreviewGlyph* findGlyph(char code) {
    for (const PreviewGlyph& glyph : kGlyphs) {
        if (glyph.code == code) {
            return &glyph;
        }
    }
    return nullptr;
}

/// The band's inks, as the same RGB values the demo's `Color`s narrow to.
f1::palette::Rgb inkColor(f1::hud::Ink ink) {
    switch (ink) {
        case f1::hud::Ink::White:
            return {255, 255, 255};
        case f1::hud::Ink::Gray:
            return {141, 141, 141};
        case f1::hud::Ink::Cyan:
            return {0, 194, 255};     // Color::Cyan, PR32 0x061F
        case f1::hud::Ink::Red:
            return {193, 18, 31};     // Color::Red, PR32 0xB884
        case f1::hud::Ink::Orange:
            return {255, 159, 28};    // Color::Orange, PR32 0xFCE3
        case f1::hud::Ink::Accent:
            return {255, 213, 0};     // Color::Yellow, PR32 0xFEA0
        case f1::hud::Ink::Green:
            return {0, 228, 54};      // Color::Green, PR32 0x0707
        case f1::hud::Ink::Black:
        default:
            return {0, 0, 0};
    }
}

/// Draws text at the demo's metrics: 5 px glyph, 1 px spacing, scaled.
void drawText(Canvas& canvas, const char* text, int x, int y, int scale,
              f1::palette::Rgb ink) {
    int penX = x;
    for (const char* p = text; *p != '\0'; ++p) {
        const PreviewGlyph* glyph = findGlyph(*p);
        if (glyph != nullptr) {
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (glyph->rows[row][col] == '#') {
                        canvas.fill(penX + col * scale, y + row * scale, scale, scale, ink);
                    }
                }
            }
        }
        penX += (5 + 1) * scale;
    }
}

/// A line the way the band needs one: the map is a polyline, and a pixel-by-pixel
/// walk is all the preview has to offer (the engine has `drawLine`).
void drawLine(Canvas& canvas, int x0, int y0, int x1, int y1, f1::palette::Rgb ink) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    dy = -dy;
    int error = dx + dy;
    while (true) {
        canvas.set(x0, y0, ink);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            x0 += sx;
        }
        if (twice <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

/// The surface `hud::paint` draws into: the demo's target, over a byte canvas.
struct CanvasTarget {
    Canvas& canvas;

    void rect(int x, int y, int w, int h, f1::hud::Ink ink) {
        canvas.fill(x, y, w, h, inkColor(ink));
    }

    void text(const char* text, int x, int y, int scale, f1::hud::Ink ink) {
        drawText(canvas, text, x, y, scale, inkColor(ink));
    }

    void line(int x0, int y0, int x1, int y1, f1::hud::Ink ink) {
        drawLine(canvas, x0, y0, x1, y1, inkColor(ink));
    }
};

bool writeBmp(const Canvas& canvas, const char* path) {
    const int rowBytes = canvas.width * 3;
    const int padding = (4 - (rowBytes % 4)) % 4;
    const int imageBytes = (rowBytes + padding) * canvas.height;
    const int fileBytes = 54 + imageBytes;

    std::FILE* file = std::fopen(path, "wb");
    if (file == nullptr) {
        std::perror(path);
        return false;
    }

    const std::int32_t headerBytes = 54;
    const std::int32_t headerSize = 40;
    const std::int16_t planes = 1;
    const std::int16_t bitsPerPixel = 24;
    const std::int32_t width = canvas.width;
    const std::int32_t height = canvas.height;

    std::uint8_t header[54] = {};
    header[0] = 'B';
    header[1] = 'M';
    std::memcpy(&header[2], &fileBytes, 4);
    std::memcpy(&header[10], &headerBytes, 4);
    std::memcpy(&header[14], &headerSize, 4);
    std::memcpy(&header[18], &width, 4);
    std::memcpy(&header[22], &height, 4);
    std::memcpy(&header[26], &planes, 2);
    std::memcpy(&header[28], &bitsPerPixel, 2);
    std::memcpy(&header[34], &imageBytes, 4);
    std::fwrite(header, 1, sizeof(header), file);

    const std::uint8_t pad[3] = {0, 0, 0};
    for (int y = canvas.height - 1; y >= 0; --y) {
        for (int x = 0; x < canvas.width; ++x) {
            const f1::palette::Rgb colour =
                f1::palette::fromRgb332(canvas.pixels[static_cast<std::size_t>(y) * canvas.width + x]);
            const std::uint8_t bgr[3] = {colour.b, colour.g, colour.r};
            std::fwrite(bgr, 1, 3, file);
        }
        if (padding > 0) {
            std::fwrite(pad, 1, static_cast<std::size_t>(padding), file);
        }
    }

    std::fclose(file);
    return true;
}

} // namespace

int main(int argc, char** argv) {
    int circuitIndex = 0;
    int zSegments = 96;
    int lateral = 0;
    int eye = -1000000;                          // unset: follow the car
    int ahead = -1;                              // unset: car at the bottom
    int screenNumber = 0;                        // 0: no presentation
    int width = 240;
    int height = 240;
    const char* frameName = "centre";
    const char* out = "/tmp/road.bmp";
    int kmh = 137;
    bool highGear = false;
    int seconds = 33;
    int score = 420;
    const char* stateName = "running";
    bool drawHud = true;
    int rivalCount = -1;                        // -1: the circuit's own traffic
    std::uint32_t seed = f1::Traffic::kSeed;
    bool drawRivals = true;
    bool drawTitle = false;
    int level = 0;
    const char* toneName = nullptr;              // -1: the circuit's own sky

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasNext = i + 1 < argc;
        if (arg == "--circuit" && hasNext) {
            circuitIndex = std::atoi(argv[++i]);
        } else if (arg == "--z" && hasNext) {
            zSegments = std::atoi(argv[++i]);
        } else if (arg == "--x" && hasNext) {
            lateral = std::atoi(argv[++i]);
        } else if (arg == "--eye" && hasNext) {
            eye = std::atoi(argv[++i]);
        } else if (arg == "--ahead" && hasNext) {
            ahead = std::atoi(argv[++i]);
        } else if (arg == "--screen" && hasNext) {
            screenNumber = std::atoi(argv[++i]);
        } else if (arg == "--frame" && hasNext) {
            frameName = argv[++i];
        } else if (arg == "--kmh" && hasNext) {
            kmh = std::atoi(argv[++i]);
        } else if (arg == "--gear" && hasNext) {
            const std::string gear = argv[++i];
            if (gear == "hi") {
                highGear = true;
            } else if (gear != "low") {
                std::fprintf(stderr, "unknown gear: %s\n", gear.c_str());
                return 2;
            }
        } else if (arg == "--time" && hasNext) {
            seconds = std::atoi(argv[++i]);
        } else if (arg == "--score" && hasNext) {
            score = std::atoi(argv[++i]);
        } else if (arg == "--state" && hasNext) {
            stateName = argv[++i];
        } else if (arg == "--no-hud") {
            drawHud = false;
        } else if (arg == "--rivals" && hasNext) {
            rivalCount = std::atoi(argv[++i]);
        } else if (arg == "--no-rivals") {
            drawRivals = false;
        } else if (arg == "--title") {
            drawTitle = true;
        } else if (arg == "--level" && hasNext) {
            level = std::atoi(argv[++i]);
        } else if (arg == "--tone" && hasNext) {
            toneName = argv[++i];
        } else if (arg == "--seed" && hasNext) {
            seed = static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 0));
        } else if (arg == "--size" && hasNext) {
            const char* spec = argv[++i];
            width = std::atoi(spec);
            const char* cross = std::strchr(spec, 'x');
            height = cross != nullptr ? std::atoi(cross + 1) : width;
        } else if (arg == "-o" && hasNext) {
            out = argv[++i];
        } else {
            std::fprintf(stderr, "unknown argument: %s\n", arg.c_str());
            return 2;
        }
    }

    if (circuitIndex < 0 || circuitIndex >= f1::circuits::kCount) {
        std::fprintf(stderr, "circuit %d out of range (0..%d)\n", circuitIndex,
                     f1::circuits::kCount - 1);
        return 2;
    }
    if (width <= 0 || height <= 0 || width > 1024 || height > 1024) {
        std::fprintf(stderr, "bad size %dx%d\n", width, height);
        return 2;
    }

    if (drawTitle) {
        if (level < 0 || level >= f1::levels::kLevelCount) {
            std::fprintf(stderr, "level %d out of range (0..%d)\n", level,
                         f1::levels::kLevelCount - 1);
            return 2;
        }
        Canvas canvas(width, height);
        CanvasTarget target{canvas};
        f1::title::paint(target, width, height, level);
        if (!writeBmp(canvas, out)) {
            return 1;
        }
        std::printf("title %d x %d, level %d selected\n", width, height, level + 1);
        std::printf("wrote %s\n", out);
        return 0;
    }

    if (screenNumber > 0) {
        Canvas canvas(width, height);
        CanvasTarget target{canvas};
        f1::minimap::Shape map{};
        f1::minimap::build(f1::circuits::kCircuits[(screenNumber - 1) % f1::circuits::kCount],
                           map);
        f1::screen::paint(target, width, height, map, screenNumber);
        if (!writeBmp(canvas, out)) {
            return 1;
        }
        std::printf("circuit screen No.%d, %d x %d\n", screenNumber, width, height);
        std::printf("wrote %s\n", out);
        return 0;
    }

    f1::road::Projection projection;
    projection.build(width, height);

    f1::road::Camera camera;
    camera.zQ8 = static_cast<std::uint32_t>(zSegments) << 8;
    camera.xQ8 = eye == -1000000 ? f1::road::eyeXQ8(lateral) : eye;

    Canvas canvas(width, height);
    // A copy: `--tone` repaints this circuit's sky without touching the table.
    f1::Circuit circuit = f1::circuits::kCircuits[circuitIndex];
    if (toneName != nullptr && !f1::palette::toneFromName(toneName, circuit.tone)) {
        std::fprintf(stderr, "unknown tone: %s\n", toneName);
        return 2;
    }
    const f1::road::WalkResult result =
        f1::road::paint(canvas, projection, circuit, camera, width, height);

    // The field the demo would have when it starts: the circuit's own count at
    // the opening spacing, before any of it has been recycled.
    f1::Traffic field;
    const int wanted = rivalCount >= 0 ? rivalCount : static_cast<int>(circuit.traffic);
    if (drawRivals) {
        field.start(static_cast<std::uint8_t>(wanted), seed);

        // The same plan the panel walks, drawn with the same five frames: a
        // rival's size is its tier, and the tier is the road's own geometry.
        f1::road::RivalPlan plan;
        f1::road::planRivals(plan, projection, circuit, camera, field);
        for (int i = 0; i < plan.count; ++i) {
            const f1::road::PlacedRival& placed = plan.items[i];
            const int palette = placed.rival->palette % 3;
            const std::uint8_t* data = nullptr;
            switch (placed.tier) {
                case 0: data = f1::generated::kRival0; break;
                case 1: data = f1::generated::kRival1; break;
                case 2: data = f1::generated::kRival2; break;
                case 3: data = f1::generated::kRival3; break;
                default: data = f1::generated::kRival4; break;
            }
            blitSprite(canvas, data, f1::generated::kRivalWidth[placed.tier],
                       f1::generated::kRivalHeight[placed.tier], kRivalInks[palette], placed.x,
                       placed.y);
        }
    }

    const std::uint8_t* frame = f1::generated::kCarCentre;
    if (std::strcmp(frameName, "left") == 0) {
        frame = f1::generated::kCarLeft;
    } else if (std::strcmp(frameName, "right") == 0) {
        frame = f1::generated::kCarRight;
    } else if (std::strcmp(frameName, "centre") != 0) {
        std::fprintf(stderr, "unknown frame: %s\n", frameName);
        return 2;
    }

    int carX = 0;
    int carY = 0;
    if (ahead >= 0) {
        // The finish sequence's receding car: the same placement the scene uses.
        const f1::road::AheadPlacement placed = f1::road::placeAhead(
            projection, circuit, camera, static_cast<std::uint32_t>(ahead) << 8, lateral);
        if (placed.visible) {
            const int tier = placed.tier;
            const std::uint8_t* data = nullptr;
            switch (tier) {
                case 0: data = f1::generated::kRival0; break;
                case 1: data = f1::generated::kRival1; break;
                case 2: data = f1::generated::kRival2; break;
                case 3: data = f1::generated::kRival3; break;
                default: data = f1::generated::kRival4; break;
            }
            blitSprite(canvas, data, f1::generated::kRivalWidth[tier],
                       f1::generated::kRivalHeight[tier], kRivalInks[0], placed.x, placed.y);
            carX = placed.x;
            carY = placed.y;
        }
    } else {
        carX = f1::road::carColumn(f1::road::bottomCentre(projection, camera),
                                   projection.halfWidth(projection.rows - 1),
                                   f1::generated::kCarWidth / 2, lateral);
        carY = height - f1::generated::kCarHeight - 2;
        blitCar(canvas, frame, carX, carY);
    }

    // The band, drawn by the demo's own painter. The box is wound up to the
    // requested speed through the real gear rules, so the tachometer and the
    // gear word cannot disagree with the number beside them.
    f1::GearBox gears;
    if (highGear) {
        f1::Driving shift;
        shift.shiftUp = true;
        gears.step(shift, 16);
        gears.step(f1::Driving{}, 16);
    }
    {
        f1::Driving pedal;
        pedal.throttle = true;
        for (int frameStep = 0; frameStep < 6000 && gears.kmh() < kmh; ++frameStep) {
            gears.step(pedal, 16);
        }
    }

    f1::Race race;
    race.start(circuit);
    race.timeLeftMs = seconds * 1000;
    race.distanceQ8 = static_cast<std::uint32_t>(score) * 2560u / 200u;
    const std::string state = stateName;
    if (state == "timeout") {
        race.state = f1::RaceState::TimedOut;
    } else if (state == "finish") {
        race.state = f1::RaceState::Finished;
    } else if (state != "running") {
        std::fprintf(stderr, "unknown state: %s\n", stateName);
        return 2;
    }

    if (drawHud) {
        f1::minimap::Shape map{};
        f1::minimap::build(circuit, map);
        CanvasTarget target{canvas};
        f1::hud::paint(target, width, race, gears, map,
                       f1::minimap::indexAt(circuit, camera.zQ8));
    }



    if (!writeBmp(canvas, out)) {
        return 1;
    }

    int centreTop = 0;
    int centreMiddle = 0;
    int centreBottom = 0;
    f1::road::walk(projection, circuit, camera, [&](const f1::road::Row& row) {
        const int index = row.y - projection.horizon;
        if (index == 0) {
            centreTop = row.centre;
        } else if (index == projection.rows / 2) {
            centreMiddle = row.centre;
        } else if (index == projection.rows - 1) {
            centreBottom = row.centre;
        }
    });

    std::printf("circuit %d of %d, %d segments, %d x %d, z=%d seg, x=%d/256, %s sky\n",
                circuitIndex + 1, f1::circuits::kCount, circuit.count, width, height, zSegments,
                lateral, f1::palette::toneName(circuit.tone));
    std::printf("horizon %d, band %d rows, half width at the bottom %d px\n", projection.horizon,
                projection.rows, projection.halfWidth(projection.rows - 1));
    std::printf("far bend %d px; centre far/middle/near: %d/%d/%d\n", result.farBend, centreTop,
                centreMiddle, centreBottom);
    std::printf("car %s frame at %d,%d for x=%d/256, eye %d/256\n", frameName, carX, carY,
                lateral, camera.xQ8);
    if (drawRivals) {
        std::printf("rivals %d of seed 0x%08X:", field.count(),
                    static_cast<unsigned>(seed));
        for (int i = 0; i < field.count(); ++i) {
            std::printf(" +%d@x%d", field.rival(i).aheadQ8 >> 8, field.rival(i).xQ8);
        }
        std::printf("\n");
    } else {
        std::printf("rivals skipped\n");
    }
    std::printf("hud %s: %s %d km/h, %d s left, lap %d, score %u, state %s\n",
                drawHud ? "painted" : "skipped", highGear ? "HI" : "LOW", gears.kmh(),
                race.secondsLeft(), static_cast<int>(race.lap), race.score(), stateName);
    std::printf("wrote %s\n", out);
    return 0;
}
