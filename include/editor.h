#ifndef EDITOR_H
#define EDITOR_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    EDIT_OK = 0, EDIT_BAD_FONT, EDIT_UNSUPPORTED_CMAP, EDIT_UNSUPPORTED_NAME,
    EDIT_MISSING_GLYPH, EDIT_MEMORY, EDIT_IO, EDIT_SAME_PATH
} EditStatus;

typedef struct { uint16_t source; uint16_t target; } EditorMapping;
typedef struct { uint16_t codepoint; uint16_t glyph_id; } CmapEntry;

/** Builds a renamed font whose selected Thai code points display the Kho Khwai glyph. */
EditStatus editor_build_prank(const uint8_t *input, size_t input_length,
                              uint8_t **output, size_t *output_length);

/** Builds a font using caller-provided Unicode-to-Unicode glyph mappings. */
EditStatus editor_build_custom(const uint8_t *input, size_t input_length,
                               const EditorMapping *mappings, size_t mapping_count,
                               uint8_t **output, size_t *output_length);

/** Enumerates mapped BMP code points from the preferred format-4 cmap. */
EditStatus editor_list_cmap(const uint8_t *input, size_t input_length,
                            CmapEntry *entries, size_t capacity, size_t *entry_count);

/** Returns a user-facing description for an editor result. */
const char *editor_status_message(EditStatus status);

#endif
