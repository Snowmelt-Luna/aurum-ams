/* seed_real.c —— 将参考教务系统结构、经脱敏处理的演示数据写入 .dat 文件
 * 数据结构参考：广州大学教学综合信息服务平台（jwxt.gzhu.edu.cn）首页可见信息
 * 说明：所有真实姓名与学号已替换为虚构值，仅保留结构、课程名、班级/专业等
 * 采集时间：2026-12-12
 * 用法：编译后运行一次，会清空现有数据并写入演示资料
 *   gcc -std=c11 -O2 -o seed_real.exe seed_real.c storage.c entities.c cjson.c -lws2_32
 *   seed_real.exe
 */
#include "common.h"

static void clear_store(EntityType t) {
    Store *s = &g_store[t];
    s->count = 0;
    s->header.count = 0;
    s->header.next_id = 1;
}

static void add_account(const char *user, const char *pass, int role, const char *ref) {
    Account *a = (Account *)store_add(&g_store[ENT_ACCOUNT]);
    a->id = g_store[ENT_ACCOUNT].header.next_id - 1;
    snprintf(a->username, sizeof(a->username), "%s", user);
    snprintf(a->password, sizeof(a->password), "%s", pass);
    a->role = role;
    snprintf(a->ref_id, sizeof(a->ref_id), "%s", ref);
    a->status = ACC_ACTIVE;
}

static void add_student(const char *sno, const char *name, const char *classid, const char *major) {
    Student *x = (Student *)store_add(&g_store[ENT_STUDENT]);
    x->id = g_store[ENT_STUDENT].header.next_id - 1;
    snprintf(x->sno, sizeof(x->sno), "%s", sno);
    snprintf(x->name, sizeof(x->name), "%s", name);
    snprintf(x->class_id, sizeof(x->class_id), "%s", classid);
    snprintf(x->major, sizeof(x->major), "%s", major);
}

static void add_teacher(const char *tno, const char *name, const char *dept) {
    Teacher *x = (Teacher *)store_add(&g_store[ENT_TEACHER]);
    x->id = g_store[ENT_TEACHER].header.next_id - 1;
    snprintf(x->tno, sizeof(x->tno), "%s", tno);
    snprintf(x->name, sizeof(x->name), "%s", name);
    snprintf(x->dept, sizeof(x->dept), "%s", dept);
}

static void add_course(const char *cno, const char *name, int credit, int hours,
                       const char *teacher, const char *term) {
    Course *c = (Course *)store_add(&g_store[ENT_COURSE]);
    c->id = g_store[ENT_COURSE].header.next_id - 1;
    snprintf(c->cno, sizeof(c->cno), "%s", cno);
    snprintf(c->name, sizeof(c->name), "%s", name);
    c->credit = credit; c->hours = hours;
    snprintf(c->teacher, sizeof(c->teacher), "%s", teacher);
    snprintf(c->term, sizeof(c->term), "%s", term);
}

static void add_enroll(const char *sno, const char *cno, const char *term) {
    Enrollment *e = (Enrollment *)store_add(&g_store[ENT_ENROLLMENT]);
    e->id = g_store[ENT_ENROLLMENT].header.next_id - 1;
    snprintf(e->sno, sizeof(e->sno), "%s", sno);
    snprintf(e->cno, sizeof(e->cno), "%s", cno);
    snprintf(e->term, sizeof(e->term), "%s", term);
    now_str(e->selected_at, sizeof(e->selected_at));
}

static void add_notice(const char *title, int category, const char *content,
                       const char *publisher, const char *created_at) {
    Notice *n = (Notice *)store_add(&g_store[ENT_NOTICE]);
    n->id = g_store[ENT_NOTICE].header.next_id - 1;
    snprintf(n->title, sizeof(n->title), "%s", title);
    n->category = category;
    snprintf(n->content, sizeof(n->content), "%s", content);
    snprintf(n->publisher, sizeof(n->publisher), "%s", publisher);
    snprintf(n->created_at, sizeof(n->created_at), "%s", created_at);
}

