/* seed_bulk.c —— 批量生成演示数据（中等规模，全部实体，真实风格虚构姓名）
 * 用法：gcc -std=c11 -O2 -o seed_bulk.exe seed_bulk.c storage.c entities.c cjson.c -lws2_32
 *       seed_bulk.exe
 * 注意：清空所有实体后重建，会覆盖现有 .dat。
 */
#include "common.h"

/* ---------- 真实风格虚构姓名池（非张三李四式） ---------- */
static const char *SURNAME[] = {
    "陈","林","黄","周","吴","郑","王","李","刘","杨","赵","徐","孙","马","朱",
    "胡","郭","何","高","罗","梁","宋","谢","唐","许","邓","冯","韩","曹","曾",
    "彭","萧","蔡","潘","田","董","袁","于","余","叶","蒋","杜","苏","魏","程"
};
#define NSUR (int)(sizeof(SURNAME)/sizeof(SURNAME[0]))

static const char *MALE_GIVEN[] = {
    "嘉俊","思远","宇轩","浩然","子墨","梓豪","俊杰","明哲","泽宇","昱辰",
    "文博","睿哲","弈凡","昶铭","景行","书言","知远","亦航","承宇","彦霖",
    "博文","启明","立诚","思齐","弘毅","嘉言","修远","致远","清和","明轩"
};
#define NMG (int)(sizeof(MALE_GIVEN)/sizeof(MALE_GIVEN[0]))

static const char *FEMALE_GIVEN[] = {
    "雨桐","思涵","若曦","欣妍","芷晴","语嫣","诗涵","嘉怡","婉清","静姝",
    "若彤","慧敏","雅琳","悦宁","书瑶","安琪","佩珊","敏行","知微","芷若",
    "清越","宛秋","凝霜","言蹊","若楠","思颖","可欣","静宜","舒窈","若华"
};
#define NFG (int)(sizeof(FEMALE_GIVEN)/sizeof(FEMALE_GIVEN[0]))

static const char *MAJORS[] = {
    "计算机科学与技术","软件工程","物联网工程","电子信息工程","通信工程",
    "自动化","人工智能","数据科学与大数据技术","网络工程","信息安全"
};
#define NMAJ (int)(sizeof(MAJORS)/sizeof(MAJORS[0]))

static const char *DEPTS[] = {
    "计算机学院","电子信息工程学院","自动化学院","人工智能学院","数学学院",
    "物理学院","外国语学院","经济管理学院"
};
#define NDEP (int)(sizeof(DEPTS)/sizeof(DEPTS[0]))

static const char *TITLES[] = {"教授","副教授","讲师","助教"};
#define NTT (int)(sizeof(TITLES)/sizeof(TITLES[0]))

static const char *COURSE_NAMES[] = {
    "C语言程序设计","数据结构","操作系统","计算机网络","数据库系统原理",
    "离散数学","高等数学","线性代数","概率论与数理统计","大学物理",
    "大学英语","计算机组成原理","编译原理","软件工程","人工智能导论",
    "机器学习基础","数字电路与逻辑设计","信号与系统","通信原理","自动控制原理"
};
#define NCO (int)(sizeof(COURSE_NAMES)/sizeof(COURSE_NAMES[0]))

static const char *NOTICE_TITLES[] = {
    "关于2026-2027学年第二学期选课工作的通知",
    "关于期末考试安排的通知",
    "关于国家奖学金评审工作的通知",
    "关于校园网升级维护的通知",
    "关于学科竞赛报名的通知",
    "关于图书馆开放时间调整的通知",
    "关于英语四六级考试报名的提醒",
    "关于暑期社会实践的通知",
    "关于教学评估工作的通知",
    "关于宿舍安全检查的通知"
};
#define NNT (int)(sizeof(NOTICE_TITLES)/sizeof(NOTICE_TITLES[0]))

static const char *APP_TYPES_CONTENT[] = {
    "申请缓考本学期高等数学课程考试",
    "申请办理学生证补办手续",
    "申请转专业至计算机科学与技术",
    "申请创新创业学分认定",
    "申请成绩作废并重修"
};

static const char *HW_TITLES[] = {
    "第1章 基础语法练习","第2章 控制结构作业","第3章 函数与递归",
    "第4章 数组与字符串","第5章 指针综合练习","第6章 结构体应用",
    "链表实现与操作","文件读写综合实验","排序与查找算法","综合程序设计"
};
#define NHW (int)(sizeof(HW_TITLES)/sizeof(HW_TITLES[0]))

/* ---------- 辅助 ---------- */
#define N_STU 200
#define N_TEA 50
#define N_CLS 30
#define N_COURSE 100
#define N_ACCOUNT (N_STU + N_TEA + 1)

