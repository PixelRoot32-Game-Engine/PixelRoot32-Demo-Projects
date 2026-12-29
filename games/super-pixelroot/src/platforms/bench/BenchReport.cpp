#ifdef PLATFORM_BENCH

#include "BenchReport.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include <core/Scene.h>
#include <physics/CollisionSystem.h>
#include <physics/SpatialGrid.h>
#include <physics/StaticActor.h>

#include "BenchLoop.h"
#include "rules/World.h"
#include "scenes/SuperPixelrootScene.h"

namespace superpixelroot::platform::bench {

Stats summarize(std::vector<double> v) {
    Stats s;
    if (v.empty()) return s;
    double sum = 0.0;
    for (double x : v) sum += x;
    s.mean = sum / static_cast<double>(v.size());
    std::sort(v.begin(), v.end());
    auto pct = [&](double p) {
        const size_t idx = static_cast<size_t>(p * static_cast<double>(v.size() - 1) + 0.5);
        return v[std::min(idx, v.size() - 1)];
    };
    s.p50 = pct(0.50);
    s.p95 = pct(0.95);
    s.p99 = pct(0.99);
    s.max = v.back();
    return s;
}

bool writePpm(std::string_view path, const uint16_t* fb, int width, int height) {
    if (fb == nullptr) return false;
    FILE* f = std::fopen(std::string(path).c_str(), "wb");
    if (f == nullptr) return false;
    std::fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; ++i) {
        const uint16_t c = fb[i];
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((c >> 11) & 0x1F) * 255 / 31),
            static_cast<uint8_t>(((c >> 5) & 0x3F) * 255 / 63),
            static_cast<uint8_t>((c & 0x1F) * 255 / 31),
        };
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
    return true;
}

void writeCsvHeader(std::FILE* csv, bool realtime) {
    if (csv == nullptr) return;
    std::fprintf(csv, realtime
        ? "frame,interval_us,update_us,draw_us,present_us,delay_us,level,px,py,score,coins\n"
        : "frame,update_us,draw_us,total_us,level,px,py,score,coins\n");
}

void writeCsvRow(std::FILE* csv, bool realtime, int frame,
                 double updateUs, double drawUs, double totalUs,
                 int64_t intervalUs, double presentUs, double delayUs,
                 int level, float px, float py,
                 unsigned score, unsigned coins) {
    if (csv == nullptr) return;
    if (realtime) {
        std::fprintf(csv, "%d,%lld,%.0f,%.0f,%.0f,%.0f,%d,%.2f,%.2f,%u,%u\n",
                     frame, static_cast<long long>(intervalUs), updateUs, drawUs,
                     presentUs, delayUs, level, px, py, score, coins);
    } else {
        std::fprintf(csv, "%d,%.0f,%.0f,%.0f,%d,%.2f,%.2f,%u,%u\n",
                     frame, updateUs, drawUs, totalUs, level, px, py, score, coins);
    }
}

void printReport(const ReportInput& in) {
    const BenchRun& run = *in.run;
    const auto su = summarize(run.updateUs);
    const auto sd = summarize(run.drawUs);
    const auto st = summarize(run.totalUs);
    const auto si = summarize(run.intervalUs);
    const std::string scenario(in.scenario);
    std::printf("bench scenario=%s frames=%d mode=%s\n", scenario.c_str(), in.frames,
                in.realtime ? "realtime" : "fixed");
    std::printf("update_us   mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                su.mean, su.p50, su.p95, su.p99, su.max);
    std::printf("draw_us     mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                sd.mean, sd.p50, sd.p95, sd.p99, sd.max);
    if (in.realtime) {
        std::printf("interval_us mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                    si.mean, si.p50, si.p95, si.p99, si.max);
    } else {
        std::printf("frame_us    mean=%.0f p50=%.0f p95=%.0f p99=%.0f max=%.0f\n",
                    st.mean, st.p50, st.p95, st.p99, st.max);
    }
    std::printf("over_16_7ms=%d over_33_3ms=%d\n", run.over16, run.over33);
    std::printf("ram_bytes World=%u SceneBase=%u CollisionSystem=%u SpatialGrid=%u StaticActor=%u SceneTotal=%u\n",
                static_cast<unsigned>(sizeof(superpixelroot::rules::World)),
                static_cast<unsigned>(sizeof(pixelroot32::core::Scene)),
                static_cast<unsigned>(sizeof(pixelroot32::physics::CollisionSystem)),
                static_cast<unsigned>(sizeof(pixelroot32::physics::SpatialGrid)),
                static_cast<unsigned>(sizeof(pixelroot32::physics::StaticActor)),
                static_cast<unsigned>(sizeof(superpixelroot::SuperPixelrootScene)));
    std::printf("entities=%d tileBodies=%d\n", in.entities, in.tileBodies);
#ifdef SUPER_PIXELROOT_PROFILE
    {
        const double n = static_cast<double>(in.frames);
        std::printf("sections_us tick=%.0f physics=%.0f | draw=%.0f sky=%.0f tilemap=%.0f blocks=%.0f enemies=%.0f items=%.0f popups=%.0f player=%.0f hud=%.0f\n",
                    run.profileTickUs / n, run.profilePhysicsUs / n,
                    run.profileDrawUs / n, run.profileSkyUs / n,
                    run.profileTilemapUs / n, run.profileBlocksUs / n,
                    run.profileEnemiesUs / n, run.profileItemsUs / n,
                    run.profilePopupsUs / n, run.profilePlayerUs / n,
                    run.profileHudUs / n);
    }
#endif
    const auto& w = *in.world;
    std::printf("final level=%d room=%u px=%.2f py=%.2f h=%d big=%d crouch=%d score=%u coins=%u\n",
                static_cast<int>(w.level), static_cast<unsigned>(w.room),
                w.player.x, w.player.y, w.player.height, (int)w.player.big,
                (int)w.player.crouching,
                static_cast<unsigned>(w.score), static_cast<unsigned>(w.coinsCollected));
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
