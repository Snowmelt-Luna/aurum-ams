# Experiment Report

> 🌐 简体中文版：[docs/实验报告.md](../实验报告.md)

## Design and Implementation of a University Academic Management System

> Course: C Programming Course Design
> Team: 李家豪 (lead), 吴博雄, 徐梓森
> Date: December 2026

---

## 1. Objectives

1. Apply C structs, pointers, dynamic memory, file I/O and modular design to build a realistic management information system.
2. Master **binary file persistence**: fixed-length records, file headers, atomic rewrite — and understand the trade-offs versus relational databases.
3. Learn **network programming basics** by implementing a lightweight HTTP server from scratch on raw sockets, understanding HTTP message structure and the client–server model.
4. Practice **frontend–backend separation**: a C backend exposes JSON APIs; a native web frontend calls them with `fetch`, understanding REST contracts and state management.
5. Build **data visualizations** (hand-written SVG) and an **intelligent assistant** on the frontend, exploring how far a "zero-dependency frontend" can go.
6. Develop teamwork and engineering habits across requirements → design → coding → integration → testing → documentation → iteration.

## 2. Environment

| Item | Configuration |
|---|---|
| OS | Windows 11 |
| Compiler | GCC (x86_64-w64-mingw32 / MinGW-w64) |
| Backend | C11 (`-std=c11 -Wall -O2`) |
| Frontend | Native HTML5 / CSS3 / JavaScript (ES6+), zero framework |
| JSON | cJSON (single-file integration) |
| Browser | Chrome / Edge |
| Storage | Binary files (`.dat`) |
| Tools | Git / GCC command line (Makefile, build.bat), GitHub Actions |

## 3. Principles

### 3.1 Overall architecture

A **B/S architecture**: the browser runs a native JS SPA; the C program runs an embedded Winsock2 HTTP server on a local port; they communicate over HTTP + JSON. All data is persisted by the C backend in binary files. "C backend + browser UI" leverages C for memory/file operations while avoiding C GUI complexity.

### 3.2 Binary storage

Each entity has a `.dat` file: a 40-byte header followed by fixed-length records.

- **Header** (40 bytes): magic `AMSDAT01`, version, record count, auto-increment ID counter.
- **Fixed-length records**: theoretically addressable by `header + index × sizeof(struct)`; the current implementation loads everything into memory at startup and searches linearly, and deletion uses `memmove` to keep records contiguous.
- **Atomic rewrite**: write `.tmp`, then replace, preventing corruption on mid-write crash.
- Compared to an RDBMS: zero dependencies and portable single files, suitable for coursework scale; lacks indexes and concurrency control.

### 3.3 HTTP server

The backend creates a TCP socket with Winsock2, binds, listens, and parses requests:

1. **Request line**: method and path.
2. **Headers**: read `Content-Length`, `X-Session-Id`, etc. (case-insensitive, header region only).
3. **Body**: loop `recv` until `Content-Length` bytes arrive (with a 2 MB cap), then parse with cJSON.

Requests are dispatched by path prefix: authentication endpoints verify credentials and issue session IDs; generic CRUD endpoints mutate in-memory arrays and atomically rewrite files; business endpoints (enroll, grades, approvals) enforce rules. Responses are JSON with CORS headers.

### 3.4 Access control

Three layers: **authentication + authorization + row filtering**:

- **Authentication**: login issues a session `sid`; subsequent requests carry `X-Session-Id`; missing sessions return 401.
- **Authorization (routes)**: role checks reject forbidden APIs with 403 (e.g. students cannot access logs). Write operations are also role-checked: students may only create their own pending requests and submit their own homework/enrollments; teachers cannot write accounts/logs/sessions/teachers/classes.
- **Row filtering (data)**: students' results are filtered by `sno === own`; teachers see grades/attendance/assignments/courses scoped to courses they teach; single-record reads/writes are also visibility-checked.

