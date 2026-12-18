# System Design

> 🌐 简体中文版：[docs/设计说明.md](../设计说明.md)

## 1. Architecture

```
┌──────────────────────────────────────────────────────────┐
│  Browser (native HTML/CSS/JS SPA, zero framework)         │
│  - index.html  page shell (login / app shell / modal / AI)│
│  - style.css   design system (theme / motion / responsive)│
│  - app.js      routing, state, API wrapper, views, AI     │
│  - i18n.js     lightweight ZH/EN i18n + live DOM retranslation │
└────────────────────────┬─────────────────────────────────┘
                         │ fetch + JSON (X-Session-Id header)
┌────────────────────────▼─────────────────────────────────┐
│  C backend (ams.exe)                                      │
│  - http_server.c  Winsock2 HTTP, routing, authz, CSV      │
│  - account.c      authentication & sessions               │
│  - business.c     enrollment / grades / GPA / approvals   │
│  - db.c           generic CRUD + filter/sort/page + row filter │
│  - storage.c      binary file store, atomic rewrite       │
│  - entities.c     entity metadata (offsetof driven)       │
│  - cjson.c        JSON parser / serializer                │
└────────────────────────┬─────────────────────────────────┘
                         │ fread / fwrite
┌────────────────────────▼─────────────────────────────────┐
│  data/*.dat  binary files (14 entities)                   │
└──────────────────────────────────────────────────────────┘
```

Key idea: **the backend owns data and business rules; the frontend owns presentation.** They are decoupled by a JSON + REST contract, so the frontend can be replaced without touching the backend. Static assets live in the repository root `frontend/`, independent of `backend/`.

## 2. Data Structures

### 2.1 Storage decisions

- One `.dat` file per entity (14 total), isolated for debugging and backup.
- In-memory dynamic arrays with `realloc`, indexable and resizable.
- UTF-8 text in fixed-length `char` arrays sized for Chinese (3 bytes per char + headroom).
- Auto-increment IDs use a persisted counter (`next_id`) in each file header, so IDs remain monotonic across restarts.
- Writes use "`.tmp` then replace" atomic rewrite to avoid corruption on crash.

### 2.2 File header (40 bytes)

```c
#define AMS_MAGIC "AMSDAT01"
typedef struct {
    char magic[8];      /* AMSDAT01 magic check */
    int  version;       /* currently 1 */
    int  count;         /* number of records */
    int  next_id;       /* next auto-increment ID */
    int  reserved[5];
} FileHeader;           /* 8 + 8 * 4 = 40 bytes */
```

### 2.3 Entities (14)

| Entity | File | Main fields |
|---|---|---|
| Student | student.dat | sno, name, gender, birth, class_id, major, phone, email |
| Teacher | teacher.dat | tno, name, gender, title, dept, phone |
| Course | course.dat | cno, name, credit, hours, teacher, term, nature |
| Account | account.dat | username, password, role, ref_id, status |
| Enrollment | enrollment.dat | sno, cno, term, selected_at |
| Grade | grade.dat | sno, cno, term, daily, final_score, total, point |
| Attendance | attendance.dat | sno, cno, date, status, note |
| Class | class.dat | class_id, name, major, counselor |
| Assignment | assignment.dat | cno, title, content, deadline, teacher |
| Submission | submission.dat | assignment_id, sno, content, submitted_at, score, comment |
| Application | application.dat | sno, type, content, created_at, status, approver, opinion |
| Notice | notice.dat | title, category, content, publisher, created_at |
| Log | log.dat | username, action, target, created_at, result |
| Session | session.dat | sid, username, role, created_at, expires_at |

### 2.4 Key enums

- Roles: `ROLE_ADMIN=0`, `ROLE_TEACHER=1`, `ROLE_STUDENT=2`
- Application status: `APP_PENDING=0`, `APP_APPROVED=1`, `APP_REJECTED=2`
- Attendance status: `ATT_PRESENT=0`, `ATT_ABSENT=1`, `ATT_LEAVE=2`

## 3. Modules

### 3.1 Backend

| File | Responsibility |
|---|---|
| `common.h` | enums, structs, metadata, globals, prototypes |
| `cjson.h/c` | compact cJSON implementation (parse / print) |
| `storage.c` | Store: load, full rewrite, dynamic array, log append |
| `entities.c` | metadata tables for the 14 entities (offsetof) |
| `db.c` | generic CRUD: JSON↔record mapping, filters, sorting, paging, batch delete, row-level filtering |
| `account.c` | login, session token, expiry check, password change |
| `business.c` | enrollment checks, grades/GPA, approvals, stats, homework |
| `http_server.c` | HTTP service, routing, authorization, request parsing (Content-Length loop), URL decoding, CSV export, static files |
| `main.c` | startup, seed accounts, start server |

### 3.2 Frontend (groups inside `app.js` plus `i18n.js`)

| Group | Responsibility |
|---|---|
| `Calendar` / `TermPicker` / `CardSelect` | reusable date / term / enum-card pickers |
| `App.go()` | page routing: active nav, breadcrumb, view render |
| `renderCRUD()` | generic table page: filters, sorting, paging, batch actions, export, add/edit/delete |
| `renderHome / Grade / Gpa / Assignment / Application / Stats` | business views |
| `donutChart / lineChart / heatmap / sparkline` | hand-written SVG visualizations |
| `aiLocal / aiParseQuery / aiReport / aiRemote` | AI assistant engine (local + optional remote, ZH/EN intents) |
| `globalSearch` | top-bar global search |
| `validateField` | form format validation |
| `i18n.js` | ZH→EN dictionary, dynamic patterns, `MutationObserver`-driven retranslation, data-area exclusions |

