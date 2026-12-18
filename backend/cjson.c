/* cJSON 精简实现 —— 支持解析/生成对象、数组、字符串、数字、布尔、null */
#include "cjson.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

static const char *ep;

void *cJSON_malloc(size_t size) { return malloc(size); }
void cJSON_free(void *ptr) { free(ptr); }
cJSON *cJSON_GetErrorPtr(void) { return NULL; }

static cJSON *new_item(void) {
    cJSON *item = (cJSON *)cJSON_malloc(sizeof(cJSON));
    if (!item) return NULL;
    memset(item, 0, sizeof(*item));
    return item;
}

cJSON *cJSON_CreateNull(void)            { cJSON *i = new_item(); if (i) i->type = cJSON_NULL; return i; }
cJSON *cJSON_CreateTrue(void)            { cJSON *i = new_item(); if (i) i->type = cJSON_True; return i; }
cJSON *cJSON_CreateFalse(void)           { cJSON *i = new_item(); if (i) i->type = cJSON_False; return i; }
cJSON *cJSON_CreateBool(int b)           { return b ? cJSON_CreateTrue() : cJSON_CreateFalse(); }
cJSON *cJSON_CreateNumber(double num)    { cJSON *i = new_item(); if (i) { i->type = cJSON_Number; i->valuedouble = num; i->valueint = (int)num; } return i; }
cJSON *cJSON_CreateArray(void)           { cJSON *i = new_item(); if (i) i->type = cJSON_Array; return i; }
cJSON *cJSON_CreateObject(void)          { cJSON *i = new_item(); if (i) i->type = cJSON_Object; return i; }

cJSON *cJSON_CreateString(const char *string) {
    cJSON *i = new_item();
    if (!i) return NULL;
    i->type = cJSON_String;
    if (string) {
        size_t len = strlen(string);
        i->valuestring = (char *)cJSON_malloc(len + 1);
        if (i->valuestring) memcpy(i->valuestring, string, len + 1);
    }
    return i;
}

void cJSON_Delete(cJSON *item) {
    cJSON *next;
    while (item) {
        next = item->next;
        if (!(item->type & 0x100) && item->child) cJSON_Delete(item->child);
        if (item->valuestring) cJSON_free(item->valuestring);
        if (item->string) cJSON_free(item->string);
        cJSON_free(item);
        item = next;
    }
}

static void add_item_to(cJSON *array, cJSON *item) {
    if (!array || !item) return;
    item->next = NULL;
    if (!array->child) {            /* 空容器：作为首节点 */
        array->child = item;
        item->prev = NULL;
        return;
    }
    cJSON *c = array->child;        /* 尾插：遍历到链表末尾 */
    while (c->next) c = c->next;
    c->next = item;
    item->prev = c;
}

cJSON *cJSON_AddItemToArray(cJSON *array, cJSON *item) { add_item_to(array, item); return array; }

cJSON *cJSON_AddItemToObject(cJSON *object, const char *string, cJSON *item) {
    if (!object || !item) return NULL;
    if (item->string) cJSON_free(item->string);
    item->string = (char *)cJSON_malloc(strlen(string) + 1);
    strcpy(item->string, string);
    add_item_to(object, item);
    return item;
}

cJSON *cJSON_DetachItemFromObject(cJSON *object, const char *string) {
    if (!object || !string) return NULL;
    cJSON *c = object->child, *prev = NULL;
    while (c) {
        if (c->string && strcmp(c->string, string) == 0) {
            if (prev) prev->next = c->next; else object->child = c->next;
            if (c->next) c->next->prev = prev;
            c->next = c->prev = NULL;
            return c;
        }
        prev = c; c = c->next;
    }
    return NULL;
}
cJSON *cJSON_ReplaceItemInObject(cJSON *object, const char *string, cJSON *newitem) {
    if (!object || !newitem) return NULL;
    cJSON *c = cJSON_GetObjectItemCaseSensitive(object, string);
    if (!c) return cJSON_AddItemToObject(object, string, newitem);
    if (newitem->string) cJSON_free(newitem->string);
    newitem->string = (char *)cJSON_malloc(strlen(string) + 1);
    strcpy(newitem->string, string);
    newitem->next = c->next; newitem->prev = c->prev;
    if (c->prev) c->prev->next = newitem; else object->child = newitem;
    if (c->next) c->next->prev = newitem;
    c->next = c->prev = NULL;
    cJSON_Delete(c);
    return newitem;
}

