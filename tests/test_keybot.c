#include "../src/util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define ASSERT_EQ(actual, expected, msg) do { \
    unsigned long _a = (unsigned long)(actual); \
    unsigned long _e = (unsigned long)(expected); \
    if (_a != _e) { \
        fprintf(stderr, "FAIL: %s (got 0x%lx, expected 0x%lx)\n", (msg), _a, _e); \
        failures++; \
    } \
} while (0)

static void test_utf8_valid(void)
{
    /* "A" + U+00E9 (e-acute) + U+20AC (euro) + U+1F600 (grinning face) + "\n" */
    const unsigned char input[] = {
        0x41,
        0xC3, 0xA9,
        0xE2, 0x82, 0xAC,
        0xF0, 0x9F, 0x98, 0x80,
        0x0A
    };
    const uint32_t expected[] = {
        0x0041U, 0x00E9U, 0x20ACU, 0x1F600U, 0x000AU
    };

    keybot_utf8_decoder_t dec;
    keybot_utf8_init(&dec);

    size_t idx = 0;
    for (size_t i = 0; i < sizeof(input); i++) {
        uint32_t cp = 0;
        int rc = keybot_utf8_feed(&dec, input[i], &cp);
        if (rc == KEYBOT_UTF8_OK) {
            ASSERT_EQ(idx < 5, 1, "decoded count within bounds");
            if (idx < 5) {
                ASSERT_EQ(cp, expected[idx], "decoded valid UTF-8 codepoint");
            }
            idx++;
        } else {
            ASSERT_EQ(rc, KEYBOT_UTF8_MORE, "valid UTF-8 continuation");
        }
    }

    ASSERT_EQ(idx, 5, "decoded all 5 valid codepoints");
    ASSERT_EQ(keybot_utf8_flush(&dec), 0, "clean flush after valid input");
}

static void test_utf8_boundaries_and_invalid(void)
{
    keybot_utf8_decoder_t dec;
    uint32_t cp = 0;

    /* Boundary U+10FFFF: F4 8F BF BF */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xF4, &cp), KEYBOT_UTF8_MORE, "U+10FFFF b0");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x8F, &cp), KEYBOT_UTF8_MORE, "U+10FFFF b1");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xBF, &cp), KEYBOT_UTF8_MORE, "U+10FFFF b2");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xBF, &cp), KEYBOT_UTF8_OK, "U+10FFFF b3");
    ASSERT_EQ(cp, 0x10FFFFU, "U+10FFFF value");

    /* Out of range U+110000: F4 90 80 80 */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xF4, &cp), KEYBOT_UTF8_MORE, "U+110000 b0");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x90, &cp), KEYBOT_UTF8_MORE, "U+110000 b1");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x80, &cp), KEYBOT_UTF8_MORE, "U+110000 b2");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x80, &cp), KEYBOT_UTF8_INVALID, "reject U+110000");

    /* Overlong 2-byte '/': C0 AF */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xC0, &cp), KEYBOT_UTF8_INVALID, "reject 0xC0 starter");

    /* Overlong 3-byte '/': E0 80 AF */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xE0, &cp), KEYBOT_UTF8_MORE, "overlong3 b0");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x80, &cp), KEYBOT_UTF8_MORE, "overlong3 b1");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xAF, &cp), KEYBOT_UTF8_INVALID, "reject overlong 3-byte");

    /* UTF-16 surrogate U+D800: ED A0 80 */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xED, &cp), KEYBOT_UTF8_MORE, "surrogate b0");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xA0, &cp), KEYBOT_UTF8_MORE, "surrogate b1");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x80, &cp), KEYBOT_UTF8_INVALID, "reject UTF-16 surrogate");

    /* Stray continuation byte */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x80, &cp), KEYBOT_UTF8_INVALID, "reject stray continuation");

    /* Truncated sequence followed by ASCII 'A' */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xC3, &cp), KEYBOT_UTF8_MORE, "truncated start");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x41, &cp), KEYBOT_UTF8_TRUNCATED, "detect truncated");
    ASSERT_EQ(keybot_utf8_feed(&dec, 0x41, &cp), KEYBOT_UTF8_OK, "recover ASCII after truncation");
    ASSERT_EQ(cp, 0x41U, "recovered ASCII value");

    /* Truncated sequence at EOF */
    keybot_utf8_init(&dec);
    ASSERT_EQ(keybot_utf8_feed(&dec, 0xE2, &cp), KEYBOT_UTF8_MORE, "eof truncated start");
    ASSERT_EQ(keybot_utf8_flush(&dec), KEYBOT_UTF8_INVALID, "flush flags truncated sequence");
    ASSERT_EQ(keybot_utf8_flush(&dec), 0, "second flush is clean");
}

static void test_utf16_conversion(void)
{
    uint16_t out[2] = { 0, 0 };

    ASSERT_EQ(keybot_codepoint_to_utf16('A', out), 1, "ASCII to UTF-16 len");
    ASSERT_EQ(out[0], 0x0041U, "ASCII to UTF-16 unit");

    ASSERT_EQ(keybot_codepoint_to_utf16(0x20ACU, out), 1, "BMP to UTF-16 len");
    ASSERT_EQ(out[0], 0x20ACU, "BMP to UTF-16 unit");

    ASSERT_EQ(keybot_codepoint_to_utf16(0x1F600U, out), 2, "emoji surrogate pair len");
    ASSERT_EQ(out[0], 0xD83DU, "emoji high surrogate");
    ASSERT_EQ(out[1], 0xDE00U, "emoji low surrogate");

    ASSERT_EQ(keybot_codepoint_to_utf16(0x10FFFFU, out), 2, "max codepoint len");
    ASSERT_EQ(out[0], 0xDBFFU, "max high surrogate");
    ASSERT_EQ(out[1], 0xDFFFU, "max low surrogate");

    ASSERT_EQ(keybot_codepoint_to_utf16(0xD800U, out), 0, "reject lone surrogate");
    ASSERT_EQ(keybot_codepoint_to_utf16(0x110000U, out), 0, "reject > U+10FFFF");
}

static void test_secure_zero_and_msleep(void)
{
    unsigned char secret[16];
    memset(secret, 0xAA, sizeof(secret));

    keybot_secure_zero(secret, sizeof(secret));
    for (size_t i = 0; i < sizeof(secret); i++) {
        ASSERT_EQ(secret[i], 0, "secret byte zeroed");
    }

    keybot_secure_zero(NULL, 0);
    keybot_msleep(-10);
    keybot_msleep(0);
    keybot_msleep(5);
}

int main(void)
{
    test_utf8_valid();
    test_utf8_boundaries_and_invalid();
    test_utf16_conversion();
    test_secure_zero_and_msleep();

    if (failures > 0) {
        fprintf(stderr, "%d test(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("All unit tests passed.\n");
    return EXIT_SUCCESS;
}
