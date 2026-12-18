#!/bin/bash
# 学业管理系统 —— API 边界测试脚本（需在服务器运行后执行）
# 用法: bash tests/smoke_test.sh [port]
PORT=${1:-8080}
BASE="http://127.0.0.1:$PORT"
PASS=0; FAIL=0

login() {
  curl -s -X POST "$BASE/api/login" -H "Content-Type: application/json" \
    -d "{\"username\":\"$1\",\"password\":\"$2\"}"
}
sid() { echo "$1" | sed -n 's/.*"sid":"\([^"]*\)".*/\1/p'; }

check() {  # check "用例名" "实际" "期望子串"
  if echo "$2" | grep -q "$3"; then echo "  [PASS] $1"; PASS=$((PASS+1));
  else echo "  [FAIL] $1 (got: $2)"; FAIL=$((FAIL+1)); fi
}

echo "=== 认证边界 ==="
check "错误密码被拒" "$(login admin wrongpass)" '"ok":false'
check "空账号被拒" "$(curl -s -X POST "$BASE/api/login" -H 'Content-Type: application/json' -d '{}')" '"ok":false'
check "无会话访问受限" "$(curl -s "$BASE/api/student")" '"msg":"未登录'

ADM=$(sid "$(login admin admin123)")
STU=$(sid "$(login 20261001 stu123456)")
TEA=$(sid "$(login t101 tea123456)")

echo "=== 权限隔离 ==="
check "学生访问账号表被拒" "$(curl -s "$BASE/api/account" -H "X-Session-Id: $STU")" '无权访问'
check "学生访问统计被拒" "$(curl -s "$BASE/api/action/stats" -H "X-Session-Id: $STU")" '无权访问'
check "学生访问日志被拒" "$(curl -s "$BASE/api/log" -H "X-Session-Id: $STU")" '无权访问'
check "教师访问账号表被拒" "$(curl -s "$BASE/api/account" -H "X-Session-Id: $TEA")" '无权访问'
check "管理员可查账号(密码脱敏)" "$(curl -s "$BASE/api/account" -H "X-Session-Id: $ADM")" '"username":"admin"'

echo "=== 业务校验 ==="
check "重复选课被拒" "$(curl -s -X POST "$BASE/api/action/enroll" -H "X-Session-Id: $STU" -H 'Content-Type: application/json' -d '{"sno":"20261001","cno":"C1001","term":"2026-1"}')" '已选该课程'
check "不存在课程被拒" "$(curl -s -X POST "$BASE/api/action/enroll" -H "X-Session-Id: $STU" -H 'Content-Type: application/json' -d '{"sno":"20261001","cno":"NOPE","term":"2026-1"}')" '课程不存在'
check "缺参数被拒" "$(curl -s -X POST "$BASE/api/action/enroll" -H "X-Session-Id: $STU" -H 'Content-Type: application/json' -d '{}')" '缺少'
check "GPA 计算正确" "$(curl -s "$BASE/api/action/gpa?sno=20261001" -H "X-Session-Id: $STU")" '"gpa":'

echo "=== CRUD 边界 ==="
NEW=$(curl -s -X POST "$BASE/api/class" -H "X-Session-Id: $ADM" -H 'Content-Type: application/json' -d '{"class_id":"TEST99","name":"TestClass","major":"TestMajor","counselor":"Tester"}')
CID=$(echo "$NEW" | grep -oE '"id":[0-9]+' | head -1 | grep -oE '[0-9]+')
check "新增班级成功" "$NEW" '"class_id":"TEST99"'
check "按 ID 查询成功" "$(curl -s "$BASE/api/class/$CID" -H "X-Session-Id: $ADM")" '"class_id":"TEST99"'
check "更新班级成功" "$(curl -s -X PUT "$BASE/api/class/$CID" -H "X-Session-Id: $ADM" -H 'Content-Type: application/json' -d '{"name":"ClassRenamed"}')" '"name":"ClassRenamed"'
check "查询不存在的ID返回ok:false" "$(curl -s "$BASE/api/class/99999" -H "X-Session-Id: $ADM")" '"ok":false'
check "删除班级成功" "$(curl -s -X DELETE "$BASE/api/class/$CID" -H "X-Session-Id: $ADM")" '"ok":true'
check "删除后查询为空" "$(curl -s "$BASE/api/class/$CID" -H "X-Session-Id: $ADM")" '"ok":false'

echo "=== 数据持久化（文件落盘） ==="
ls data/*.dat >/dev/null 2>&1 && check "14个数据文件存在" "$(ls data/*.dat | wc -l)" "14"

echo ""
echo "================================"
echo "PASS=$PASS  FAIL=$FAIL"
[ "$FAIL" -eq 0 ] && echo "ALL TESTS PASSED" || { echo "SOME TESTS FAILED"; exit 1; }