static void clear_store(EntityType t) {
    Store *s = &g_store[t];
    s->count = 0; s->header.count = 0; s->header.next_id = 1;
}
static void pick_name(int i, int female, char *out, size_t n) {
    snprintf(out, n, "%s%s",
        SURNAME[i % NSUR],
        female ? FEMALE_GIVEN[i % NFG] : MALE_GIVEN[i % NMG]);
}
static void rand_date(char *buf, size_t n, int y, int mmin, int mmax) {
    int mo = mmin + (mmin + (y*7+mmax) % (mmax - mmin + 1)) % (mmax - mmin + 1);
    int day = 1 + ((y*13 + mo*17) % 27);
    snprintf(buf, n, "%04d-%02d-%02d", y, mo, day);
}

int main(void) {
    printf("=== Bulk seeding (medium scale, all entities) ===\n");
    storage_init_all();
    for (int i = 0; i < ENT_COUNT; i++) clear_store((EntityType)i);

    /* ---- 班级 30 ---- */
    for (int i = 0; i < N_CLS; i++) {
        Class *c = (Class *)store_add(&g_store[ENT_CLASS]);
        c->id = g_store[ENT_CLASS].header.next_id - 1;
        snprintf(c->class_id, sizeof(c->class_id), "CLS%03d", 2601 + i);
        snprintf(c->name, sizeof(c->name), "%s%02d班",
            i % 3 == 0 ? "计科" : i % 3 == 1 ? "软件" : "物联", i + 1);
        snprintf(c->major, sizeof(c->major), "%s", MAJORS[i % NMAJ]);
        char tname[64]; pick_name(i, i % 2 == 0, tname, sizeof(tname));
        snprintf(c->counselor, sizeof(c->counselor), "%s", tname);
    }

    /* ---- 教师 50 ---- */
    for (int i = 0; i < N_TEA; i++) {
        Teacher *t = (Teacher *)store_add(&g_store[ENT_TEACHER]);
        t->id = g_store[ENT_TEACHER].header.next_id - 1;
        snprintf(t->tno, sizeof(t->tno), "T%03d", 101 + i);
        pick_name(i + 7, i % 2 == 1, t->name, sizeof(t->name));
        snprintf(t->gender, sizeof(t->gender), "%s", i % 2 == 1 ? "女" : "男");
        snprintf(t->title, sizeof(t->title), "%s", TITLES[i % NTT]);
        snprintf(t->dept, sizeof(t->dept), "%s", DEPTS[i % NDEP]);
        snprintf(t->phone, sizeof(t->phone), "138%08d", 10000000 + i*137);
    }

    /* ---- 学生 200 ---- */
    for (int i = 0; i < N_STU; i++) {
        Student *s = (Student *)store_add(&g_store[ENT_STUDENT]);
        s->id = g_store[ENT_STUDENT].header.next_id - 1;
        snprintf(s->sno, sizeof(s->sno), "2026%04d", 1001 + i);
        pick_name(i, i % 2 == 0, s->name, sizeof(s->name));
        snprintf(s->gender, sizeof(s->gender), "%s", i % 2 == 0 ? "女" : "男");
        rand_date(s->birth, sizeof(s->birth), 2004 + (i % 3), 1, 12);
        snprintf(s->class_id, sizeof(s->class_id), "CLS%03d", 2601 + (i % N_CLS));
        snprintf(s->major, sizeof(s->major), "%s", MAJORS[i % NMAJ]);
        snprintf(s->phone, sizeof(s->phone), "139%08d", 10000000 + i*311);
        snprintf(s->email, sizeof(s->email), "stu%04d@example.edu.cn", 1001 + i);
    }

    /* ---- 课程 100 ---- */
    for (int i = 0; i < N_COURSE; i++) {
        Course *c = (Course *)store_add(&g_store[ENT_COURSE]);
        c->id = g_store[ENT_COURSE].header.next_id - 1;
        snprintf(c->cno, sizeof(c->cno), "C%04d", 1001 + i);
        snprintf(c->name, sizeof(c->name), "%s", COURSE_NAMES[i % NCO]);
        c->credit = 2 + (i % 4);
        c->hours = c->credit * 16;
        snprintf(c->teacher, sizeof(c->teacher), "T%03d", 101 + (i % N_TEA));
        snprintf(c->term, sizeof(c->term), "2026-%d", 1 + (i % 2));
        snprintf(c->nature, sizeof(c->nature), "%s", i % 3 == 0 ? "必修" : i % 3 == 1 ? "选修" : "限选");
    }

    /* ---- 账户：管理员1 + 教师50 + 学生200 ---- */
    {
        Account *a = (Account *)store_add(&g_store[ENT_ACCOUNT]);
        a->id = g_store[ENT_ACCOUNT].header.next_id - 1;
        snprintf(a->username, sizeof(a->username), "admin");
        snprintf(a->password, sizeof(a->password), "admin123");
        a->role = ROLE_ADMIN; snprintf(a->ref_id, sizeof(a->ref_id), "0"); a->status = ACC_ACTIVE;
    }
    for (int i = 0; i < N_TEA; i++) {
        Account *a = (Account *)store_add(&g_store[ENT_ACCOUNT]);
        a->id = g_store[ENT_ACCOUNT].header.next_id - 1;
        snprintf(a->username, sizeof(a->username), "t%03d", 101 + i);
        snprintf(a->password, sizeof(a->password), "tea123456");
        a->role = ROLE_TEACHER;
        snprintf(a->ref_id, sizeof(a->ref_id), "T%03d", 101 + i);
        a->status = ACC_ACTIVE;
    }
    for (int i = 0; i < N_STU; i++) {
        Account *a = (Account *)store_add(&g_store[ENT_ACCOUNT]);
        a->id = g_store[ENT_ACCOUNT].header.next_id - 1;
        snprintf(a->username, sizeof(a->username), "2026%04d", 1001 + i);
        snprintf(a->password, sizeof(a->password), "stu123456");
        a->role = ROLE_STUDENT;
        snprintf(a->ref_id, sizeof(a->ref_id), "2026%04d", 1001 + i);
        a->status = ACC_ACTIVE;
    }

    /* ---- 选课：每名学生 4-6 门（约1000条） ---- */
    for (int i = 0; i < N_STU; i++) {
        char sno[32]; snprintf(sno, sizeof(sno), "2026%04d", 1001 + i);
        int n = 4 + (i % 3);
        for (int j = 0; j < n; j++) {
            int ci = (i * 7 + j * 11) % N_COURSE;
            Enrollment *e = (Enrollment *)store_add(&g_store[ENT_ENROLLMENT]);
            e->id = g_store[ENT_ENROLLMENT].header.next_id - 1;
            snprintf(e->sno, sizeof(e->sno), "%s", sno);
            snprintf(e->cno, sizeof(e->cno), "C%04d", 1001 + ci);
            snprintf(e->term, sizeof(e->term), "2026-%d", 1 + (ci % 2));
            now_str(e->selected_at, sizeof(e->selected_at));
        }
    }

    /* ---- 成绩：每名学生 3-5 条（约800条） ---- */
    for (int i = 0; i < N_STU; i++) {
        char sno[32]; snprintf(sno, sizeof(sno), "2026%04d", 1001 + i);
        int n = 3 + (i % 3);
        for (int j = 0; j < n; j++) {
            int ci = (i * 5 + j * 13) % N_COURSE;
            Grade *g = (Grade *)store_add(&g_store[ENT_GRADE]);
            g->id = g_store[ENT_GRADE].header.next_id - 1;
            snprintf(g->sno, sizeof(g->sno), "%s", sno);
            snprintf(g->cno, sizeof(g->cno), "C%04d", 1001 + ci);
            snprintf(g->term, sizeof(g->term), "2026-%d", 1 + (ci % 2));
            g->daily = 60 + ((i*17+j*23) % 40);
            g->final_score = 55 + ((i*29+j*19) % 45);
            g->total = g->daily * 0.4f + g->final_score * 0.6f;
            float t = g->total;
            g->point = t>=90?4.0f:t>=85?3.7f:t>=82?3.3f:t>=78?3.0f:t>=75?2.7f:
                       t>=72?2.3f:t>=68?2.0f:t>=64?1.5f:t>=60?1.0f:0.0f;
        }
    }

    /* ---- 考勤：每名学生 2-4 条（约600条） ---- */
    for (int i = 0; i < N_STU; i++) {
        char sno[32]; snprintf(sno, sizeof(sno), "2026%04d", 1001 + i);
        int n = 2 + (i % 3);
        for (int j = 0; j < n; j++) {
            int ci = (i * 3 + j * 7) % N_COURSE;
            Attendance *at = (Attendance *)store_add(&g_store[ENT_ATTENDANCE]);
            at->id = g_store[ENT_ATTENDANCE].header.next_id - 1;
            snprintf(at->sno, sizeof(at->sno), "%s", sno);
            snprintf(at->cno, sizeof(at->cno), "C%04d", 1001 + ci);
            rand_date(at->date, sizeof(at->date), 2026, 9, 12);
            at->status = (i + j) % 7 == 0 ? 2 : (i + j) % 5 == 0 ? 1 : 0;
            snprintf(at->note, sizeof(at->note), "%s", at->status==2?"请假":at->status==1?"缺勤":"正常");
        }
    }

    /* ---- 作业：每门课程 1 条（100条） ---- */
    for (int i = 0; i < N_COURSE; i++) {
        Assignment *a = (Assignment *)store_add(&g_store[ENT_ASSIGNMENT]);
        a->id = g_store[ENT_ASSIGNMENT].header.next_id - 1;
        snprintf(a->cno, sizeof(a->cno), "C%04d", 1001 + i);
        snprintf(a->title, sizeof(a->title), "%s", HW_TITLES[i % NHW]);
        snprintf(a->content, sizeof(a->content), "请完成%s相关习题，并提交源代码与运行截图。", HW_TITLES[i % NHW]);
        rand_date(a->deadline, sizeof(a->deadline), 2026, 10, 12);
        snprintf(a->teacher, sizeof(a->teacher), "T%03d", 101 + (i % N_TEA));
    }

    /* ---- 作业提交：每名学生 2 条（400条） ---- */
    for (int i = 0; i < N_STU; i++) {
        char sno[32]; snprintf(sno, sizeof(sno), "2026%04d", 1001 + i);
        for (int j = 0; j < 2; j++) {
            int aid = 1 + (i * 3 + j * 17) % g_store[ENT_ASSIGNMENT].count;
            Submission *b = (Submission *)store_add(&g_store[ENT_SUBMISSION]);
            b->id = g_store[ENT_SUBMISSION].header.next_id - 1;
            b->assignment_id = aid;
            snprintf(b->sno, sizeof(b->sno), "%s", sno);
            snprintf(b->content, sizeof(b->content), "作业已完成，主要思路见附件代码。");
            now_str(b->submitted_at, sizeof(b->submitted_at));
            b->score = (i % 2 == 0) ? -1.0f : (float)(70 + (i*11+j*7) % 30);
        }
    }

    /* ---- 审批申请：每 4 名学生 1 条（50条） ---- */
    for (int i = 0; i < N_STU; i += 4) {
        char sno[32]; snprintf(sno, sizeof(sno), "2026%04d", 1001 + i);
        Application *p = (Application *)store_add(&g_store[ENT_APPLICATION]);
        p->id = g_store[ENT_APPLICATION].header.next_id - 1;
        snprintf(p->sno, sizeof(p->sno), "%s", sno);
        p->type = i % 4;
        snprintf(p->content, sizeof(p->content), "%s", APP_TYPES_CONTENT[i % 5]);
        now_str(p->created_at, sizeof(p->created_at));
        p->status = (i / 4) % 3;
        if (p->status != 0) {
            snprintf(p->approver, sizeof(p->approver), "T%03d", 101 + (i % N_TEA));
            snprintf(p->opinion, sizeof(p->opinion), "%s", p->status==1?"同意":"不同意，请补充材料");
        }
    }

    /* ---- 通知 30 ---- */
    for (int i = 0; i < 30; i++) {
        Notice *n = (Notice *)store_add(&g_store[ENT_NOTICE]);
        n->id = g_store[ENT_NOTICE].header.next_id - 1;
        snprintf(n->title, sizeof(n->title), "%s", NOTICE_TITLES[i % NNT]);
        n->category = i % 3;
        snprintf(n->content, sizeof(n->content), "请各位同学按照通知要求及时办理相关手续，逾期不予受理。");
        snprintf(n->publisher, sizeof(n->publisher), "教务处");
        rand_date(n->created_at, sizeof(n->created_at), 2026, 9, 12);
    }

    /* ---- 操作日志 100 ---- */
    for (int i = 0; i < 100; i++) {
        Log *l = (Log *)store_add(&g_store[ENT_LOG]);
        l->id = g_store[ENT_LOG].header.next_id - 1;
        snprintf(l->username, sizeof(l->username), "2026%04d", 1001 + (i % N_STU));
        l->action = i % 6;
        snprintf(l->target, sizeof(l->target), "%s",
            l->action==0?"login":l->action==2?"enrollment":l->action==3?"grade":"record");
        rand_date(l->created_at, sizeof(l->created_at), 2026, 10, 12);
        l->result = (i % 11 == 0) ? 0 : 1;
    }

    storage_save_all();

    printf("Done. Records per entity:\n");
    printf("  accounts=%d students=%d teachers=%d classes=%d courses=%d\n",
        g_store[ENT_ACCOUNT].count, g_store[ENT_STUDENT].count, g_store[ENT_TEACHER].count,
        g_store[ENT_CLASS].count, g_store[ENT_COURSE].count);
    printf("  enrollments=%d grades=%d attendance=%d assignments=%d submissions=%d\n",
        g_store[ENT_ENROLLMENT].count, g_store[ENT_GRADE].count, g_store[ENT_ATTENDANCE].count,
        g_store[ENT_ASSIGNMENT].count, g_store[ENT_SUBMISSION].count);
    printf("  applications=%d notices=%d logs=%d\n",
        g_store[ENT_APPLICATION].count, g_store[ENT_NOTICE].count, g_store[ENT_LOG].count);
    return 0;
}
