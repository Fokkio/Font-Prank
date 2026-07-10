#ifndef TTF_H
#define TTF_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    TTF_OK = 0,
    TTF_ERR_ARGUMENT,
    TTF_ERR_TRUNCATED,
    TTF_ERR_SIGNATURE,
    TTF_ERR_TABLE_COUNT,
    TTF_ERR_TABLE_BOUNDS,
    TTF_ERR_DUPLICATE_TABLE,
    TTF_ERR_NOT_FOUND
} TtfStatus;

typedef struct {
    uint32_t tag;
    uint32_t checksum;
    uint32_t offset;
    uint32_t length;
} TtfTable;

typedef struct {
    const uint8_t *bytes;
    size_t length;
    uint32_t scaler_type;
    uint16_t table_count;
} TtfFont;

/** Parses and validates an in-memory TrueType/OpenType SFNT directory. */
TtfStatus ttf_parse(const uint8_t *bytes, size_t length, TtfFont *font);

/** Returns a validated table record by its four-byte tag. */
TtfStatus ttf_find_table(const TtfFont *font, uint32_t tag, TtfTable *table);

/** Creates an SFNT tag from four ASCII bytes. */
uint32_t ttf_tag(char a, char b, char c, char d);

/** Returns a stable description for a parser status. */
const char *ttf_status_message(TtfStatus status);

#endif