cJSON *cJSON_AddNullToObject(cJSON *o, const char *n)     { return cJSON_AddItemToObject(o, n, cJSON_CreateNull()); }
cJSON *cJSON_AddTrueToObject(cJSON *o, const char *n)     { return cJSON_AddItemToObject(o, n, cJSON_CreateTrue()); }
cJSON *cJSON_AddFalseToObject(cJSON *o, const char *n)    { return cJSON_AddItemToObject(o, n, cJSON_CreateFalse()); }
cJSON *cJSON_AddBoolToObject(cJSON *o, const char *n, int b) { return cJSON_AddItemToObject(o, n, cJSON_CreateBool(b)); }
cJSON *cJSON_AddNumberToObject(cJSON *o, const char *n, double v) { return cJSON_AddItemToObject(o, n, cJSON_CreateNumber(v)); }
cJSON *cJSON_AddStringToObject(cJSON *o, const char *n, const char *v) { return cJSON_AddItemToObject(o, n, cJSON_CreateString(v)); }

int cJSON_GetArraySize(const cJSON *array) {
    int n = 0; cJSON *c = array ? array->child : NULL;
    while (c) { n++; c = c->next; }
    return n;
}
cJSON *cJSON_GetArrayItem(const cJSON *array, int index) {
    cJSON *c = array ? array->child : NULL;
    if (index < 0) return NULL;
    while (c && index--) c = c->next;
    return c;
}
cJSON *cJSON_GetObjectItemCaseSensitive(const cJSON *object, const char *string) {
    cJSON *c = object ? object->child : NULL;
    if (!string) return NULL;
    while (c) { if (c->string && strcmp(c->string, string) == 0) return c; c = c->next; }
    return NULL;
}
cJSON *cJSON_GetObjectItem(const cJSON *object, const char *string) {
    return cJSON_GetObjectItemCaseSensitive(object, string);
}

int cJSON_IsInvalid(const cJSON *i) { return i && i->type == cJSON_Invalid; }
int cJSON_IsFalse(const cJSON *i)   { return i && i->type == cJSON_False; }
int cJSON_IsTrue(const cJSON *i)    { return i && i->type == cJSON_True; }
int cJSON_IsBool(const cJSON *i)    { return i && (i->type == cJSON_True || i->type == cJSON_False); }
int cJSON_IsNull(const cJSON *i)    { return i && i->type == cJSON_NULL; }
int cJSON_IsNumber(const cJSON *i)  { return i && i->type == cJSON_Number; }
int cJSON_IsString(const cJSON *i)  { return i && i->type == cJSON_String; }
int cJSON_IsArray(const cJSON *i)   { return i && i->type == cJSON_Array; }
int cJSON_IsObject(const cJSON *i)  { return i && i->type == cJSON_Object; }
char *cJSON_GetStringValue(cJSON *i) { return (i && i->type == cJSON_String) ? i->valuestring : NULL; }
double cJSON_GetNumberValue(cJSON *i) { return (i && i->type == cJSON_Number) ? i->valuedouble : 0; }

/* ---------------- 解析 ---------------- */
static cJSON *parse_value(const char **s);

static void skip_ws(const char **s) {
    while (**s && isspace((unsigned char)**s)) (*s)++;
}

static int hex4(const char *s, unsigned int *out) {
    unsigned int v = 0; int k;
    for (k = 0; k < 4; k++) {
        char c = s[k];
        v <<= 4;
        if (c >= '0' && c <= '9') v += c - '0';
        else if (c >= 'a' && c <= 'f') v += c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v += c - 'A' + 10;
        else return 0;
    }
    *out = v; return 1;
}

