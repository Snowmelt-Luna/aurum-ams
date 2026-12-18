/* http_server.c —— 原生 Winsock2 HTTP 服务：请求解析、路由分发、JSON 响应、静态文件服务 */
#include "common.h"
#include <ctype.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define closesocket close
#endif

/* 前端静态资源目录：优先项目根 frontend/（从 backend/ 运行时为 ../frontend），兼容 frontend/ 与旧 web/ */
static const char *FRONTEND_DIRS[] = { "../frontend", "frontend", "web" };
#define FRONTEND_DIR_COUNT (int)(sizeof(FRONTEND_DIRS) / sizeof(FRONTEND_DIRS[0]))
#define MAX_REQ_SIZE (2 * 1024 * 1024)

/* 读取文件全部内容，返回 malloc 的缓冲区，size 输出长度 */
static char *read_file(const char *path, long *size) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, n, f);
    fclose(f);
    buf[r] = 0;
    *size = (long)r;
    return buf;
}

static const char *content_type(const char *path) {
    if (strstr(path, ".html")) return "text/html; charset=utf-8";
    if (strstr(path, ".js"))   return "application/javascript; charset=utf-8";
    if (strstr(path, ".css"))  return "text/css; charset=utf-8";
    if (strstr(path, ".json")) return "application/json; charset=utf-8";
    return "application/octet-stream";
}

static void send_response(SOCKET c, int code, const char *reason, const char *ctype, const char *body, long len) {
    char head[512];
    int hn = snprintf(head, sizeof(head),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type, Authorization, X-Session-Id\r\n"
        "Connection: close\r\n\r\n",
        code, reason, ctype, len);
    send(c, head, hn, 0);
    if (body && len > 0) send(c, body, (int)len, 0);
}

static void send_json(SOCKET c, int code, cJSON *obj) {
    char *s = cJSON_PrintUnformatted(obj);
    if (!s) { s = (char *)malloc(3); if (!s) return; s[0] = '{'; s[1] = '}'; s[2] = 0; }
    send_response(c, code, code == 200 ? "OK" : (code == 404 ? "Not Found" : "Error"),
                  "application/json; charset=utf-8", s, (long)strlen(s));
    free(s);
}

/* 统一错误 JSON 响应 */
static void send_err(SOCKET c, int code, const char *msg) {
    cJSON *e = cJSON_CreateObject();
    cJSON_AddBoolToObject(e, "ok", 0);
    cJSON_AddStringToObject(e, "msg", msg);
    send_json(c, code, e);
    cJSON_Delete(e);
}

/* 发送前端静态文件：依次尝试 ../frontend、frontend、web 目录 */
static void send_file(SOCKET c, const char *name) {
    char path[256];
    long n = 0;
    char *buf = NULL;
    for (int i = 0; i < FRONTEND_DIR_COUNT && !buf; i++) {
        snprintf(path, sizeof(path), "%s/%s", FRONTEND_DIRS[i], name);
        buf = read_file(path, &n);
    }
    if (!buf) { send_response(c, 404, "Not Found", "text/plain; charset=utf-8", "Not Found", 9); return; }
    send_response(c, 200, "OK", content_type(name), buf, n);
    free(buf);
}

/* 大小写不敏感前缀比较 */
static int ci_prefix(const char *s, const char *prefix) {
    while (*prefix) {
        if (tolower((unsigned char)*s) != tolower((unsigned char)*prefix)) return 0;
        s++; prefix++;
    }
    return 1;
}

/* 从请求头中提取 header 值（大小写不敏感，仅扫描请求头区域，不匹配正文） */
static void get_header(const char *req, const char *name, char *out, size_t n) {
    out[0] = 0;
    size_t nl = strlen(name);
    const char *p = req;
    while (*p && !(p[0] == '\r' && p[1] == '\n')) {
        const char *e = strstr(p, "\r\n");
        if (!e) break;
        if ((size_t)(e - p) >= nl && ci_prefix(p, name)) {
            const char *v = p + nl;
            while (v < e && (*v == ' ' || *v == '\t')) v++;
            size_t vlen = (size_t)(e - v);
            if (vlen >= n) vlen = n - 1;
            memcpy(out, v, vlen);
            out[vlen] = 0;
            return;
        }
        p = e + 2;
    }
}

