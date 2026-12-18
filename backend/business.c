/* business.c —— 选课校验、成绩/GPA、审批、统计、作业提交等业务规则 */
#include "common.h"

static int find_student(const char *sno) {
    Store *s = &g_store[ENT_STUDENT];
    for (int i = 0; i < s->count; i++) {
        Student *st = (Student *)store_at(s, i);
        if (strcmp(st->sno, sno) == 0) return st->id;
    }
    return 0;
}

static float point_of(float score) {
    if (score >= 90) return 4.0f;
    if (score >= 85) return 3.7f;
    if (score >= 82) return 3.3f;
    if (score >= 78) return 3.0f;
    if (score >= 75) return 2.7f;
    if (score >= 72) return 2.3f;
    if (score >= 68) return 2.0f;
    if (score >= 64) return 1.5f;
    if (score >= 60) return 1.0f;
    return 0.0f;
}

cJSON *biz_enroll(cJSON *body, int role, int ref_id, const char *user) {
    (void)ref_id;
    char sno[32] = {0}, cno[32] = {0}, term[16] = {0};
    cJSON *sv = cJSON_GetObjectItem(body, "sno");
    cJSON *cv = cJSON_GetObjectItem(body, "cno");
    cJSON *tv = cJSON_GetObjectItem(body, "term");
    if (sv && cJSON_IsString(sv)) snprintf(sno, sizeof(sno), "%s", cJSON_GetStringValue(sv));
    if (cv && cJSON_IsString(cv)) snprintf(cno, sizeof(cno), "%s", cJSON_GetStringValue(cv));
    if (tv && cJSON_IsString(tv)) snprintf(term, sizeof(term), "%s", cJSON_GetStringValue(tv));

    cJSON *r = cJSON_CreateObject();
    if (!sno[0] || !cno[0]) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "缺少 sno 或 cno");
        return r;
    }
    /* 学期缺省统一为 2026-1：先归一化，保证重复校验与落库一致 */
    if (!term[0]) snprintf(term, sizeof(term), "2026-1");
    /* 课程是否存在 */
    Store *cs = &g_store[ENT_COURSE];
    Course *course = NULL;
    for (int i = 0; i < cs->count; i++) {
        Course *c = (Course *)store_at(cs, i);
        if (strcmp(c->cno, cno) == 0) { course = c; break; }
    }
    if (!course) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "课程不存在");
        return r;
    }
    /* 重复选课校验 */
    Store *es = &g_store[ENT_ENROLLMENT];
    for (int i = 0; i < es->count; i++) {
        Enrollment *e = (Enrollment *)store_at(es, i);
        if (strcmp(e->sno, sno) == 0 && strcmp(e->cno, cno) == 0 && strcmp(e->term, term) == 0) {
            cJSON_AddBoolToObject(r, "ok", 0);
            cJSON_AddStringToObject(r, "msg", "已选该课程，请勿重复选课");
            return r;
        }
    }
    /* 学分上限校验（当前学期已选学分 + 本次 <= 30） */
    int total = course->credit;
    for (int i = 0; i < es->count; i++) {
        Enrollment *e = (Enrollment *)store_at(es, i);
        if (strcmp(e->sno, sno) == 0 && strcmp(e->term, term) == 0) {
            for (int j = 0; j < cs->count; j++) {
                Course *c = (Course *)store_at(cs, j);
                if (strcmp(c->cno, e->cno) == 0) total += c->credit;
            }
        }
    }
    if (total > 30) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "超过学期学分上限（30）");
        return r;
    }

    Enrollment *en = (Enrollment *)store_add(es);
    en->id = es->header.next_id - 1;
    snprintf(en->sno, sizeof(en->sno), "%s", sno);
    snprintf(en->cno, sizeof(en->cno), "%s", cno);
    snprintf(en->term, sizeof(en->term), "%s", term);
    now_str(en->selected_at, sizeof(en->selected_at));
    store_save(es);
    log_write(user ? user : "-", LOG_CREATE, "enrollment", 1);

    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddStringToObject(r, "msg", "选课成功");
    cJSON_AddNumberToObject(r, "id", en->id);
    return r;
}

