# User Manual

> 🌐 简体中文版：[docs/用户手册.md](../用户手册.md)

## 1. Requirements

- Windows, a modern browser (Chrome / Edge, latest recommended).
- The prebuilt `backend/ams.exe` (or build it as described in README).

## 2. Start the System

```bash
cd backend
./ams.exe 8080
```

Open <http://127.0.0.1:8080/> to reach the login page.

## 3. Login

Enter username and password and click **Sign In**. You can also click a demo account chip to fill the form:

| Role | Username | Password |
|---|---|---|
| Administrator | `admin` | `admin123` |
| Teacher | `t101` | `tea123456` |
| Student | `20261001` | `stu123456` |

After login the sidebar shows the features available to your role, and the top bar shows your role badge and a **session countdown** (turns red and warns within the last 5 minutes).

## 4. Common Operations

### 4.1 Global search

Type a student ID, name, course code, course name, or notice title in the top bar; the dropdown lists matches labelled Student / Course / Notice; click to jump and locate.

### 4.2 List pages

- **Filter**: enter a field (or pick from suggestions) and a value, click Search; Reset restores everything.
- **Sort**: click a sortable header to sort ascending/descending (server-side global sort).
- **Paging**: choose 10 / 20 / 50 rows per page and navigate.
- **Batch**: tick rows or Select page; the toolbar shows "N selected"; Delete selected asks for confirmation.
- **Export**: Export CSV downloads the current filtered/paged view (UTF-8 BOM for Excel).
- **Long text**: ellipsis in cells with full text on hover.

### 4.3 Add / Edit / Delete

- Click "+ Add XX" or a row's Edit to open the form.
- Asterisks mark required fields; student ID (8 digits), phone (11 digits), email, course code etc. are validated live.
- Date fields open a calendar, term fields open term cards, enum fields open card selectors.
- Deleting requires confirmation.

### 4.4 Change password / Sign out

The bottom-left **Change password** lets you update your own password; **Sign out** ends the session.

### 4.5 Switch between Chinese and English

- A language button (`EN` / `中文`) is at the top-right of the login card and the top bar. Click to toggle between Simplified Chinese and English.
- The whole UI retranslates live without reload: nav, titles, buttons, table headers, forms, toasts and AI replies. The choice is saved in the browser, and `?lang=en` forces English directly.
- Table data (student IDs, names, course names) and notice bodies are never translated.

## 5. Administrator Features

- **Dashboard**: stat cards (count-up + sparklines), quick actions, academic calendar marking assignment deadlines (click to filter).
- **Students / Teachers / Classes / Courses**: full CRUD with the common operations above.
- **Enrollments**: view all enrollments, drop courses.
- **Grades**: enter grades (student ID, course code, term, coursework, final) with automatic total and grade point; list shows course names; print support.
- **Attendance**: record attendance.
- **Approvals**: review student requests; Approve or Reject with comments.
- **Notices**: publish/edit; "View" opens a detail modal.
- **Activity Log**: logins and key actions are recorded; admin only.
- **Analytics**: donut charts (grade / GPA / gender), term score trend line, attendance heatmap, metric sparklines.

## 6. Teacher Features

- **Dashboard**: teacher shortcuts and academic calendar.
- **Grades**: enter and view grades; printing supported.
- **Assignments**: publish assignments (course code, title, deadline); grade submissions with score and comment.
- **Approvals**: review student requests.
- **Attendance**: record and view attendance.
- **Notices**: view notice details (read-only).

> Teachers cannot access class management, activity logs, analytics, or teacher management.

## 7. Student Features

- **Dashboard**: study-related shortcuts and academic calendar.
- **Grades**: only your own grades are shown (automatically filtered by student ID), with course names.
- **GPA Lookup**: your ID is prefilled; shows GPA, credits earned, course count, and a detail table (code / name / credits / total / point); "Print transcript" supported.
- **Assignments**: view assignments and submit content.
- **Approvals**: submit a request (transfer / make-up exam / grade void / credit recognition), view status.
- **Notices**: view notice details.

> Students cannot access full enrollment views, activity logs, or analytics.

## 8. AI Assistant

Click the glowing floating orb at bottom-right to open the chat panel.

- **Ask data questions**: e.g. "What is Chen Yutong's GPA?", "How many students failed C1001?", "Who are the top 3 by GPA?", "How many courses are there?" — English and Chinese queries are both supported when the UI is in English.
- **One-sentence actions**: e.g. "List students majoring in Computer Science" returns a table inside the chat.
- **Performance report**: ask "Generate an academic performance report" for score overview, GPA distribution, attendance and suggestions.
- **Voice input**: click the microphone button (requires browser speech recognition support).
- Top-right ↻ clears the conversation; ✕ closes the panel; Esc also closes.

> AI replies are generated from live system data and are for reference only; the default local engine works offline.

## 9. Data

On first run 14 binary `.dat` files are created in `backend/data/`. Do not edit them manually. Data persists across restarts.
