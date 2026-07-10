#include "ttf.h"

#include <stdio.h>
#include <stdlib.h>

static int load_file(const char *path, uint8_t **bytes, size_t *length)
{
    FILE *file = fopen(path, "rb");
    long file_length;
    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0 || (file_length = ftell(file)) < 0 ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    *bytes = malloc((size_t)file_length);
    if (*bytes == NULL || fread(*bytes, 1U, (size_t)file_length, file) != (size_t)file_length) {
        free(*bytes);
        *bytes = NULL;
        fclose(file);
        return 0;
    }
    fclose(file);
    *length = (size_t)file_length;
    return 1;
}

int main(int argc, char **argv)
{
    uint8_t *bytes = NULL;
    size_t length = 0U;
    TtfFont font;
    TtfTable cmap;
    TtfStatus status;

    if (argc != 2) {
        fprintf(stderr, "Usage: ttf-prank <font.ttf>\n");
        return 2;
    }
    if (!load_file(argv[1], &bytes, &length)) {
        fprintf(stderr, "Could not read input file.\n");
        return 1;
    }
    status = ttf_parse(bytes, length, &font);
    if (status == TTF_OK) status = ttf_find_table(&font, ttf_tag('c', 'm', 'a', 'p'), &cmap);
    if (status != TTF_OK) {
        fprintf(stderr, "Invalid font: %s\n", ttf_status_message(status));
        free(bytes);
        return 1;
    }
    printf("Valid SFNT: %u tables; cmap offset=%u length=%u\n",
           font.table_count, cmap.offset, cmap.length);
    free(bytes);
    return 0;
}
