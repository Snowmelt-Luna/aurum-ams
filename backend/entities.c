/* entities.c —— 14 个实体的字段元数据表，供通用 CRUD 与 JSON 映射使用 */
#include "common.h"

static void init_entity(int idx, const char *name, const char *file, size_t rec_size,
                        FieldDef *fields, int n) {
    EntityDef *e = &g_entities[idx];
    snprintf(e->name, sizeof(e->name), "%s", name);
    snprintf(e->file, sizeof(e->file), "%s", file);
    e->rec_size = rec_size;
    e->nfields = n;
    for (int i = 0; i < n; i++) e->fields[i] = fields[i];
    g_entity_count = idx + 1 > g_entity_count ? idx + 1 : g_entity_count;
}

/* 为避免 offsetof 宏在不同结构体上重复定义，这里直接用各结构体 */
#define FIELD(n, t, st, fld, sz) { n, t, offsetof(st, fld), sz }

void entities_init(void) {
    /* 0 student */
    FieldDef fs[] = {
        FIELD("id", FT_INT, Student, id, 0),
        FIELD("sno", FT_STR, Student, sno, 32),
        FIELD("name", FT_STR, Student, name, 64),
        FIELD("gender", FT_STR, Student, gender, 8),
        FIELD("birth", FT_STR, Student, birth, 16),
        FIELD("class_id", FT_STR, Student, class_id, 32),
        FIELD("major", FT_STR, Student, major, 64),
        FIELD("phone", FT_STR, Student, phone, 24),
        FIELD("email", FT_STR, Student, email, 64)
    };
    init_entity(0, "student", "student.dat", sizeof(Student), fs, 9);

    /* 1 teacher */
    FieldDef ft[] = {
        FIELD("id", FT_INT, Teacher, id, 0),
        FIELD("tno", FT_STR, Teacher, tno, 32),
        FIELD("name", FT_STR, Teacher, name, 64),
        FIELD("gender", FT_STR, Teacher, gender, 8),
        FIELD("title", FT_STR, Teacher, title, 32),
        FIELD("dept", FT_STR, Teacher, dept, 64),
        FIELD("phone", FT_STR, Teacher, phone, 24)
    };
    init_entity(1, "teacher", "teacher.dat", sizeof(Teacher), ft, 7);

    /* 2 course */
    FieldDef fc[] = {
        FIELD("id", FT_INT, Course, id, 0),
        FIELD("cno", FT_STR, Course, cno, 32),
        FIELD("name", FT_STR, Course, name, 96),
        FIELD("credit", FT_INT, Course, credit, 0),
        FIELD("hours", FT_INT, Course, hours, 0),
        FIELD("teacher", FT_STR, Course, teacher, 32),
        FIELD("term", FT_STR, Course, term, 16),
        FIELD("nature", FT_STR, Course, nature, 32)
    };
    init_entity(2, "course", "course.dat", sizeof(Course), fc, 8);

    /* 3 account */
    FieldDef fa[] = {
        FIELD("id", FT_INT, Account, id, 0),
        FIELD("username", FT_STR, Account, username, 32),
        FIELD("password", FT_STR, Account, password, 64),
        FIELD("role", FT_INT, Account, role, 0),
        FIELD("ref_id", FT_STR, Account, ref_id, 32),
        FIELD("status", FT_INT, Account, status, 0)
    };
    init_entity(3, "account", "account.dat", sizeof(Account), fa, 6);

    /* 4 enrollment */
    FieldDef fen[] = {
        FIELD("id", FT_INT, Enrollment, id, 0),
        FIELD("sno", FT_STR, Enrollment, sno, 32),
        FIELD("cno", FT_STR, Enrollment, cno, 32),
        FIELD("term", FT_STR, Enrollment, term, 16),
        FIELD("selected_at", FT_STR, Enrollment, selected_at, 20)
    };
    init_entity(4, "enrollment", "enrollment.dat", sizeof(Enrollment), fen, 5);

    /* 5 grade */
    FieldDef fg[] = {
        FIELD("id", FT_INT, Grade, id, 0),
        FIELD("sno", FT_STR, Grade, sno, 32),
        FIELD("cno", FT_STR, Grade, cno, 32),
        FIELD("term", FT_STR, Grade, term, 16),
        FIELD("daily", FT_FLOAT, Grade, daily, 0),
        FIELD("final_score", FT_FLOAT, Grade, final_score, 0),
        FIELD("total", FT_FLOAT, Grade, total, 0),
        FIELD("point", FT_FLOAT, Grade, point, 0)
    };
    init_entity(5, "grade", "grade.dat", sizeof(Grade), fg, 8);

    /* 6 attendance */
    FieldDef fat[] = {
        FIELD("id", FT_INT, Attendance, id, 0),
        FIELD("sno", FT_STR, Attendance, sno, 32),
        FIELD("cno", FT_STR, Attendance, cno, 32),
        FIELD("date", FT_STR, Attendance, date, 16),
        FIELD("status", FT_INT, Attendance, status, 0),
        FIELD("note", FT_STR, Attendance, note, 128)
    };
    init_entity(6, "attendance", "attendance.dat", sizeof(Attendance), fat, 6);

    /* 7 class */
    FieldDef fcl[] = {
        FIELD("id", FT_INT, Class, id, 0),
        FIELD("class_id", FT_STR, Class, class_id, 32),
        FIELD("name", FT_STR, Class, name, 64),
        FIELD("major", FT_STR, Class, major, 64),
        FIELD("counselor", FT_STR, Class, counselor, 64)
    };
    init_entity(7, "class", "class.dat", sizeof(Class), fcl, 5);

    /* 8 assignment */
    FieldDef fas[] = {
        FIELD("id", FT_INT, Assignment, id, 0),
        FIELD("cno", FT_STR, Assignment, cno, 32),
        FIELD("title", FT_STR, Assignment, title, 128),
        FIELD("content", FT_STR, Assignment, content, 512),
        FIELD("deadline", FT_STR, Assignment, deadline, 20),
        FIELD("teacher", FT_STR, Assignment, teacher, 32)
    };
    init_entity(8, "assignment", "assignment.dat", sizeof(Assignment), fas, 6);

    /* 9 submission */
    FieldDef fsub[] = {
        FIELD("id", FT_INT, Submission, id, 0),
        FIELD("assignment_id", FT_INT, Submission, assignment_id, 0),
        FIELD("sno", FT_STR, Submission, sno, 32),
        FIELD("content", FT_STR, Submission, content, 1024),
        FIELD("submitted_at", FT_STR, Submission, submitted_at, 20),
        FIELD("score", FT_FLOAT, Submission, score, 0),
        FIELD("comment", FT_STR, Submission, comment, 256)
    };
    init_entity(9, "submission", "submission.dat", sizeof(Submission), fsub, 7);

    /* 10 application */
    FieldDef fap[] = {
        FIELD("id", FT_INT, Application, id, 0),
        FIELD("sno", FT_STR, Application, sno, 32),
        FIELD("type", FT_INT, Application, type, 0),
        FIELD("content", FT_STR, Application, content, 512),
        FIELD("created_at", FT_STR, Application, created_at, 20),
        FIELD("status", FT_INT, Application, status, 0),
        FIELD("approver", FT_STR, Application, approver, 32),
        FIELD("opinion", FT_STR, Application, opinion, 256)
    };
    init_entity(10, "application", "application.dat", sizeof(Application), fap, 8);

    /* 11 notice */
    FieldDef fno[] = {
        FIELD("id", FT_INT, Notice, id, 0),
        FIELD("title", FT_STR, Notice, title, 128),
        FIELD("category", FT_INT, Notice, category, 0),
        FIELD("content", FT_STR, Notice, content, 1024),
        FIELD("publisher", FT_STR, Notice, publisher, 32),
        FIELD("created_at", FT_STR, Notice, created_at, 20)
    };
    init_entity(11, "notice", "notice.dat", sizeof(Notice), fno, 6);

    /* 12 log */
    FieldDef flog[] = {
        FIELD("id", FT_INT, Log, id, 0),
        FIELD("username", FT_STR, Log, username, 32),
        FIELD("action", FT_INT, Log, action, 0),
        FIELD("target", FT_STR, Log, target, 64),
        FIELD("created_at", FT_STR, Log, created_at, 20),
        FIELD("result", FT_INT, Log, result, 0)
    };
    init_entity(12, "log", "log.dat", sizeof(Log), flog, 6);

    /* 13 session */
    FieldDef fse[] = {
        FIELD("id", FT_INT, Session, id, 0),
        FIELD("sid", FT_STR, Session, sid, 64),
        FIELD("username", FT_STR, Session, username, 32),
        FIELD("role", FT_INT, Session, role, 0),
        FIELD("created_at", FT_STR, Session, created_at, 20),
        FIELD("expires_at", FT_STR, Session, expires_at, 20)
    };
    init_entity(13, "session", "session.dat", sizeof(Session), fse, 6);
}

EntityDef *entity_by_name(const char *name) {
    for (int i = 0; i < g_entity_count; i++)
        if (strcmp(g_entities[i].name, name) == 0) return &g_entities[i];
    return NULL;
}

EntityType entity_type_of(const char *name) {
    for (int i = 0; i < g_entity_count; i++)
        if (strcmp(g_entities[i].name, name) == 0) return (EntityType)i;
    return ENT_COUNT;
}
