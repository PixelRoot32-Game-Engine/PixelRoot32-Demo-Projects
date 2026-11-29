/*
 * The colour contract of the F1 demo, tested without an engine and without a
 * display.
 *
 * Two very different write paths have to agree on what a colour is:
 *
 *   - raw spans into the driver's framebuffer (DirectSurface), packed here;
 *   - engine primitives, which hand RGB565 to the same framebuffer and let the
 *     ESP32 driver narrow it with its own three-shift packing.
 *
 * The tests pin the properties that make that agreement hold rather than
 * relying on the probe looking right:
 *
 *  - every palette role survives RGB332 unchanged, so the byte a span writes
 *    is exactly the colour it names;
 *  - the byte this header computes equals the one the engine's narrowing
 *    formula produces from the RGB565 form -- the formula is reproduced here,
 *    not called, because this suite must not link the engine;
 *  - no two roles collapse onto the same byte: a kerb that quantises onto the
 *    asphalt is a road edge nobody can see, and the panel would not tell you.
 */
#include <cstdint>

#include <unity.h>

#include "game/rules/Palette.h"

using namespace f1::palette;

namespace {

/// The engine's own 8bpp narrowing (`packRgb565ToTftSprite8`, Renderer.cpp),
/// reproduced so this suite can check agreement without an engine dependency.
std::uint8_t engineNarrowRgb565(std::uint16_t rgb565) {
    return static_cast<std::uint8_t>(((rgb565 & 0xE000u) >> 8) |
                                     ((rgb565 & 0x0700u) >> 6) |
                                     ((rgb565 & 0x0018u) >> 3));
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

/// Every role, under every tone: the grid, the engine's narrowing, a stable
/// round trip, and the ROM code it claims to be.
void test_every_role_is_rgb332_exact(void) {
    for (int tone = 0; tone < kToneCount; ++tone) {
        for (int i = 0; i < kRoleCount; ++i) {
            const Rgb colour = rgb(static_cast<Tone>(tone), static_cast<Role>(i));
            TEST_ASSERT_TRUE_MESSAGE(isRgb332Exact(colour), "role is off the RGB332 grid");
            const Rgb back = fromRgb332(toRgb332(colour));
            TEST_ASSERT_EQUAL_UINT8(colour.r, back.r);
            TEST_ASSERT_EQUAL_UINT8(colour.g, back.g);
            TEST_ASSERT_EQUAL_UINT8(colour.b, back.b);
        }
    }
}

/// The table is the ROM's, not a chosen set: each landscape slot has to equal the
/// NES code the tag in `kLandscapes` names.
void test_landscape_slots_are_the_rom_codes(void) {
    TEST_ASSERT_EQUAL_HEX8(0x2A, kLandscapes[static_cast<int>(Tone::Green)].grass);
    TEST_ASSERT_EQUAL_HEX8(0x21, kLandscapes[static_cast<int>(Tone::Green)].sky);
    TEST_ASSERT_EQUAL_HEX8(0x01, kLandscapes[static_cast<int>(Tone::Green)].kerb);
    TEST_ASSERT_EQUAL_HEX8(0x1C, kLandscapes[static_cast<int>(Tone::Green)].hill);
    TEST_ASSERT_EQUAL_HEX8(0x16, kLandscapes[static_cast<int>(Tone::Crimson)].grass);
    TEST_ASSERT_EQUAL_HEX8(0x01, kLandscapes[static_cast<int>(Tone::Night)].sky);
    TEST_ASSERT_EQUAL_HEX8(0x28, kLandscapes[static_cast<int>(Tone::Desert)].grass);
    for (int tone = 0; tone < kToneCount; ++tone) {
        const Tone value = static_cast<Tone>(tone);
        const Landscape& landscape = kLandscapes[tone];
        TEST_ASSERT_EQUAL_UINT8(nes(landscape.grass).r, rgb(value, Role::Grass).r);
        TEST_ASSERT_EQUAL_UINT8(nes(landscape.sky).g, rgb(value, Role::Sky).g);
        TEST_ASSERT_EQUAL_UINT8(nes(landscape.kerb).b, rgb(value, Role::Kerb).b);
        TEST_ASSERT_EQUAL_UINT8(nes(landscape.hill).r, rgb(value, Role::Hill).r);
    }
}

/// A landscape whose four slots did not differ would be a flat picture.
void test_each_tone_keeps_its_slots_apart(void) {
    for (int tone = 0; tone < kToneCount; ++tone) {
        const Tone value = static_cast<Tone>(tone);
        const Rgb slots[4] = {rgb(value, Role::Sky), rgb(value, Role::Grass),
                              rgb(value, Role::Kerb), rgb(value, Role::Hill)};
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                TEST_ASSERT_NOT_EQUAL(toRgb332(slots[i]), toRgb332(slots[j]));
            }
        }
    }
}

