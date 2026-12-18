/* db.c —— 通用 CRUD：基于 EntityDef 元数据做 JSON <-> 记录映射，含基础权限过滤 */
#include "common.h"

static void *field_ptr(unsigned char *rec, const FieldDef *f) { return rec + f->offset; }

/* 记录 -> JSON。account 的 password 字段不外泄 */
static cJSON *rec_to_json(EntityType t, const unsigned char *rec) {
    EntityDef *e = &g_entities[t];
    cJSON *obj = cJSON_CreateObject();
    for (int i = 0; i < e->nfields; i++) {
        FieldDef *f = &e->fields[i];
        if (t == ENT_ACCOUNT && strcmp(f->name, "password") == 0) continue;
        void *p = field_ptr((unsigned char *)rec, f);
        switch (f->type) {
            case FT_INT:   cJSON_AddNumberToObject(obj, f->name, *(int *)p); break;
            case FT_FLOAT: cJSON_AddNumberToObject(obj, f->name, *(float *)p); break;
            case FT_STR:   cJSON_AddStringToObject(obj, f->name, (char *)p); break;
        }
    }
    return obj;
}

/* JSON -> 记录。只写入 JSON 中出现的字段 */
static void json_to_rec(EntityType t, const cJSON *json, unsigned char *rec) {
    EntityDef *e = &g_entities[t];
    for (int i = 0; i < e->nfields; i++) {
        FieldDef *f = &e->fields[i];
        cJSON *v = cJSON_GetObjectItem(json, f->name);
        if (!v) continue;
        void *p = field_ptr(rec, f);
        switch (f->type) {
            case FT_INT:   if (cJSON_IsNumber(v)) *(int *)p = (int)cJSON_GetNumberValue(v); break;
            case FT_FLOAT: if (cJSON_IsNumber(v)) *(float *)p = (float)cJSON_GetNumberValue(v); break;
            case FT_STR: {
                char *s = cJSON_GetStringValue(v);
                if (s) { snprintf((char *)p, f->size, "%s", s); }
                break;
            }
        }
    }
}

/* 取出记录里某个字符串字段的值（用于权限/过滤） */
static const char *rec_str(EntityType t, const unsigned char *rec, const char *field) {
    EntityDef *e = &g_entities[t];
    for (int i = 0; i < e->nfields; i++) {
        if (strcmp(e->fields[i].name, field) == 0 && e->fields[i].type == FT_STR)
            return (const char *)field_ptr((unsigned char *)rec, &e->fields[i]);
    }
    return "";
}

/* 实体可见性：权限统一由 HTTP 路由层按角色拦截，此处不再二次过滤 */
static int entity_visible(EntityType t, int role) {
    (void)t; (void)role;
    return 1;
}

/* 课程 cno 是否由教师 tno 授课 */
static int course_taught_by(const char *cno, const char *tno) {
    if (!tno || !tno[0]) return 1;   /* 无教师身份则不过滤 */
    Store *cs = &g_store[ENT_COURSE];
    for (int i = 0; i < cs->count; i++) {
        Course *c = (Course *)store_at(cs, i);
        if (strcmp(c->cno, cno) == 0) return strcmp(c->teacher, tno) == 0;
    }
    return 0;   /* 找不到课程则不属于该教师 */
}

/* 单条记录是否通过过滤（权限 + 查询条件） */
static int rec_pass(EntityType t, const unsigned char *rec, int role, int ref_id,
                    const char *filter_field, const char *filter_val, const char *ref_str) {
    /* 学生行级过滤：只看 sno 与本人学号一致的记录；无 sno 字段的实体不过滤 */
    if (role == ROLE_STUDENT && ref_id > 0) {
        const char *sno = rec_str(t, rec, "sno");
        if (sno && sno[0]) {
            char mysno[32] = {0};
            snprintf(mysno, sizeof(mysno), "%d", ref_id);
            if (strcmp(sno, mysno) != 0) return 0;
        }
    }
    /* 教师过滤：成绩/考勤通过课程查授课教师；作业直接比发布教师 */
    if (role == ROLE_TEACHER && ref_str && ref_str[0]) {
        if (t == ENT_GRADE || t == ENT_ATTENDANCE) {
            const char *cno = rec_str(t, rec, "cno");
            if (cno && cno[0] && !course_taught_by(cno, ref_str)) return 0;
        } else if (t == ENT_ASSIGNMENT || t == ENT_COURSE) {
            const char *teacher = rec_str(t, rec, "teacher");
            if (teacher && teacher[0] && strcmp(teacher, ref_str) != 0) return 0;
        }
    }
    if (filter_field && filter_val) {
        const char *v = rec_str(t, rec, filter_field);
        if (!v || strcmp(v, filter_val) != 0) return 0;
    }
    return 1;
}