## 4. API

| Method | Path | Description |
|---|---|---|
| POST | `/api/login` | login (public) |
| POST | `/api/logout` | logout |
| GET | `/api/me` | current session info |
| GET/POST | `/api/<entity>` | list (`field`/`value` filter, `page`/`page_size`, `sort_field`/`sort_order`) / create |
| GET/PUT/DELETE | `/api/<entity>/<id>` | read / update / delete one record |
| POST | `/api/<entity>/batch-delete` | batch delete |
| GET | `/api/<entity>/export` | CSV export (with UTF-8 BOM) |
| POST | `/api/action/enroll` | enroll (students can only enroll themselves) |
| POST | `/api/action/grade` | grade entry (teacher / admin) |
| GET | `/api/action/gpa?sno=` | GPA calculation (students forced to own ID) |
| GET | `/api/action/stats` | system stats (admin) |
| GET | `/api/action/analytics` | aggregated analytics (admin / teacher) |
| POST | `/api/action/approve/<id>` | approve / reject requests (teacher / admin) |
| POST | `/api/action/submit` | submit homework (student, forced own ID) |
| POST | `/api/action/gradehw/<id>` | grade submission (teacher / admin) |
| POST | `/api/action/change-password` | change own password |

> The AI assistant reuses the existing read endpoints; no extra backend API is required. The optional real LLM endpoint is a frontend configuration, disabled by default.

## 5. Business Rules

- **Grades**: total = coursework × 0.4 + final × 0.6; grade point by band (≥90→4.0, 85–89→3.7, …, <60→0).
- **GPA** = Σ(point × credits) / Σcredits (graded courses only).
- **Enrollment**: course exists, no duplicate for the same term, term credit cap (≤30).
- **Permissions**: administrator full access; teachers write academic entities and may grade/approve; students only learn-related features and only their own data (row-level filtering). Write endpoints are role-checked at the route layer and records are visibility-checked on single-record access.

## 6. Frontend Design System

### 6.1 Visual language

- **Palette**: deep navy (`--navy` family) primary, champagne gold (`--gold` family) accent, light gray background — calm and refined business look.
- **Hierarchy**: card layouts, unified radius / shadow / spacing / typography scale.
- **Motion**: spring-like easing (`--ease-spring`), fade-up entrances, breathing glows, stroke drawing, skeleton shimmer — restrained and tactile.

### 6.2 Components

- **Calendar**: popover calendar anchored to trigger; click-outside / Esc close; disables future dates.
- **TermPicker**: academic-year grouped term cards; current badge; future terms disabled; legend.
- **CardSelect**: two-column card style enum picker with check marks.
- Shared expand / hover / select / disabled motion language.

### 6.3 Responsive

- Breakpoint `≤768px`: sidebar becomes a drawer with overlay; toolbar wraps; modal full-width; stat cards two columns; charts scroll horizontally.
- `≤900px`: global search hidden to prevent crowding.

### 6.4 Print friendly

`@media print` hides sidebar, top bar, AI panel, toolbars and pager; tables switch to black-and-white borders for transcripts.

### 6.5 Internationalization (i18n)

- Source language is Simplified Chinese (the literals in code are Chinese); target is English; dictionaries and patterns live in `frontend/i18n.js`.
- Language buttons (`EN` / `中文`) appear at the top-right of the login card and top bar; choice is persisted in `localStorage` (`ams_lang`) and can be forced with `?lang=en` / `?lang=zh`.
- Translation layer combines exact dictionary lookups with dynamic regex patterns (pagination, counts, countdown, welcome line, etc.); a `MutationObserver` translates asynchronously inserted DOM; switching language restores cached originals then retranslates.
- Data zones are excluded: direct table `TD` text, AI bubbles, notice body, cell tooltips — so user data is never mistranslated.
- AI assistant is extended with English keyword intents and English answer templates. English docs: `README.en.md` and `docs/en/`.

## 7. Security Measures

- Password field masked in API responses.
- Sessions identified by `sid`, stored in `localStorage`, sent via `X-Session-Id`; backend validates expiry.
- Missing session → 401; unauthorized → 403.
- Frontend escapes user input with `esc()` against XSS; AI replies escaped as well.
- Atomic file rewrite via `.tmp` then replace.
- URL query parameters are percent-decoded, enabling Chinese filters.
- Write operations are role-checked at the route layer: students may only submit their own applications (forced own student ID, pending status), their own homework, and their own enrollments; teacher writes to accounts/logs/sessions/teachers/classes are rejected; single-record read/write also performs row visibility checks.
- HTTP requests are read in a loop according to `Content-Length` (up to 2 MB), supporting segmented arrival and larger bodies.
- Frontend assets are decoupled into `frontend/`; the backend started from `backend/` resolves `../frontend` first.

## 8. Known Limitations

- Teachers can see all enrollments, submissions and applications; only grades/attendance/assignments/courses are filtered by taught courses.
- Enrollment time conflicts are not detected (only credit cap and duplicates).
- AI assistant defaults to a local rule engine (keyword matching, not a true NLP model); a real model needs manual endpoint configuration.
- Fixed-length binary storage truncates overly long text (e.g. notice body > 1024 bytes).
- The HTTP server is single-threaded and file writes have no concurrency protection — acceptable for a course project and single-user demo.