static char *parse_string(const char **s) {
    const char *p = *s;
    size_t cap = 64, len = 0;
    char *out = (char *)cJSON_malloc(cap);
    if (!out) return NULL;
    if (*p != '"') { cJSON_free(out); return NULL; }
    p++;
    while (*p && *p != '"') {
        if (len + 5 >= cap) { cap *= 2; char *t = (char *)realloc(out, cap); if (!t) { cJSON_free(out); return NULL; } out = t; }
        if (*p == '\\') {
            p++;
            switch (*p) {
                case '"': out[len++] = '"'; p++; break;
                case '\\': out[len++] = '\\'; p++; break;
                case '/': out[len++] = '/'; p++; break;
                case 'b': out[len++] = '\b'; p++; break;
                case 'f': out[len++] = '\f'; p++; break;
                case 'n': out[len++] = '\n'; p++; break;
                case 'r': out[len++] = '\r'; p++; break;
                case 't': out[len++] = '\t'; p++; break;
                case 'u': {
                    unsigned int cp;
                    if (hex4(p + 1, &cp)) {
                        p += 5;
                        if (cp < 0x80) out[len++] = (char)cp;
                        else if (cp < 0x800) {
                            out[len++] = (char)(0xC0 | (cp >> 6));
                            out[len++] = (char)(0x80 | (cp & 0x3F));
                        } else {
                            out[len++] = (char)(0xE0 | (cp >> 12));
                            out[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                            out[len++] = (char)(0x80 | (cp & 0x3F));
                        }
                    } else { out[len++] = 'u'; p++; }
                    break;
                }
                default: out[len++] = *p ? *p : '?'; p++; break;
            }
        } else {
            out[len++] = *p++;
        }
    }
    if (*p == '"') p++;
    out[len] = '\0';
    *s = p;
    return out;
}

static cJSON *parse_number(const char **s) {
    const char *p = *s;
    double n = 0; int sign = 1;
    if (*p == '-') { sign = -1; p++; }
    while (*p >= '0' && *p <= '9') { n = n * 10 + (*p - '0'); p++; }
    if (*p == '.') {
        double f = 0, scale = 0.1;
        p++;
        while (*p >= '0' && *p <= '9') { f += (*p - '0') * scale; scale *= 0.1; p++; }
        n += f;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        int es = 1; if (*p == '-') { es = -1; p++; } else if (*p == '+') p++;
        int e = 0; while (*p >= '0' && *p <= '9') { e = e * 10 + (*p - '0'); p++; }
        n *= pow(10, es * e);
    }
    *s = p;
    return cJSON_CreateNumber(sign * n);
}

static cJSON *parse_value(const char **s) {
    skip_ws(s);
    const char *p = *s;
    if (!*p) return NULL;
    if (*p == '"') {
        char *str = parse_string(s);
        if (!str) return NULL;
        cJSON *i = new_item();
        if (i) { i->type = cJSON_String; i->valuestring = str; }
        else free(str);
        return i;
    }
    if (*p == '{') {
        cJSON *obj = cJSON_CreateObject();
        p++; skip_ws(&p);
        if (*p == '}') { *s = p + 1; return obj; }
        while (*p) {
            skip_ws(&p);
            char *key = parse_string(&p);
            if (!key) { cJSON_Delete(obj); return NULL; }
            skip_ws(&p);
            if (*p != ':') { cJSON_free(key); cJSON_Delete(obj); return NULL; }
            p++; skip_ws(&p);
            cJSON *val = parse_value(&p);
            if (!val) { cJSON_free(key); cJSON_Delete(obj); return NULL; }
            cJSON_AddItemToObject(obj, key, val);
            cJSON_free(key);
            skip_ws(&p);
            if (*p == ',') { p++; continue; }
            if (*p == '}') { *s = p + 1; return obj; }
            cJSON_Delete(obj); return NULL;
        }
        cJSON_Delete(obj); return NULL;
    }
    if (*p == '[') {
        cJSON *arr = cJSON_CreateArray();
        p++; skip_ws(&p);
        if (*p == ']') { *s = p + 1; return arr; }
        while (*p) {
            cJSON *val = parse_value(&p);
            if (!val) { cJSON_Delete(arr); return NULL; }
            add_item_to(arr, val);
            skip_ws(&p);
            if (*p == ',') { p++; continue; }
            if (*p == ']') { *s = p + 1; return arr; }
            cJSON_Delete(arr); return NULL;
        }
        cJSON_Delete(arr); return NULL;
    }
    if (strncmp(p, "true", 4) == 0)  { *s = p + 4; return cJSON_CreateTrue(); }
    if (strncmp(p, "false", 5) == 0) { *s = p + 5; return cJSON_CreateFalse(); }
    if (strncmp(p, "null", 4) == 0)  { *s = p + 4; return cJSON_CreateNull(); }
    if (*p == '-' || (*p >= '0' && *p <= '9')) return parse_number(s);
    return NULL;
}

cJSON *cJSON_Parse(const char *value) {
    if (!value) return NULL;
    const char *p = value;
    cJSON *root = parse_value(&p);
    if (!root) ep = p;
    return root;
}

cJSON *cJSON_ParseWithLength(const char *value, size_t buffer_length) {
    char *buf = (char *)cJSON_malloc(buffer_length + 1);
    if (!buf) return NULL;
    memcpy(buf, value, buffer_length);
    buf[buffer_length] = '\0';
    cJSON *r = cJSON_Parse(buf);
    cJSON_free(buf);
    return r;
}

/* ---------------- 打印 ---------------- */
typedef struct { char *buf; size_t len, cap; int pretty; int depth; } PrintBuf;

static void pb_ensure(PrintBuf *pb, size_t need) {
    if (pb->len + need + 1 <= pb->cap) return;
    while (pb->len + need + 1 > pb->cap) pb->cap *= 2;
    char *t = (char *)realloc(pb->buf, pb->cap);
    if (t) pb->buf = t;
}
static void pb_puts(PrintBuf *pb, const char *s) {
    size_t n = strlen(s); pb_ensure(pb, n); memcpy(pb->buf + pb->len, s, n); pb->len += n; pb->buf[pb->len] = 0;
}
static void pb_indent(PrintBuf *pb) {
    if (!pb->pretty) return;
    for (int i = 0; i < pb->depth; i++) pb_puts(pb, "    ");
}
static void print_escaped(PrintBuf *pb, const char *s) {
    pb_puts(pb, "\"");
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
            case '"': pb_puts(pb, "\\\""); break;
            case '\\': pb_puts(pb, "\\\\"); break;
            case '\n': pb_puts(pb, "\\n"); break;
            case '\r': pb_puts(pb, "\\r"); break;
            case '\t': pb_puts(pb, "\\t"); break;
            case '\b': pb_puts(pb, "\\b"); break;
            case '\f': pb_puts(pb, "\\f"); break;
            default:
                if (c < 0x20) { char t[8]; snprintf(t, sizeof(t), "\\u%04x", c); pb_puts(pb, t); }
                else { pb_ensure(pb, 1); pb->buf[pb->len++] = (char)c; pb->buf[pb->len] = 0; }
        }
    }
    pb_puts(pb, "\"");
}
static void print_value(PrintBuf *pb, const cJSON *item);

