/* ============ 轻量前端国际化（i18n） ============
 * 源语言：zh-CN（代码内文案为中文原文）；目标语言：en-US
 * 方案：词典（原文 -> 译文）+ 动态模式正则，对 DOM 文本 / 占位符做运行时翻译；
 *      通过 MutationObserver 自动覆盖异步渲染内容；切换语言时恢复原文后重译。
 * 排除数据区域：表格 TD 直接文本、AI 对话气泡、通知正文、数据单元格 title 等。
 * 纯函数部分（translate / t）可在 Node 下单测，见 frontend/tests/i18n.test.js。
 */
(function (root) {
  'use strict';

  var LANG_KEY = 'ams_lang';
  var lang = 'zh';
  var started = false;
  var observer = null;

  var MONTHS = ['January', 'February', 'March', 'April', 'May', 'June',
    'July', 'August', 'September', 'October', 'November', 'December'];

  /* 中文原文 -> English */
  var DICT = {
    /* ---- 品牌 / 角色 / 登录 ---- */
    '学业管理系统 · Academic Management System': 'Academic Management System',
    '学业管理系统': 'Academic Management System',
    '管理员': 'Administrator', '教师': 'Teacher', '学生': 'Student',
    '账号': 'Username', '密码': 'Password',
    '请输入账号': 'Enter username', '请输入密码': 'Enter password',
    '登 录': 'Sign In', '演示账号：': 'Demo accounts:', '登录失败': 'Login failed',
    '退出登录': 'Sign out', '修改密码': 'Change password',
    '旧密码': 'Current password', '新密码（至少6位）': 'New password (min 6 chars)',
    '修改失败': 'Update failed', '密码修改成功': 'Password updated',
    '切换语言': 'Switch language', '切换导航': 'Toggle navigation',
    '全局搜索': 'Global search', '搜索学号/姓名/课程/通知…': 'Search ID / name / course / notice…',

    /* ---- 导航 / 模块 ---- */
    '工作台': 'Dashboard', '首页': 'Home', '列表': 'List',
    '概览': 'Overview', '教务管理': 'Academic', '教学互动': 'Teaching',
    '信息中心': 'Information', '我的学业': 'My Studies',
    '学生管理': 'Students', '教师管理': 'Teachers', '班级管理': 'Classes',
    '课程管理': 'Courses', '选课管理': 'Enrollments', '成绩管理': 'Grades',
    '考勤管理': 'Attendance', 'GPA 查询': 'GPA Lookup', '作业管理': 'Assignments',
    '审批中心': 'Approvals', '通知公告': 'Notices', '操作日志': 'Activity Log',
    '统计报表': 'Analytics', '页面不存在': 'Page not found',

    /* ---- 通用操作 / 状态提示 ---- */
    '查询': 'Search', '重置': 'Reset', '导出CSV': 'Export CSV', '批量删除': 'Delete selected',
    '全选本页': 'Select page', '新增': 'Add', '编辑': 'Edit', '删除': 'Delete', '查看': 'View',
    '保存': 'Save', '保存中...': 'Saving...', '取消': 'Cancel', '关闭': 'Close', '打印': 'Print',
    '筛选': 'Filter', '全部': 'All', '重试': 'Retry', '退课': 'Drop', '选课': 'Enroll',
    '批改': 'Grade', '提交': 'Submit', '通过': 'Approve', '驳回': 'Reject',
    '新增成功': 'Created', '新增失败': 'Create failed', '保存成功': 'Saved', '保存失败': 'Save failed',
    '已删除': 'Deleted', '删除失败': 'Delete failed', '请确认': 'Confirm', '确认删除': 'Confirm delete',
    '确定要删除这条记录吗？此操作不可撤销。': 'Delete this record? This cannot be undone.',
    '请先选择要删除的记录': 'Select records to delete first', '批量删除失败': 'Batch delete failed',
    '当前没有可导出的数据': 'No data to export', '数据加载失败': 'Failed to load data',
    '请检查网络或稍后重试': 'Check your network or try again later',
    '筛选字段': 'Filter field', '筛选值': 'Filter value',
    '数据总量': 'Total records', '当前页': 'Current page', '本页记录': 'Rows on page',
    '操作': 'Actions', '每页': 'Per page', '条': 'rows', '上一页': 'Previous', '下一页': 'Next',
    '请填写必填项': 'Please fill in required fields', '此项为必填': 'Required',
    '学号应为 8 位数字': 'Student ID must be 8 digits', '工号格式不正确': 'Invalid staff ID',
    '手机号应为 11 位数字': 'Phone must be 11 digits', '邮箱格式不正确': 'Invalid email',
    '应为非负数字': 'Must be a non-negative number', '课程号格式如 C1001': 'Course code like C1001',
    '班级号格式如 CLS2601': 'Class ID like CLS2601',
    '请选择': 'Please select', '点击选择': 'Click to select', '展开选项': 'Show options',
    '点击选择学期': 'Select term', '点击选择日期': 'Select date', '打开日历': 'Open calendar',
    '打开学期选择': 'Select term',
    '会话将在 5 分钟内到期，请及时保存': 'Session expires in 5 minutes. Save your work.',
    '会话已过期，请重新登录': 'Session expired. Please sign in again.',
    '通知详情': 'Notice details', '教务': 'Academic', '系统': 'System', '（无正文）': '(No content)',

    /* ---- 字段 / 表头 ---- */
    '学号': 'Student ID', '姓名': 'Name', '性别': 'Gender', '专业': 'Major', '电话': 'Phone',
    '工号': 'Staff ID', '职称': 'Title', '院系': 'Department', '班级编号': 'Class ID',
    '班级名称': 'Class name', '辅导员': 'Counselor', '课程号': 'Course code', '课程名': 'Course name',
    '学分': 'Credits', '学时': 'Hours', '授课教师': 'Instructor', '授课教师工号': 'Instructor staff ID',
    '学期': 'Term', '选课时间': 'Selected at', '平时分': 'Coursework', '期末分': 'Final',
    '总评': 'Total', '绩点': 'Grade point', '日期': 'Date', '状态': 'Status', '备注': 'Note',
    '编号': 'ID', '标题': 'Title', '截止时间': 'Deadline', '发布教师': 'Publisher', '类型': 'Type',
    '内容': 'Content', '审批人': 'Approver', '类别': 'Category', '发布人': 'Publisher',
    '时间': 'Time', '对象': 'Target', '结果': 'Result', '名称': 'Name',
    '男': 'Male', '女': 'Female', '出生日期': 'Date of birth', '邮箱': 'Email',
    '班级': 'Class', '课程': 'Course', '成绩': 'Grade', '考勤': 'Attendance', '作业': 'Assignment',
    '审批': 'Approval', '通知': 'Notice', '日志': 'Log',
    '课程性质': 'Course type', '必修': 'Required', '选修': 'Elective',
    '状态(0出勤/1缺勤/2请假)': 'Status (0 present / 1 absent / 2 leave)',
    '类别(0教务/1学生/2系统)': 'Category (0 academic / 1 student / 2 system)',
    '作业ID': 'Assignment ID', '分数': 'Score', '评语': 'Comment', '申请内容': 'Details',
    '学籍异动': 'Transfer', '缓考': 'Make-up exam', '成绩作废': 'Grade void',
    '学分认定': 'Credit recognition', '学籍异动/转专业': 'Transfer / change major', '其他': 'Other',
    '待审批': 'Pending', '已通过': 'Approved', '已驳回': 'Rejected', '未批改': 'Ungraded',

    /* ---- 空态 ---- */
    '暂无成绩': 'No grades', '暂无成绩明细': 'No grade details',
    '未查询到该学号的成绩': 'No grades found for this student ID',
    '暂无选课记录': 'No enrollments', '暂无作业': 'No assignments', '暂无提交': 'No submissions',
    '暂无申请': 'No requests', '暂无趋势数据': 'No trend data',

    /* ---- 注册 / 登录页 ---- */
    '选课操作': 'Enroll', '已选课程': 'Enrolled courses',
    '课程号(如 CS101)': 'Course code (e.g. CS101)', '学期(如 2026-1)': 'Term (e.g. 2026-1)',
    '选课成功': 'Enrolled', '选课失败': 'Enrollment failed', '已退课': 'Dropped',
    '录入与查询学生成绩': 'Enter and review grades', '查看我的成绩': 'View my grades',
    '录入成绩': 'Enter grade', '保存成绩': 'Save grade', '成绩列表': 'Grade list',
    '按学分加权计算平均绩点': 'Credit-weighted grade point average', '打印成绩单': 'Print transcript',
    '已修学分': 'Credits earned', '课程数': 'Courses', '成绩明细': 'Grade details',
    '发布与批改作业': 'Publish and grade assignments', '查看并提交作业': 'View and submit assignments',
    '发布作业': 'Publish assignment', '作业列表': 'Assignments', '截止日期': 'Due date',
    '提交记录': 'Submissions', '批改作业': 'Grade submission', '批改成功': 'Graded',
    '提交作业': 'Submit assignment', '作业内容': 'Content', '提交成功': 'Submitted',
    '提交失败': 'Submit failed', '发布成功': 'Published', '发布失败': 'Publish failed',
    '审核学生提交的申请': 'Review student requests', '提交申请并查看进度': 'Submit requests and track progress',
    '提交申请': 'Submit request', '申请列表': 'Requests', '同意': 'Approved', '不同意': 'Rejected',
    '已通过审批': 'Request approved', '已驳回申请': 'Request rejected',

    /* ---- 工作台 / 统计 ---- */
    '快捷入口': 'Quick actions', '学术日历': 'Academic calendar',
    '我的成绩': 'My grades', '作业提交': 'Submit assignment', '申请提交': 'Submit request',
    '成绩录入': 'Enter grades',
    '系统数据概览与可视化分析': 'Overview and visual analytics',
    '成绩分布': 'Grade distribution', '绩点分布': 'GPA distribution',
    '学生性别比例': 'Gender ratio', '关键指标': 'Key metrics',
    '学期成绩趋势': 'Term score trend', '考勤活跃热力图（近8周）': 'Attendance heatmap (last 8 weeks)',
    '平均成绩': 'Average score', '考勤率': 'Attendance rate', '成绩记录数': 'Grade records',
    '成绩记录': 'Grades', '学生总数': 'Students', '总计': 'Total', '少': 'Less', '多': 'More',
    '选课记录': 'Enrollments', '待审申请': 'Pending requests',

    /* ---- 日历 / 学期 / 卡片选择器 ---- */
    '今天': 'Today', '清除': 'Clear', '上个月': 'Previous month', '下个月': 'Next month',
    '选择学期': 'Select term', '点击卡片切换学期': 'Click a card to switch term',
    '当前学期': 'Current term', '尚未开始': 'Not started', '当前': 'Current', '未开始': 'Not started',
    '一': 'Mon', '二': 'Tue', '三': 'Wed', '四': 'Thu', '五': 'Fri', '六': 'Sat', '日': 'Sun',
    '点击日期筛选作业': 'Click a date to filter assignments',

    /* ---- AI 助手 ---- */
    'AI 智能助手': 'AI Assistant', '基于校本数据 · 在线': 'School data · Online',
    '清空对话': 'Clear chat', '语音输入': 'Voice input', '发送': 'Send',
    '问问我，比如：陈雨桐的绩点是多少？': "Ask me, e.g. What is Chen Yutong's GPA?",
    'AI 正在思考': 'AI is thinking',
    'AI 生成内容仅供参考 · 数据来自本系统': 'AI-generated content is for reference only · Data from this system',
    '你好，我是广大 AMS 智能助手': "Hi, I'm the AMS Assistant",
    '我可以帮你查询学业数据、分析学情、用一句话办事。试试下面的问题：': 'I can look up academic data, analyze performance, and run tasks in one sentence. Try one:',
    '陈雨桐的绩点是多少？': "What is Chen Yutong's GPA?",
    'C1001 有多少人不及格？': 'How many students failed C1001?',
    '查询计算机科学与技术专业的学生': 'List students majoring in Computer Science',
    '绩点排名前三是谁？': 'Who are the top 3 by GPA?',
    '系统有多少门课程？': 'How many courses are there?',
    '生成学情分析报告': 'Generate an academic performance report',
    '当前浏览器不支持语音输入': 'Voice input is not supported in this browser',
    '语音识别失败': 'Voice recognition failed'
  };

  /* 动态文本模式：正则 + 替换模板 / 函数 */
  var PATTERNS = [
    [/^会话剩余 (\d{2}):(\d{2})$/, 'Session $1:$2'],
    [/^已选 (\d+) 条$/, '$1 selected'],
    [/^已选 (\d{4}-\d{2}-\d{2})$/, 'Selected $1'],
    [/^共 (\d+) 条 · 第 (\d+)\/(\d+) 页$/, '$1 records · Page $2/$3'],
    [/^共 (\d+) 条$/, '$1 records'],
    [/^共 (.+?) 数据管理$/, function (m) { return (DICT[m[1]] || m[1]) + ' records overview'; }],
    [/^(\d{4})年 (\d+)月$/, function (m) { return MONTHS[parseInt(m[2], 10) - 1] + ' ' + m[1]; }],
    [/^(\d{4}) 学年$/, 'Academic Year $1'],
    [/^(\d{4})学年 第(\d+)学期$/, 'Academic Year $1 · Semester $2'],
    [/^欢迎回来，(.+)$/, 'Welcome back, $1'],
    [/^当前身份：(.+?) · 学业管理系统工作台$/, function (m) { return 'Role: ' + (DICT[m[1]] || m[1]) + ' · Academic Management System'; }],
    [/^已导出 (\d+) 条到 CSV$/, 'Exported $1 rows to CSV'],
    [/^已删除 (\d+) 条$/, 'Deleted $1 records'],
    [/^已保存，总评 (.+)$/, 'Saved · Total $1'],
    [/^已筛选 (.+) 截止的作业$/, 'Assignments due $1 filtered'],
    [/^确定要删除选中的 (\d+) 条记录吗？此操作不可撤销。$/, 'Delete $1 selected records? This cannot be undone.'],
    [/^暂无(.+)数据$/, function (m) { return 'No ' + (DICT[m[1]] || m[1]).toLowerCase() + ' records'; }],
    [/^新增(.+)$/, function (m) { return 'Add ' + (DICT[m[1]] || m[1]); }],
    [/^输入(.+)，精确匹配$/, function (m) { return 'Enter ' + (DICT[m[1]] || m[1]) + ' (exact match)'; }],
    [/^网络错误：(.+)$/, 'Network error: $1'],
    [/^导出失败：(.+)$/, 'Export failed: $1'],
    [/^(\d{4}-\d{2}-\d{2})：(\d+) 条考勤$/, '$1: $2 attendance records'],
    [/^(\d{4}-\d{2}-\d{2}) 有(\d+)项作业$/, '$1 · $2 assignments'],
    [/^没有找到"(.+?)"相关的记录$/, 'No results for "$1"']
  ];

  function normalizeLang(l) { return l === 'en' ? 'en' : 'zh'; }
  function lookup(s) { return DICT[s] || s; }

  /* 纯函数：把中文原文翻译为当前语言（不触碰 DOM） */
  function translate(raw) {
    if (lang !== 'en' || !raw) return raw;
    var m = raw.match(/^(\s*)([\s\S]*?)(\s*)$/);
    if (!m) return raw;
    var core = m[2];
    if (!core || !/[\u4e00-\u9fff]/.test(core)) return raw;
    var out = DICT[core];
    if (out == null) {
      for (var i = 0; i < PATTERNS.length; i++) {
        var re = PATTERNS[i][0], rep = PATTERNS[i][1];
        if (re.test(core)) {
          out = (typeof rep === 'function') ? rep(re.exec(core)) : core.replace(re, rep);
          break;
        }
      }
    }
    return out == null ? raw : m[1] + out + m[3];
  }

  /* 供 JS 主动调用：返回当前语言下的字典译文并填充 {var} 占位符 */
  function t(raw, vars) {
    var s = raw;
    if (lang === 'en') {
      var v = DICT[raw];
      if (v != null) s = v;
    }
    if (vars && typeof vars === 'object') {
      s = s.replace(/\{(\w+)\}/g, function (m, k) { return vars[k] != null ? String(vars[k]) : m; });
    }
    return s;
  }

  /* ---------- DOM 翻译 ---------- */
  var origText = new WeakMap();
  var origAttr = new WeakMap();
  var origTitle = null;
  var SKIP_TAGS = { SCRIPT: 1, STYLE: 1, TEXTAREA: 1, CODE: 1, PRE: 1, NOSCRIPT: 1 };
  var SKIP_SEL = '.ai-bubble, .ai-table, .nd-content, .notice-detail, .cell-clip, .lang-btn';

  function skipTextNode(node) {
    var p = node.parentElement;
    if (!p) return true;
    if (SKIP_TAGS[p.tagName]) return true;
    if (p.tagName === 'TD') return true;      /* 表格数据列（按钮/标签等子元素不受影响） */
    if (p.isContentEditable) return true;
    if (p.closest && p.closest(SKIP_SEL)) return true;
    return false;
  }

  function skipAttrEl(el) {
    return !!(el.closest && el.closest('.ai-bubble, .ai-table, .nd-content, .notice-detail, .cell-clip'));
  }

  function translateNode(node) {
    if (!node || node.nodeType !== 3) return;
    if (skipTextNode(node)) return;
    if (lang === 'zh') {
      var o0 = origText.get(node);
      if (o0 != null && node.nodeValue !== o0) node.nodeValue = o0;
      return;
    }
    var cur = node.nodeValue;
    var orig = origText.get(node);
    if (orig == null) {
      if (!/[\u4e00-\u9fff]/.test(cur)) return;
      orig = cur;
      origText.set(node, orig);
    } else {
      var prev = translate(orig);
      if (cur !== orig && cur !== prev) { orig = cur; origText.set(node, orig); }
    }
    var next = translate(orig);
    if (next !== cur) node.nodeValue = next;
  }

  function translateAttr(el, name) {
    if (!el || el.nodeType !== 1) return;
    var cur = el.getAttribute(name);
    if (cur == null) return;
    if (lang === 'zh') {
      var store0 = origAttr.get(el);
      if (store0 && store0[name] != null) {
        if (cur !== store0[name]) el.setAttribute(name, store0[name]);
        delete store0[name];
      }
      return;
    }
    if (skipAttrEl(el)) return;
    var store = origAttr.get(el);
    if (!store) { store = {}; origAttr.set(el, store); }
    var orig = store[name];
    if (orig == null) {
      if (!/[\u4e00-\u9fff]/.test(cur)) return;
      orig = cur; store[name] = orig;
    } else if (cur !== orig && cur !== translate(orig)) {
      orig = cur; store[name] = orig;
    }
    var next = translate(orig);
    if (next !== cur) el.setAttribute(name, next);
  }

  function applyElement(root) {
    if (!root || root.nodeType !== 1) return;
    if (root.nodeType === 1) {
      ['placeholder', 'title', 'aria-label'].forEach(function (a) {
        if (root.hasAttribute(a)) translateAttr(root, a);
      });
    }
    var walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, null);
    var n;
    while ((n = walker.nextNode())) translateNode(n);
    var els = root.querySelectorAll('[placeholder],[title],[aria-label]');
    for (var i = 0; i < els.length; i++) {
      ['placeholder', 'title', 'aria-label'].forEach(function (a) {
        if (els[i].hasAttribute(a)) translateAttr(els[i], a);
      });
    }
  }

  function applyAll() {
    if (typeof document === 'undefined' || !document.body) return;
    applyElement(document.body);
    if (origTitle == null) origTitle = document.title;
    document.title = lang === 'en' ? translate(origTitle) : origTitle;
  }

  function handleMutations(list) {
    for (var i = 0; i < list.length; i++) {
      var m = list[i];
      if (m.type === 'childList') {
        for (var j = 0; j < m.addedNodes.length; j++) {
          var node = m.addedNodes[j];
          if (node.nodeType === 3) translateNode(node);
          else if (node.nodeType === 1) applyElement(node);
        }
      } else if (m.type === 'characterData') {
        translateNode(m.target);
      } else if (m.type === 'attributes') {
        translateAttr(m.target, m.attributeName);
      }
    }
  }

  function updateButtons() {
    if (typeof document === 'undefined') return;
    var btns = document.querySelectorAll('#lang-btn, #login-lang');
    for (var i = 0; i < btns.length; i++) btns[i].textContent = lang === 'en' ? '中文' : 'EN';
  }

  function setLang(l) {
    var nl = normalizeLang(l);
    if (nl === lang) { updateButtons(); return; }
    lang = nl;
    try { localStorage.setItem(LANG_KEY, lang); } catch (e) {}
    if (typeof document !== 'undefined') document.documentElement.lang = lang === 'en' ? 'en' : 'zh-CN';
    updateButtons();
    applyAll();
    try {
      if (typeof window !== 'undefined' && window.dispatchEvent) {
        window.dispatchEvent(new CustomEvent('ams:langchange', { detail: { lang: lang } }));
      }
    } catch (e) {}
  }

  function start() {
    if (started || typeof document === 'undefined' || !document.body) return;
    started = true;
    var initial = 'zh';
    try {
      var qp = new URLSearchParams(window.location.search).get('lang');
      var saved = localStorage.getItem(LANG_KEY);
      initial = normalizeLang(qp || saved || 'zh');
      if (qp) localStorage.setItem(LANG_KEY, initial);
    } catch (e) {}
    lang = initial;
    document.documentElement.lang = lang === 'en' ? 'en' : 'zh-CN';
    var btns = document.querySelectorAll('#lang-btn, #login-lang');
    for (var i = 0; i < btns.length; i++) {
      btns[i].addEventListener('click', function () { setLang(lang === 'en' ? 'zh' : 'en'); });
    }
    updateButtons();
    applyAll();
    observer = new MutationObserver(handleMutations);
    observer.observe(document.body, {
      childList: true, subtree: true, characterData: true,
      attributes: true, attributeFilter: ['placeholder', 'title', 'aria-label']
    });
  }

  var api = {
    get lang() { return lang; },
    isEn: function () { return lang === 'en'; },
    setLang: setLang,
    toggle: function () { setLang(lang === 'en' ? 'zh' : 'en'); },
    t: t,
    translate: translate,
    init: start,
    _dict: DICT,
    _patterns: PATTERNS
  };

  if (typeof window !== 'undefined') {
    window.I18n = api;
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
    else start();
  }
  if (typeof module !== 'undefined' && module.exports) { module.exports = api; }
})(typeof window !== 'undefined' ? window : globalThis);