cJSON *biz_grade(cJSON *body, int role, int ref_id, const char *user) {
    (void)role; (void)ref_id;
    char sno[32] = {0}, cno[32] = {0}, term[16] = {0};
    float daily = 0, final_score = 0;
    cJSON *sv = cJSON_GetObjectItem(body, "sno");
    cJSON *cv = cJSON_GetObjectItem(body, "cno");
    cJSON *tv = cJSON_GetObjectItem(body, "term");
    cJSON *dv = cJSON_GetObjectItem(body, "daily");
    cJSON *fv = cJSON_GetObjectItem(body, "final_score");
    if (sv && cJSON_IsString(sv)) snprintf(sno, sizeof(sno), "%s", cJSON_GetStringValue(sv));
    if (cv && cJSON_IsString(cv)) snprintf(cno, sizeof(cno), "%s", cJSON_GetStringValue(cv));
    if (tv && cJSON_IsString(tv)) snprintf(term, sizeof(term), "%s", cJSON_GetStringValue(tv));
    if (dv && cJSON_IsNumber(dv)) daily = (float)cJSON_GetNumberValue(dv);
    if (fv && cJSON_IsNumber(fv)) final_score = (float)cJSON_GetNumberValue(fv);

    cJSON *r = cJSON_CreateObject();
    if (!sno[0] || !cno[0]) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "缺少 sno 或 cno");
        return r;
    }
    float total = daily * 0.4f + final_score * 0.6f;
    float point = point_of(total);

    Store *gs = &g_store[ENT_GRADE];
    Grade *g = NULL;
    for (int i = 0; i < gs->count; i++) {
        Grade *x = (Grade *)store_at(gs, i);
        if (strcmp(x->sno, sno) == 0 && strcmp(x->cno, cno) == 0 && strcmp(x->term, term) == 0) { g = x; break; }
    }
    if (!g) {
        g = (Grade *)store_add(gs);
        g->id = gs->header.next_id - 1;
        snprintf(g->sno, sizeof(g->sno), "%s", sno);
        snprintf(g->cno, sizeof(g->cno), "%s", cno);
        snprintf(g->term, sizeof(g->term), "%s", term[0] ? term : "2026-1");
    }
    g->daily = daily; g->final_score = final_score; g->total = total; g->point = point;
    store_save(gs);
    log_write(user ? user : "-", LOG_CREATE, "grade", 1);

    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddNumberToObject(r, "total", total);
    cJSON_AddNumberToObject(r, "point", point);
    return r;
}

cJSON *biz_gpa(const char *sno) {
    cJSON *r = cJSON_CreateObject();
    Store *gs = &g_store[ENT_GRADE];
    Store *cs = &g_store[ENT_COURSE];
    double sum = 0, credits = 0;
    int count = 0;
    for (int i = 0; i < gs->count; i++) {
        Grade *g = (Grade *)store_at(gs, i);
        if (sno && sno[0] && strcmp(g->sno, sno) != 0) continue;
        int credit = 0;
        for (int j = 0; j < cs->count; j++) {
            Course *c = (Course *)store_at(cs, j);
            if (strcmp(c->cno, g->cno) == 0) { credit = c->credit; break; }
        }
        sum += g->point * credit;
        credits += credit;
        count++;
    }
    double gpa = credits > 0 ? sum / credits : 0;
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddStringToObject(r, "sno", sno ? sno : "");
    cJSON_AddNumberToObject(r, "gpa", gpa);
    cJSON_AddNumberToObject(r, "credits", credits);
    cJSON_AddNumberToObject(r, "courses", count);
    return r;
}

cJSON *biz_approve(int id, int action, const char *opinion, const char *user) {
    cJSON *r = cJSON_CreateObject();
    Store *as = &g_store[ENT_APPLICATION];
    Application *a = (Application *)store_get(as, id);
    if (!a) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "申请不存在");
        return r;
    }
    a->status = action;
    snprintf(a->approver, sizeof(a->approver), "%s", user ? user : "-");
    snprintf(a->opinion, sizeof(a->opinion), "%s", opinion ? opinion : "");
    store_save(as);
    log_write(user ? user : "-", LOG_APPROVE, "application", 1);
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddNumberToObject(r, "status", a->status);
    return r;
}

cJSON *biz_submit(cJSON *body, int role, int ref_id, const char *user) {
    (void)role; (void)ref_id;
    int aid = 0; char sno[32] = {0}, content[1024] = {0};
    cJSON *av = cJSON_GetObjectItem(body, "assignment_id");
    cJSON *sv = cJSON_GetObjectItem(body, "sno");
    cJSON *cv = cJSON_GetObjectItem(body, "content");
    if (av && cJSON_IsNumber(av)) aid = (int)cJSON_GetNumberValue(av);
    if (sv && cJSON_IsString(sv)) snprintf(sno, sizeof(sno), "%s", cJSON_GetStringValue(sv));
    if (cv && cJSON_IsString(cv)) snprintf(content, sizeof(content), "%s", cJSON_GetStringValue(cv));
    cJSON *r = cJSON_CreateObject();
    if (!aid || !sno[0]) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "缺少 assignment_id 或 sno");
        return r;
    }
    Store *bs = &g_store[ENT_SUBMISSION];
    Submission *b = (Submission *)store_add(bs);
    b->id = bs->header.next_id - 1;
    b->assignment_id = aid;
    snprintf(b->sno, sizeof(b->sno), "%s", sno);
    snprintf(b->content, sizeof(b->content), "%s", content);
    now_str(b->submitted_at, sizeof(b->submitted_at));
    b->score = -1;
    store_save(bs);
    log_write(user ? user : "-", LOG_CREATE, "submission", 1);
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddNumberToObject(r, "id", b->id);
    return r;
}