/* URL percent 解码：把 %XX 还原为原始字节（UTF-8 中文关键） */
static int hex_val(char c){
    if(c>='0'&&c<='9') return c-'0';
    if(c>='a'&&c<='f') return c-'a'+10;
    if(c>='A'&&c<='F') return c-'A'+10;
    return -1;
}
static void url_decode(const char *src, char *dst, size_t dn){
    size_t i=0,j=0;
    while(src[i] && j+1<dn){
        if(src[i]=='%' && hex_val(src[i+1])>=0 && hex_val(src[i+2])>=0){
            dst[j++]=(char)((hex_val(src[i+1])<<4)|hex_val(src[i+2]));
            i+=3;
        } else if(src[i]=='+'){ dst[j++]=' '; i++; }
        else { dst[j++]=src[i++]; }
    }
    dst[j]=0;
}
static void get_query(const char *path, const char *name, char *out, size_t n) {
    out[0] = 0;
    const char *q = strchr(path, '?');
    if (!q) return;
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", q + 1);
    char *tok = strtok(buf, "&");
    while (tok) {
        char key[64] = {0}, val[512] = {0};
        char *eq = strchr(tok, '=');
        if (eq) {
            size_t kl = (size_t)(eq - tok);
            if (kl >= sizeof(key)) kl = sizeof(key) - 1;
            memcpy(key, tok, kl); key[kl] = 0;
            url_decode(eq + 1, val, sizeof(val));
            if (strcmp(key, name) == 0) { snprintf(out, n, "%s", val); return; }
        }
        tok = strtok(NULL, "&");
    }
}

/* 权限模型辅助 */
static int admin_only_entity(EntityType t) {
    return t == ENT_ACCOUNT || t == ENT_LOG || t == ENT_SESSION;
}

static int can_write_entity(EntityType t, int role) {
    if (role == ROLE_ADMIN) return 1;
    if (role == ROLE_TEACHER) return !(admin_only_entity(t) || t == ENT_TEACHER || t == ENT_CLASS);
    return 0;   /* 学生仅允许通过专用动作与提交申请写入 */
}

/* 生成实体 CSV（带 UTF-8 BOM，Excel 中文兼容），返回 malloc 缓冲区 */
static char *export_csv(EntityType t, int role, int ref_id, const char *ref_str) {
    EntityDef *e = &g_entities[t];
    size_t cap = 4096, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return NULL;
    /* UTF-8 BOM */
    buf[len++] = (char)0xEF; buf[len++] = (char)0xBB; buf[len++] = (char)0xBF;
    buf[len] = 0;
    #define CSV_ENSURE(extra) if (len + (extra) + 1 > cap) { \
        while (len + (extra) + 1 > cap) cap *= 2; \
        char *tmp = (char *)realloc(buf, cap); if (!tmp) { free(buf); return NULL; } buf = tmp; }
    {
        int first = 1;
        for (int i = 0; i < e->nfields; i++) {
            if (t == ENT_ACCOUNT && strcmp(e->fields[i].name, "password") == 0) continue;
            CSV_ENSURE(64);
            len += sprintf(buf + len, "%s%s", first ? "" : ",", e->fields[i].name);
            first = 0;
        }
    }
    CSV_ENSURE(2); buf[len++] = '\r'; buf[len++] = '\n'; buf[len] = 0;
    /* 数据行：复用 db_list 过滤逻辑——这里直接调 db_list_page 拿 JSON 再转 CSV */
    cJSON *list = db_list_page(t, NULL, role, ref_id, 1, 0, ref_str);
    int n = cJSON_GetArraySize(list);
    for (int r = 0; r < n; r++) {
        cJSON *row = cJSON_GetArrayItem(list, r);
        int first = 1;
        for (int i = 0; i < e->nfields; i++) {
            const char *key = e->fields[i].name;
            if (t == ENT_ACCOUNT && strcmp(key, "password") == 0) continue;
            cJSON *v = cJSON_GetObjectItem(row, key);
            char val[512] = {0};
            if (v && cJSON_IsString(v)) snprintf(val, sizeof(val), "%s", cJSON_GetStringValue(v));
            else if (v && cJSON_IsNumber(v)) snprintf(val, sizeof(val), "%.6g", cJSON_GetNumberValue(v));
            /* CSV 转义：双引号加倍，含逗号/引号/换行则加引号 */
            int need_quote = strchr(val, ',') != NULL || strchr(val, '"') != NULL || strchr(val, '\n') != NULL;
            CSV_ENSURE(strlen(val) * 2 + 4);
            if (!first) buf[len++] = ',';
            first = 0;
            if (need_quote) {
                buf[len++] = '"';
                for (char *p = val; *p; p++) { if (*p == '"') buf[len++] = '"'; buf[len++] = *p; }
                buf[len++] = '"';
            } else { len += sprintf(buf + len, "%s", val); }
        }
        CSV_ENSURE(2); buf[len++] = '\r'; buf[len++] = '\n'; buf[len] = 0;
    }
    cJSON_Delete(list);
    return buf;
    #undef CSV_ENSURE
}

