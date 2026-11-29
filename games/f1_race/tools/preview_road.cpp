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
 * `--z` is in segments, `--x` in -256..256 lateral units, `--size WxH` sets the
 * canvas (240x240 and 320x240 are the two real ones). The BMP header is written
 * with host integers, so the tool is little-endian only -- it is a development
 * aid, not a shipped asset path.
 */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/rules/Circuit.h"
#include "game/rules/Palette.h"
#include "game/rules/RoadMath.h"
#include "game/rules/RoadView.h"
#include "generated/circuits.h"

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
    int width = 240;
    int height = 240;
    const char* out = "/tmp/road.bmp";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasNext = i + 1 < argc;
        if (arg == "--circuit" && hasNext) {
            circuitIndex = std::atoi(argv[++i]);
        } else if (arg == "--z" && hasNext) {
            zSegments = std::atoi(argv[++i]);
        } else if (arg == "--x" && hasNext) {
            lateral = std::atoi(argv[++i]);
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

    f1::road::Projection projection;
    projection.build(width, height);

    f1::road::Camera camera;
    camera.zQ8 = static_cast<std::uint32_t>(zSegments) << 8;
    camera.xQ8 = lateral;

    Canvas canvas(width, height);
    const f1::Circuit& circuit = f1::circuits::kCircuits[circuitIndex];
    const f1::road::WalkResult result =
        f1::road::paint(canvas, projection, circuit, camera, width, height);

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

    std::printf("circuit %d of %d, %d segments, %d x %d, z=%d seg, x=%d/256\n", circuitIndex + 1,
                f1::circuits::kCount, circuit.count, width, height, zSegments, lateral);
    std::printf("horizon %d, band %d rows, half width at the bottom %d px\n", projection.horizon,
                projection.rows, projection.halfWidth(projection.rows - 1));
    std::printf("far bend %d px; centre far/middle/near: %d/%d/%d\n", result.farBend, centreTop,
                centreMiddle, centreBottom);
    std::printf("wrote %s\n", out);
    return 0;
}