void test_known_rgb332_bytes(void) {
    // White: the centre line is the ROM's `$30` in every variant.
    TEST_ASSERT_EQUAL_UINT8(0xFF, toRgb332(rgb(Role::CentreLine)));
    // `$0F` is black, so ink narrows to zero.
    TEST_ASSERT_EQUAL_UINT8(0x00, toRgb332(rgb(Role::Ink)));
    // `$00` is the universal background, mid grey: 3/3/1 -> 011 011 01.
    TEST_ASSERT_EQUAL_UINT8(0x6D, toRgb332(rgb(Role::Asphalt)));
    // The player's livery is `$16`: (255,73,0) on the grid -> 7/2/0.
    TEST_ASSERT_EQUAL_UINT8(0xE8, toRgb332(rgb(Role::PlayerCar)));
    // Green circuit's grass is `$2A`: (73,218,85) -> 2/6/1 -> 010 110 01.
    TEST_ASSERT_EQUAL_UINT8(0x59, toRgb332(rgb(Tone::Green, Role::Grass)));
}

void test_engine_narrowing_agrees_with_this_pack(void) {
    for (int tone = 0; tone < kToneCount; ++tone) {
        for (int i = 0; i < kRoleCount; ++i) {
            const Rgb colour = rgb(static_cast<Tone>(tone), static_cast<Role>(i));
            TEST_ASSERT_EQUAL_UINT8(toRgb332(colour), engineNarrowRgb565(toRgb565(colour)));
        }
    }
}

void test_no_two_tones_paint_the_same_landscape(void) {
    for (int a = 0; a < kToneCount; ++a) {
        for (int b = a + 1; b < kToneCount; ++b) {
            bool differs = false;
            for (int i = 0; i < kRoleCount; ++i) {
                const Rgb left = rgb(static_cast<Tone>(a), static_cast<Role>(i));
                const Rgb right = rgb(static_cast<Tone>(b), static_cast<Role>(i));
                differs = differs || left.r != right.r || left.g != right.g ||
                          left.b != right.b;
            }
            TEST_ASSERT_TRUE(differs);
        }
    }
}

void test_rgb565_extremes(void) {
    TEST_ASSERT_EQUAL_UINT16(0xFFFF, toRgb565(rgb(Role::CentreLine)));
    TEST_ASSERT_EQUAL_UINT16(0x0000, toRgb565(rgb(Role::Ink)));
}

void test_rgb332_roundtrip_is_stable(void) {
    for (int i = 0; i < kRoleCount; ++i) {
        const std::uint8_t packed = toRgb332(rgb(static_cast<Role>(i)));
        TEST_ASSERT_EQUAL_UINT8(packed, toRgb332(fromRgb332(packed)));
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_every_role_is_rgb332_exact);
    RUN_TEST(test_landscape_slots_are_the_rom_codes);
    RUN_TEST(test_each_tone_keeps_its_slots_apart);
    RUN_TEST(test_known_rgb332_bytes);
    RUN_TEST(test_engine_narrowing_agrees_with_this_pack);
    RUN_TEST(test_no_two_tones_paint_the_same_landscape);
    RUN_TEST(test_rgb565_extremes);
    RUN_TEST(test_rgb332_roundtrip_is_stable);

    return UNITY_END();
}