cJSON *biz_grade_hw(int id, cJSON *body, const char *user) {
    cJSON *r = cJSON_CreateObject();
    Store *bs = &g_store[ENT_SUBMISSION];
    Submission *b = (Submission *)store_get(bs, id);
    if (!b) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "提交不存在");
        return r;
    }
    cJSON *sc = cJSON_GetObjectItem(body, "score");
    cJSON *cm = cJSON_GetObjectItem(body, "comment");
    if (sc && cJSON_IsNumber(sc)) b->score = (float)cJSON_GetNumberValue(sc);
    if (cm && cJSON_IsString(cm)) snprintf(b->comment, sizeof(b->comment), "%s", cJSON_GetStringValue(cm));
    store_save(bs);
    log_write(user ? user : "-", LOG_UPDATE, "submission_grade", 1);
    cJSON_AddBoolToObject(r, "ok", 1);
    return r;
}

cJSON *biz_stats(void) {
    cJSON *r = cJSON_CreateObject();
    cJSON_AddNumberToObject(r, "students",  g_store[ENT_STUDENT].count);
    cJSON_AddNumberToObject(r, "teachers",  g_store[ENT_TEACHER].count);
    cJSON_AddNumberToObject(r, "courses",   g_store[ENT_COURSE].count);
    cJSON_AddNumberToObject(r, "classes",   g_store[ENT_CLASS].count);
    cJSON_AddNumberToObject(r, "enrollments", g_store[ENT_ENROLLMENT].count);
    cJSON_AddNumberToObject(r, "grades",    g_store[ENT_GRADE].count);
    cJSON_AddNumberToObject(r, "assignments", g_store[ENT_ASSIGNMENT].count);
    cJSON_AddNumberToObject(r, "applications", g_store[ENT_APPLICATION].count);
    cJSON_AddNumberToObject(r, "pending_apps", 0);
    Store *as = &g_store[ENT_APPLICATION];
    int pending = 0;
    for (int i = 0; i < as->count; i++) {
        Application *a = (Application *)store_at(as, i);
        if (a->status == APP_PENDING) pending++;
    }
    cJSON_ReplaceItemInObject(r, "pending_apps", cJSON_CreateNumber(pending));
    return r;
}

/* 聚合分析：成绩分布、绩点分布、课程均分、考勤率、性别比例 */
cJSON *biz_analytics(void) {
    cJSON *r = cJSON_CreateObject();
    /* 成绩分布：6 个分数段 */
    int bands[6] = {0}; /* <60,60-69,70-79,80-89,90-100,总数 */
    double sum = 0; int gcount = 0;
    Store *gs = &g_store[ENT_GRADE];
    for (int i = 0; i < gs->count; i++) {
        Grade *g = (Grade *)store_at(gs, i);
        float t = g->total;
        if (t < 60) bands[0]++; else if (t < 70) bands[1]++; else if (t < 80) bands[2]++;
        else if (t < 90) bands[3]++; else bands[4]++;
        sum += t; gcount++;
    }
    bands[5] = gcount;
    cJSON *gb = cJSON_CreateArray();
    const char *labels[] = {"<60","60-69","70-79","80-89","90-100"};
    for (int i = 0; i < 5; i++) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "label", labels[i]);
        cJSON_AddNumberToObject(o, "count", bands[i]);
        cJSON_AddItemToArray(gb, o);
    }
    cJSON_AddItemToObject(r, "grade_bands", gb);
    cJSON_AddNumberToObject(r, "grade_avg", gcount ? sum / gcount : 0);

    /* 绩点分布 */
    int pb[5] = {0}; /* 0,1-2,2-3,3-3.7,>=4 */
    for (int i = 0; i < gs->count; i++) {
        Grade *g = (Grade *)store_at(gs, i);
        float p = g->point;
        if (p <= 0) pb[0]++; else if (p < 2) pb[1]++; else if (p < 3) pb[2]++;
        else if (p < 4) pb[3]++; else pb[4]++;
    }
    cJSON *pa = cJSON_CreateArray();
    const char *plabels[] = {"0","0-2","2-3","3-4","4.0"};
    for (int i = 0; i < 5; i++) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "label", plabels[i]);
        cJSON_AddNumberToObject(o, "count", pb[i]);
        cJSON_AddItemToArray(pa, o);
    }
    cJSON_AddItemToObject(r, "point_bands", pa);

    /* 考勤率 */
    Store *ats = &g_store[ENT_ATTENDANCE];
    int present = 0;
    for (int i = 0; i < ats->count; i++) {
        Attendance *a = (Attendance *)store_at(ats, i);
        if (a->status == ATT_PRESENT) present++;
    }
    cJSON_AddNumberToObject(r, "attendance_rate", ats->count ? (double)present / ats->count * 100 : 0);

    /* 性别比例 */
    Store *sts = &g_store[ENT_STUDENT];
    int male = 0, female = 0;
    for (int i = 0; i < sts->count; i++) {
        Student *s = (Student *)store_at(sts, i);
        if (strcmp(s->gender, "男") == 0) male++;
        else if (strcmp(s->gender, "女") == 0) female++;
    }
    cJSON_AddNumberToObject(r, "male", male);
    cJSON_AddNumberToObject(r, "female", female);
    return r;
}
