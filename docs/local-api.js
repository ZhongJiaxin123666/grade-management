/* GitHub Pages 静态演示版：浏览器端接口层
 * 原页面通过 fetch('/api/...') 与后端交互；本脚本拦截这些请求，
 * 用 localStorage 中的数据模拟后端，使纯静态托管也能完整演示功能。
 */
(function () {
  'use strict';

  var SEED = {
 "next_stu": 31,
 "next_score": 88,
 "users": [
  {
   "username": "admin",
   "password": "123456",
   "role": "管理员"
  },
  {
   "username": "teacher",
   "password": "123456",
   "role": "教师"
  }
 ],
 "students": [
  {
   "id": 1,
   "name": "张三",
   "student_no": "20260001",
   "gender": "男",
   "class_name": "计算机2401班",
   "phone": "13800138001",
   "password": "123456"
  },
  {
   "id": 2,
   "name": "李娜",
   "student_no": "20260002",
   "gender": "女",
   "class_name": "计算机2401班",
   "phone": "13800138002",
   "password": "123456"
  },
  {
   "id": 3,
   "name": "王强",
   "student_no": "20260003",
   "gender": "男",
   "class_name": "软件工程2402班",
   "phone": "13800138003",
   "password": "123456"
  },
  {
   "id": 4,
   "name": "刘洋",
   "student_no": "20260004",
   "gender": "女",
   "class_name": "软件工程2402班",
   "phone": "13800138004",
   "password": "123456"
  },
  {
   "id": 5,
   "name": "陈静",
   "student_no": "20260005",
   "gender": "女",
   "class_name": "人工智能2401班",
   "phone": "13800138005",
   "password": "123456"
  },
  {
   "id": 6,
   "name": "赵敏",
   "student_no": "20260006",
   "gender": "女",
   "class_name": "计算机2601班",
   "phone": "13900100000",
   "password": "123456"
  },
  {
   "id": 7,
   "name": "钱伟",
   "student_no": "20260007",
   "gender": "男",
   "class_name": "软件工程2602班",
   "phone": "13900100001",
   "password": "123456"
  },
  {
   "id": 8,
   "name": "孙丽",
   "student_no": "20260008",
   "gender": "女",
   "class_name": "人工智能2601班",
   "phone": "13900100002",
   "password": "123456"
  },
  {
   "id": 9,
   "name": "周杰",
   "student_no": "20260009",
   "gender": "男",
   "class_name": "计算机2601班",
   "phone": "13900100003",
   "password": "123456"
  },
  {
   "id": 10,
   "name": "吴强",
   "student_no": "20260010",
   "gender": "男",
   "class_name": "软件工程2602班",
   "phone": "13900100004",
   "password": "123456"
  },
  {
   "id": 11,
   "name": "郑芳",
   "student_no": "20260011",
   "gender": "女",
   "class_name": "人工智能2601班",
   "phone": "13900100005",
   "password": "123456"
  },
  {
   "id": 12,
   "name": "王超",
   "student_no": "20260012",
   "gender": "男",
   "class_name": "计算机2601班",
   "phone": "13900100006",
   "password": "123456"
  },
  {
   "id": 13,
   "name": "冯婷",
   "student_no": "20260013",
   "gender": "女",
   "class_name": "软件工程2602班",
   "phone": "13900100007",
   "password": "123456"
  },
  {
   "id": 14,
   "name": "陈浩",
   "student_no": "20260014",
   "gender": "男",
   "class_name": "人工智能2601班",
   "phone": "13900100008",
   "password": "123456"
  },
  {
   "id": 15,
   "name": "褚静",
   "student_no": "20260015",
   "gender": "女",
   "class_name": "计算机2601班",
   "phone": "13900100009",
   "password": "123456"
  },
  {
   "id": 16,
   "name": "卫东",
   "student_no": "20260016",
   "gender": "男",
   "class_name": "软件工程2602班",
   "phone": "13900100010",
   "password": "123456"
  },
  {
   "id": 17,
   "name": "蒋雯",
   "student_no": "20260017",
   "gender": "女",
   "class_name": "人工智能2601班",
   "phone": "13900100011",
   "password": "123456"
  },
  {
   "id": 18,
   "name": "沈磊",
   "student_no": "20260018",
   "gender": "男",
   "class_name": "计算机2601班",
   "phone": "13900100012",
   "password": "123456"
  },
  {
   "id": 19,
   "name": "韩雪",
   "student_no": "20260019",
   "gender": "女",
   "class_name": "软件工程2602班",
   "phone": "13900100013",
   "password": "123456"
  },
  {
   "id": 20,
   "name": "杨帆",
   "student_no": "20260020",
   "gender": "男",
   "class_name": "人工智能2601班",
   "phone": "13900100014",
   "password": "123456"
  },
  {
   "id": 21,
   "name": "朱琳",
   "student_no": "20260021",
   "gender": "女",
   "class_name": "计算机2601班",
   "phone": "13900100015",
   "password": "123456"
  },
  {
   "id": 22,
   "name": "秦明",
   "student_no": "20260022",
   "gender": "男",
   "class_name": "软件工程2602班",
   "phone": "13900100016",
   "password": "123456"
  },
  {
   "id": 23,
   "name": "尤佳",
   "student_no": "20260023",
   "gender": "女",
   "class_name": "人工智能2601班",
   "phone": "13900100017",
   "password": "123456"
  },
  {
   "id": 24,
   "name": "许峰",
   "student_no": "20260024",
   "gender": "男",
   "class_name": "计算机2601班",
   "phone": "13900100018",
   "password": "123456"
  },
  {
   "id": 25,
   "name": "何燕",
   "student_no": "20260025",
   "gender": "女",
   "class_name": "软件工程2602班",
   "phone": "13900100019",
   "password": "123456"
  },
  {
   "id": 26,
   "name": "吕刚",
   "student_no": "20260026",
   "gender": "男",
   "class_name": "人工智能2601班",
   "phone": "13900100020",
   "password": "123456"
  },
  {
   "id": 27,
   "name": "施婷",
   "student_no": "20260027",
   "gender": "女",
   "class_name": "计算机2601班",
   "phone": "13900100021",
   "password": "123456"
  },
  {
   "id": 28,
   "name": "张宇",
   "student_no": "20260028",
   "gender": "男",
   "class_name": "软件工程2602班",
   "phone": "13900100022",
   "password": "123456"
  },
  {
   "id": 29,
   "name": "孔亮",
   "student_no": "20260029",
   "gender": "男",
   "class_name": "人工智能2601班",
   "phone": "13900100023",
   "password": "123456"
  },
  {
   "id": 30,
   "name": "曹颖",
   "student_no": "20260030",
   "gender": "女",
   "class_name": "计算机2601班",
   "phone": "13900100024",
   "password": "123456"
  }
 ],
 "scores": [
  {
   "id": 1,
   "student_id": 1,
   "subject": "高等数学",
   "score": 92,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 2,
   "student_id": 1,
   "subject": "大学英语",
   "score": 85,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 3,
   "student_id": 1,
   "subject": "C语言程序设计",
   "score": 96,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 4,
   "student_id": 2,
   "subject": "高等数学",
   "score": 78,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 5,
   "student_id": 2,
   "subject": "大学英语",
   "score": 91,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 6,
   "student_id": 2,
   "subject": "C语言程序设计",
   "score": 83,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 7,
   "student_id": 3,
   "subject": "高等数学",
   "score": 56,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 8,
   "student_id": 3,
   "subject": "大学英语",
   "score": 72,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 9,
   "student_id": 3,
   "subject": "C语言程序设计",
   "score": 68,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 10,
   "student_id": 4,
   "subject": "高等数学",
   "score": 88,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 11,
   "student_id": 4,
   "subject": "大学英语",
   "score": 95,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 12,
   "student_id": 5,
   "subject": "高等数学",
   "score": 81,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 13,
   "student_id": 6,
   "subject": "高等数学",
   "score": 92,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 14,
   "student_id": 6,
   "subject": "大学英语",
   "score": 88,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 15,
   "student_id": 6,
   "subject": "C语言程序设计",
   "score": 95,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 16,
   "student_id": 7,
   "subject": "高等数学",
   "score": 78,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 17,
   "student_id": 7,
   "subject": "大学英语",
   "score": 85,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 18,
   "student_id": 7,
   "subject": "C语言程序设计",
   "score": 72,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 19,
   "student_id": 8,
   "subject": "高等数学",
   "score": 66,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 20,
   "student_id": 8,
   "subject": "大学英语",
   "score": 74,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 21,
   "student_id": 8,
   "subject": "C语言程序设计",
   "score": 81,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 22,
   "student_id": 9,
   "subject": "高等数学",
   "score": 55,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 23,
   "student_id": 9,
   "subject": "大学英语",
   "score": 68,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 24,
   "student_id": 9,
   "subject": "C语言程序设计",
   "score": 63,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 25,
   "student_id": 10,
   "subject": "高等数学",
   "score": 88,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 26,
   "student_id": 10,
   "subject": "大学英语",
   "score": 92,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 27,
   "student_id": 10,
   "subject": "C语言程序设计",
   "score": 90,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 28,
   "student_id": 11,
   "subject": "高等数学",
   "score": 73,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 29,
   "student_id": 11,
   "subject": "大学英语",
   "score": 79,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 30,
   "student_id": 11,
   "subject": "C语言程序设计",
   "score": 76,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 31,
   "student_id": 12,
   "subject": "高等数学",
   "score": 48,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 32,
   "student_id": 12,
   "subject": "大学英语",
   "score": 61,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 33,
   "student_id": 12,
   "subject": "C语言程序设计",
   "score": 58,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 34,
   "student_id": 13,
   "subject": "高等数学",
   "score": 95,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 35,
   "student_id": 13,
   "subject": "大学英语",
   "score": 90,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 36,
   "student_id": 13,
   "subject": "C语言程序设计",
   "score": 93,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 37,
   "student_id": 14,
   "subject": "高等数学",
   "score": 82,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 38,
   "student_id": 14,
   "subject": "大学英语",
   "score": 77,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 39,
   "student_id": 14,
   "subject": "C语言程序设计",
   "score": 85,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 40,
   "student_id": 15,
   "subject": "高等数学",
   "score": 69,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 41,
   "student_id": 15,
   "subject": "大学英语",
   "score": 72,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 42,
   "student_id": 15,
   "subject": "C语言程序设计",
   "score": 66,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 43,
   "student_id": 16,
   "subject": "高等数学",
   "score": 91,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 44,
   "student_id": 16,
   "subject": "大学英语",
   "score": 86,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 45,
   "student_id": 16,
   "subject": "C语言程序设计",
   "score": 89,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 46,
   "student_id": 17,
   "subject": "高等数学",
   "score": 58,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 47,
   "student_id": 17,
   "subject": "大学英语",
   "score": 65,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 48,
   "student_id": 17,
   "subject": "C语言程序设计",
   "score": 70,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 49,
   "student_id": 18,
   "subject": "高等数学",
   "score": 76,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 50,
   "student_id": 18,
   "subject": "大学英语",
   "score": 81,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 51,
   "student_id": 18,
   "subject": "C语言程序设计",
   "score": 79,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 52,
   "student_id": 19,
   "subject": "高等数学",
   "score": 84,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 53,
   "student_id": 19,
   "subject": "大学英语",
   "score": 88,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 54,
   "student_id": 19,
   "subject": "C语言程序设计",
   "score": 82,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 55,
   "student_id": 20,
   "subject": "高等数学",
   "score": 63,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 56,
   "student_id": 20,
   "subject": "大学英语",
   "score": 59,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 57,
   "student_id": 20,
   "subject": "C语言程序设计",
   "score": 66,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 58,
   "student_id": 21,
   "subject": "高等数学",
   "score": 97,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 59,
   "student_id": 21,
   "subject": "大学英语",
   "score": 94,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 60,
   "student_id": 21,
   "subject": "C语言程序设计",
   "score": 96,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 61,
   "student_id": 22,
   "subject": "高等数学",
   "score": 71,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 62,
   "student_id": 22,
   "subject": "大学英语",
   "score": 68,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 63,
   "student_id": 22,
   "subject": "C语言程序设计",
   "score": 74,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 64,
   "student_id": 23,
   "subject": "高等数学",
   "score": 86,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 65,
   "student_id": 23,
   "subject": "大学英语",
   "score": 90,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 66,
   "student_id": 23,
   "subject": "C语言程序设计",
   "score": 88,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 67,
   "student_id": 24,
   "subject": "高等数学",
   "score": 52,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 68,
   "student_id": 24,
   "subject": "大学英语",
   "score": 60,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 69,
   "student_id": 24,
   "subject": "C语言程序设计",
   "score": 57,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 70,
   "student_id": 25,
   "subject": "高等数学",
   "score": 79,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 71,
   "student_id": 25,
   "subject": "大学英语",
   "score": 83,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 72,
   "student_id": 25,
   "subject": "C语言程序设计",
   "score": 77,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 73,
   "student_id": 26,
   "subject": "高等数学",
   "score": 68,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 74,
   "student_id": 26,
   "subject": "大学英语",
   "score": 72,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 75,
   "student_id": 26,
   "subject": "C语言程序设计",
   "score": 70,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 76,
   "student_id": 27,
   "subject": "高等数学",
   "score": 93,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 77,
   "student_id": 27,
   "subject": "大学英语",
   "score": 89,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 78,
   "student_id": 27,
   "subject": "C语言程序设计",
   "score": 91,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 79,
   "student_id": 28,
   "subject": "高等数学",
   "score": 74,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 80,
   "student_id": 28,
   "subject": "大学英语",
   "score": 66,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 81,
   "student_id": 28,
   "subject": "C语言程序设计",
   "score": 80,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 82,
   "student_id": 29,
   "subject": "高等数学",
   "score": 61,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 83,
   "student_id": 29,
   "subject": "大学英语",
   "score": 58,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 84,
   "student_id": 29,
   "subject": "C语言程序设计",
   "score": 64,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 85,
   "student_id": 30,
   "subject": "高等数学",
   "score": 89,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 86,
   "student_id": 30,
   "subject": "大学英语",
   "score": 92,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  },
  {
   "id": 87,
   "student_id": 30,
   "subject": "C语言程序设计",
   "score": 87,
   "term": "2026-1",
   "exam_date": "2026-12-18"
  }
 ],
 "sessions": {
  "tk4JsHvqe8zwTmfMtGCWc6dPWG": {
   "username": "admin",
   "name": "admin",
   "role": "管理员",
   "endpoint": "teacher",
   "expiry": 1797612239.8086674
  }
 }
};
  var DB_KEY = 'gh_pages_grade_db_v1';
  var db;

  function clone(o) { return JSON.parse(JSON.stringify(o)); }

  function loadDb() {
    try {
      var raw = localStorage.getItem(DB_KEY);
      if (raw) {
        var d = JSON.parse(raw);
        if (d && d.students && d.scores) { d.sessions = d.sessions || {}; return d; }
      }
    } catch (e) {}
    var fresh = clone(SEED);
    fresh.sessions = {};
    fresh.students.forEach(function (s) { if (!s.password) s.password = '123456'; });
    try { localStorage.setItem(DB_KEY, JSON.stringify(fresh)); } catch (e) {}
    return fresh;
  }
  function saveDb() {
    try { localStorage.setItem(DB_KEY, JSON.stringify(db)); } catch (e) {}
  }
  db = loadDb();

  function stuName(sid) {
    for (var i = 0; i < db.students.length; i++)
      if (db.students[i].id === sid) return db.students[i].name;
    return '未知学生';
  }
  function scoreFull(sc) {
    var d = {};
    for (var k in sc) if (Object.prototype.hasOwnProperty.call(sc, k)) d[k] = sc[k];
    d.student_name = stuName(sc.student_id);
    return d;
  }
  function fmtg(n) { return Number(n) % 1 === 0 ? String(n) : String(n); }
  function randToken() {
    var s = 'tk', c = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
    for (var i = 0; i < 24; i++) s += c.charAt(Math.floor(Math.random() * c.length));
    return s;
  }

  /* ---------- 个人成绩分析 ---------- */
  function localAnalysis(sid) {
    var st = null;
    for (var i = 0; i < db.students.length; i++) if (db.students[i].id === sid) { st = db.students[i]; break; }
    if (!st) return { ok: false, msg: '未找到该学生' };
    var mine = db.scores.filter(function (s) { return s.student_id === sid; });
    var cnt = mine.length, mx = 0, mn = 0, avg = 0, ps = 0, exc = 0;
    if (cnt) {
      var vals = mine.map(function (s) { return s.score; });
      mx = Math.max.apply(null, vals); mn = Math.min.apply(null, vals);
      avg = vals.reduce(function (a, b) { return a + b; }, 0) / cnt;
      ps = vals.filter(function (v) { return v >= 60; }).length * 100 / cnt;
      exc = vals.filter(function (v) { return v >= 90; }).length;
    }
    var by = {};
    db.students.forEach(function (s) {
      var arr = db.scores.filter(function (x) { return x.student_id === s.id; });
      if (arr.length) by[s.id] = arr.reduce(function (a, b) { return a + b.score; }, 0) / arr.length;
    });
    var ids = Object.keys(by).map(Number).sort(function (a, b) { return by[b] - by[a]; });
    var rank = ids.indexOf(sid) >= 0 ? ids.indexOf(sid) + 1 : 0;
    var ranked = ids.length;
    var subj = {};
    mine.forEach(function (s) { subj[s.subject] = s.score; });
    var subjects = [];
    Object.keys(subj).forEach(function (name) {
      var score = subj[name];
      var arr = db.scores.filter(function (s) { return s.subject === name; }).map(function (s) { return s.score; });
      var cavg = arr.reduce(function (a, b) { return a + b; }, 0) / arr.length;
      subjects.push({ name: name, score: score, class_avg: cavg, diff: score - cavg });
    });
    var advice = [];
    function add(t, x) { advice.push({ type: t, text: x }); }
    if (!cnt) {
      add('info', '该学生暂无成绩记录，建议先录入成绩后再生成学习建议。');
    } else {
      if (avg >= 90 && rank === 1) add('good', '整体表现非常突出，平均分 ' + avg.toFixed(1) + '，班级第 1 名。建议保持优势，挑战更高难度内容。');
      else if (avg >= 90) add('good', '整体表现优秀，平均分 ' + avg.toFixed(1) + '，班级第 ' + rank + '/' + ranked + ' 名。知识掌握扎实，保持当前节奏即可。');
      else if (avg >= 75) add('good', '整体表现良好，平均分 ' + avg.toFixed(1) + '，班级第 ' + rank + '/' + ranked + ' 名。基础较稳，仍有上升空间。');
      else if (avg >= 60) add('warn', '整体达到及格水平，平均分 ' + avg.toFixed(1) + '，班级第 ' + rank + '/' + ranked + ' 名。建议查漏补缺，争取向良好档迈进。');
      else add('danger', '平均分 ' + avg.toFixed(1) + '，低于及格线，班级第 ' + rank + '/' + ranked + ' 名。需尽快梳理薄弱知识点，制定补强计划。');
      if (subjects.length) {
        var worst = subjects.reduce(function (a, b) { return a.diff < b.diff ? a : b; });
        if (worst.diff < -3) add('danger', '「' + worst.name + '」是当前最薄弱科目：' + fmtg(worst.score) + ' 分，低于班级平均 ' + Math.abs(worst.diff).toFixed(1) + ' 分。建议优先安排该科复习，从错题和基础概念入手。');
        var fc = subjects.filter(function (s) { return s.score < 60; }).length;
        if (fc > 0) add('danger', '有 ' + fc + ' 个科目不及格，需重点关注并及时补考。建议先看懂课本例题，再针对性刷题巩固。');
        var best = subjects.reduce(function (a, b) { return a.diff > b.diff ? a : b; });
        if (best.diff > 3) add('good', '「' + best.name + '」是优势科目：' + fmtg(best.score) + ' 分，高于班级平均 ' + best.diff.toFixed(1) + ' 分。可保持学习方法。');
        if (subjects.length >= 2) {
          var hi = Math.max.apply(null, subjects.map(function (s) { return s.score; }));
          var lo = Math.min.apply(null, subjects.map(function (s) { return s.score; }));
          if (hi - lo > 20) add('warn', '各科差距达 ' + fmtg(hi - lo) + ' 分（最高 ' + fmtg(hi) + ' / 最低 ' + fmtg(lo) + '），存在偏科。建议均衡分配学习时间。');
        }
      }
      subjects.forEach(function (s) {
        var tip = null;
        if (s.name.indexOf('数学') >= 0 || s.name.indexOf('高数') >= 0) tip = '数学类科目重在理解概念与多练真题，建议整理错题本，每周复盘一次。';
        else if (s.name.indexOf('英语') >= 0 || s.name.indexOf('外语') >= 0) tip = '英语类科目贵在坚持，建议每天背单词、读短文，积累词汇与语感。';
        else if (['c语言', '程序', '编程', '数据结构'].some(function (k) { return s.name.toLowerCase().indexOf(k) >= 0; })) tip = '编程类科目需要多动手实践，建议独立完成课后习题并多写代码。';
        if (tip) add('info', '针对「' + s.name + '」：' + tip);
      });
    }
    return {
      ok: true, id: st.id, name: st.name, student_no: st.student_no || '', class_name: st.class_name || '',
      count: cnt, avg: avg, max: mx, min: mn, pass_rate: ps, exc_count: exc, rank: rank, ranked: ranked,
      subjects: subjects, advice: advice
    };
  }

  /* ---------- AI 规则问答 ---------- */
  function localAi(q, studentMode, myRank, myTotal, myAvg, sliceDb) {
    var D = sliceDb || db;
    q = (q || '').trim();
    var low = q.toLowerCase();
    function has(keys) { return keys.some(function (k) { return q.indexOf(k) >= 0 || low.indexOf(k) >= 0; }); }
    if (has(['你好', '您好', '嗨', 'hi', 'hello', '帮助', '功能', '你是谁'])) {
      if (studentMode) return '你好！我是你的成绩助手，可以帮你：\n• 查看你自己的各科成绩\n• 了解你是否有不及格科目\n• 查询你的班级排名与平均分\n• 针对薄弱科目给出学习建议\n直接输入问题即可。';
      return '你好！我是成绩助手，可以帮你：\n• 查询学生成绩（如「张三的成绩」）\n• 查找不及格科目（如「谁不及格」）\n• 查看班级排名与平均分\n• 查询某科目整体情况\n• 统计学生数量、及格率\n直接输入问题即可。';
    }
    if (studentMode && has(['我的排名', '我的名次', '我排名第', '我排第', '我第几名', '排第几', '我的位次'])) {
      if (myRank === null || myRank === undefined) return '你目前还没有成绩记录，暂时无法排名。';
      var head = '你在全班 ' + myTotal + ' 名有成绩的同学中，综合平均分排名 <b>第 ' + myRank + ' 名</b>';
      if (myAvg !== null && myAvg !== undefined) head += '，你的平均分是 ' + myAvg.toFixed(1) + ' 分';
      if (myTotal && myRank) { var pct = Math.round(myRank / myTotal * 100); head += '，超过了约 ' + (100 - pct) + '% 的同学。'; }
      else head += '。';
      return head + '\n你可以继续问我「我的成绩」查看各科分数。';
    }
    if (studentMode && has(['我的成绩', '我成绩', '我的分数', '我考得', '我怎么样', '我的情况', '我的平均分', '我平均', '我的平均', '我考了多少'])) {
      var arr = D.scores;
      if (!arr.length) return '你目前还没有成绩记录。';
      var vals = arr.map(function (s) { return s.score; });
      var avg = vals.reduce(function (a, b) { return a + b; }, 0) / vals.length;
      var t = '你的成绩：共 ' + arr.length + ' 科，平均 ' + avg.toFixed(1) + ' 分，最高 ' + fmtg(Math.max.apply(null, vals)) + '，最低 ' + fmtg(Math.min.apply(null, vals)) + '\n';
      arr.forEach(function (s) { t += '• ' + s.subject + '：' + fmtg(s.score) + ' 分\n'; });
      return t;
    }
    if (has(['不及格', '挂科', '没及格'])) {
      var fails = D.scores.filter(function (s) { return s.score < 60; });
      if (!fails.length) return '好消息！目前没有不及格的科目，大家都过关了。';
      var t2 = '目前共有 ' + fails.length + ' 人次不及格：\n';
      fails.slice(0, 15).forEach(function (s) { t2 += '• ' + stuName(s.student_id) + ' 的' + s.subject + ' ' + fmtg(s.score) + ' 分\n'; });
      return t2;
    }
    if (has(['排名', '最好', '第一', '最高', '优秀', '厉害', '名次'])) {
      if (studentMode && myRank !== null && myRank !== undefined)
        return '你在全班 ' + myTotal + ' 名有成绩的同学中，综合平均分排名 <b>第 ' + myRank + ' 名</b>，平均分 ' + myAvg.toFixed(1) + ' 分。\n你可以继续问我「我的成绩」查看各科分数。';
      var by = {};
      D.students.forEach(function (st) {
        var a = D.scores.filter(function (s) { return s.student_id === st.id; });
        if (a.length) by[st.id] = a.reduce(function (x, y) { return x + y.score; }, 0) / a.length;
      });
      var rankedSt = D.students.filter(function (st) { return by[st.id] !== undefined; })
        .sort(function (a, b) { return by[b.id] - by[a.id]; });
      if (!rankedSt.length) return '目前还没有成绩数据，无法排名。';
      var t3 = '按平均分排名（共 ' + rankedSt.length + ' 人）：\n';
      rankedSt.slice(0, 8).forEach(function (st, i) { t3 += (i + 1) + '. ' + st.name + ' — 平均 ' + by[st.id].toFixed(1) + ' 分\n'; });
      return t3;
    }
    if (has(['及格率', '优秀率', '统计', '整体', '平均成绩', '总体', '全班', '多少人', '几个学生'])) {
      var sc = D.scores;
      if (!sc.length) return '目前还没有成绩数据。';
      var total = sc.length;
      var av = sc.reduce(function (a, b) { return a + b.score; }, 0) / total;
      var psv = sc.filter(function (s) { return s.score >= 60; }).length * 100 / total;
      var esv = sc.filter(function (s) { return s.score >= 90; }).length * 100 / total;
      var subs = {}; sc.forEach(function (s) { subs[s.subject] = 1; });
      return '系统概况：\n• 学生 ' + D.students.length + ' 人，成绩记录 ' + total + ' 条\n• 总平均分 ' + av.toFixed(1) + '\n• 及格率 ' + psv.toFixed(1) + '%\n• 优秀率 ' + esv.toFixed(1) + '%\n• 共开设 ' + Object.keys(subs).length + ' 个科目';
    }
    var subnames = Array.from(new Set(D.scores.map(function (s) { return s.subject; }))).sort(function (a, b) { return b.length - a.length; });
    for (var i = 0; i < subnames.length; i++) {
      var sub = subnames[i];
      if (q.indexOf(sub) >= 0) {
        var arr2 = D.scores.filter(function (s) { return s.subject === sub; }).map(function (s) { return s.score; });
        var mx2 = Math.max.apply(null, arr2), mn2 = Math.min.apply(null, arr2);
        var av2 = arr2.reduce(function (a, b) { return a + b; }, 0) / arr2.length;
        return '「' + sub + '」整体情况：\n• 参考人数 ' + arr2.length + ' 人\n• 平均 ' + av2.toFixed(1) + ' 分\n• 最高 ' + fmtg(mx2) + ' 分，最低 ' + fmtg(mn2) + ' 分\n';
      }
    }
    var students = D.students.slice().sort(function (a, b) { return b.name.length - a.name.length; });
    for (var j = 0; j < students.length; j++) {
      var st2 = students[j];
      if (q.indexOf(st2.name) >= 0) {
        var arr3 = D.scores.filter(function (s) { return s.student_id === st2.id; });
        if (!arr3.length) return st2.name + ' 目前还没有成绩记录。';
        var v3 = arr3.map(function (s) { return s.score; });
        var av3 = v3.reduce(function (a, b) { return a + b; }, 0) / v3.length;
        var t4 = st2.name + ' 的成绩：共 ' + arr3.length + ' 科，平均 ' + av3.toFixed(1) + ' 分，最高 ' + fmtg(Math.max.apply(null, v3)) + '，最低 ' + fmtg(Math.min.apply(null, v3)) + '\n';
        arr3.forEach(function (s) { t4 += '• ' + s.subject + '：' + fmtg(s.score) + ' 分\n'; });
        return t4;
      }
    }
    return '我不太确定你的问题。你可以问我：\n• 「谁不及格？」\n• 「张三的成绩怎么样？」\n• 「班级排名」\n• 「高等数学考得怎么样？」\n• 「全班及格率是多少？」\n输入「帮助」查看全部功能。';
  }

  /* ---------- 接口分发 ---------- */
  function handleApi(method, route, query, body, token) {
    var ok = function (msg) { var r = { ok: true }; if (msg) r.msg = msg; return r; };
    var fail = function (msg, code) { return { ok: false, msg: msg, _code: code || 200 }; };
    var res = fail('接口不存在');

    if (route === '/api/login' && method === 'POST') {
      var endpoint = body.endpoint || 'teacher';
      var u = (body.username || '').trim(), p = body.password || '';
      if (endpoint === 'student') {
        var stu = null;
        for (var i = 0; i < db.students.length; i++)
          if (db.students[i].student_no === u && (db.students[i].password || '123456') === p) { stu = db.students[i]; break; }
        if (stu) {
          var tk = randToken();
          db.sessions[tk] = { username: u, name: stu.name, role: '学生', endpoint: 'student', student_id: stu.id, expiry: Date.now() + 8 * 3600 * 1000 };
          saveDb();
          res = { ok: true, token: tk, username: u, role: '学生', name: stu.name, student_id: stu.id, endpoint: 'student' };
        } else res = fail('学号或密码错误');
      } else {
        var user = null;
        for (var m = 0; m < db.users.length; m++) if (db.users[m].username === u && db.users[m].password === p) { user = db.users[m]; break; }
        if (user) {
          var tk2 = randToken();
          db.sessions[tk2] = { username: user.username, name: user.username, role: user.role, endpoint: 'teacher', expiry: Date.now() + 8 * 3600 * 1000 };
          saveDb();
          res = { ok: true, token: tk2, username: user.username, role: user.role, name: user.username, endpoint: 'teacher' };
        } else res = fail('用户名或密码错误');
      }
    } else if (route === '/api/check') {
      var sess = db.sessions[token];
      res = { ok: !!(sess && sess.expiry > Date.now()) };
    } else if (route === '/api/logout' && method === 'POST') {
      delete db.sessions[token]; saveDb(); res = ok();
    } else if (route.indexOf('/api/') === 0) {
      var sess2 = db.sessions[token];
      if (!sess2 || sess2.expiry <= Date.now()) return fail('登录已过期，请重新登录');
      var isTeacher = sess2.role === '管理员' || sess2.role === '教师';
      var mySid = sess2.student_id;
      var WRITE = [['/api/students', 'POST'], ['/api/student', 'PUT'], ['/api/student', 'DELETE'], ['/api/scores', 'POST'], ['/api/score', 'DELETE'], ['/api/enroll', 'POST']];
      if (!isTeacher && WRITE.some(function (x) { return x[0] === route && x[1] === method; })) return fail('无权限：仅教师可录入或修改成绩', 403);

      if (route === '/api/students' && method === 'GET') {
        var kw = (query.keyword || '').toLowerCase();
        var pool = isTeacher ? db.students : db.students.filter(function (s) { return s.id === mySid; });
        var data = pool.filter(function (s) { return !kw || ((s.name + ' ' + s.student_no + ' ' + s.class_name).toLowerCase().indexOf(kw) >= 0); });
        res = { ok: true, data: data, total: data.length };
      } else if (route === '/api/students' && method === 'POST') {
        if (!body.name) res = fail('姓名不能为空');
        else {
          db.students.push({ id: db.next_stu, name: body.name, student_no: body.student_no || '', gender: body.gender || '', class_name: body.class_name || '', phone: body.phone || '', password: '123456' });
          db.next_stu += 1; saveDb(); res = ok('学生添加成功');
        }
      } else if (route === '/api/student' && method === 'PUT') {
        var sid = parseInt(query.id || '0', 10);
        var st = null;
        for (var a = 0; a < db.students.length; a++) if (db.students[a].id === sid) { st = db.students[a]; break; }
        if (!st) res = fail('未找到该学生');
        else {
          if (body.name) st.name = body.name;
          ['student_no', 'gender', 'class_name', 'phone'].forEach(function (k) { st[k] = body[k] || ''; });
          saveDb(); res = ok('学生信息已更新');
        }
      } else if (route === '/api/student' && method === 'DELETE') {
        var sid2 = parseInt(query.id || '0', 10);
        var before = db.students.length;
        db.students = db.students.filter(function (s) { return s.id !== sid2; });
        if (db.students.length < before) { db.scores = db.scores.filter(function (s) { return s.student_id !== sid2; }); saveDb(); res = ok('学生及其成绩已删除'); }
        else res = fail('未找到该学生');
      } else if (route === '/api/scores' && method === 'GET') {
        var fsid = parseInt(query.student_id || '0', 10), subj = query.subject || '';
        var pool2 = isTeacher ? db.scores : db.scores.filter(function (x) { return x.student_id === mySid; });
        var data2 = pool2.filter(function (s) { return (!fsid || s.student_id === fsid) && (!subj || s.subject.indexOf(subj) >= 0); }).map(scoreFull);
        res = { ok: true, data: data2 };
      } else if (route === '/api/scores' && method === 'POST') {
        var scid = parseInt(body.student_id, 10) || 0;
        var scv = parseFloat(body.score);
        if (isNaN(scv)) scv = -1;
        if (!scid || !body.subject) res = fail('请选择学生并填写科目');
        else if (scv < 0 || scv > 100) res = fail('成绩需在 0-100 之间');
        else {
          db.scores.push({ id: db.next_score, student_id: scid, subject: body.subject, score: scv, term: body.term || '', exam_date: body.exam_date || '' });
          db.next_score += 1; saveDb(); res = ok('成绩录入成功');
        }
      } else if (route === '/api/score' && method === 'DELETE') {
        var delid = parseInt(query.id || '0', 10);
        var b2 = db.scores.length;
        db.scores = db.scores.filter(function (s) { return s.id !== delid; });
        if (db.scores.length < b2) { saveDb(); res = ok('成绩记录已删除'); } else res = fail('未找到该记录');
      } else if (route === '/api/enroll' && method === 'POST') {
        if (!body.name || !body.subject) res = fail('姓名和科目不能为空');
        else {
          var es = parseFloat(body.score); if (isNaN(es)) es = -1;
          if (es < 0 || es > 100) res = fail('成绩需在 0-100 之间');
          else {
            var st3 = null;
            if (body.student_no) st3 = db.students.filter(function (s) { return s.student_no === body.student_no; })[0];
            if (!st3 && !body.student_no) st3 = db.students.filter(function (s) { return s.name === body.name; })[0];
            var isNew = false;
            if (!st3) { st3 = { id: db.next_stu, name: '', student_no: '', gender: '', class_name: '', phone: '', password: '123456' }; db.next_stu += 1; db.students.push(st3); isNew = true; }
            st3.name = body.name;
            ['student_no', 'gender', 'class_name', 'phone'].forEach(function (k) { if (body[k]) st3[k] = body[k]; });
            db.scores.push({ id: db.next_score, student_id: st3.id, subject: body.subject, score: es, term: body.term || '', exam_date: body.exam_date || '' });
            db.next_score += 1; saveDb();
            res = { ok: true, student_id: st3.id, created: isNew, msg: isNew ? '学生及成绩已添加' : '学生信息已更新，成绩已录入' };
          }
        }
      } else if (route === '/api/stats' && method === 'GET') {
        var sc2 = isTeacher ? db.scores : db.scores.filter(function (x) { return x.student_id === mySid; });
        var av = 0, ps = 0, es = 0;
        if (sc2.length) {
          av = sc2.reduce(function (a, b) { return a + b.score; }, 0) / sc2.length;
          ps = sc2.filter(function (s) { return s.score >= 60; }).length * 100 / sc2.length;
          es = sc2.filter(function (s) { return s.score >= 90; }).length * 100 / sc2.length;
        }
        var subjmap = {};
        sc2.forEach(function (s) { (subjmap[s.subject] = subjmap[s.subject] || []).push(s.score); });
        var subjects2 = Object.keys(subjmap).map(function (k) { var v = subjmap[k]; return { name: k, avg: v.reduce(function (a, b) { return a + b; }, 0) / v.length, count: v.length }; });
        res = { ok: true, total_students: isTeacher ? db.students.length : 1, total_scores: sc2.length, avg: av, pass_rate: ps, excellent_rate: es, subjects: subjects2 };
      } else if (route === '/api/analysis' && method === 'GET') {
        var aid = parseInt(query.id || '0', 10);
        res = localAnalysis(isTeacher ? aid : mySid);
      } else if (route === '/api/ai' && method === 'POST') {
        var question = body.question || '';
        if (isTeacher) res = { ok: true, answer: localAi(question) };
        else {
          var sdb = { students: db.students.filter(function (s) { return s.id === mySid; }), scores: db.scores.filter(function (x) { return x.student_id === mySid; }) };
          var by2 = {};
          db.students.forEach(function (st) { var arr = db.scores.filter(function (s) { return s.student_id === st.id; }); if (arr.length) by2[st.id] = arr.reduce(function (a, b) { return a + b.score; }, 0) / arr.length; });
          var rankedIds = Object.keys(by2).map(Number).sort(function (a, b) { return by2[b] - by2[a]; });
          var myRank = rankedIds.indexOf(mySid) >= 0 ? rankedIds.indexOf(mySid) + 1 : null;
          var adviceKeys = ['学习建议', '建议', '薄弱', '我的分析', '怎么提高', '如何改进', '怎么提升'];
          if (adviceKeys.some(function (k) { return question.indexOf(k) >= 0; })) {
            var ana = localAnalysis(mySid);
            var items = ana.advice || [];
            if (items.length) res = { ok: true, answer: '给你的学习建议：\n' + items.map(function (x) { return '• ' + x.text; }).join('\n') };
            else res = { ok: true, answer: '你目前还没有成绩记录，暂时无法生成学习建议。' };
          } else res = { ok: true, answer: localAi(question, true, myRank, rankedIds.length, by2[mySid], sdb) };
        }
      } else if (route === '/api/export' && method === 'GET') {
        if (!isTeacher) return fail('无权限：仅教师可导出数据', 403);
        res = { students: db.students, scores: db.scores.map(scoreFull) };
      }
    }
    return res;
  }

  /* ---------- 拦截 fetch ---------- */
  var nativeFetch = window.fetch ? window.fetch.bind(window) : null;
  window.fetch = function (input, init) {
    var url = (typeof input === 'string') ? input : (input && input.url) || '';
    if (url.indexOf('/api/') < 0) {
      if (nativeFetch) return nativeFetch(input, init);
      return Promise.reject(new Error('无法加载资源: ' + url));
    }
    var parsed, pathname, query = {};
    try { parsed = new URL(url, window.location.href); pathname = parsed.pathname; parsed.searchParams.forEach(function (v, k) { query[k] = v; }); }
    catch (e) { pathname = url.split('?')[0]; }
    var method = ((init && init.method) || 'GET').toUpperCase();
    var body = {};
    try { body = (init && init.body) ? JSON.parse(init.body) : {}; } catch (e) { body = {}; }
    var token = '';
    if (init && init.headers) token = init.headers['X-Token'] || init.headers['x-token'] || '';
    var out;
    try { out = handleApi(method, pathname, query, body, token); }
    catch (e) { out = { ok: false, msg: '本地处理出错：' + e.message }; }
    var bodyText = JSON.stringify(out);
    return Promise.resolve({
      ok: true, status: out._code || 200,
      text: function () { return Promise.resolve(bodyText); },
      json: function () { return Promise.resolve(out); }
    });
  };
})();