/* 收集过滤条件与排序参数 */
static void parse_filter(cJSON *query, const char **ff, const char **fv,
                         const char **sort_field, int *desc) {
    *ff = NULL; *fv = NULL; *sort_field = NULL; *desc = 0;
    if (query && cJSON_IsObject(query)) {
        cJSON *f = cJSON_GetObjectItem(query, "field");
        cJSON *v = cJSON_GetObjectItem(query, "value");
        cJSON *sf = cJSON_GetObjectItem(query, "sort_field");
        cJSON *so = cJSON_GetObjectItem(query, "sort_order");
        if (f) *ff = cJSON_GetStringValue(f);
        if (v && cJSON_IsString(v)) *fv = cJSON_GetStringValue(v);
        if (sf && cJSON_IsString(sf)) *sort_field = cJSON_GetStringValue(sf);
        if (so && cJSON_IsString(so) && strcmp(cJSON_GetStringValue(so), "desc") == 0) *desc = 1;
    }
}

/* 查找字段定义（用于排序比较） */
static const FieldDef *find_field(EntityType t, const char *name) {
    EntityDef *e = &g_entities[t];
    for (int i = 0; i < e->nfields; i++)
        if (strcmp(e->fields[i].name, name) == 0) return &e->fields[i];
    return NULL;
}

/* 比较两条记录某字段（返回 -1/0/1） */
static int cmp_rec(EntityType t, const unsigned char *a, const unsigned char *b, const FieldDef *f) {
    void *pa = field_ptr((unsigned char *)a, f), *pb = field_ptr((unsigned char *)b, f);
    switch (f->type) {
        case FT_INT: {
            int va = *(int *)pa, vb = *(int *)pb;
            return va < vb ? -1 : (va > vb ? 1 : 0);
        }
        case FT_FLOAT: {
            float va = *(float *)pa, vb = *(float *)pb;
            return va < vb ? -1 : (va > vb ? 1 : 0);
        }
        case FT_STR:
            return strcmp((char *)pa, (char *)pb);
    }
    return 0;
}

cJSON *db_list(EntityType t, cJSON *query, int role, int ref_id) {
    return db_list_page(t, query, role, ref_id, 1, 0, NULL);
}

/* qsort 比较上下文（qsort 无 ctx 参数，用全局变量传递） */
typedef struct { EntityType t; const FieldDef *f; int desc; } SortCtx;
static SortCtx g_sort_ctx;
static int qsort_cmp(const void *x, const void *y) {
    const unsigned char *a = *(const unsigned char * const *)x;
    const unsigned char *b = *(const unsigned char * const *)y;
    int r = cmp_rec(g_sort_ctx.t, a, b, g_sort_ctx.f);
    return g_sort_ctx.desc ? -r : r;
}

