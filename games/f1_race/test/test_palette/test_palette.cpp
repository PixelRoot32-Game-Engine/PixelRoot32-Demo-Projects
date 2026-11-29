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

void test_every_role_is_rgb332_exact(void) {
    for (int i = 0; i < kRoleCount; ++i) {
        TEST_ASSERT_TRUE_MESSAGE(isRgb332Exact(kRoles[i]), "role is off the RGB332 grid");
        const Rgb back = fromRgb332(toRgb332(kRoles[i]));
        TEST_ASSERT_EQUAL_UINT8(kRoles[i].r, back.r);
        TEST_ASSERT_EQUAL_UINT8(kRoles[i].g, back.g);
        TEST_ASSERT_EQUAL_UINT8(kRoles[i].b, back.b);
    }
}

void test_known_rgb332_bytes(void) {
    TEST_ASSERT_EQUAL_UINT8(0xFF, toRgb332(rgb(Role::CentreLine)));
    TEST_ASSERT_EQUAL_UINT8(0x00, toRgb332(rgb(Role::Ink)));
    // Sky = (73,146,255): 3-bit indices 2/4, 2-bit index 3 -> 010 100 11.
    TEST_ASSERT_EQUAL_UINT8(0x53, toRgb332(rgb(Role::Sky)));
    // Grass = (73,182,0): 2/5/0 -> 010 101 00.
    TEST_ASSERT_EQUAL_UINT8(0x54, toRgb332(rgb(Role::Grass)));
    // Player car = (219,36,0): 6/1/0 -> 110 001 00.
    TEST_ASSERT_EQUAL_UINT8(0xC4, toRgb332(rgb(Role::PlayerCar)));
}

void test_engine_narrowing_agrees_with_this_pack(void) {
    for (int i = 0; i < kRoleCount; ++i) {
        TEST_ASSERT_EQUAL_UINT8(toRgb332(kRoles[i]),
                                engineNarrowRgb565(toRgb565(kRoles[i])));
    }
}

void test_no_two_roles_share_a_byte(void) {
    for (int i = 0; i < kRoleCount; ++i) {
        for (int j = i + 1; j < kRoleCount; ++j) {
            TEST_ASSERT_NOT_EQUAL(toRgb332(kRoles[i]), toRgb332(kRoles[j]));
        }
    }
}

void test_rgb565_extremes(void) {
    TEST_ASSERT_EQUAL_UINT16(0xFFFF, toRgb565(rgb(Role::CentreLine)));
    TEST_ASSERT_EQUAL_UINT16(0x0000, toRgb565(rgb(Role::Ink)));
}

void test_rgb332_roundtrip_is_stable(void) {
    for (int i = 0; i < kRoleCount; ++i) {
        const std::uint8_t packed = toRgb332(kRoles[i]);
        TEST_ASSERT_EQUAL_UINT8(packed, toRgb332(fromRgb332(packed)));
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_every_role_is_rgb332_exact);
    RUN_TEST(test_known_rgb332_bytes);
    RUN_TEST(test_engine_narrowing_agrees_with_this_pack);
    RUN_TEST(test_no_two_roles_share_a_byte);
    RUN_TEST(test_rgb565_extremes);
    RUN_TEST(test_rgb332_roundtrip_is_stable);

    return UNITY_END();
}