### 3.5 Data visualization

Hand-written SVG without chart libraries:

- **Donut**: `<circle>` with `stroke-dasharray` / `stroke-dashoffset` per segment, animated stroke growth.
- **Line chart**: computed points → `<path>`; dash-offset draw animation; grid and labels hand-drawn.
- **Heatmap**: date cells with five density levels.

### 3.6 AI assistant

The default local rule engine matches intent keywords and queries real system APIs, composing answers (e.g. "X's GPA" → look up student by name → aggregate grade points). An **OpenAI-compatible endpoint** (`AI_CONFIG`) is reserved for a real model. The engine supports Chinese and English queries and localizes replies when the UI language is English.

### 3.7 Internationalization (i18n)

A lightweight client-side i18n layer (`frontend/i18n.js`) stores ZH→EN dictionaries and dynamic patterns, translates DOM text/attributes at runtime, watches async rendering via `MutationObserver`, and restores originals when switching back to Chinese. Language toggles live on the login card and top bar; data cells, AI bubbles and notice bodies are excluded. English documentation (`README.en.md`, `docs/en/`) mirrors the Chinese docs.

## 4. Steps

1. **Requirements**: reference a real academic system's menu to define scope and the three-role model.
2. **Design**: architecture, data structures, API endpoints, module split and phases (`系统大纲.md`).
3. **Data structures**: 14 structs + file header + Store load/save/grow.
4. **Backend**: cJSON, generic CRUD, authentication, business rules, HTTP server, main program.
5. **Frontend**: login page, role dashboards and feature pages, business visual system.
6. **Integration**: browser testing of all three roles; fixed permission filtering, missing fields, encoding issues.
7. **Testing**: API boundary test script (19 cases) and restart persistence verification.
8. **Enhancement iterations**:
   - **Visual & UX**: palette, card layouts, motion language, SVG icon set;
   - **Advanced pickers**: calendar, term cards, enum card selector;
   - **Data visualization**: donut, trend line, attendance heatmap, sparklines;
   - **AI assistant**: chat UI, local engine, one-sentence actions, voice input;
   - **Robustness & details**: Chinese filter decoding fix, CSV export of current view, form validation, global search, printing, error/retry states, responsive & accessibility;
   - **i18n & engineering**: ZH/EN runtime switch, English docs, GitHub Actions CI and tag releases.
9. **Documentation**: README (ZH/EN), design, user manual, experiment report, team division.

## 5. Results

### 5.1 Implemented features

| Area | Contents |
|---|---|
| Roles & permissions | three roles, sessions, route authorization, row-level filtering, write permission checks |
| Business management | students / teachers / classes / courses / enrollments / grades / attendance / assignments / approvals / notices |
| Computation | grade total & point, credit-weighted GPA, enrollment credit cap |
| Visualization | donut, trend line, attendance heatmap, sparklines |
| AI assistant | data Q&A, one-sentence actions, performance report, voice input |
| UX | calendar/term/card pickers, global search, printing, CSV export, paging & batch ops |
| i18n & CI | ZH/EN live switch, English docs, Actions build + 19 tests + release bundles |

### 5.2 Test results

`tests/smoke_test.sh`: **19/19 passed**.

| Category | Cases | Coverage | Result |
|---|---|---|---|
| Authentication boundaries | 3 | wrong password, empty credentials, no-session 401 | all pass |
| Authorization isolation | 5 | student/teacher 403 on admin APIs, logs admin-only, password masking | all pass |
| Business validation | 4 | duplicate enrollment, missing course, missing params, GPA | all pass |
| CRUD boundaries | 6 | add / get by ID / update / nonexistent ID / delete / get after delete | all pass |
| Persistence | 1 | 14 `.dat` files on disk | all pass |