cJSON *db_list_page(EntityType t, cJSON *query, int role, int ref_id, int page, int page_size,
                    const char *ref_str) {
    Store *s = &g_store[t];
    const char *ff, *fv, *sort_field; int desc;
    parse_filter(query, &ff, &fv, &sort_field, &desc);
    const FieldDef *sf = sort_field ? find_field(t, sort_field) : NULL;

    /* 收集过滤后的记录指针 */
    unsigned char **recs = (unsigned char **)malloc((s->count > 0 ? s->count : 1) * sizeof(void *));
    int n = 0;
    if (recs) {
        for (int i = 0; i < s->count; i++) {
            unsigned char *rec = (unsigned char *)store_at(s, i);
            if (rec_pass(t, rec, role, ref_id, ff, fv, ref_str)) recs[n++] = rec;
        }
        /* 全局排序 */
        if (sf && n > 1) {
            g_sort_ctx.t = t; g_sort_ctx.f = sf; g_sort_ctx.desc = desc;
            qsort(recs, n, sizeof(void *), qsort_cmp);
        }
    }

    /* 不分页：返回纯数组（兼容旧调用） */
    if (page_size <= 0) {
        cJSON *arr = cJSON_CreateArray();
        for (int i = 0; i < n; i++) cJSON_AddItemToArray(arr, rec_to_json(t, recs[i]));
        free(recs);
        return arr;
    }
    /* 分页 */
    cJSON *res = cJSON_CreateObject();
    cJSON *arr = cJSON_CreateArray();
    int p = page > 0 ? page : 1;
    int start = (p - 1) * page_size;
    for (int i = start; i < n && cJSON_GetArraySize(arr) < page_size; i++)
        cJSON_AddItemToArray(arr, rec_to_json(t, recs[i]));
    cJSON_AddItemToObject(res, "rows", arr);
    cJSON_AddNumberToObject(res, "total", n);
    cJSON_AddNumberToObject(res, "page", p);
    cJSON_AddNumberToObject(res, "page_size", page_size);
    cJSON_AddNumberToObject(res, "pages", (n + page_size - 1) / page_size);
    free(recs);
    return res;
}

cJSON *db_get(EntityType t, int id) {
    Store *s = &g_store[t];
    unsigned char *rec = (unsigned char *)store_get(s, id);
    if (!rec) return NULL;
    return rec_to_json(t, rec);
}

/* 单条记录对当前身份是否可见（行级权限：学生本人 / 教师所授课程） */
int db_visible(EntityType t, int id, int role, int ref_id, const char *ref_str) {
    unsigned char *rec = (unsigned char *)store_get(&g_store[t], id);
    if (!rec) return 0;
    return rec_pass(t, rec, role, ref_id, NULL, NULL, ref_str);
}

cJSON *db_add(EntityType t, cJSON *json) {
    Store *s = &g_store[t];
    unsigned char *rec = (unsigned char *)store_add(s);
    if (!rec) return NULL;
    json_to_rec(t, json, rec);
    /* id 由 store_add 分配，禁止 JSON 覆盖 */
    *(int *)rec = s->header.next_id - 1;
    store_save(s);
    return rec_to_json(t, rec);
}

cJSON *db_update(EntityType t, int id, cJSON *json) {
    Store *s = &g_store[t];
    unsigned char *rec = (unsigned char *)store_get(s, id);
    if (!rec) return NULL;
    /* 保护 id 字段不被改 */
    cJSON *idv = cJSON_GetObjectItem(json, "id");
    if (idv) cJSON_Delete(cJSON_DetachItemFromObject(json, "id"));
    json_to_rec(t, json, rec);
    *(int *)rec = id;
    store_save(s);
    return rec_to_json(t, rec);
}

int db_delete(EntityType t, int id) {
    Store *s = &g_store[t];
    int rc = store_remove(s, id);
    if (rc == 0) store_save(s);
    return rc;
}

/* 批量删除：先校验所有 id 存在，再统一删除并回写一次（原子性） */
int db_batch_delete(EntityType t, cJSON *ids, int *deleted) {
    Store *s = &g_store[t];
    int n = cJSON_GetArraySize(ids);
    if (n <= 0) return -1;
    /* 校验全部存在 */
    for (int i = 0; i < n; i++) {
        cJSON *v = cJSON_GetArrayItem(ids, i);
        int id = (int)cJSON_GetNumberValue(v);
        if (!cJSON_IsNumber(v) || !store_get(s, id)) return -2;
    }
    /* 统一删除 */
    int cnt = 0;
    for (int i = 0; i < n; i++) {
        int id = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(ids, i));
        if (store_remove(s, id) == 0) cnt++;
    }
    if (cnt > 0) store_save(s);
    *deleted = cnt;
    return 0;
}