/* 路由分发：返回 1 表示已处理 API */
static int route_api(SOCKET c, const char *method, const char *path, const char *body, const char *sid) {
    int role = -1, ref_id = 0; char user[64] = {0}, refstr[64] = {0};
    int authed = auth_check(sid, &role, &ref_id, user, sizeof(user), refstr, sizeof(refstr));

    /* 登录 / 登出 */
    if (strcmp(path, "/api/login") == 0 && strcmp(method, "POST") == 0) {
        cJSON *b = cJSON_Parse(body ? body : "{}");
        cJSON *r = auth_login(b ? b : cJSON_CreateObject());
        send_json(c, 200, r);
        cJSON_Delete(r);
        if (b) cJSON_Delete(b);
        return 1;
    }
    if (strcmp(path, "/api/logout") == 0 && strcmp(method, "POST") == 0) {
        cJSON *b = cJSON_Parse(body ? body : "{}");
        if (!b) b = cJSON_CreateObject();
        cJSONAddString(b, "sid", sid);
        cJSON *r = auth_logout(b);
        send_json(c, 200, r);
        cJSON_Delete(r); cJSON_Delete(b);
        return 1;
    }
    if (strcmp(path, "/api/me") == 0) { send_json(c, 200, auth_me(sid)); return 1; }

    if (strcmp(path, "/api/action/change-password") == 0 && strcmp(method, "POST") == 0) {
        if (!authed) { send_err(c, 401, "未登录"); return 1; }
        cJSON *b = cJSON_Parse(body && body[0] ? body : "{}");
        if (!b) b = cJSON_CreateObject();
        cJSON *r = auth_change_password(user, b);
        send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(b); return 1;
    }

    if (!authed) { send_err(c, 401, "未登录或会话已过期"); return 1; }

    /* 特殊业务动作 */
    if (strcmp(path, "/api/action/enroll") == 0 && strcmp(method, "POST") == 0) {
        cJSON *b = cJSON_Parse(body ? body : "{}");
        if (!b || !cJSON_IsObject(b)) { if (b) cJSON_Delete(b); b = cJSON_CreateObject(); }
        /* 学生只能为本人选课 */
        if (role == ROLE_STUDENT)
            cJSON_ReplaceItemInObject(b, "sno", cJSON_CreateString(refstr[0] ? refstr : ""));
        cJSON *r = biz_enroll(b, role, ref_id, user);
        send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(b); return 1;
    }
    if (strcmp(path, "/api/action/grade") == 0 && strcmp(method, "POST") == 0) {
        if (role != ROLE_TEACHER && role != ROLE_ADMIN) { send_err(c, 403, "无权操作"); return 1; }
        cJSON *b = cJSON_Parse(body ? body : "{}");
        if (!b || !cJSON_IsObject(b)) { if (b) cJSON_Delete(b); send_err(c, 400, "请求体无效"); return 1; }
        cJSON *r = biz_grade(b, role, ref_id, user);
        send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(b); return 1;
    }
    if (strncmp(path, "/api/action/gpa", 14) == 0) {
        char sno[64] = {0}; get_query(path, "sno", sno, sizeof(sno));
        /* 学生只能查询本人 GPA */
        if (role == ROLE_STUDENT)
            snprintf(sno, sizeof(sno), "%s", refstr[0] ? refstr : "");
        cJSON *r = biz_gpa(sno); send_json(c, 200, r); cJSON_Delete(r); return 1;
    }
    if (strncmp(path, "/api/action/approve/", 20) == 0 && strcmp(method, "POST") == 0) {
        int id = atoi(path + 20);
        cJSON *b = cJSON_Parse(body ? body : "{}");
        int act = 1; const char *op = "";
        if (b) {
            cJSON *av = cJSON_GetObjectItem(b, "action");
            cJSON *ov = cJSON_GetObjectItem(b, "opinion");
            if (av && cJSON_IsNumber(av)) act = (int)cJSON_GetNumberValue(av);
            if (ov && cJSON_IsString(ov)) op = cJSON_GetStringValue(ov);
        }
        if (role != ROLE_TEACHER && role != ROLE_ADMIN) {
            if (b) cJSON_Delete(b);
            send_err(c, 403, "无权审批"); return 1;
        }
        cJSON *r = biz_approve(id, act, op, user);
        send_json(c, 200, r); cJSON_Delete(r); if (b) cJSON_Delete(b); return 1;
    }
    if (strcmp(path, "/api/action/stats") == 0) {
        if (role != ROLE_ADMIN) { send_err(c, 403, "无权访问"); return 1; }
        cJSON *r = biz_stats(); send_json(c, 200, r); cJSON_Delete(r); return 1;
    }
    if (strcmp(path, "/api/action/analytics") == 0) {
        if (role != ROLE_ADMIN && role != ROLE_TEACHER) { send_err(c, 403, "无权访问"); return 1; }
        cJSON *r = biz_analytics(); send_json(c, 200, r); cJSON_Delete(r); return 1;
    }
    if (strcmp(path, "/api/action/submit") == 0 && strcmp(method, "POST") == 0) {
        if (role != ROLE_STUDENT) { send_err(c, 403, "无权操作"); return 1; }
        cJSON *b = cJSON_Parse(body ? body : "{}");
        if (!b || !cJSON_IsObject(b)) { if (b) cJSON_Delete(b); b = cJSON_CreateObject(); }
        /* 学生只能提交本人作业 */
        cJSON_ReplaceItemInObject(b, "sno", cJSON_CreateString(refstr[0] ? refstr : ""));
        cJSON *r = biz_submit(b, role, ref_id, user);
        send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(b); return 1;
    }
    if (strncmp(path, "/api/action/gradehw/", 20) == 0 && strcmp(method, "POST") == 0) {
        if (role != ROLE_TEACHER && role != ROLE_ADMIN) { send_err(c, 403, "无权操作"); return 1; }
        int id = atoi(path + 20);
        cJSON *b = cJSON_Parse(body ? body : "{}");
        if (!b || !cJSON_IsObject(b)) { if (b) cJSON_Delete(b); b = cJSON_CreateObject(); }
        cJSON *r = biz_grade_hw(id, b, user);
        send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(b); return 1;
    }

    /* 通用 CRUD：/api/<entity> 与 /api/<entity>/<id> */
    if (strncmp(path, "/api/", 5) == 0) {
        char rest[128];
        snprintf(rest, sizeof(rest), "%s", path + 5);
        /* 去掉 query */
        char *q = strchr(rest, '?');
        if (q) *q = 0;
        char name[64] = {0}, idstr[32] = {0};
        char *slash = strchr(rest, '/');
        if (slash) {
            snprintf(name, sizeof(name), "%.*s", (int)(slash - rest), rest);
            snprintf(idstr, sizeof(idstr), "%s", slash + 1);
        } else snprintf(name, sizeof(name), "%s", rest);

        EntityType t = entity_type_of(name);
        if (t == ENT_COUNT) { send_err(c, 404, "未知资源"); return 1; }
        /* 管理员专属实体 */
        if (admin_only_entity(t) && role != ROLE_ADMIN) { send_err(c, 403, "无权访问"); return 1; }

        if (!idstr[0]) {
            if (strcmp(method, "GET") == 0) {
                char ff[64] = {0}, fv[128] = {0};
                get_query(path, "field", ff, sizeof(ff));
                get_query(path, "value", fv, sizeof(fv));
                /* 分页参数：有 page_size 就分页，否则兼容旧版返回全量数组 */
                char psbuf[16] = {0}, pbuf[16] = {0};
                get_query(path, "page_size", psbuf, sizeof(psbuf));
                get_query(path, "page", pbuf, sizeof(pbuf));
                int page_size = psbuf[0] ? atoi(psbuf) : 0;
                int page = pbuf[0] ? atoi(pbuf) : 1;
                char sfbuf[64] = {0}, sobuf[16] = {0};
                get_query(path, "sort_field", sfbuf, sizeof(sfbuf));
                get_query(path, "sort_order", sobuf, sizeof(sobuf));
                cJSON *qobj = cJSON_CreateObject();
                if (ff[0]) cJSON_AddStringToObject(qobj, "field", ff);
                if (fv[0]) cJSON_AddStringToObject(qobj, "value", fv);
                if (sfbuf[0]) cJSON_AddStringToObject(qobj, "sort_field", sfbuf);
                if (sobuf[0]) cJSON_AddStringToObject(qobj, "sort_order", sobuf);
                cJSON *r = db_list_page(t, qobj, role, ref_id, page, page_size, refstr);
                send_json(c, 200, r); cJSON_Delete(r); cJSON_Delete(qobj); return 1;
            }
            if (strcmp(method, "POST") == 0) {
                cJSON *b = cJSON_Parse(body && body[0] ? body : "{}");
                if (!b || !cJSON_IsObject(b)) {
                    if (b) cJSON_Delete(b);
                    send_err(c, 400, "请求体必须是合法的 JSON 对象");
                    return 1;
                }
                if (role == ROLE_STUDENT) {
                    /* 学生只能提交申请，且仅能提交本人、待审批状态的申请 */
                    if (t != ENT_APPLICATION) { cJSON_Delete(b); send_err(c, 403, "无权操作"); return 1; }
                    cJSON_ReplaceItemInObject(b, "sno", cJSON_CreateString(refstr[0] ? refstr : ""));
                    cJSON_ReplaceItemInObject(b, "status", cJSON_CreateNumber(APP_PENDING));
                    cJSON_ReplaceItemInObject(b, "approver", cJSON_CreateString(""));
                    cJSON_ReplaceItemInObject(b, "opinion", cJSON_CreateString(""));
                } else if (!can_write_entity(t, role)) {
                    cJSON_Delete(b); send_err(c, 403, "无权操作"); return 1;
                }
                cJSON *r = db_add(t, b);
                log_write(user, LOG_CREATE, name, r ? 1 : 0);
                if (r) { send_json(c, 200, r); cJSON_Delete(r); }
                else send_err(c, 500, "创建失败");
                cJSON_Delete(b); return 1;
            }
        } else if (strcmp(idstr, "export") == 0 && strcmp(method, "GET") == 0) {
            /* 导出 CSV：仅管理员/教师，账号/日志/会话仅管理员 */
            if (role == ROLE_STUDENT || (admin_only_entity(t) && role != ROLE_ADMIN)) {
                send_err(c, 403, "无权导出"); return 1;
            }
            char *csv = export_csv(t, role, ref_id, refstr);
            if (!csv) { send_err(c, 500, "导出失败"); return 1; }
            /* 手动发送带 Content-Disposition 的响应，触发浏览器下载 */
            char head[512];
            int hn = snprintf(head, sizeof(head),
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/csv; charset=utf-8\r\n"
                "Content-Disposition: attachment; filename=\"%s.csv\"\r\n"
                "Content-Length: %ld\r\n"
                "Access-Control-Allow-Origin: *\r\n"
                "Connection: close\r\n\r\n", name, (long)strlen(csv));
            send(c, head, hn, 0);
            send(c, csv, (int)strlen(csv), 0);
            free(csv);
            log_write(user, LOG_UPDATE, name, 1);
            return 1;
        } else if (strcmp(idstr, "batch-delete") == 0 && strcmp(method, "POST") == 0) {
            /* 批量删除：请求体 {"ids":[1,2,3]} */
            if (!can_write_entity(t, role)) { send_err(c, 403, "无权操作"); return 1; }
            cJSON *b = cJSON_Parse(body && body[0] ? body : "{}");
            cJSON *ids = b ? cJSON_GetObjectItem(b, "ids") : NULL;
            if (!ids || !cJSON_IsArray(ids)) {
                if (b) cJSON_Delete(b);
                send_err(c, 400, "ids 必须是数组"); return 1;
            }
            /* 非管理员：不能删除自己不可见的记录（行级权限） */
            if (role != ROLE_ADMIN) {
                int nids = cJSON_GetArraySize(ids);
                for (int i = 0; i < nids; i++) {
                    cJSON *v = cJSON_GetArrayItem(ids, i);
                    if (cJSON_IsNumber(v)) {
                        int idv = (int)cJSON_GetNumberValue(v);
                        if (store_get(&g_store[t], idv) && !db_visible(t, idv, role, ref_id, refstr)) {
                            cJSON_Delete(b); send_err(c, 403, "无权操作"); return 1;
                        }
                    }
                }
            }
            int deleted = 0;
            int rc = db_batch_delete(t, ids, &deleted);
            cJSON *r = cJSON_CreateObject();
            cJSON_AddBoolToObject(r, "ok", rc == 0);
            cJSON_AddNumberToObject(r, "deleted", deleted);
            if (rc == -2) cJSON_AddStringToObject(r, "msg", "部分 ID 不存在，未执行删除");
            log_write(user, LOG_DELETE, name, rc == 0);
            send_json(c, rc == 0 ? 200 : 400, r); cJSON_Delete(r); if (b) cJSON_Delete(b); return 1;
        } else {
            /* id 合法性校验：必须全部为数字且 > 0 */
            int valid_id = idstr[0] != '\0';
            for (char *p = idstr; *p; p++) if (*p < '0' || *p > '9') { valid_id = 0; break; }
            if (!valid_id || atoi(idstr) <= 0) { send_err(c, 400, "无效的 ID"); return 1; }
            int id = atoi(idstr);
            int rec_exists = store_get(&g_store[t], id) != NULL;
            if (strcmp(method, "GET") == 0) {
                if (!rec_exists) {
                    cJSON *e = cJSON_CreateObject(); cJSON_AddBoolToObject(e, "ok", 0);
                    send_json(c, 404, e); cJSON_Delete(e); return 1;
                }
                if (!db_visible(t, id, role, ref_id, refstr)) { send_err(c, 403, "无权访问"); return 1; }
                cJSON *r = db_get(t, id);
                if (!r) { cJSON *e = cJSON_CreateObject(); cJSON_AddBoolToObject(e, "ok", 0);
                          send_json(c, 404, e); cJSON_Delete(e); }
                else { send_json(c, 200, r); cJSON_Delete(r); }
                return 1;
            }
            if (strcmp(method, "PUT") == 0) {
                if (role == ROLE_STUDENT || !can_write_entity(t, role)) { send_err(c, 403, "无权操作"); return 1; }
                if (rec_exists && !db_visible(t, id, role, ref_id, refstr)) { send_err(c, 403, "无权操作"); return 1; }
                cJSON *b = cJSON_Parse(body && body[0] ? body : "{}");
                if (!b || !cJSON_IsObject(b)) {
                    if (b) cJSON_Delete(b);
                    send_err(c, 400, "请求体必须是合法的 JSON 对象");
                    return 1;
                }
                cJSON *r = db_update(t, id, b);
                log_write(user, LOG_UPDATE, name, r ? 1 : 0);
                if (r) { send_json(c, 200, r); cJSON_Delete(r); }
                else send_err(c, 404, "记录不存在");
                cJSON_Delete(b); return 1;
            }
            if (strcmp(method, "DELETE") == 0) {
                if (role == ROLE_STUDENT || !can_write_entity(t, role)) { send_err(c, 403, "无权操作"); return 1; }
                if (rec_exists && !db_visible(t, id, role, ref_id, refstr)) { send_err(c, 403, "无权操作"); return 1; }
                int rc = db_delete(t, id);
                cJSON *r = cJSON_CreateObject(); cJSON_AddBoolToObject(r, "ok", rc == 0);
                log_write(user, LOG_DELETE, name, rc == 0);
                send_json(c, 200, r); cJSON_Delete(r); return 1;
            }
        }
    }
    return 0;
}

