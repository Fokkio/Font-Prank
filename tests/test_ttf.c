#include "ttf.h"

#include <stdio.h>
#include <string.h>

#define ASSERT_EQ(expected, actual) do { \
    if ((expected) != (actual)) { \
        fprintf(stderr, "FAIL line %d: expected %d, got %d\n", __LINE__, (expected), (actual)); \
        return 0; \
    } \
} while (0)

static void write_u16be(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value >> 8U); out[1] = (uint8_t)value;
}

static void write_u32be(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24U); out[1] = (uint8_t)(value >> 16U);
    out[2] = (uint8_t)(value >> 8U); out[3] = (uint8_t)value;
}

static void make_font(uint8_t font[32])
{
    memset(font, 0, 32U);
    write_u32be(font, 0x00010000U);
    write_u16be(font + 4U, 1U);
    write_u32be(font + 12U, ttf_tag('c', 'm', 'a', 'p'));
    write_u32be(font + 20U, 28U);
    write_u32be(font + 24U, 4U);
}

static int should_parse_valid_directory(void)
{
    uint8_t bytes[32]; TtfFont font; TtfTable table;
    make_font(bytes);
    ASSERT_EQ(TTF_OK, ttf_parse(bytes, sizeof(bytes), &font));
    ASSERT_EQ(TTF_OK, ttf_find_table(&font, ttf_tag('c','m','a','p'), &table));
    ASSERT_EQ(28, (int)table.offset);
    return 1;
}

static int should_reject_truncated_directory(void)
{
    uint8_t bytes[12] = {0}; TtfFont font;
    write_u32be(bytes, 0x00010000U); write_u16be(bytes + 4U, 1U);
    ASSERT_EQ(TTF_ERR_TRUNCATED, ttf_parse(bytes, sizeof(bytes), &font));
    return 1;
}

static int should_reject_out_of_bounds_table(void)
{
    uint8_t bytes[32]; TtfFont font; TtfTable table;
    make_font(bytes); write_u32be(bytes + 24U, 100U);
    ASSERT_EQ(TTF_OK, ttf_parse(bytes, sizeof(bytes), &font));
    ASSERT_EQ(TTF_ERR_TABLE_BOUNDS,
              ttf_find_table(&font, ttf_tag('c','m','a','p'), &table));
    return 1;
}

int main(void)
{
    int passed = 0;
    passed += should_parse_valid_directory();
    passed += should_reject_truncated_directory();
    passed += should_reject_out_of_bounds_table();
    printf("%d/3 tests passed\n", passed);
    return passed == 3 ? 0 : 1;
}
