/* UTF-8 / UTF-16 TSV and GNU gettext (.po) translation dictionary for Disco Elysium macOS. */
#ifndef DVI_DICT_H
#define DVI_DICT_H

#include <stddef.h>
#include <stdint.h>

typedef struct DviDictStats {
    uint32_t builtin_key_count;
    uint32_t builtin_en_count;
    uint32_t custom_key_count;
    uint32_t custom_en_count;
    uint32_t custom_files_loaded;
} DviDictStats;

void dvi_dict_init(void);
void dvi_dict_reserve(uint32_t builtin_key_hint);
int  dvi_dict_load_tsv_file(const char *path, int is_custom);
int  dvi_dict_load_po_file(const char *path, int is_custom);
void dvi_dict_load_custom_dir(const char *dir_path);

/* Looks up translation in UTF-16. Returns pointer + *out_len if found, else NULL.
 * Precedence: custom by key -> custom by English -> builtin by key -> builtin by English. */
const uint16_t *dvi_dict_lookup(const uint16_t *term, uint32_t term_len,
                                const uint16_t *en, uint32_t en_len,
                                uint32_t *out_len, int *from_custom_out);

void dvi_dict_stats(DviDictStats *out);

size_t dvi_utf8_to_utf16(const char *src, size_t srclen, uint16_t *dst, size_t cap);
void   dvi_utf16_to_utf8(const uint16_t *src, int32_t srclen, char *dst, int cap);

#endif /* DVI_DICT_H */