/* 简易 cJSON 辅助：向对象添加字符串（body 可能为 NULL，安全处理） */
void cJSONAddString(cJSON *obj, const char *key, const char *val) {
    if (obj && cJSON_IsObject(obj)) cJSON_AddStringToObject(obj, key, val ? val : "");
}

static void handle_client(SOCKET c) {
    /* 按 Content-Length 循环读取完整请求（支持分包到达与较大请求体，上限 MAX_REQ_SIZE） */
    size_t cap = 8192, len = 0;
    char *req = (char *)malloc(cap);
    if (!req) { closesocket(c); return; }
    req[0] = 0;
    int header_done = 0;
    size_t need = 0;
    for (;;) {
        if (len + 1 >= cap) {
            if (cap >= MAX_REQ_SIZE) break;
            size_t ncap = cap * 2;
            if (ncap > MAX_REQ_SIZE) ncap = MAX_REQ_SIZE;
            char *t = (char *)realloc(req, ncap);
            if (!t) break;
            req = t; cap = ncap;
        }
        int n = recv(c, req + len, (int)(cap - len - 1), 0);
        if (n <= 0) break;
        len += (size_t)n;
        req[len] = 0;
        if (!header_done) {
            char *he = strstr(req, "\r\n\r\n");
            if (he) {
                header_done = 1;
                size_t hlen = (size_t)(he - req) + 4;
                char cl[32] = {0};
                get_header(req, "Content-Length:", cl, sizeof(cl));
                long body_len = cl[0] ? atol(cl) : 0;
                if (body_len < 0) body_len = 0;
                if (hlen + (size_t)body_len > MAX_REQ_SIZE) { free(req); closesocket(c); return; }
                need = hlen + (size_t)body_len;
            }
        }
        if (header_done && len >= need) break;
    }
    if (!header_done || len == 0) { free(req); closesocket(c); return; }
    if (need > len) need = len;
    req[need] = 0;

    if (strncmp(req, "OPTIONS", 7) == 0) {
        send_response(c, 200, "OK", "text/plain", "", 0);
        free(req); closesocket(c); return;
    }

    char method[16] = {0}, path[512] = {0};
    sscanf(req, "%15s %511s", method, path);

    char sid[256] = {0};
    get_header(req, "X-Session-Id:", sid, sizeof(sid));
    if (!sid[0]) get_header(req, "Authorization: Bearer ", sid, sizeof(sid));
    if (!sid[0]) get_query(path, "sid", sid, sizeof(sid));

    /* 请求体（按 Content-Length 已截断并终止） */
    const char *body = strstr(req, "\r\n\r\n");
    if (body) body += 4; else body = "";

    if (strncmp(path, "/api/", 5) == 0) {
        if (route_api(c, method, path, body, sid)) { free(req); closesocket(c); return; }
    }

    /* 静态资源（前端位于项目根 frontend/，见 FRONTEND_DIRS） */
    if (strcmp(path, "/") == 0 || strncmp(path, "/index.html", 11) == 0) send_file(c, "index.html");
    else if (strncmp(path, "/app.js", 7) == 0) send_file(c, "app.js");
    else if (strncmp(path, "/i18n.js", 8) == 0) send_file(c, "i18n.js");
    else if (strncmp(path, "/style.css", 10) == 0) send_file(c, "style.css");
    else send_response(c, 404, "Not Found", "text/plain; charset=utf-8", "Not Found", 9);
    free(req); closesocket(c);
}

int http_run(int port) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { fprintf(stderr, "WSAStartup failed\n"); return 1; }
#endif
    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { fprintf(stderr, "socket failed\n"); return 1; }
    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((u_short)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind failed (port %d)\n", port); closesocket(srv); return 1;
    }
    if (listen(srv, 16) == SOCKET_ERROR) { fprintf(stderr, "listen failed\n"); closesocket(srv); return 1; }
    printf("HTTP server listening on http://localhost:%d/\n", port);

    while (1) {
        SOCKET c = accept(srv, NULL, NULL);
        if (c == INVALID_SOCKET) continue;
        handle_client(c);
    }
    closesocket(srv);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