int main(void) {
    printf("=== Seeding REAL data captured from jwxt.gzhu.edu.cn ===\n");
    storage_init_all();

    for (int i = 0; i < ENT_COUNT; i++) clear_store((EntityType)i);

    /* ---- 账户：保留系统演示账号 + 真实学生账号 ---- */
    add_account("admin", "admin123", ROLE_ADMIN, "0");
    add_account("teacher", "teacher123", ROLE_TEACHER, "T001");
    add_account("student", "student123", ROLE_STUDENT, "20260001");
    add_account("20260001", "student123", ROLE_STUDENT, "20260001");

    /* ---- 学生：真实资料（学号/姓名/班级/专业） ---- */
    add_student("20260001", "李明", "物联262", "物联网工程");

    /* ---- 教师：来自课表与调课通知（工号未公开，用占位） ---- */
    add_teacher("T001", "王敏", "电子与通信工程学院");
    add_teacher("T002", "赵强", "电子与通信工程学院");

    /* ---- 课程：来自考试安排与课表（课程号/学分未公开，用占位） ---- */
    add_course("COURSE01", "离散数学", 4, 64, "王敏", "2026-2027-1");
    add_course("COURSE02", "C语言程序设计Ⅰ", 4, 64, "", "2026-2027-1");
    add_course("COURSE03", "高等数学Ⅰ1", 5, 80, "", "2026-2027-1");
    add_course("COURSE04", "通用英语1", 3, 48, "", "2026-2027-1");
    add_course("COURSE05", "校纪校规考试（入学教育）", 1, 16, "", "2026-2027-1");

    /* ---- 选课：该学生本学期课程 ---- */
    add_enroll("20260001", "COURSE01", "2026-2027-1");
    add_enroll("20260001", "COURSE02", "2026-2027-1");
    add_enroll("20260001", "COURSE03", "2026-2027-1");
    add_enroll("20260001", "COURSE04", "2026-2027-1");

    /* ---- 通知：真实调课/补课通知 ---- */
    add_notice("补课提醒", CAT_STUDENT,
        "赵强老师将在第16周星期六第7-8节补课，请相关同学留意。",
        "教务处", "2026-10-23 15:23:27");
    add_notice("调课或换教室或换教师提醒（王敏 第5周）", CAT_STUDENT,
        "王敏老师于第5周调课，具体安排以最新课表为准。",
        "教务处", "2026-09-28 11:46:02");
    add_notice("调课或换教室或换教师提醒（王敏 第5周）", CAT_STUDENT,
        "王敏老师于第5周更换教室，具体安排以最新课表为准。",
        "教务处", "2026-09-24 09:33:56");
    add_notice("调课或换教室或换教师提醒（王敏 第7周）", CAT_STUDENT,
        "王敏老师于第7周调课，具体安排以最新课表为准。",
        "教务处", "2026-09-11 09:53:58");
    add_notice("【通知】2026级本科专业人才培养方案", CAT_ACADEMIC,
        "2026级本科专业人才培养方案已发布，请查看。",
        "教务处", "2026-09-07 00:00:00");

    /* ---- 考试安排写入通知（系统无独立考试实体） ---- */
    add_notice("考试安排：C语言程序设计Ⅰ", CAT_ACADEMIC,
        "2026-2027-1 C语言程序设计Ⅰ 2027-01-06 09:00-11:00 理科南222",
        "教务处", "2026-12-01 00:00:00");
    add_notice("考试安排：高等数学Ⅰ1", CAT_ACADEMIC,
        "2026-2027-1 高等数学Ⅰ1 2027-01-05 09:00-11:00 理科南322（阶）",
        "教务处", "2026-12-01 00:00:00");
    add_notice("考试安排：通用英语1", CAT_ACADEMIC,
        "2026-2027-1 通用英语1 2027-01-04 09:00-11:00 文新711（阶）",
        "教务处", "2026-12-01 00:00:00");
    add_notice("考试安排：离散数学", CAT_ACADEMIC,
        "2026-2027-1 离散数学 2026-12-30 14:00-16:00 理科南222",
        "教务处", "2026-12-01 00:00:00");

    storage_save_all();
    printf("Done. Real data written to data/*.dat\n");
    printf("  students=%d teachers=%d courses=%d enrollments=%d notices=%d accounts=%d\n",
        g_store[ENT_STUDENT].count, g_store[ENT_TEACHER].count,
        g_store[ENT_COURSE].count, g_store[ENT_ENROLLMENT].count,
        g_store[ENT_NOTICE].count, g_store[ENT_ACCOUNT].count);
    return 0;
}
