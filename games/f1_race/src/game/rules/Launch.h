/**
 * @file Launch.h
 * @brief The two words the native binary understands, and what they mean.
 *
 * The demo boots on the title because that is what a player gets. The native
 * binary also has to be usable as a measuring instrument: the profile window
 * starts drawing when a race does, and nothing in a headless run can press
 * Start. So the binary takes `--race` (open on the road, level 1) and
 * `--level N` (open on the road at level N, written 1-based like the title
 * prints it).
 *
 * The parse lives here, in `rules/`, for the same reason the gearbox does: it
 * is an integer rule with a truth table, so the host suite can pin it without a
 * window. The platform file keeps the `main()` and nothing about the grammar.
 *
 * Two behaviours are deliberate rather than incidental:
 *   - an unknown word is stepped over, because SDL and wrappers put their own
 *     arguments on the same line;
 *   - a level number the table cannot hold is clamped instead of refused, since
 *     the only caller is a profiling run and the nearest level profiles the
 *     same code. A `--level` with no number at all asks for nothing, so the
 *     demo opens on the title.
 */
#pragma once

#include <cstdint>

#include "game/rules/Levels.h"

namespace f1::launch {

/// What the command line asked the binary to do.
struct Request {
    bool race = false;  ///< Start on the road instead of the title.
    int level = 0;      ///< 0-based level to start at, inside the levels table.
};

/// @brief True when two NUL-terminated words are the same, without <cstring>.
constexpr bool sameWord(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

/**
 * @brief Reads a whole word as a number.
 *
 * Returns false when the word is not a number at all (`night`, `2x`, nothing);
 * a number the levels table cannot hold is still a number, and the caller
 * clamps it. Saturating instead of wrapping keeps a long string defined.
 */
inline bool numberFromWord(const char* word, int& out) {
    if (word == nullptr) {
        return false;
    }
    const char* at = word;
    bool negative = false;
    if (*at == '-' || *at == '+') {
        negative = *at == '-';
        ++at;
    }
    if (*at < '0' || *at > '9') {
        return false;
    }
    int value = 0;
    while (*at >= '0' && *at <= '9') {
        if (value < 1000000) {
            value = value * 10 + (*at - '0');
        }
        ++at;
    }
    if (*at != '\0') {
        return false;
    }
    out = negative ? -value : value;
    return true;
}

/**
 * @brief Reads `argc`/`argv` into a Request.
 *
 * `argv[0]` is the binary's own name and is skipped. The 1-based level on the
 * command line becomes the 0-based index the rest of the demo uses.
 */
inline Request parse(int argc, const char* const* argv) {
    Request request{};

    for (int i = 1; i < argc && argv != nullptr; ++i) {
        const char* word = argv[i];
        if (word == nullptr) {
            continue;
        }
        if (sameWord(word, "--race")) {
            request.race = true;
            continue;
        }
        if (sameWord(word, "--level")) {
            int written = 0;
            if (i + 1 >= argc || !numberFromWord(argv[i + 1], written)) {
                // Unusable: leave the request as it was and do not eat the word,
                // which may well belong to somebody else's argument.
                continue;
            }
            ++i;
            const int slot = written < 1 ? 1 : (written > levels::kLevelCount
                                                    ? levels::kLevelCount
                                                    : written);
            request.level = slot - 1;
            request.race = true;
        }
    }

    return request;
}

} // namespace f1::launch
