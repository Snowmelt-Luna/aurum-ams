#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <time.h>

#include "cjson.h"

/* ========== 常量 ========== */
#define DATA_DIR      "data"
#define SESSION_TTL   7200    /* 会话有效期（秒） */
#define MAX_ENTITIES  14
#define MAX_FIELDS    16

/* ========== 枚举 ========== */
typedef enum { ROLE_ADMIN = 0, ROLE_TEACHER = 1, ROLE_STUDENT = 2 } Role;
typedef enum { ACC_ACTIVE = 0, ACC_DISABLED = 1 } AccountStatus;
typedef enum { ATT_PRESENT = 0, ATT_ABSENT = 1, ATT_LEAVE = 2 } AttStatus;
typedef enum { APP_PENDING = 0, APP_APPROVED = 1, APP_REJECTED = 2 } AppStatus;
typedef enum { APP_TRANSFER = 0, APP_MAKEUP = 1, APP_VOID = 2, APP_CREDIT = 3 } AppType;
typedef enum { CAT_ACADEMIC = 0, CAT_STUDENT = 1, CAT_SYSTEM = 2 } NoticeCategory;
typedef enum { LOG_LOGIN = 0, LOG_LOGOUT = 1, LOG_CREATE = 2, LOG_UPDATE = 3, LOG_DELETE = 4, LOG_APPROVE = 5 } LogAction;

/* ========== 实体枚举 ========== */
typedef enum {
    ENT_STUDENT = 0, ENT_TEACHER, ENT_COURSE, ENT_ACCOUNT, ENT_ENROLLMENT,
    ENT_GRADE, ENT_ATTENDANCE, ENT_CLASS, ENT_ASSIGNMENT, ENT_SUBMISSION,
    ENT_APPLICATION, ENT_NOTICE, ENT_LOG, ENT_SESSION, ENT_COUNT
} EntityType;

/* ========== 文件头（每个 .dat 通用，40 字节） ========== */
#define AMS_MAGIC "AMSDAT01"
typedef struct {
    char magic[8];
    int  version;
    int  count;
    int  next_id;
    int  reserved[5];
} FileHeader;

/* ========== 实体结构体（首字段 int id 为内部自增主键） ========== */
typedef struct { int id; char sno[32], name[64], gender[8], birth[16], class_id[32], major[64], phone[24], email[64]; } Student;
typedef struct { int id; char tno[32], name[64], gender[8], title[32], dept[64], phone[24]; } Teacher;
typedef struct { int id; char cno[32], name[96]; int credit, hours; char teacher[32], term[16], nature[32]; } Course;
typedef struct { int id; char username[32], password[64]; int role; char ref_id[32]; int status; } Account;
typedef struct { int id; char sno[32], cno[32], term[16], selected_at[20]; } Enrollment;
typedef struct { int id; char sno[32], cno[32], term[16]; float daily, final_score, total, point; } Grade;
typedef struct { int id; char sno[32], cno[32], date[16]; int status; char note[128]; } Attendance;
typedef struct { int id; char class_id[32], name[64], major[64], counselor[64]; } Class;
typedef struct { int id; char cno[32], title[128], content[512], deadline[20], teacher[32]; } Assignment;
typedef struct { int id; int assignment_id; char sno[32], content[1024], submitted_at[20]; float score; char comment[256]; } Submission;
typedef struct { int id; char sno[32]; int type; char content[512], created_at[20]; int status; char approver[32], opinion[256]; } Application;
typedef struct { int id; char title[128]; int category; char content[1024], publisher[32], created_at[20]; } Notice;
typedef struct { int id; char username[32]; int action; char target[64], created_at[20]; int result; } Log;
typedef struct { int id; char sid[64], username[32]; int role; char created_at[20], expires_at[20]; } Session;

/* ========== 字段元数据（驱动通用 CRUD） ========== */
typedef enum { FT_INT, FT_FLOAT, FT_STR } FieldType;
typedef struct {
    const char *name;    /* JSON key */
    FieldType   type;
    size_t      offset;  /* offsetof */
    size_t      size;    /* FT_STR 时字符串数组长度 */
} FieldDef;
typedef struct {
    char        name[32];    /* 实体名，如 "student" */
    char        file[64];    /* 数据文件名 */
    size_t      rec_size;
    int         nfields;
    FieldDef    fields[MAX_FIELDS];
} EntityDef;

/* ========== Store（内存动态数组 + 文件持久化） ========== */
typedef struct {
    char       path[160];
    size_t     rec_size;
    FileHeader header;
    unsigned char *items;   /* 动态数组 */
    int        count;
    int        cap;
} Store;

/* ========== 全局 ========== */
extern Store     g_store[ENT_COUNT];
extern EntityDef g_entities[ENT_COUNT];
extern int       g_entity_count;

/* ========== 通用工具 ========== */
void now_str(char *buf, size_t n);            /* 当前时间 YYYY-MM-DD HH:MM:SS */
int  gen_sid(char *buf, size_t n);            /* 生成会话ID */
void log_write(const char *user, int action, const char *target, int result);

/* ========== storage.c ========== */
int   store_init(Store *s, const char *file, size_t rec_size);
int   store_load(Store *s);
int   store_save(Store *s);
void *store_add(Store *s);                    /* 扩容并返回新记录（id 自增） */
void *store_at(Store *s, int i);
void *store_get(Store *s, int id);            /* 按内部 id 查找 */
int   store_remove(Store *s, int id);
void  storage_init_all(void);
void  storage_save_all(void);

/* ========== entities.c ========== */
EntityDef *entity_by_name(const char *name);
EntityType entity_type_of(const char *name);

/* ========== db.c（通用 CRUD） ========== */
cJSON *db_list(EntityType t, cJSON *query, int role, int ref_id);
/* 分页列表：page 从 1 开始，page_size<=0 表示不分页（兼容旧调用） */
cJSON *db_list_page(EntityType t, cJSON *query, int role, int ref_id, int page, int page_size,
                    const char *ref_str);   /* ref_str: 教师工号，用于所授课程过滤 */
cJSON *db_get(EntityType t, int id);
int    db_visible(EntityType t, int id, int role, int ref_id, const char *ref_str);
cJSON *db_add(EntityType t, cJSON *json);
cJSON *db_update(EntityType t, int id, cJSON *json);
int    db_delete(EntityType t, int id);
int    db_batch_delete(EntityType t, cJSON *ids, int *deleted); /* 批量删除，返回成功数 */

/* ========== auth.c ========== */
cJSON *auth_login(cJSON *body);
cJSON *auth_logout(cJSON *body);
int    auth_check(const char *sid, int *role, int *ref_id, char *user, size_t ulen,
                  char *ref_str, size_t rlen);   /* ref_str: 关联ID字符串(学号/工号) */
cJSON *auth_me(const char *sid);
cJSON *auth_change_password(const char *user, cJSON *body);

/* ========== business.c ========== */
cJSON *biz_enroll(cJSON *body, int role, int ref_id, const char *user);
cJSON *biz_grade(cJSON *body, int role, int ref_id, const char *user);
cJSON *biz_gpa(const char *sno);
cJSON *biz_approve(int id, int action, const char *opinion, const char *user);
cJSON *biz_stats(void);
cJSON *biz_analytics(void);
cJSON *biz_submit(cJSON *body, int role, int ref_id, const char *user);
cJSON *biz_grade_hw(int id, cJSON *body, const char *user);

/* ========== http_server.c ========== */
int http_run(int port);
void cJSONAddString(cJSON *obj, const char *key, const char *val);

#endif
