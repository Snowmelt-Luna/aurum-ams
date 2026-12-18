/* account.c —— 登录认证、会话管理、权限校验、密码修改 */
#include "common.h"

static Account *find_account_by_user(const char *user) {
    Store *s = &g_store[ENT_ACCOUNT];
    for (int i = 0; i < s->count; i++) {
        Account *a = (Account *)store_at(s, i);
        if (strcmp(a->username, user) == 0) return a;
    }
    return NULL;
}

static Session *find_session(const char *sid) {
    Store *s = &g_store[ENT_SESSION];
    for (int i = 0; i < s->count; i++) {
        Session *ss = (Session *)store_at(s, i);
        if (strcmp(ss->sid, sid) == 0) return ss;
    }
    return NULL;
}

cJSON *auth_login(cJSON *body) {
    char user[64] = {0}, pass[128] = {0};
    cJSON *u = cJSON_GetObjectItem(body, "username");
    cJSON *p = cJSON_GetObjectItem(body, "password");
    if (u && cJSON_IsString(u)) snprintf(user, sizeof(user), "%s", cJSON_GetStringValue(u));
    if (p && cJSON_IsString(p)) snprintf(pass, sizeof(pass), "%s", cJSON_GetStringValue(p));
    if (!user[0] || !pass[0]) {
        cJSON *r = cJSON_CreateObject();
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "用户名或密码为空");
        return r;
    }

    Account *a = find_account_by_user(user);
    if (!a || a->status != ACC_ACTIVE || strcmp(a->password, pass) != 0) {
        log_write(user, LOG_LOGIN, "login", 0);
        cJSON *r = cJSON_CreateObject();
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "账号或密码错误");
        return r;
    }

    Store *ss = &g_store[ENT_SESSION];
    Session *sess = (Session *)store_add(ss);
    if (!sess) { return cJSON_CreateObject(); }
    sess->id = ss->header.next_id - 1;
    gen_sid(sess->sid, sizeof(sess->sid));
    snprintf(sess->username, sizeof(sess->username), "%s", a->username);
    sess->role = a->role;
    now_str(sess->created_at, sizeof(sess->created_at));
    {
        time_t t = time(NULL) + SESSION_TTL;
        struct tm m;
#ifdef _WIN32
        struct tm *ptm = localtime(&t);
        if (ptm) m = *ptm; else memset(&m, 0, sizeof(m));
#else
        localtime_r(&t, &m);
#endif
        snprintf(sess->expires_at, sizeof(sess->expires_at), "%04d-%02d-%02d %02d:%02d:%02d",
                 m.tm_year + 1900, m.tm_mon + 1, m.tm_mday, m.tm_hour, m.tm_min, m.tm_sec);
    }
    store_save(ss);
    log_write(user, LOG_LOGIN, "login", 1);

    cJSON *r = cJSON_CreateObject();
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddStringToObject(r, "sid", sess->sid);
    cJSON_AddNumberToObject(r, "role", a->role);
    cJSON_AddStringToObject(r, "username", a->username);
    cJSON_AddStringToObject(r, "ref_id", a->ref_id);
    return r;
}

cJSON *auth_change_password(const char *user, cJSON *body) {
    cJSON *r = cJSON_CreateObject();
    char old[128] = {0}, neu[128] = {0};
    cJSON *o = cJSON_GetObjectItem(body, "old_password");
    cJSON *n = cJSON_GetObjectItem(body, "new_password");
    if (o && cJSON_IsString(o)) snprintf(old, sizeof(old), "%s", cJSON_GetStringValue(o));
    if (n && cJSON_IsString(n)) snprintf(neu, sizeof(neu), "%s", cJSON_GetStringValue(n));
    if (!old[0] || !neu[0]) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "旧密码或新密码为空");
        return r;
    }
    Account *a = find_account_by_user(user);
    if (!a || strcmp(a->password, old) != 0) {
        log_write(user, LOG_UPDATE, "change_password", 0);
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "旧密码不正确");
        return r;
    }
    if (strlen(neu) < 6) {
        cJSON_AddBoolToObject(r, "ok", 0);
        cJSON_AddStringToObject(r, "msg", "新密码至少 6 位");
        return r;
    }
    snprintf(a->password, sizeof(a->password), "%s", neu);
    store_save(&g_store[ENT_ACCOUNT]);
    log_write(user, LOG_UPDATE, "change_password", 1);
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddStringToObject(r, "msg", "密码修改成功");
    return r;
}