- **Restart persistence**: students, grades (total & point) and logs survive restart.
- **Browser end-to-end**: login, queries, CRUD, AI Q&A, global search, notice modal, transcript printing verified for all three roles.
- **Frontend i18n unit tests**: 25 assertions pass (`node frontend/tests/i18n.test.js`), plus jsdom DOM translation checks during development.

### 5.3 Key issues & fixes

| # | Symptom | Root cause | Fix |
|---|---|---|---|
| 1 | Login response missing fields | cJSON linked-list insert used head insertion, overwriting middle nodes | switched to tail insertion |
| 2 | Admin log list empty | duplicate permission filtering in data and HTTP layers, mutually exclusive | authorization unified at route layer; data layer only row filtering |
| 3 | Students could query all grades | empty row-filter condition meant no filtering | explicit `sno` filtering for students |
| 4 | Potential crash writing struct metadata | `name/file` were pointers but written via `snprintf` | changed to fixed-size char arrays |
| 5 | **Chinese filter always empty** | `get_query()` kept `%XX` raw bytes | added `url_decode()` percent-decoding |
| 6 | **Views did not refresh when switching pages** | template referenced `cols` before its declaration (JS TDZ error) failed innerHTML update | moved `cols` / `formFields` declarations before template |
| 7 | AI reply showed `<b>` literally | typewriter inserted plain text via `insertAdjacentText` | type plain text then render full HTML when done |
| 8 | "GPA ranking" mistaken for single-person GPA | intent branch order | moved ranking check ahead of GPA lookup |
| 9 | CSV export ignored filters | frontend called full backend export | export generated from the current filtered/paged view |
| 10 | Duplicate buttons in reminder modal | notice detail reused form footer | hide Cancel per scenario |
| 11 | Teacher couldn't see assignments they published | teacher field used username (`t101`) but filtering compared staff ID (`T101`) | publish with `me.ref_str` staff ID |
| 12 | Write APIs lacked role checks; per-ID read could leak | generic CRUD had no write authorization / single-record visibility checks | route-layer write policy, forced own data for students, `db_visible()` checks |
| 13 | Request bodies >8 KB or split across packets truncated | single `recv` without `Content-Length` loop | loop until header+body complete (2 MB cap) |

### 5.4 Iteration process (excerpt)

The project continued after functional completion: Chinese filter fix, visualisation system upgrade, AI assistant, UX details, responsive layout, i18n, CI/release automation. Each iteration ran the regression script; final result stayed 19/19.

## 6. Summary

**Technical takeaways**

1. **Beyond the console**: a raw-socket HTTP server behind a web frontend made HTTP messages, dispatch and B/S architecture concrete.
2. **Persistence engineering**: fixed-length records + header + atomic rewrite explain why databases are designed the way they are, and expose their limits on indexing/concurrency.
3. **Zero-dependency frontend**: hand-written SVG charts, componentized pickers, and a rule-based assistant show what native browser APIs can do.
4. **Debugging method**: minimal instrumentation (document.title/DOM markers) traced hidden bugs (URL decoding, JS TDZ) to root causes rather than guesses.

**Engineering & collaboration**: three members split backend / frontend / testing-docs around one API contract; each change went through develop → self-test → regression → browser check → docs.

**Limitations & future work**: finer per-course filtering for teacher-side enrollments/submissions/requests, enrollment time-conflict detection, real LLM + richer school knowledge base, thread pool and file locks for concurrency. Acceptable for a course project with clear room for growth.

Overall, the project delivered a complete, polished academic management system and walked the full software engineering cycle: design—implementation—testing—iteration—delivery.

## 7. References

1. *The C Programming Language* (Kernighan & Ritchie)
2. cJSON documentation (https://github.com/DaveGamble/cJSON)
3. Winsock2 networking documentation (Microsoft Learn)
4. RFC 7230 / RFC 9112 — HTTP/1.1 message syntax
5. MDN Web Docs: Fetch API, SVG, Web Speech API
6. Guangzhou University Teaching Integrated Information Service Platform (menu reference)
