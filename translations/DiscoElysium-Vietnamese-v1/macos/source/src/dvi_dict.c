/*
 *  Fast UTF-16 hash table loader for built-in TSV UI dictionaries and drop-in
 *  GNU gettext (.po) / .tsv full-script translation packs (supports 100k+ entries).
 */
#include "dvi_dict.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

/* ------------------------------------------------------------------ UTF-8 <-> UTF-16 */
size_t dvi_utf8_to_utf16(const char *src, size_t srclen, uint16_t *dst, size_t cap) {
    size_t i = 0, o = 0;
    const unsigned char *s = (const unsigned char *)src;
    while (i < srclen) {
        uint32_t cp = 0xFFFD;
        unsigned char b0 = s[i];
        if (b0 < 0x80) {
            cp = b0;
            i += 1;
        } else if ((b0 & 0xE0) == 0xC0 && i + 1 < srclen && (s[i + 1] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(s[i + 1] & 0x3F);
            if (cp < 0x80) cp = 0xFFFD;
            i += 2;
        } else if ((b0 & 0xF0) == 0xE0 && i + 2 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x0F) << 12) | ((uint32_t)(s[i + 1] & 0x3F) << 6) |
                 (uint32_t)(s[i + 2] & 0x3F);
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
            i += 3;
        } else if ((b0 & 0xF8) == 0xF0 && i + 3 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80 &&
                   (s[i + 3] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x07) << 18) | ((uint32_t)(s[i + 1] & 0x3F) << 12) |
                 ((uint32_t)(s[i + 2] & 0x3F) << 6) | (uint32_t)(s[i + 3] & 0x3F);
            if (cp < 0x10000 || cp > 0x10FFFF) cp = 0xFFFD;
            i += 4;
        } else {
            i += 1;
        }
        if (cp <= 0xFFFF) {
            if (dst && o + 1 < cap) dst[o] = (uint16_t)cp;
            o += 1;
        } else {
            cp -= 0x10000;
            if (dst && o + 2 < cap) {
                dst[o]     = (uint16_t)(0xD800 + (cp >> 10));
                dst[o + 1] = (uint16_t)(0xDC00 + (cp & 0x3FF));
            }
            o += 2;
        }
    }
    if (dst && cap > 0) dst[(o < cap) ? o : (cap - 1)] = 0;
    return o;
}

