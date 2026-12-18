<div align="center">
  <img src="docs/assets/banner.svg" alt="AURUM AMS — Academic Management System" width="100%">

  <br/>

  [![Build, Test & Release](https://github.com/Snowmelt-Luna/aurum-ams/actions/workflows/build.yml/badge.svg)](https://github.com/Snowmelt-Luna/aurum-ams/actions/workflows/build.yml)
  [![Release](https://img.shields.io/github/v/release/Snowmelt-Luna/aurum-ams?style=flat-square&color=c6a15b)](https://github.com/Snowmelt-Luna/aurum-ams/releases)
  ![C](https://img.shields.io/badge/C-C11-00599C?style=flat-square&logo=c&logoColor=white)
  ![Frontend](https://img.shields.io/badge/Frontend-Zero--Dependency%20SPA-c6a15b?style=flat-square)
  ![Storage](https://img.shields.io/badge/Storage-Binary%20.dat-0b2545?style=flat-square)
  ![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square&logo=windows&logoColor=white)

  <h3>用 C 语言从零构建的完整大学教务平台</h3>
  <p><b>内嵌 HTTP 服务 · 原生单页应用 · 二进制文件持久化 · 零框架依赖 · 开箱即用</b></p>
  <p><a href="README.md"><b>简体中文</b></a> · <a href="README.en.md">English</a></p>
</div>

---

## ✨ 项目亮点

| | 亮点 | 说明 |
|---|---|---|
| 🧱 | **零依赖全栈** | C11 手写 Winsock2 HTTP 服务 + 自实现 cJSON + 原生 HTML/CSS/JS SPA，无框架、无构建、单个 `ams.exe` 即可运行 |
| 🗂️ | **二进制持久化** | 14 类实体独立 `.dat` 文件，40 字节文件头 + 定长记录 + 自增主键 + `.tmp` 原子回写，启动全量载入内存 |
| 🛡️ | **三角色权限体系** | 管理员 / 教师 / 学生；认证 → 路由授权 → 行级过滤三层模型，写操作按角色校验，学生数据强制本人 |
| 📊 | **纯手写 SVG 可视化** | 环形图（成绩/绩点/性别分布）、学期趋势折线、考勤热力图、指标卡迷你趋势线，零图表库 |
| 🤖 | **AI 智能助手** | 基于系统真实数据的自然语言问答、一句话办事、学情分析报告、Web Speech 语音输入，预留 OpenAI 兼容接口 |
| ⚙️ | **工程化交付** | GitHub Actions 自动构建 + 19 项 API 回归测试 + 标签自动发版，Release 附带可直接运行的便携包 |
| 🌐 | **中英双语（i18n）+ 多语言文档** | 登录页与顶栏一键切换 简体中文 / English，界面文案实时重译（词典 + 模式匹配 + DOM 观察器）；提供 `README.en.md` 与 `docs/en/` 英文文档，含 i18n 单元测试 |

> **Aurum** 取拉丁语「金」之意 —— 呼应系统沉稳藏青与香槟金的商务视觉，也寓意把繁杂教务打磨成一套精致、可靠的产品。

## 🏗️ 系统架构

```mermaid
flowchart LR
    subgraph Browser["浏览器 · 原生 SPA（零框架）"]
        UI["index.html / style.css / app.js<br/>路由 · 状态 · 组件 · 表单"]
        VIZ["手写 SVG 图表"]
        AI["AI 助手 · 本地规则引擎"]
    end

    subgraph Backend["C11 后端 · ams.exe"]
        HTTP["http_server.c<br/>Winsock2 HTTP · 路由 · 权限 · CSV · 静态资源"]
        ACC["account.c<br/>登录认证 · 会话过期"]
        BIZ["business.c<br/>选课 · 成绩 · GPA · 审批 · 作业 · 统计"]
        DB["db.c · entities.c<br/>通用 CRUD · 筛选排序分页 · 行级过滤"]
        STO["storage.c<br/>Store 动态数组 · 原子回写"]
    end

    subgraph Data["二进制持久化"]
        DAT[("backend/data/*.dat<br/>40B 文件头 + 定长记录")]
    end

    UI -->|"fetch JSON · X-Session-Id"| HTTP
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

**请求流转**：浏览器 `fetch` 携带 `X-Session-Id` → 后端解析 HTTP 报文（按 `Content-Length` 完整读取）→ 认证与角色校验 → 业务规则/通用 CRUD → 内存数组操作并原子回写 `.dat` → 统一 JSON 响应。

## 🚀 快速开始

**环境要求**：Windows 10/11（或安装 MSYS2 MinGW-w64 的环境）。

### 方式一：下载即用（推荐）

前往 [Releases](https://github.com/Snowmelt-Luna/aurum-ams/releases) 下载 `ams-windows-x64.zip`，解压后：

```bash
cd backend
./ams.exe 8080
```

或直接双击 `backend/run.bat`。浏览器打开 <http://127.0.0.1:8080/>。

### 方式二：源码编译

```bash
cd backend
gcc -std=c11 -Wall -O2 -o ams.exe \
    main.c cjson.c storage.c entities.c db.c account.c business.c http_server.c -lws2_32
./ams.exe 8080
```

也可使用 `make` 或 `build.bat`。前端位于项目根 `frontend/`，后端从 `backend/` 启动时会自动按 `../frontend` 解析。

### 演示账号

登录页提供「演示账号」快捷按钮，一键填充。

| 角色 | 账号 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 教师 | `t101` | `tea123456` |
| 学生 | `20261001` | `stu123456` |

## 🧩 功能全景

<table>
<tr><th align="left">领域</th><th align="left">能力</th></tr>
<tr><td><b>教务管理</b></td><td>学生 / 教师 / 班级 / 课程 / 选课管理；完整增删改查、字段筛选、服务端全局排序、分页、批量删除、CSV 导出</td></tr>
<tr><td><b>学业核心</b></td><td>成绩录入（平时 40% + 期末 60% 自动总评，分段换算绩点）、学分加权 GPA 与成绩明细、考勤记录、作业发布/提交/批改、学生申请审批流转</td></tr>
<tr><td><b>信息中心</b></td><td>通知公告（详情弹窗）、操作日志（仅管理员）、统计报表（成绩/绩点/性别分布环形图、学期趋势折线、考勤热力图）</td></tr>
<tr><td><b>智能助手</b></td><td>绩点查询（支持姓名→学号）、不及格统计、平均分、性别比例、绩点排名、教师/课程/班级统计、学情分析报告、一句话筛选办事、语音输入</td></tr>
<tr><td><b>高效交互</b></td><td>全局搜索、日历日期选择器、学期卡片选择器、卡片式枚举选择、成绩单打印、CSV 跟随筛选导出、表单实时校验、会话倒计时提醒</td></tr>
<tr><td><b>界面体验</b></td><td>高端商务风视觉体系（藏青 + 香槟金）、SVG 线性图标库、淡入上滑/呼吸光晕/骨架屏动效、响应式抽屉与移动端适配、打印样式、Esc 与 aria 无障碍细节</td></tr>
</table>

## 🔐 权限与安全

- **认证**：登录下发会话 `sid`，请求携带 `X-Session-Id`；无会话返回 401，会话按过期时间自动失效。
- **授权（路由层）**：管理员全权；教师可读写教学业务实体，不可触碰账号/日志/会话/教师/班级写入；学生只读，写操作仅限本人申请、本人选课与本人作业提交。
- **行级过滤（数据层）**：学生查询按 `sno` 仅见本人数据；教师按所授课程过滤成绩/考勤/作业/课程；单条读写同样做可见性校验。
- **细节防护**：密码字段脱敏、前端输出转义防 XSS、URL percent-decoding 支持中文筛选、静态资源目录与后端解耦。

| 能力 | 管理员 | 教师 | 学生 |
|---|:---:|:---:|:---:|
| 账号 / 日志 / 会话 | ✅ | ❌ | ❌ |
| 学生 / 课程 / 选课 / 成绩 / 考勤 / 作业 / 审批 / 通知 | ✅ 全部 | ✅ 教学业务可写，部分按所授过滤 | 👁️ 仅本人相关 / 只读 |
| 提交申请 / 提交作业 / 选课 | ✅ | — | ✅ 仅限本人 |
| 统计报表 | ✅ | 聚合分析接口可用（页面仅管理员） | ❌ |

## 📁 目录结构

```
.
├── README.md                  # 项目说明（简体中文）
├── README.en.md               # Project overview (English)
├── 系统大纲.md                # 系统设计、开发全过程与迭代记录
├── .github/workflows/build.yml # CI：构建 + 回归 + i18n 单测 + 标签自动发版
├── frontend/                  # 前端（原生 HTML/CSS/JS 单页应用）
│   ├── index.html             # 页面骨架（登录页 / 应用外壳 / 模态 / AI 面板）
│   ├── style.css              # 设计体系（配色 / 组件 / 动效 / 响应式 / 打印 / 语言切换）
│   ├── app.js                 # 路由、状态、API 封装、功能页渲染、AI 引擎（中英文意图）
│   ├── i18n.js                # 轻量国际化：中英词典 + 动态模式 + DOM 自动重译
│   └── tests/i18n.test.js     # i18n 纯函数单元测试（Node）
├── backend/                   # C11 后端
│   ├── *.c / *.h              # common/cjson/storage/entities/db/account/business/http_server/main
│   ├── Makefile / build.bat / run.bat
│   ├── ams.exe                # 已编译可执行文件（Windows x64）
│   ├── data/                  # 预置演示数据（14 个 .dat）
│   └── tests/smoke_test.sh    # 19 项 API 边界与回归测试
└── docs/                      # 课程交付文档
    ├── assets/banner.svg      # README 视觉横幅
    ├── 设计说明.md
    ├── 用户手册.md
    ├── 实验报告.md
    ├── 分工说明.md
    └── en/                    # English docs: Design / UserManual / ExperimentReport / TeamDivision
```

## 🧪 测试

```bash
cd backend
./ams.exe 8080 &
bash tests/smoke_test.sh 8080
```

预期结果：**PASS=19 FAIL=0**。

| 类别 | 用例数 | 覆盖点 |
|---|---:|---|
| 认证边界 | 3 | 错误密码拒绝、空账号拒绝、无会话 401 |
| 权限隔离 | 5 | 学生/教师越权 403、日志仅管理员、密码脱敏 |
| 业务校验 | 4 | 重复选课、课程不存在、缺参数、GPA 计算 |
| CRUD 边界 | 6 | 新增 / 按 ID 查询 / 更新 / 不存在 ID / 删除 / 删除后查询 |
| 持久化 | 1 | 14 个数据文件落盘 |

前端国际化单元测试（Node）：

```bash
node frontend/tests/i18n.test.js
```

预期结果：**PASS=25 FAIL=0**。

## ⚙️ 自动构建与发布

工作流：[`.github/workflows/build.yml`](.github/workflows/build.yml)

- **自动构建**：每次 push / PR，在 `windows-latest` + MSYS2 UCRT64 MinGW-w64 下编译后端，运行全部 19 项接口回归测试，并上传 `ams.exe` 作为 Artifact。
- **自动发布**：推送 `v*` 标签（如 `v1.0.0`）自动创建 GitHub Release，附带：
  - `ams-windows-x64.zip` —— 可直接运行的便携包（`backend/ams.exe`、`backend/data/`、`frontend/`、`run.bat`、`README.md`）；
  - `ams.exe` —— 单独的后端可执行文件。

```bash
git tag v1.0.1
git push origin v1.0.1
```

## 📚 文档导航

| 文档 | 内容 |
|---|---|
| [设计说明](docs/设计说明.md) | 系统架构、数据结构、模块划分、API 设计、业务规则、前端设计体系、安全措施 |
| [用户手册](docs/用户手册.md) | 运行环境、三角色操作指引、AI 助手使用、通用操作 |
| [实验报告](docs/实验报告.md) | 实验目的、原理、步骤、结果、问题与解决、迭代过程、总结 |
| [分工说明](docs/分工说明.md) | 小组构成、按模块的分工明细、协作方式、工作量分布 |
| [系统大纲](系统大纲.md) | 系统设计决策与开发全过程记录 |

## 👥 开发团队

| 成员 | 角色 | 主要负责 |
|---|---|---|
| 李家豪 | 组长 | 后端架构与核心模块（存储 / CRUD / 认证 / 业务规则 / HTTP 服务 / API 契约） |
| 吴博雄 | 组员 | 前端页面、UI 视觉与交互（SPA 架构、视觉体系、选择器组件、数据可视化、AI 助手前端） |
| 徐梓森 | 组员 | 测试、文档与数据（回归测试脚本、端到端实测、种子数据、交付文档） |

> 分工以技术层为主线、按功能模块细化，详见 [docs/分工说明.md](docs/分工说明.md)。

## 📌 数据说明

- 首次运行自动使用 `backend/data/` 中的预置演示数据（约 200 学生、50 教师、100 课程、999 条选课、799 条成绩等），无需初始化。
- 如需重置数据，删除 `backend/data/` 后运行 `seed_bulk.exe`（批量演示数据）或 `seed_real.exe`（精简数据），再启动 `ams.exe`。
- 二进制定长存储会截断超长文本（如通知正文 >1024 字节）；更多边界见 [设计说明 · 已知限制](docs/设计说明.md)。

---

<div align="center">
  <sub>如果这个项目对你有帮助，欢迎点个 ⭐ Star · Built with C11 &amp; Vanilla JS</sub>
</div>
