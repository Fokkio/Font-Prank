#include "ttf.h"

#define SFNT_HEADER_SIZE 12U
#define TABLE_RECORD_SIZE 16U
#define MAX_TABLE_COUNT 4096U

static uint16_t read_u16be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8U) | bytes[1]);
}

static uint32_t read_u32be(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24U) |
           ((uint32_t)bytes[1] << 16U) |
           ((uint32_t)bytes[2] << 8U) |
           (uint32_t)bytes[3];
}

static int range_is_valid(size_t total, uint32_t offset, uint32_t length)
{
    return (size_t)offset <= total && (size_t)length <= total - (size_t)offset;
}

static TtfTable read_table(const uint8_t *record)
{
    TtfTable table;
    table.tag = read_u32be(record);
    table.checksum = read_u32be(record + 4U);
    table.offset = read_u32be(record + 8U);
    table.length = read_u32be(record + 12U);
    return table;
}

static int signature_is_supported(uint32_t signature)
{
    return signature == 0x00010000U || signature == ttf_tag('t', 'r', 'u', 'e') ||
           signature == ttf_tag('O', 'T', 'T', 'O');
}

uint32_t ttf_tag(char a, char b, char c, char d)
{
    return ((uint32_t)(uint8_t)a << 24U) | ((uint32_t)(uint8_t)b << 16U) |
           ((uint32_t)(uint8_t)c << 8U) | (uint32_t)(uint8_t)d;
}

TtfStatus ttf_parse(const uint8_t *bytes, size_t length, TtfFont *font)
{
    size_t directory_size;
    uint16_t table_count;

    if (bytes == NULL || font == NULL) return TTF_ERR_ARGUMENT;
    if (length < SFNT_HEADER_SIZE) return TTF_ERR_TRUNCATED;
    if (!signature_is_supported(read_u32be(bytes))) return TTF_ERR_SIGNATURE;

    table_count = read_u16be(bytes + 4U);
    if (table_count == 0U || table_count > MAX_TABLE_COUNT) return TTF_ERR_TABLE_COUNT;
    directory_size = SFNT_HEADER_SIZE + (size_t)table_count * TABLE_RECORD_SIZE;
    if (directory_size > length) return TTF_ERR_TRUNCATED;

    font->bytes = bytes;
    font->length = length;
    font->scaler_type = read_u32be(bytes);
    font->table_count = table_count;
    return TTF_OK;
}

TtfStatus ttf_find_table(const TtfFont *font, uint32_t tag, TtfTable *table)
{
    uint16_t index;
    int found = 0;

    if (font == NULL || table == NULL || font->bytes == NULL) return TTF_ERR_ARGUMENT;
    for (index = 0U; index < font->table_count; ++index) {
        const uint8_t *record = font->bytes + SFNT_HEADER_SIZE +
                                (size_t)index * TABLE_RECORD_SIZE;
        TtfTable candidate = read_table(record);
        if (!range_is_valid(font->length, candidate.offset, candidate.length)) {
            return TTF_ERR_TABLE_BOUNDS;
        }
        if (candidate.tag == tag) {
            if (found) return TTF_ERR_DUPLICATE_TABLE;
            *table = candidate;
            found = 1;
        }
    }
    return found ? TTF_OK : TTF_ERR_NOT_FOUND;
}

const char *ttf_status_message(TtfStatus status)
{
    static const char *const messages[] = {
        "success", "invalid argument", "truncated font", "unsupported signature",
        "invalid table count", "table outside file", "duplicate table", "table not found"
    };
    if ((unsigned int)status >= sizeof(messages) / sizeof(messages[0])) return "unknown error";
    return messages[status];
}
