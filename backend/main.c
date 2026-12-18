/* main.c —— 学业管理系统后端入口：初始化存储、启动 HTTP 服务 */
#include "common.h"

void ensure_accounts_seed(void);

int main(int argc, char **argv) {
    int port = 8080;
    if (argc > 1) port = atoi(argv[1]);
    if (port <= 0 || port > 65535) port = 8080;

    printf("=== Academic Management System (C backend) ===\n");
    storage_init_all();
    storage_save_all();
    ensure_accounts_seed();
    printf("[init] HTTP server starting on port %d ...\n", port);
    printf("[init] open http://127.0.0.1:%d/ in your browser\n", port);

    return http_run(port);
}

/* 初始化示例账号（学生/教师/管理员），便于演示与测试 */
void ensure_accounts_seed(void) {
    Store *s = &g_store[ENT_ACCOUNT];
    if (s->count > 0) return;

    struct { const char *u, *p, *ref; int role; } seeds[] = {
        { "admin",   "admin123",   "0",           ROLE_ADMIN },
        { "teacher", "teacher123", "T001",        ROLE_TEACHER },
        { "student", "student123", "20260001",    ROLE_STUDENT }
    };
    for (int i = 0; i < 3; i++) {
        Account *a = (Account *)store_add(s);
        a->id = s->header.next_id - 1;
        snprintf(a->username, sizeof(a->username), "%s", seeds[i].u);
        snprintf(a->password, sizeof(a->password), "%s", seeds[i].p);
        a->role = seeds[i].role;
        snprintf(a->ref_id, sizeof(a->ref_id), "%s", seeds[i].ref);
        a->status = ACC_ACTIVE;
    }
    store_save(s);

    /* 示例学生 */
    Store *st = &g_store[ENT_STUDENT];
    if (st->count == 0) {
        Student *x = (Student *)store_add(st);
        x->id = st->header.next_id - 1;
        snprintf(x->sno, sizeof(x->sno), "20260001");
        snprintf(x->name, sizeof(x->name), "张三");
        snprintf(x->gender, sizeof(x->gender), "男");
        snprintf(x->class_id, sizeof(x->class_id), "计科2601");
        snprintf(x->major, sizeof(x->major), "计算机科学与技术");
        store_save(st);
    }
    /* 示例课程 */
    Store *cs = &g_store[ENT_COURSE];
    if (cs->count == 0) {
        Course *c = (Course *)store_add(cs);
        c->id = cs->header.next_id - 1;
        snprintf(c->cno, sizeof(c->cno), "CS101");
        snprintf(c->name, sizeof(c->name), "C语言程序设计");
        c->credit = 4; c->hours = 64;
        snprintf(c->teacher, sizeof(c->teacher), "T001");
        snprintf(c->term, sizeof(c->term), "2026-1");
        store_save(cs);
    }
}