void dvi_utf16_to_utf8(const uint16_t *src, int32_t srclen, char *dst, int cap) {
    if (!dst || cap <= 0) return;
    int o = 0;
    if (!src || srclen <= 0) { dst[0] = '\0'; return; }
    for (int32_t i = 0; i < srclen; i++) {
        uint32_t cp = src[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < srclen &&
            src[i + 1] >= 0xDC00 && src[i + 1] <= 0xDFFF) {
            cp = 0x10000 + (((cp - 0xD800) << 10) | (src[++i] - 0xDC00));
        }
        if (cp < 0x80) {
            if (o + 1 >= cap) break;
            dst[o++] = (char)cp;
        } else if (cp < 0x800) {
            if (o + 2 >= cap) break;
            dst[o++] = (char)(0xC0 | (cp >> 6));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            if (o + 3 >= cap) break;
            dst[o++] = (char)(0xE0 | (cp >> 12));
            dst[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        } else {
            if (o + 4 >= cap) break;
            dst[o++] = (char)(0xF0 | (cp >> 18));
            dst[o++] = (char)(0x80 | ((cp >> 12) & 0x3F));
            dst[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    dst[o] = '\0';
}

/* ------------------------------------------------------------------ Arena + Open Hash Map */
typedef struct ArenaChunk {
    struct ArenaChunk *next;
    size_t used;
    size_t cap;
    uint16_t data[];
} ArenaChunk;

typedef struct {
    uint64_t hash;
    uint16_t *k;
    uint32_t klen;
    uint16_t *v;
    uint32_t vlen;
} MapEntry;

typedef struct {
    MapEntry *entries;
    uint32_t count;
    uint32_t *slots;
    uint32_t cap;
    uint32_t entry_cap;
    ArenaChunk *arena;
} DictMap;

static DictMap g_builtin_key, g_builtin_en, g_custom_key, g_custom_en;
static uint32_t g_custom_files = 0;

static uint64_t fnv64_u16(const uint16_t *s, uint32_t len) {
    uint64_t h = 14695981039346656037ULL;
    for (uint32_t i = 0; i < len; i++) {
        h ^= s[i];
        h *= 1099511628211ULL;
    }
    return h ? h : 1;
}

static uint16_t *arena_dup_utf8_as_u16(DictMap *m, const char *s, size_t slen, uint32_t *out_len) {
    size_t need = dvi_utf8_to_utf16(s, slen, NULL, 0) + 1;
    if (!m->arena || m->arena->used + need > m->arena->cap) {
        size_t chunk_u16 = (need > (1u << 20)) ? (need + 4096) : (1u << 20); /* ~2 MB UTF-16 slabs */
        ArenaChunk *c = (ArenaChunk *)malloc(sizeof(ArenaChunk) + chunk_u16 * sizeof(uint16_t));
        if (!c) return NULL;
        c->used = 0;
        c->cap = chunk_u16;
        c->next = m->arena;
        m->arena = c;
    }
    uint16_t *dst = m->arena->data + m->arena->used;
    size_t actual = dvi_utf8_to_utf16(s, slen, dst, need);
    m->arena->used += actual + 1;
    if (out_len) *out_len = (uint32_t)actual;
    return dst;
}

static void map_rehash(DictMap *m, uint32_t new_cap) {
    uint32_t *ns = (uint32_t *)calloc(new_cap, sizeof(uint32_t));
    if (!ns) return;
    uint32_t mask = new_cap - 1;
    for (uint32_t i = 0; i < m->count; i++) {
        uint32_t slot = (uint32_t)(m->entries[i].hash & mask);
        while (ns[slot]) slot = (slot + 1) & mask;
        ns[slot] = i + 1;
    }
    free(m->slots);
    m->slots = ns;
    m->cap = new_cap;
}

static void map_put_utf8(DictMap *m, const char *key, size_t klen_b, const char *val, size_t vlen_b, int keep_existing) {
    if (!key || !klen_b || !val || !vlen_b) return;
    if (m->cap == 0) map_rehash(m, 4096);
    if (m->count * 2 >= m->cap) map_rehash(m, m->cap * 2);
    if (m->count >= m->entry_cap) {
        uint32_t ncap = m->entry_cap ? m->entry_cap * 2 : 2048;
        MapEntry *ne = (MapEntry *)realloc(m->entries, (size_t)ncap * sizeof(MapEntry));
        if (!ne) return;
        m->entries = ne;
        m->entry_cap = ncap;
    }

    /* Convert key temporarily to check duplicates without wasting arena if keep_existing */
    size_t ku16_need = dvi_utf8_to_utf16(key, klen_b, NULL, 0);
    if (ku16_need == 0) return;
    uint16_t stack_buf[512];
    uint16_t *tmp_k = (ku16_need + 1 <= 512) ? stack_buf : (uint16_t *)malloc((ku16_need + 1) * sizeof(uint16_t));
    if (!tmp_k) return;
    size_t actual_k = dvi_utf8_to_utf16(key, klen_b, tmp_k, ku16_need + 1);
    uint64_t h = fnv64_u16(tmp_k, (uint32_t)actual_k);
    uint32_t mask = m->cap - 1;
    uint32_t slot = (uint32_t)(h & mask);
    while (m->slots[slot]) {
        MapEntry *e = &m->entries[m->slots[slot] - 1];
        if (e->hash == h && e->klen == actual_k && memcmp(e->k, tmp_k, actual_k * sizeof(uint16_t)) == 0) {
            if (!keep_existing) {
                uint32_t vu16 = 0;
                uint16_t *pv = arena_dup_utf8_as_u16(m, val, vlen_b, &vu16);
                if (pv) { e->v = pv; e->vlen = vu16; }
            }
            if (tmp_k != stack_buf) free(tmp_k);
            return;
        }
        slot = (slot + 1) & mask;
    }

    uint32_t ku16_final = 0, vu16_final = 0;
    uint16_t *pk = arena_dup_utf8_as_u16(m, key, klen_b, &ku16_final);
    uint16_t *pv = arena_dup_utf8_as_u16(m, val, vlen_b, &vu16_final);
    if (tmp_k != stack_buf) free(tmp_k);
    if (!pk || !pv) return;

    MapEntry *dst = &m->entries[m->count];
    dst->hash = h;
    dst->k = pk;
    dst->klen = ku16_final;
    dst->v = pv;
    dst->vlen = vu16_final;
    m->count++;
    m->slots[slot] = m->count;
}

static const uint16_t *map_find(const DictMap *m, const uint16_t *k, uint32_t klen, uint32_t *out_len) {
    if (!m->slots || !k || klen == 0) return NULL;
    uint64_t h = fnv64_u16(k, klen);
    uint32_t mask = m->cap - 1;
    uint32_t slot = (uint32_t)(h & mask);
    while (m->slots[slot]) {
        const MapEntry *e = &m->entries[m->slots[slot] - 1];
        if (e->hash == h && e->klen == klen && memcmp(e->k, k, (size_t)klen * sizeof(uint16_t)) == 0) {
            if (out_len) *out_len = e->vlen;
            return e->v;
        }
        slot = (slot + 1) & mask;
    }
    return NULL;
}

/* ------------------------------------------------------------------ Helpers */
static char *read_entire_file(const char *path, size_t *out_sz) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz_l = ftell(f);
    if (sz_l < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    size_t sz = (size_t)sz_l;
    char *buf = (char *)malloc(sz + 1);
    if (!buf || (sz > 0 && fread(buf, 1, sz, f) != sz)) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    buf[sz] = '\0';
    if (out_sz) *out_sz = sz;
    return buf;
}

static size_t unescape_c_str(char *dst, const char *src, size_t n) {
    size_t o = 0;
    for (size_t i = 0; i < n; i++) {
        if (src[i] == '\\' && i + 1 < n) {
            char d = src[i + 1];
            if (d == 'n')  { dst[o++] = '\n'; i++; continue; }
            if (d == 't')  { dst[o++] = '\t'; i++; continue; }
            if (d == 'r')  { dst[o++] = '\r'; i++; continue; }
            if (d == '"')  { dst[o++] = '"';  i++; continue; }
            if (d == '\\') { dst[o++] = '\\'; i++; continue; }
        }
        dst[o++] = src[i];
    }
    dst[o] = '\0';
    return o;
}

typedef struct {
    char *buf;
    size_t len, cap;
} StrBuf;

static void sb_append_unescaped(StrBuf *sb, const char *src, size_t n) {
    if (sb->len + n + 1 > sb->cap) {
        size_t nc = sb->cap ? sb->cap * 2 : 512;
        while (nc < sb->len + n + 1) nc *= 2;
        char *nb = (char *)realloc(sb->buf, nc);
        if (!nb) return;
        sb->buf = nb;
        sb->cap = nc;
    }
    size_t added = unescape_c_str(sb->buf + sb->len, src, n);
    sb->len += added;
}

static void sb_clear(StrBuf *sb) {
    sb->len = 0;
    if (sb->buf) sb->buf[0] = '\0';
}

/* ------------------------------------------------------------------ Parsers */
void dvi_dict_init(void) {
    memset(&g_builtin_key, 0, sizeof g_builtin_key);
    memset(&g_builtin_en, 0, sizeof g_builtin_en);
    memset(&g_custom_key, 0, sizeof g_custom_key);
    memset(&g_custom_en, 0, sizeof g_custom_en);
    g_custom_files = 0;
}

void dvi_dict_reserve(uint32_t builtin_key_hint) {
    if (builtin_key_hint == 0) return;
    uint32_t slots_cap = 4096;
    uint32_t target_slots = (builtin_key_hint > (UINT32_MAX / 2)) ? (1u << 30) : (builtin_key_hint * 2);
    while (slots_cap < target_slots && slots_cap < (1u << 30)) slots_cap *= 2;
    if (g_builtin_key.cap < slots_cap) map_rehash(&g_builtin_key, slots_cap);
    if (g_builtin_key.entry_cap < builtin_key_hint) {
        MapEntry *ne = (MapEntry *)realloc(g_builtin_key.entries, (size_t)builtin_key_hint * sizeof(MapEntry));
        if (ne) {
            g_builtin_key.entries = ne;
            g_builtin_key.entry_cap = builtin_key_hint;
        }
    }
}

int dvi_dict_load_tsv_file(const char *path, int is_custom) {
    size_t sz = 0;
    char *raw = read_entire_file(path, &sz);
    if (!raw) return 0;

    char *p = raw;
    if (sz >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
        p += 3; sz -= 3;
    }

    DictMap *km = is_custom ? &g_custom_key : &g_builtin_key;
    DictMap *em = is_custom ? &g_custom_en  : &g_builtin_en;
    int loaded = 0;

    size_t tmp_cap = 4096;
    char *tmp = (char *)malloc(tmp_cap);
    if (!tmp) { free(raw); return 0; }

    size_t i = 0;
    while (i < sz) {
        size_t ls = i;
        while (i < sz && p[i] != '\n') i++;
        size_t le = i;
        if (i < sz) i++;
        if (le > ls && p[le - 1] == '\r') le--;
        if (le <= ls || p[ls] == '#') continue;

        /* Find tabs: supports `key \t vi` or `key \t en \t vi` */
        ssize_t t1 = -1, t2 = -1;
        for (size_t k = ls; k < le; k++) {
            if (p[k] == '\t') {
                if (t1 < 0) t1 = (ssize_t)k;
                else { t2 = (ssize_t)k; break; }
            }
        }
        if (t1 < 0) continue;

        const char *key = p + ls;
        size_t klen = (size_t)t1 - ls;
        const char *en = NULL, *val = NULL;
        size_t elen = 0, vlen = 0;
        if (t2 >= 0) {
            en = p + t1 + 1;
            elen = (size_t)t2 - (size_t)t1 - 1;
            val = p + t2 + 1;
            vlen = le - (size_t)t2 - 1;
        } else {
            val = p + t1 + 1;
            vlen = le - (size_t)t1 - 1;
        }
        if (vlen == 0) continue;

        if (vlen + elen + 16 > tmp_cap) {
            tmp_cap = vlen + elen + 1024;
            char *nt = (char *)realloc(tmp, tmp_cap);
            if (!nt) break;
            tmp = nt;
        }
        size_t uvlen = unescape_c_str(tmp, val, vlen);
        if (uvlen == 0) continue;
        if (klen > 0) {
            map_put_utf8(km, key, klen, tmp, uvlen, 0);
            loaded++;
        }
        if (en && elen > 0) {
            char *etmp = tmp + uvlen + 1;
            size_t uelen = unescape_c_str(etmp, en, elen);
            if (uelen > 0) map_put_utf8(em, etmp, uelen, tmp, uvlen, 1);
        }
    }

    free(tmp);
    free(raw);
    if (is_custom && loaded > 0) g_custom_files++;
    return loaded > 0;
}

int dvi_dict_load_po_file(const char *path, int is_custom) {
    size_t sz = 0;
    char *raw = read_entire_file(path, &sz);
    if (!raw) return 0;

    char *p = raw;
    if (sz >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
        p += 3; sz -= 3;
    }

    DictMap *km = is_custom ? &g_custom_key : &g_builtin_key;
    DictMap *em = is_custom ? &g_custom_en  : &g_builtin_en;

    StrBuf ctx = {0}, id = {0}, str = {0};
    enum { SEC_NONE = 0, SEC_CTX, SEC_ID, SEC_STR, SEC_SKIP } sec = SEC_NONE;
    int loaded = 0;

    #define FLUSH_PO_ENTRY() do { \
        if (str.len > 0 && (ctx.len > 0 || id.len > 0)) { \
            if (ctx.len > 0) { map_put_utf8(km, ctx.buf, ctx.len, str.buf, str.len, 0); loaded++; } \
            if (id.len > 0)  { map_put_utf8(em, id.buf, id.len, str.buf, str.len, 1); if (!ctx.len) loaded++; } \
        } \
        sb_clear(&ctx); sb_clear(&id); sb_clear(&str); sec = SEC_NONE; \
    } while (0)

    size_t i = 0;
    while (i < sz) {
        size_t ls = i;
        while (i < sz && p[i] != '\n') i++;
        size_t le = i;
        if (i < sz) i++;
        if (le > ls && p[le - 1] == '\r') le--;
        while (ls < le && (p[ls] == ' ' || p[ls] == '\t')) ls++;
        while (le > ls && (p[le - 1] == ' ' || p[le - 1] == '\t')) le--;

        if (ls >= le) {
            FLUSH_PO_ENTRY();
            continue;
        }
        if (p[ls] == '#') continue;

        size_t rlen = le - ls;
        const char *line = p + ls;

        if (rlen >= 7 && strncmp(line, "msgctxt", 7) == 0 && (line[7] == ' ' || line[7] == '\t')) {
            if (sec == SEC_STR) FLUSH_PO_ENTRY();
            sec = SEC_CTX;
        } else if (rlen >= 12 && strncmp(line, "msgid_plural", 12) == 0) {
            sec = SEC_SKIP;
        } else if (rlen >= 5 && strncmp(line, "msgid", 5) == 0 && (line[5] == ' ' || line[5] == '\t')) {
            if (sec == SEC_STR) FLUSH_PO_ENTRY();
            sec = SEC_ID;
        } else if (rlen >= 9 && strncmp(line, "msgstr[0]", 9) == 0) {
            sec = SEC_STR;
        } else if (rlen >= 7 && strncmp(line, "msgstr[", 7) == 0) {
            sec = SEC_SKIP;
        } else if (rlen >= 6 && strncmp(line, "msgstr", 6) == 0 && (line[6] == ' ' || line[6] == '\t')) {
            sec = SEC_STR;
        }

        const char *q1 = (const char *)memchr(line, '"', rlen);
        const char *q2 = NULL;
        if (q1) {
            for (const char *q = q1 + 1; q < line + rlen; q++) {
                if (*q == '\\' && q + 1 < line + rlen) { q++; continue; }
                if (*q == '"') { q2 = q; break; }
            }
        }
        if (q1 && q2 && q2 > q1) {
            size_t frag_len = (size_t)(q2 - (q1 + 1));
            if (sec == SEC_CTX)      sb_append_unescaped(&ctx, q1 + 1, frag_len);
            else if (sec == SEC_ID)  sb_append_unescaped(&id,  q1 + 1, frag_len);
            else if (sec == SEC_STR) sb_append_unescaped(&str, q1 + 1, frag_len);
        }
    }
    FLUSH_PO_ENTRY();

    #undef FLUSH_PO_ENTRY
    free(ctx.buf); free(id.buf); free(str.buf);
    free(raw);
    if (is_custom && loaded > 0) g_custom_files++;
    return loaded > 0;
}

static int ends_with_ci(const char *s, const char *sfx) {
    size_t sl = strlen(s), xl = strlen(sfx);
    return sl >= xl && strcasecmp(s + sl - xl, sfx) == 0;
}

static int cmp_str_ptr(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

void dvi_dict_load_custom_dir(const char *dir_path) {
    if (!dir_path || !dir_path[0]) return;
    DIR *d = opendir(dir_path);
    if (!d) return;

    char *names[128];
    int count = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && count < 128) {
        if (de->d_name[0] == '.') continue;
        if (ends_with_ci(de->d_name, ".po") || ends_with_ci(de->d_name, ".tsv")) {
            names[count++] = strdup(de->d_name);
        }
    }
    closedir(d);

    qsort(names, (size_t)count, sizeof(char *), cmp_str_ptr);
    char full[1024];
    for (int i = 0; i < count; i++) {
        snprintf(full, sizeof full, "%s/%s", dir_path, names[i]);
        if (ends_with_ci(names[i], ".po")) dvi_dict_load_po_file(full, 1);
        else dvi_dict_load_tsv_file(full, 1);
        free(names[i]);
    }
}

const uint16_t *dvi_dict_lookup(const uint16_t *term, uint32_t term_len,
                                const uint16_t *en, uint32_t en_len,
                                uint32_t *out_len, int *from_custom_out) {
    const uint16_t *r = NULL;
    if (from_custom_out) *from_custom_out = 0;

    if (term && term_len > 0) {
        r = map_find(&g_custom_key, term, term_len, out_len);
        if (r) { if (from_custom_out) *from_custom_out = 1; return r; }
    }
    if (en && en_len > 0) {
        r = map_find(&g_custom_en, en, en_len, out_len);
        if (r) { if (from_custom_out) *from_custom_out = 1; return r; }
    }
    if (term && term_len > 0) {
        r = map_find(&g_builtin_key, term, term_len, out_len);
        if (r) return r;
    }
    if (en && en_len > 0) {
        r = map_find(&g_builtin_en, en, en_len, out_len);
        if (r) return r;
    }
    return NULL;
}

void dvi_dict_stats(DviDictStats *out) {
    if (!out) return;
    out->builtin_key_count = g_builtin_key.count;
    out->builtin_en_count = g_builtin_en.count;
    out->custom_key_count = g_custom_key.count;
    out->custom_en_count = g_custom_en.count;
    out->custom_files_loaded = g_custom_files;
}
