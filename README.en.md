<div align="center">
  <img src="docs/assets/banner.svg" alt="AURUM AMS — Academic Management System" width="100%">

  <br/>

  [![Build, Test & Release](https://github.com/Snowmelt-Luna/aurum-ams/actions/workflows/build.yml/badge.svg)](https://github.com/Snowmelt-Luna/aurum-ams/actions/workflows/build.yml)
  [![Release](https://img.shields.io/github/v/release/Snowmelt-Luna/aurum-ams?style=flat-square&color=c6a15b)](https://github.com/Snowmelt-Luna/aurum-ams/releases)
  ![C](https://img.shields.io/badge/C-C11-00599C?style=flat-square&logo=c&logoColor=white)
  ![Frontend](https://img.shields.io/badge/Frontend-Zero--Dependency%20SPA-c6a15b?style=flat-square)
  ![Storage](https://img.shields.io/badge/Storage-Binary%20.dat-0b2545?style=flat-square)
  ![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square&logo=windows&logoColor=white)

  <h3>A complete university academic management platform, built from scratch in C</h3>
  <p><b>Embedded HTTP server · Native SPA · Binary file persistence · Zero framework dependency · Ready to run</b></p>
  <p><a href="README.md">简体中文</a> · <a href="README.en.md"><b>English</b></a></p>
</div>

---

## ✨ Highlights

| | Highlight | Details |
|---|---|---|
| 🧱 | **Zero-dependency full stack** | A hand-written Winsock2 HTTP server in C11, a custom cJSON implementation, and a native HTML/CSS/JS SPA — no frameworks, no build step, a single `ams.exe` to run |
| 🗂️ | **Binary persistence** | 14 `.dat` files with a 40-byte header, fixed-length records, auto-increment IDs, and `.tmp` atomic rewrite; fully loaded into memory at startup |
| 🛡️ | **Role-based access control** | Administrator / Teacher / Student; three layers — authentication, route authorization, row-level filtering; write operations are role-checked, students are pinned to their own data |
| 📊 | **Hand-written SVG charts** | Donut charts (grades / GPA / gender), term trend line chart, attendance heatmap, and sparklines — no chart library |
| 🤖 | **AI assistant** | Natural-language Q&A over real system data, one-sentence actions, academic performance reports, Web Speech voice input, and a configurable OpenAI-compatible endpoint |
| ⚙️ | **Engineering-ready** | GitHub Actions: build + 19 API regression tests + tag-driven releases with a portable zip bundle |
| 🌐 | **i18n (ZH / EN) + multilingual docs** | One-click language switch (login page & top bar); live DOM retranslation via dictionary + patterns + MutationObserver; English README and `docs/en/` translations; Node unit tests for i18n |

> **Aurum** is Latin for "gold" — reflecting the navy-and-champagne visual identity and the goal of turning messy academic administration into a refined, reliable product.

## 🏗️ Architecture

```mermaid
flowchart LR
    subgraph Browser["Browser · Native SPA (no framework)"]
        UI["index.html / style.css / app.js<br/>routing · state · components · forms"]
        I18N["i18n.js<br/>ZH/EN dictionary · live DOM translation"]
        VIZ["Hand-written SVG charts"]
        AI["AI assistant · local rule engine"]
    end

    subgraph Backend["C11 backend · ams.exe"]
        HTTP["http_server.c<br/>Winsock2 HTTP · routing · authz · CSV · static files"]
        ACC["account.c<br/>login · session expiry"]
        BIZ["business.c<br/>enroll · grades · GPA · approvals · homework · stats"]
        DB["db.c · entities.c<br/>generic CRUD · filter/sort/page · row filter"]
        STO["storage.c<br/>Store dynamic array · atomic rewrite"]
    end

    subgraph Data["Binary persistence"]
        DAT[("backend/data/*.dat<br/>40B header + fixed records")]
    end

    UI -->|"fetch JSON · X-Session-Id"| HTTP
    I18N --- UI
    VIZ --- UI
    AI --- UI
    HTTP --> ACC
    HTTP --> BIZ
    HTTP --> DB
    ACC --> STO
    BIZ --> STO
    DB --> STO
    STO <--> DAT
```

**Request flow**: the browser sends `fetch` requests with `X-Session-Id` → the server reads the full HTTP request (honoring `Content-Length`) → authentication and role checks → business rules / generic CRUD → in-memory array updates and atomic `.dat` rewrite → unified JSON response.

## 🚀 Quick Start

**Requirements**: Windows 10/11 (or MSYS2 MinGW-w64).

### Option A — Download and run (recommended)

Download `ams-windows-x64.zip` from [Releases](https://github.com/Snowmelt-Luna/aurum-ams/releases) and unzip:

```bash
cd backend
./ams.exe 8080
```

Or double-click `backend/run.bat`. Then open <http://127.0.0.1:8080/>.

### Option B — Build from source

```bash
cd backend
gcc -std=c11 -Wall -O2 -o ams.exe \
    main.c cjson.c storage.c entities.c db.c account.c business.c http_server.c -lws2_32
./ams.exe 8080
```

You can also use `make` or `build.bat`. The frontend lives in `frontend/` at the repo root; when the backend runs from `backend/` it resolves static files via `../frontend` automatically.

### Demo accounts

| Role | Username | Password |
|---|---|---|
| Administrator | `admin` | `admin123` |
| Teacher | `t101` | `tea123456` |
| Student | `20261001` | `stu123456` |

> The login page has quick-fill demo account buttons.

## 🧩 Features

<table>
<tr><th align="left">Area</th><th align="left">Capabilities</th></tr>
<tr><td><b>Academic administration</b></td><td>Students / teachers / classes / courses / enrollments; full CRUD, field filters, server-side global sorting, pagination, batch delete, CSV export</td></tr>
<tr><td><b>Academic core</b></td><td>Grade entry (coursework 40% + final 60% → automatic total, grade-point conversion), credit-weighted GPA with detail table, attendance, assignment publish/submit/grade, student request approvals</td></tr>
<tr><td><b>Information center</b></td><td>Notices (detail modal), activity logs (admin only), analytics (grade/GPA/gender donut charts, term trend, attendance heatmap)</td></tr>
<tr><td><b>AI assistant</b></td><td>GPA lookup (name → student ID), failed-course counts, average score, gender ratio, GPA ranking, teacher/course/class stats, performance report, one-sentence filtering, voice input — Chinese &amp; English queries</td></tr>
<tr><td><b>Productivity</b></td><td>Global search, calendar date picker, term card picker, card-based enum selector, transcript printing, CSV export of the current view, live form validation, session countdown warning</td></tr>
<tr><td><b>Experience</b></td><td>Premium business visual system (navy + champagne gold), SVG icon set, fade/slide/glow/skeleton animations, responsive drawer &amp; mobile layout, print styles, Esc/aria accessibility, ZH/EN language switch</td></tr>
</table>

## 🔐 Permissions & Security

- **Authentication**: login issues a session `sid`; requests carry `X-Session-Id`; missing/expired sessions return 401.
- **Authorization (routes)**: administrators have full access; teachers can read/write academic entities but cannot write accounts/logs/sessions/teachers/classes; students are read-only and may only write their own requests, enrollments, and homework submissions.
- **Row-level filtering (data)**: students only see records matching their `sno`; teachers see grades/attendance/assignments/courses scoped to their courses; single-record reads/writes are checked as well.
- **Hardening**: password field masking, frontend output escaping (XSS), URL percent-decoding for Chinese filters, frontend assets decoupled from the backend folder.

| Capability | Administrator | Teacher | Student |
|---|:---:|:---:|:---:|
| Accounts / logs / sessions | ✅ | ❌ | ❌ |
| Students / courses / enrollments / grades / attendance / homework / approvals / notices | ✅ all | ✅ academic entities (partially course-scoped) | 👁️ own data / read-only |
| Submit request / homework / enrollment | ✅ | — | ✅ own only |
| Analytics | ✅ | aggregate API allowed (page admin-only) | ❌ |

## 📁 Repository Layout

```
.
├── README.md                  # Project overview (Chinese)
├── README.en.md               # Project overview (English)
├── 系统大纲.md                # Design decisions & development log (Chinese)
├── .github/workflows/build.yml # CI: build + tests + i18n unit tests + tag releases
├── frontend/                  # Frontend (native HTML/CSS/JS SPA)
│   ├── index.html             # Page shell (login / app shell / modal / AI panel)
│   ├── style.css              # Design system (theme / components / motion / responsive / print)
│   ├── app.js                 # Routing, state, API wrapper, views, AI engine (ZH/EN intents)
│   ├── i18n.js                # Lightweight i18n: ZH→EN dictionary + patterns + DOM observer
│   └── tests/i18n.test.js     # i18n unit tests (Node)
├── backend/                   # C11 backend
│   ├── *.c / *.h              # common/cjson/storage/entities/db/account/business/http_server/main
│   ├── Makefile / build.bat / run.bat
│   ├── ams.exe                # Prebuilt Windows x64 executable
│   ├── data/                  # Demo data (14 .dat files)
│   └── tests/smoke_test.sh    # 19 API regression tests
└── docs/                      # Course deliverables
    ├── assets/banner.svg      # README banner
    ├── 设计说明.md             # Design (Chinese)
    ├── 用户手册.md             # User manual (Chinese)
    ├── 实验报告.md             # Experiment report (Chinese)
    ├── 分工说明.md             # Team division (Chinese)
    └── en/                    # English docs
        ├── Design.md
        ├── UserManual.md
        ├── ExperimentReport.md
        └── TeamDivision.md
```

## 🧪 Testing

```bash
cd backend
./ams.exe 8080 &
bash tests/smoke_test.sh 8080
```

Expected: **PASS=19 FAIL=0** (authentication 3, authorization 5, business rules 4, CRUD boundaries 6, persistence 1).

Frontend i18n unit tests (Node):

```bash
node frontend/tests/i18n.test.js
```

Expected: **PASS=25 FAIL=0**.

## ⚙️ CI / CD

Workflow: [`.github/workflows/build.yml`](.github/workflows/build.yml)

- **Build & test**: on every push / PR, run i18n unit tests, then build `ams.exe` on `windows-latest` with MSYS2 UCRT64 MinGW-w64, start the server, run all 19 API regression tests, and upload `ams.exe` as an artifact.
- **Release**: pushing a `v*` tag (e.g. `v1.0.0`) creates a GitHub Release with:
  - `ams-windows-x64.zip` — ready-to-run portable bundle (`backend/ams.exe`, `backend/data/`, `frontend/`, `run.bat`, `README.md`);
  - `ams.exe` — standalone server binary.

```bash
git tag v1.0.1
git push origin v1.0.1
```

## 📚 Documentation

| Document | Description |
|---|---|
| [Design (English)](docs/en/Design.md) | Architecture, data structures, modules, API, business rules, frontend system, security, i18n |
| [User Manual (English)](docs/en/UserManual.md) | Requirements, role guides, AI assistant, language switch, general operations |
| [Experiment Report (English)](docs/en/ExperimentReport.md) | Purpose, principles, steps, results, issues & fixes, iterations, summary |
| [Team Division (English)](docs/en/TeamDivision.md) | Team, module-level responsibilities, collaboration, workload |
| [设计说明](docs/设计说明.md) · [用户手册](docs/用户手册.md) · [实验报告](docs/实验报告.md) · [分工说明](docs/分工说明.md) | Chinese versions |
| [系统大纲](系统大纲.md) | Full development log (Chinese) |

## 👥 Team

| Member | Role | Responsibilities |
|---|---|---|
| 李家豪 (Li Jiahao) | Lead | Backend architecture & core modules (storage / CRUD / auth / business rules / HTTP server / API contract) |
| 吴博雄 (Wu Boxiong) | Member | Frontend pages, UI & interaction (SPA, visual system, pickers, data visualization, AI assistant UI, i18n UI) |
| 徐梓森 (Xu Zisen) | Member | Testing, documentation & data (regression tests, end-to-end verification, seed data, deliverables, English docs) |

## 📌 Data Notes

- On first run the backend uses the bundled demo data in `backend/data/` (≈200 students, 50 teachers, 100 courses, 999 enrollments, 799 grades, etc.) — no separate initialization needed.
- To reset, delete `backend/data/` and run `seed_bulk.exe` (bulk demo data) or `seed_real.exe` (minimal data), then start `ams.exe`.
- Fixed-length binary storage truncates overly long text (e.g. notice content > 1024 bytes); see [Design · Known limitations](docs/en/Design.md).

---

<div align="center">
  <sub>If this project helps you, consider leaving a ⭐ Star · Built with C11 &amp; Vanilla JS</sub>
</div>
