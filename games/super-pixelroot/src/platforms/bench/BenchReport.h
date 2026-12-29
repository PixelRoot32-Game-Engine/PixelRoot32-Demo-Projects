#pragma once

#include <cstdint>
#include <cstdio>
#include <string_view>
#include <vector>

namespace superpixelroot::rules {
struct World;
}

namespace superpixelroot::platform::bench {

struct BenchRun;

/**
 * @struct Stats
 * @brief Summary of one per-frame sample series in microseconds.
 */
struct Stats {
    double mean = 0.0;
    double p50 = 0.0;
    double p95 = 0.0;
    double p99 = 0.0;
    double max = 0.0;
};

/**
 * @brief Computes mean, percentiles and maximum of a sample series.
 * @param samples Per-frame measurements in microseconds; consumed by value
 * because the series is sorted in place.
 * @return Summary statistics, all zero when the series is empty.
 */
Stats summarize(std::vector<double> samples);

/**
 * @brief Writes an RGB565 framebuffer as a binary PPM (P6) image.
 * @param path Output file path.
 * @param fb RGB565 pixel buffer, row-major.
 * @param width Image width in pixels.
 * @param height Image height in pixels.
 * @return true when the file was written, false on a null buffer or I/O error.
 */
bool writePpm(std::string_view path, const uint16_t* fb, int width, int height);

/**
 * @brief Writes the per-frame CSV header matching the selected loop mode.
 * @param csv Open CSV file, or null (no-op).
 * @param realtime true for the realtime loop columns, false for fixed frames.
 */
void writeCsvHeader(std::FILE* csv, bool realtime);

/**
 * @brief Writes one per-frame CSV row matching the selected loop mode.
 * @param csv Open CSV file, or null (no-op).
 * @param realtime true for the realtime column order, false for fixed frames.
 * @param frame Zero-based frame index.
 * @param updateUs Scene update time in microseconds.
 * @param drawUs Scene draw time in microseconds.
 * @param totalUs Fixed mode: update + draw (+ present) time in microseconds.
 * @param intervalUs Realtime mode: wall-clock frame interval in microseconds.
 * @param presentUs Realtime mode: present time in microseconds.
 * @param delayUs Realtime mode: SDL_Delay time in microseconds.
 * @param level Current level id.
 * @param px Player x in pixels.
 * @param py Player y in pixels.
 * @param score Current score.
 * @param coins Current collected coin count.
 */
void writeCsvRow(std::FILE* csv, bool realtime, int frame,
                 double updateUs, double drawUs, double totalUs,
                 int64_t intervalUs, double presentUs, double delayUs,
                 int level, float px, float py,
                 unsigned score, unsigned coins);

/**
 * @struct ReportInput
 * @brief Values printed in the final summary of a bench run.
 */
struct ReportInput {
    std::string_view scenario;
    int frames = 0;
    bool realtime = false;
    const BenchRun* run = nullptr;
    const superpixelroot::rules::World* world = nullptr;
    int entities = 0;
    int tileBodies = 0;
};

/**
 * @brief Prints the final bench summary to stdout (stats, RAM sizes, counts, profile).
 * @param in Report values of the finished run.
 */
void printReport(const ReportInput& in);

}  // namespace superpixelroot::platform::bench
