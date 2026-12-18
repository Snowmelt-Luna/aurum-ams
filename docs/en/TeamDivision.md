# Team Division

> 🌐 简体中文版：[docs/分工说明.md](../分工说明.md)

## 1. Team

| Member | Role | Main responsibilities |
|---|---|---|
| 李家豪 (Li Jiahao) | Lead | Backend architecture & core modules, system integration |
| 吴博雄 (Wu Boxiong) | Member | Frontend pages, UI design & interaction |
| 徐梓森 (Xu Zisen) | Member | Testing, documentation & data preparation |

Principle: **split by technical layer, refine by module.** Each member owns one track (backend / frontend / testing & docs) with clear boundaries and a shared API contract.

## 2. Detailed Responsibilities

### 李家豪 (Lead) — Backend architecture & core modules

**Architecture & design**
- Overall architecture & technology choices: embedded HTTP server in C + browser SPA + binary file storage, zero external runtime dependencies, single executable
- Data structures: 14 entity structs, fixed-length records, file header and version magic
- API contract: REST-style endpoints, JSON request/response formats, paging and sorting parameters
- Metadata-driven generic data access layer (no hand-written CRUD per entity)

**Core modules**
- `storage.c`: binary read/write, open/close, append, in-place update, atomic rewrite
- `entities.c`: entity metadata tables (field names, types, offsets, lengths)
- `db.c`: generic create/read/update/delete, filtering, global sorting, paging, batch delete, permission filtering
- `account.c`: login, session token generation and expiry checks, password change, role checks
- `business.c`: enrollment/drop, grade entry & total calculation, GPA, homework submit/grade, approvals
- `http_server.c`: HTTP parsing, route dispatch, JSON I/O, CSV export, static file serving
- `main.c`: entry point, port argument, initialization and seed accounts

**Later enhancements**
- Fixed URL query percent-decoding so Chinese name/major filters work
- CSV export with UTF-8 BOM for Excel compatibility
- Server-side global sorting and paging to support larger tables
- Read-only REST endpoints reused by the AI assistant (no extra backend endpoints required)
- Route-level write authorization and single-record visibility checks (`db_visible`)
- HTTP request reading loop honoring `Content-Length` (up to 2 MB)
- Build scripts (Makefile / build.bat / run.bat) and integration issue fixes (cJSON ordering, duplicate filtering, encoding)

### 吴博雄 — Frontend pages, UI design & interaction

**Frontend architecture**
- SPA design: `index.html` shell, `app.js` routing and state, session and local storage
- Reusable components: Calendar, TermPicker, CardSelect
- Role-based navigation rendering

**Visual design (`style.css`)**
- Premium business visual system: navy sidebar + champagne gold accents + card layout; unified palette, shadows, radii, spacing and typography
- Login page, dashboards, table pages, analytics, modals, toasts
- Motion language: fade-up, spring scale, stroke draw, breathing glow, skeleton shimmer

**Feature pages**
- Login and three role dashboards (count-up cards, quick actions, academic calendar)
- All academic/student management pages: students, teachers, classes, courses, enrollments, grades, attendance, GPA, assignments, approvals, notices, logs, analytics
- Generic CRUD table: filter suggestions, sortable headers, paging (10/20/50), batch selection, CSV export
- Forms: multi-type fields (text/number/select/date/term/card enum), validation, password change

**Advanced interaction & visualization**
- Calendar date picker, term card picker
- Hand-written SVG: donut charts, trend line chart, attendance heatmap, sparklines
- Responsive layout and mobile adaptation
- Esc close, modal focus/aria accessibility

**AI assistant (frontend) + i18n**
- Floating orb + chat panel UI, typewriter replies
- Local intent engine with real data; Chinese and English keywords and localized replies
- Web Speech API voice input; optional OpenAI-compatible endpoint
- Internationalization layer (`frontend/i18n.js`): ZH/EN dictionary, dynamic patterns, MutationObserver retranslation, language switch on login/topbar

### 徐梓森 — Testing, documentation & data

**Testing**
- Test plan: authentication boundaries, authorization isolation, business validation, CRUD boundaries, paging/sorting, persistence
- `tests/smoke_test.sh` covering 19 cases and used as the regression gate
- Browser end-to-end walkthroughs for all three roles; issue tracking and re-verification
- Frontend i18n unit tests (`frontend/tests/i18n.test.js`, 25 assertions)

**Data**
- Seed programs `seed_bulk.c` / `seed_real.c` for demo data (students, teachers, courses, classes, enrollments, grades, attendance, assignments)
- Data distribution designed to exercise charts and AI queries

**Documentation**
- Deliverables: `README.md`, `README.en.md`, `docs/设计说明.md`, `docs/用户手册.md`, `docs/实验报告.md`, `docs/分工说明.md` and English translations in `docs/en/`
- Maintains `系统大纲.md` (design decisions, progress, iterations, issue log)
- Summarizes typical issues and root causes (encoding, duplicate filtering, Chinese filter failure, etc.)

## 3. Collaboration

- **Single source of truth**: `系统大纲.md` guides design and progress; updated after each phase.
- **Contract first**: backend defines API contract before frontend integration; tests derive from it.
- **Collective decisions**: key designs (storage, permission model, iterations) confirmed together.
- **Cross coverage**: backend fixes affecting APIs inform frontend; frontend data issues go to backend; test issues enter the issue log.
- **Iteration loop**: feature → self-test → script regression → browser check → docs update.

## 4. Workload Overview

| Area | Owner | Collaboration |
|---|---|---|
| Backend architecture & core modules | 李家豪 | 徐梓森 (test verification) |
| Frontend pages, UI & interaction | 吴博雄 | 李家豪 (API integration) |
| Visualization, AI assistant, i18n (frontend) | 吴博雄 | 李家豪 (data APIs), 徐梓森 (verification) |
| Testing & regression | 徐梓森 | everyone (fixes) |
| Documentation & materials | 徐梓森 | everyone (proofreading) |

> Note: the AI assistant is a frontend local engine using real system APIs without extra dependencies; the backend only provides existing read endpoints, so its responsibility sits with frontend + integration.