cJSON *auth_logout(cJSON *body) {
    char sid[128] = {0};
    cJSON *sv = cJSON_GetObjectItem(body, "sid");
    if (sv && cJSON_IsString(sv)) snprintf(sid, sizeof(sid), "%s", cJSON_GetStringValue(sv));
    Session *ss = find_session(sid);
    if (ss) {
        log_write(ss->username, LOG_LOGOUT, "logout", 1);
        store_remove(&g_store[ENT_SESSION], ss->id);
        store_save(&g_store[ENT_SESSION]);
    }
    cJSON *r = cJSON_CreateObject();
    cJSON_AddBoolToObject(r, "ok", 1);
    return r;
}

int auth_check(const char *sid, int *role, int *ref_id, char *user, size_t ulen,
               char *ref_str, size_t rlen) {
    if (!sid || !sid[0]) return 0;
    Session *s = find_session(sid);
    if (!s) return 0;
    /* 真实过期校验：解析 expires_at 并与当前时间比较 */
    if (s->expires_at[0]) {
        int ey=0, emo=0, ed=0, eh=0, emin=0, es=0;
        if (sscanf(s->expires_at, "%d-%d-%d %d:%d:%d", &ey,&emo,&ed,&eh,&emin,&es) == 6) {
            struct tm exp = {0};
            exp.tm_year = ey - 1900; exp.tm_mon = emo - 1; exp.tm_mday = ed;
            exp.tm_hour = eh; exp.tm_min = emin; exp.tm_sec = es;
            time_t expire_t = mktime(&exp);
            if (expire_t > 0 && difftime(time(NULL), expire_t) > 0) {
                /* 已过期：从会话表移除并保存 */
                store_remove(&g_store[ENT_SESSION], s->id);
                store_save(&g_store[ENT_SESSION]);
                return 0;
            }
        }
    }
    if (role) *role = s->role;
    if (user) snprintf(user, ulen, "%s", s->username);
    if (ref_id) *ref_id = 0;
    if (ref_str) ref_str[0] = '\0';
    /* 由账户取 ref_id（数字）与 ref_str（原始字符串：学号/工号） */
    Account *a = find_account_by_user(s->username);
    if (a) {
        if (ref_id) *ref_id = atoi(a->ref_id);
        if (ref_str) snprintf(ref_str, rlen, "%s", a->ref_id);
    }
    return 1;
}

cJSON *auth_me(const char *sid) {
    cJSON *r = cJSON_CreateObject();
    int role = -1, ref = 0; char user[64] = {0}, refstr[64] = {0};
    if (!auth_check(sid, &role, &ref, user, sizeof(user), refstr, sizeof(refstr))) {
        cJSON_AddBoolToObject(r, "ok", 0);
        return r;
    }
    cJSON_AddBoolToObject(r, "ok", 1);
    cJSON_AddNumberToObject(r, "role", role);
    cJSON_AddStringToObject(r, "username", user);
    cJSON_AddNumberToObject(r, "ref_id", ref);
    cJSON_AddStringToObject(r, "ref_str", refstr);   /* 学号或工号 */
    /* 返回当前会话过期时间（字符串 + Unix 时间戳），供前端倒计时 */
    {
        Session *s = find_session(sid);
        if (s) {
            cJSON_AddStringToObject(r, "expires_at", s->expires_at);
            int ey=0,emo=0,ed=0,eh=0,emin=0,es=0;
            if (sscanf(s->expires_at, "%d-%d-%d %d:%d:%d", &ey,&emo,&ed,&eh,&emin,&es) == 6) {
                struct tm exp = {0};
                exp.tm_year = ey-1900; exp.tm_mon = emo-1; exp.tm_mday = ed;
                exp.tm_hour = eh; exp.tm_min = emin; exp.tm_sec = es;
                cJSON_AddNumberToObject(r, "expires_ts", (double)mktime(&exp));
            }
        }
    }
    return r;
}
