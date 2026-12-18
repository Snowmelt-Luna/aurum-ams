/* i18n 纯函数单元测试（Node 运行）：node frontend/tests/i18n.test.js */
'use strict';
const assert = require('assert');
const path = require('path');
const I18n = require(path.join(__dirname, '..', 'i18n.js'));

let pass = 0;
function check(name, actual, expected) {
  if (actual === expected) { pass++; console.log('  [PASS] ' + name); }
  else { console.error('  [FAIL] ' + name + '\n    expected: ' + JSON.stringify(expected) + '\n    actual:   ' + JSON.stringify(actual)); process.exitCode = 1; }
}

I18n.setLang('en');

// 静态词典
check('导航', I18n.translate('学生管理'), 'Students');
check('按钮', I18n.translate('导出CSV'), 'Export CSV');
check('带空白保留', I18n.translate(' 核对 '), ' 核对 ');
check('未收录文案保持原文', I18n.translate('陈雨桐'), '陈雨桐');
check('英文不重复翻译', I18n.translate('Students'), 'Students');

// 动态模式
check('分页信息', I18n.translate('共 28 条 · 第 1/2 页'), '28 records · Page 1/2');
check('已选计数', I18n.translate('已选 3 条'), '3 selected');
check('会话倒计时', I18n.translate('会话剩余 01:23'), 'Session 01:23');
check('欢迎语', I18n.translate('欢迎回来，admin'), 'Welcome back, admin');
check('身份欢迎语', I18n.translate('当前身份：管理员 · 学业管理系统工作台'), 'Role: Administrator · Academic Management System');
check('页面副标题', I18n.translate('共 班级 数据管理'), 'Class records overview');
check('日历标题', I18n.translate('2026年 12月'), 'December 2026');
check('学年标签', I18n.translate('2026 学年'), 'Academic Year 2026');
check('学期卡片', I18n.translate('2026学年 第1学期'), 'Academic Year 2026 · Semester 1');
check('批量确认', I18n.translate('确定要删除选中的 3 条记录吗？此操作不可撤销。'), 'Delete 3 selected records? This cannot be undone.');
check('新增按钮', I18n.translate('新增班级'), 'Add Class');
check('空态', I18n.translate('暂无学生数据'), 'No student records');
check('筛选占位', I18n.translate('输入学号，精确匹配'), 'Enter Student ID (exact match)');
check('导出提示', I18n.translate('已导出 20 条到 CSV'), 'Exported 20 rows to CSV');
check('网络错误', I18n.translate('网络错误：timeout'), 'Network error: timeout');
check('热力图提示', I18n.translate('2026-12-18：6 条考勤'), '2026-12-18: 6 attendance records');
check('全局搜索空态', I18n.translate('没有找到"xyz"相关的记录'), 'No results for "xyz"');

// t() 模板插值
check('t 中文插值', I18n.t('共 {n} 条', { n: 5 }), '共 5 条');

I18n.setLang('zh');
check('切回中文', I18n.translate('学生管理'), '学生管理');
check('中文 t() 原样', I18n.t('学生管理'), '学生管理');

console.log('\nPASS=' + pass + (process.exitCode ? ' (FAIL)' : ' FAIL=0'));
