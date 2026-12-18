/* storage.c —— 二进制文件存储：文件头校验、载入、全量回写、动态数组 */
#include "common.h"

Store     g_store[ENT_COUNT];
EntityDef g_entities[ENT_COUNT];
int       g_entity_count = 0;

void now_str(char *buf, size_t n) {
    time_t t = time(NULL);
    struct tm m;
#ifdef _WIN32
    struct tm *ptm = localtime(&t);
    if (ptm) m = *ptm; else memset(&m, 0, sizeof(m));
#else
    localtime_r(&t, &m);
#endif
    snprintf(buf, n, "%04d-%02d-%02d %02d:%02d:%02d",
             m.tm_year + 1900, m.tm_mon + 1, m.tm_mday,
             m.tm_hour, m.tm_min, m.tm_sec);
}

int gen_sid(char *buf, size_t n) {
    static unsigned long counter = 0;
    now_str(buf, n);
    char tail[64];
    snprintf(tail, sizeof(tail), "-%lu-%d", (unsigned long)time(NULL), (int)++counter);
    strncat(buf, tail, n - strlen(buf) - 1);
    return 0;
}

int store_init(Store *s, const char *file, size_t rec_size) {
    snprintf(s->path, sizeof(s->path), "%s/%s", DATA_DIR, file);
    s->rec_size = rec_size;
    s->items = NULL;
    s->count = 0;
    s->cap = 0;
    memset(&s->header, 0, sizeof(s->header));
    return store_load(s);
}

int store_load(Store *s) {
    FILE *f = fopen(s->path, "rb");
    if (!f) {
        /* 新建文件：写入初始文件头 */
        memset(&s->header, 0, sizeof(s->header));
        memcpy(s->header.magic, AMS_MAGIC, 8);
        s->header.version = 1;
        s->header.count = 0;
        s->header.next_id = 1;
        f = fopen(s->path, "wb");
        if (f) { fwrite(&s->header, sizeof(s->header), 1, f); fclose(f); }
        return 0;
    }
    if (fread(&s->header, sizeof(s->header), 1, f) != 1) { fclose(f); return -1; }
    if (memcmp(s->header.magic, AMS_MAGIC, 8) != 0) { fclose(f); return -2; }
    int n = s->header.count;
    if (n > 0) {
        s->cap = n + 16;
        s->items = (unsigned char *)calloc(s->cap, s->rec_size);
        if (!s->items) { fclose(f); return -3; }
        if (fread(s->items, s->rec_size, n, f) != (size_t)n) {
            free(s->items); s->items = NULL; s->cap = 0; fclose(f); return -4;
        }
        s->count = n;
    }
    fclose(f);
    return 0;
}

int store_save(Store *s) {
    char tmp[180];
    snprintf(tmp, sizeof(tmp), "%s.tmp", s->path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    s->header.count = s->count;
    fwrite(&s->header, sizeof(s->header), 1, f);
    if (s->count > 0) fwrite(s->items, s->rec_size, s->count, f);
    fflush(f);
    fclose(f);
    remove(s->path);
    if (rename(tmp, s->path) != 0) return -2;
    return 0;
}

void *store_add(Store *s) {
    if (s->count >= s->cap) {
        int newcap = s->cap ? s->cap * 2 : 16;
        unsigned char *t = (unsigned char *)realloc(s->items, newcap * s->rec_size);
        if (!t) return NULL;
        s->items = t; s->cap = newcap;
    }
    unsigned char *rec = s->items + (size_t)s->count * s->rec_size;
    memset(rec, 0, s->rec_size);
    *(int *)rec = s->header.next_id++;
    s->count++;
    return rec;
}

void *store_at(Store *s, int i) {
    if (i < 0 || i >= s->count) return NULL;
    return s->items + (size_t)i * s->rec_size;
}

void *store_get(Store *s, int id) {
    for (int i = 0; i < s->count; i++) {
        unsigned char *r = s->items + (size_t)i * s->rec_size;
        if (*(int *)r == id) return r;
    }
    return NULL;
}

int store_remove(Store *s, int id) {
    for (int i = 0; i < s->count; i++) {
        unsigned char *r = s->items + (size_t)i * s->rec_size;
        if (*(int *)r == id) {
            if (i < s->count - 1)
                memmove(r, r + s->rec_size, (size_t)(s->count - i - 1) * s->rec_size);
            s->count--;
            return 0;
        }
    }
    return -1;
}

void storage_init_all(void) {
    extern void entities_init(void);
    entities_init();
    for (int i = 0; i < g_entity_count; i++) {
        int rc = store_init(&g_store[i], g_entities[i].file, g_entities[i].rec_size);
        printf("[storage] %-14s %s (records=%d)\n", g_entities[i].name,
               rc == 0 ? "OK" : "WARN", g_store[i].count);
    }
}

void storage_save_all(void) {
    for (int i = 0; i < g_entity_count; i++) store_save(&g_store[i]);
}

void log_write(const char *user, int action, const char *target, int result) {
    Store *s = &g_store[ENT_LOG];
    Log *l = (Log *)store_add(s);
    if (!l) return;
    l->id = s->header.next_id - 1;
    snprintf(l->username, sizeof(l->username), "%s", user ? user : "-");
    l->action = action;
    snprintf(l->target, sizeof(l->target), "%s", target ? target : "-");
    now_str(l->created_at, sizeof(l->created_at));
    l->result = result;
    store_save(s);
}
