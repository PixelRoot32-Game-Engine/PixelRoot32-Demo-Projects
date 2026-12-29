#ifdef PLATFORM_BENCH

#include "BenchScenario.h"

namespace superpixelroot::platform::bench {

namespace {

struct ScenarioInfo {
    ScenarioId id;
    const char* name;
    int defaultFrames;
};

// Single source of truth for the scripted scenarios: name used on the command
// line and default frame count when no frame override is given.
constexpr ScenarioInfo kScenarios[] = {
    {ScenarioId::Idle, "idle", 300},
    {ScenarioId::Walk, "walk", 300},
    {ScenarioId::Runjump, "runjump", 900},
    {ScenarioId::Pipe, "pipe", 45},
    {ScenarioId::Viewer, "viewer", 160},
    {ScenarioId::Bonus, "bonus", 600},
    {ScenarioId::Full, "full", 1200},
    {ScenarioId::Auto, "auto", 3600},
    {ScenarioId::Title, "title", 300},
    {ScenarioId::Trampoline, "trampoline", 90},
    {ScenarioId::Castle, "castle", 90},
    {ScenarioId::Boss, "boss", 320},
    {ScenarioId::Ending, "ending", 420},
    {ScenarioId::Underwater, "underwater", 200},
    {ScenarioId::Leaping, "leaping", 220},
    {ScenarioId::Water, "water", 70},
    {ScenarioId::Underground, "underground", 900},
    {ScenarioId::Slide, "slide", 240},
    {ScenarioId::Crawl, "crawl", 300},
    {ScenarioId::Star, "star", 260},
    {ScenarioId::Fireworks, "fireworks", 900},
    {ScenarioId::Buzzy, "buzzy", 200},
    {ScenarioId::Hardmode, "hardmode", 120},
    {ScenarioId::Hammerbro, "hammerbro", 100},
    {ScenarioId::Lakitu, "lakitu", 280},
    {ScenarioId::Bulletbill, "bulletbill", 110},
    {ScenarioId::Vine, "vine", 820},
    {ScenarioId::Climb, "climb", 430},
    {ScenarioId::Anim, "anim", 280},
    {ScenarioId::Pause, "pause", 80},
    {ScenarioId::W12, "w12", 1200},
    {ScenarioId::W13, "w13", 900},
    {ScenarioId::W14, "w14", 900},
    {ScenarioId::W21, "w21", 960},
    {ScenarioId::W22, "w22", 1150},
    {ScenarioId::W23, "w23", 1000},
    {ScenarioId::W24, "w24", 1050},
    {ScenarioId::W31, "w31", 1100},
    {ScenarioId::W32, "w32", 760},
    {ScenarioId::W33, "w33", 1000},
    {ScenarioId::W34, "w34", 1100},
    {ScenarioId::W41, "w41", 1320},
    {ScenarioId::W42, "w42", 1900},
    {ScenarioId::W43, "w43", 1200},
    {ScenarioId::W44, "w44", 1000},
    {ScenarioId::W51, "w51", 1240},
    {ScenarioId::W52, "w52", 1500},
    {ScenarioId::W53, "w53", 1200},
    {ScenarioId::W54, "w54", 1100},
    {ScenarioId::W61, "w61", 1240},
    {ScenarioId::W62, "w62", 1400},
    {ScenarioId::W63, "w63", 1240},
    {ScenarioId::W64, "w64", 1100},
    {ScenarioId::W71, "w71", 1240},
    {ScenarioId::W72, "w72", 1150},
    {ScenarioId::W73, "w73", 1260},
    {ScenarioId::W74, "w74", 1400},
    {ScenarioId::W81, "w81", 2500},
    {ScenarioId::W82, "w82", 1300},
    {ScenarioId::W83, "w83", 1300},
    {ScenarioId::W84, "w84", 1500},
};

}  // namespace

bool findScenario(std::string_view name, ScenarioId& out) {
    for (const ScenarioInfo& s : kScenarios) {
        if (name == s.name) {
            out = s.id;
            return true;
        }
    }
    return false;
}

int defaultFrames(ScenarioId id) {
    for (const ScenarioInfo& s : kScenarios) {
        if (s.id == id) return s.defaultFrames;
    }
    return 900;
}

}  // namespace superpixelroot::platform::bench

#endif  // PLATFORM_BENCH