static void print_object(PrintBuf *pb, const cJSON *item) {
    pb_puts(pb, "{");
    pb->depth++;
    cJSON *c = item->child;
    int first = 1;
    while (c) {
        if (!first) pb_puts(pb, ",");
        first = 0;
        if (pb->pretty) { pb_puts(pb, "\n"); pb_indent(pb); }
        print_escaped(pb, c->string ? c->string : "");
        pb_puts(pb, pb->pretty ? ": " : ":");
        print_value(pb, c);
        c = c->next;
    }
    pb->depth--;
    if (pb->pretty && item->child) { pb_puts(pb, "\n"); pb_indent(pb); }
    pb_puts(pb, "}");
}
static void print_array(PrintBuf *pb, const cJSON *item) {
    pb_puts(pb, "[");
    pb->depth++;
    cJSON *c = item->child;
    int first = 1;
    while (c) {
        if (!first) pb_puts(pb, ",");
        first = 0;
        if (pb->pretty) { pb_puts(pb, "\n"); pb_indent(pb); }
        print_value(pb, c);
        c = c->next;
    }
    pb->depth--;
    if (pb->pretty && item->child) { pb_puts(pb, "\n"); pb_indent(pb); }
    pb_puts(pb, "]");
}
static void print_value(PrintBuf *pb, const cJSON *item) {
    if (!item) { pb_puts(pb, "null"); return; }
    switch (item->type) {
        case cJSON_NULL: pb_puts(pb, "null"); break;
        case cJSON_False: pb_puts(pb, "false"); break;
        case cJSON_True: pb_puts(pb, "true"); break;
        case cJSON_Number: {
            char t[64];
            if (item->valuedouble == (double)item->valueint && fabs(item->valuedouble) < 1e15)
                snprintf(t, sizeof(t), "%d", item->valueint);
            else snprintf(t, sizeof(t), "%.10g", item->valuedouble);
            pb_puts(pb, t); break;
        }
        case cJSON_String: print_escaped(pb, item->valuestring ? item->valuestring : ""); break;
        case cJSON_Array: print_array(pb, item); break;
        case cJSON_Object: print_object(pb, item); break;
        default: pb_puts(pb, "null"); break;
    }
}
static char *print_item(const cJSON *item, int pretty) {
    if (!item) return NULL;
    PrintBuf pb;
    pb.cap = 256; pb.buf = (char *)cJSON_malloc(pb.cap); pb.len = 0; pb.pretty = pretty; pb.depth = 0;
    if (!pb.buf) return NULL;
    pb.buf[0] = 0;
    print_value(&pb, item);
    return pb.buf;
}
char *cJSON_Print(const cJSON *item) { return print_item(item, 1); }
char *cJSON_PrintUnformatted(const cJSON *item) { return print_item(item, 0); }
