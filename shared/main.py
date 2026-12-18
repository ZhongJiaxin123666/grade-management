# -*- coding: utf-8 -*-
"""
学生成绩管理系统 - 共享数据后端
所有人打开同一个链接，看到的是同一份数据（存服务端 data.json）。
Python 标准库实现，零依赖，监听 PORT 环境变量，绑定 0.0.0.0。
"""
import os, json, time, random, string, threading
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs, unquote

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_FILE = os.path.join(BASE_DIR, "data.json")
PORT = int(os.environ.get("PORT", "3000"))
LOCK = threading.Lock()

# ---------- 数据持久化 ----------
def seed_data():
    return {
        "next_stu": 31, "next_score": 88,
        "users": [
            {"username": "admin", "password": "123456", "role": "管理员"},
            {"username": "teacher", "password": "123456", "role": "教师"},
        ],
        "students": [
            {"id": 1, "name": "张三", "student_no": "20260001", "gender": "男", "class_name": "计算机2401班", "phone": "13800138001"},
            {"id": 2, "name": "李娜", "student_no": "20260002", "gender": "女", "class_name": "计算机2401班", "phone": "13800138002"},
            {"id": 3, "name": "王强", "student_no": "20260003", "gender": "男", "class_name": "软件工程2402班", "phone": "13800138003"},
            {"id": 4, "name": "刘洋", "student_no": "20260004", "gender": "女", "class_name": "软件工程2402班", "phone": "13800138004"},
            {"id": 5, "name": "陈静", "student_no": "20260005", "gender": "女", "class_name": "人工智能2401班", "phone": "13800138005"},
            {"id": 6, "name": "赵敏", "student_no": "20260006", "gender": "女", "class_name": "计算机2601班", "phone": "13900100000"},
            {"id": 7, "name": "钱伟", "student_no": "20260007", "gender": "男", "class_name": "软件工程2602班", "phone": "13900100001"},
            {"id": 8, "name": "孙丽", "student_no": "20260008", "gender": "女", "class_name": "人工智能2601班", "phone": "13900100002"},
            {"id": 9, "name": "周杰", "student_no": "20260009", "gender": "男", "class_name": "计算机2601班", "phone": "13900100003"},
            {"id": 10, "name": "吴强", "student_no": "20260010", "gender": "男", "class_name": "软件工程2602班", "phone": "13900100004"},
            {"id": 11, "name": "郑芳", "student_no": "20260011", "gender": "女", "class_name": "人工智能2601班", "phone": "13900100005"},
            {"id": 12, "name": "王超", "student_no": "20260012", "gender": "男", "class_name": "计算机2601班", "phone": "13900100006"},
            {"id": 13, "name": "冯婷", "student_no": "20260013", "gender": "女", "class_name": "软件工程2602班", "phone": "13900100007"},
            {"id": 14, "name": "陈浩", "student_no": "20260014", "gender": "男", "class_name": "人工智能2601班", "phone": "13900100008"},
            {"id": 15, "name": "褚静", "student_no": "20260015", "gender": "女", "class_name": "计算机2601班", "phone": "13900100009"},
            {"id": 16, "name": "卫东", "student_no": "20260016", "gender": "男", "class_name": "软件工程2602班", "phone": "13900100010"},
            {"id": 17, "name": "蒋雯", "student_no": "20260017", "gender": "女", "class_name": "人工智能2601班", "phone": "13900100011"},
            {"id": 18, "name": "沈磊", "student_no": "20260018", "gender": "男", "class_name": "计算机2601班", "phone": "13900100012"},
            {"id": 19, "name": "韩雪", "student_no": "20260019", "gender": "女", "class_name": "软件工程2602班", "phone": "13900100013"},
            {"id": 20, "name": "杨帆", "student_no": "20260020", "gender": "男", "class_name": "人工智能2601班", "phone": "13900100014"},
            {"id": 21, "name": "朱琳", "student_no": "20260021", "gender": "女", "class_name": "计算机2601班", "phone": "13900100015"},
            {"id": 22, "name": "秦明", "student_no": "20260022", "gender": "男", "class_name": "软件工程2602班", "phone": "13900100016"},
            {"id": 23, "name": "尤佳", "student_no": "20260023", "gender": "女", "class_name": "人工智能2601班", "phone": "13900100017"},
            {"id": 24, "name": "许峰", "student_no": "20260024", "gender": "男", "class_name": "计算机2601班", "phone": "13900100018"},
            {"id": 25, "name": "何燕", "student_no": "20260025", "gender": "女", "class_name": "软件工程2602班", "phone": "13900100019"},
            {"id": 26, "name": "吕刚", "student_no": "20260026", "gender": "男", "class_name": "人工智能2601班", "phone": "13900100020"},
            {"id": 27, "name": "施婷", "student_no": "20260027", "gender": "女", "class_name": "计算机2601班", "phone": "13900100021"},
            {"id": 28, "name": "张宇", "student_no": "20260028", "gender": "男", "class_name": "软件工程2602班", "phone": "13900100022"},
            {"id": 29, "name": "孔亮", "student_no": "20260029", "gender": "男", "class_name": "人工智能2601班", "phone": "13900100023"},
            {"id": 30, "name": "曹颖", "student_no": "20260030", "gender": "女", "class_name": "计算机2601班", "phone": "13900100024"},
        ],
        "scores": [
            {"id": 1, "student_id": 1, "subject": "高等数学", "score": 92, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 2, "student_id": 1, "subject": "大学英语", "score": 85, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 3, "student_id": 1, "subject": "C语言程序设计", "score": 96, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 4, "student_id": 2, "subject": "高等数学", "score": 78, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 5, "student_id": 2, "subject": "大学英语", "score": 91, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 6, "student_id": 2, "subject": "C语言程序设计", "score": 83, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 7, "student_id": 3, "subject": "高等数学", "score": 56, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 8, "student_id": 3, "subject": "大学英语", "score": 72, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 9, "student_id": 3, "subject": "C语言程序设计", "score": 68, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 10, "student_id": 4, "subject": "高等数学", "score": 88, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 11, "student_id": 4, "subject": "大学英语", "score": 95, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 12, "student_id": 5, "subject": "高等数学", "score": 81, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 13, "student_id": 6, "subject": "高等数学", "score": 92, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 14, "student_id": 6, "subject": "大学英语", "score": 88, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 15, "student_id": 6, "subject": "C语言程序设计", "score": 95, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 16, "student_id": 7, "subject": "高等数学", "score": 78, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 17, "student_id": 7, "subject": "大学英语", "score": 85, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 18, "student_id": 7, "subject": "C语言程序设计", "score": 72, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 19, "student_id": 8, "subject": "高等数学", "score": 66, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 20, "student_id": 8, "subject": "大学英语", "score": 74, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 21, "student_id": 8, "subject": "C语言程序设计", "score": 81, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 22, "student_id": 9, "subject": "高等数学", "score": 55, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 23, "student_id": 9, "subject": "大学英语", "score": 68, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 24, "student_id": 9, "subject": "C语言程序设计", "score": 63, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 25, "student_id": 10, "subject": "高等数学", "score": 88, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 26, "student_id": 10, "subject": "大学英语", "score": 92, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 27, "student_id": 10, "subject": "C语言程序设计", "score": 90, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 28, "student_id": 11, "subject": "高等数学", "score": 73, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 29, "student_id": 11, "subject": "大学英语", "score": 79, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 30, "student_id": 11, "subject": "C语言程序设计", "score": 76, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 31, "student_id": 12, "subject": "高等数学", "score": 48, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 32, "student_id": 12, "subject": "大学英语", "score": 61, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 33, "student_id": 12, "subject": "C语言程序设计", "score": 58, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 34, "student_id": 13, "subject": "高等数学", "score": 95, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 35, "student_id": 13, "subject": "大学英语", "score": 90, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 36, "student_id": 13, "subject": "C语言程序设计", "score": 93, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 37, "student_id": 14, "subject": "高等数学", "score": 82, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 38, "student_id": 14, "subject": "大学英语", "score": 77, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 39, "student_id": 14, "subject": "C语言程序设计", "score": 85, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 40, "student_id": 15, "subject": "高等数学", "score": 69, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 41, "student_id": 15, "subject": "大学英语", "score": 72, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 42, "student_id": 15, "subject": "C语言程序设计", "score": 66, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 43, "student_id": 16, "subject": "高等数学", "score": 91, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 44, "student_id": 16, "subject": "大学英语", "score": 86, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 45, "student_id": 16, "subject": "C语言程序设计", "score": 89, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 46, "student_id": 17, "subject": "高等数学", "score": 58, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 47, "student_id": 17, "subject": "大学英语", "score": 65, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 48, "student_id": 17, "subject": "C语言程序设计", "score": 70, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 49, "student_id": 18, "subject": "高等数学", "score": 76, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 50, "student_id": 18, "subject": "大学英语", "score": 81, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 51, "student_id": 18, "subject": "C语言程序设计", "score": 79, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 52, "student_id": 19, "subject": "高等数学", "score": 84, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 53, "student_id": 19, "subject": "大学英语", "score": 88, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 54, "student_id": 19, "subject": "C语言程序设计", "score": 82, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 55, "student_id": 20, "subject": "高等数学", "score": 63, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 56, "student_id": 20, "subject": "大学英语", "score": 59, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 57, "student_id": 20, "subject": "C语言程序设计", "score": 66, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 58, "student_id": 21, "subject": "高等数学", "score": 97, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 59, "student_id": 21, "subject": "大学英语", "score": 94, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 60, "student_id": 21, "subject": "C语言程序设计", "score": 96, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 61, "student_id": 22, "subject": "高等数学", "score": 71, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 62, "student_id": 22, "subject": "大学英语", "score": 68, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 63, "student_id": 22, "subject": "C语言程序设计", "score": 74, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 64, "student_id": 23, "subject": "高等数学", "score": 86, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 65, "student_id": 23, "subject": "大学英语", "score": 90, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 66, "student_id": 23, "subject": "C语言程序设计", "score": 88, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 67, "student_id": 24, "subject": "高等数学", "score": 52, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 68, "student_id": 24, "subject": "大学英语", "score": 60, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 69, "student_id": 24, "subject": "C语言程序设计", "score": 57, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 70, "student_id": 25, "subject": "高等数学", "score": 79, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 71, "student_id": 25, "subject": "大学英语", "score": 83, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 72, "student_id": 25, "subject": "C语言程序设计", "score": 77, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 73, "student_id": 26, "subject": "高等数学", "score": 68, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 74, "student_id": 26, "subject": "大学英语", "score": 72, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 75, "student_id": 26, "subject": "C语言程序设计", "score": 70, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 76, "student_id": 27, "subject": "高等数学", "score": 93, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 77, "student_id": 27, "subject": "大学英语", "score": 89, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 78, "student_id": 27, "subject": "C语言程序设计", "score": 91, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 79, "student_id": 28, "subject": "高等数学", "score": 74, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 80, "student_id": 28, "subject": "大学英语", "score": 66, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 81, "student_id": 28, "subject": "C语言程序设计", "score": 80, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 82, "student_id": 29, "subject": "高等数学", "score": 61, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 83, "student_id": 29, "subject": "大学英语", "score": 58, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 84, "student_id": 29, "subject": "C语言程序设计", "score": 64, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 85, "student_id": 30, "subject": "高等数学", "score": 89, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 86, "student_id": 30, "subject": "大学英语", "score": 92, "term": "2026-1", "exam_date": "2026-12-18"},
            {"id": 87, "student_id": 30, "subject": "C语言程序设计", "score": 87, "term": "2026-1", "exam_date": "2026-12-18"},
        ],
        "sessions": {},
    }

def ensure_student_passwords(db):
    """为尚未设置登录密码的学生补默认密码 123456（兼容旧数据）。"""
    for s in db["students"]:
        if not s.get("password"):
            s["password"] = "123456"

def load_db():
    if not os.path.exists(DATA_FILE):
        db = seed_data()
        ensure_student_passwords(db)
        save_db(db)
        return db
    try:
        with open(DATA_FILE, "r", encoding="utf-8") as f:
            db = json.load(f)
        if "students" not in db or "scores" not in db:
            return seed_data()
        if "sessions" not in db:
            db["sessions"] = {}
        ensure_student_passwords(db)
        return db
    except Exception:
        return seed_data()

def save_db(db):
    tmp = DATA_FILE + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(db, f, ensure_ascii=False, indent=1)
    os.replace(tmp, DATA_FILE)

def stu_name(db, sid):
    for s in db["students"]:
        if s["id"] == sid:
            return s["name"]
    return "未知学生"

def score_full(db, sc):
    d = dict(sc)
    d["student_name"] = stu_name(db, sc["student_id"])
    return d

# ---------- AI 规则引擎 ----------
def local_ai(db, q, student_mode=False, my_rank=None, my_total=None, my_avg=None):
    q = (q or "").strip()
    low = q.lower()
    def has(keys):
        return any(k in q or k in low for k in keys)
    if has(["你好", "您好", "嗨", "hi", "hello", "帮助", "功能", "你是谁"]):
        if student_mode:
            return ("你好！我是你的成绩助手，可以帮你：\n"
                    "• 查看你自己的各科成绩\n• 了解你是否有不及格科目\n"
                    "• 查询你的班级排名与平均分\n• 针对薄弱科目给出学习建议\n直接输入问题即可。")
        return ("你好！我是成绩助手，可以帮你：\n"
                "• 查询学生成绩（如「张三的成绩」）\n• 查找不及格科目（如「谁不及格」）\n"
                "• 查看班级排名与平均分\n• 查询某科目整体情况\n• 统计学生数量、及格率\n直接输入问题即可。")
    # 学生端「我的排名 / 我的名次」单独处理：只回本人名次，不泄露他人姓名
    if student_mode and has(["我的排名", "我的名次", "我排名第", "我排第", "我第几名", "排第几", "我的位次"]):
        if my_rank is None:
            return "你目前还没有成绩记录，暂时无法排名。"
        head = f"你在全班 {my_total} 名有成绩的同学中，综合平均分排名 <b>第 {my_rank} 名</b>"
        if my_avg is not None:
            head += f"，你的平均分是 {my_avg:.1f} 分"
        if my_total and my_rank:
            pct = round(my_rank / my_total * 100)
            head += f"，超过了约 {100 - pct}% 的同学。"
        else:
            head += "。"
        return head + "\n你可以继续问我「我的成绩」查看各科分数。"
    if student_mode and has(["我的成绩", "我成绩", "我的分数", "我考得", "我怎么样", "我的情况",
                             "我的平均分", "我平均", "我的平均", "我考了多少"]):
        arr = db["scores"]
        if not arr:
            return "你目前还没有成绩记录。"
        vals = [s["score"] for s in arr]
        avg = sum(vals) / len(vals)
        t = f"你的成绩：共 {len(arr)} 科，平均 {avg:.1f} 分，最高 {max(vals):g}，最低 {min(vals):g}\n"
        for s in arr:
            t += f"• {s['subject']}：{s['score']:g} 分\n"
        return t
    if has(["不及格", "挂科", "没及格"]):
        fails = [s for s in db["scores"] if s["score"] < 60]
        if not fails:
            return "好消息！目前没有不及格的科目，大家都过关了。"
        t = f"目前共有 {len(fails)} 人次不及格：\n"
        for s in fails[:15]:
            t += f"• {stu_name(db, s['student_id'])} 的{s['subject']} {s['score']:g} 分\n"
        return t
    if has(["排名", "最好", "第一", "最高", "优秀", "厉害", "名次"]):
        if student_mode and my_rank is not None:
            return (f"你在全班 {my_total} 名有成绩的同学中，综合平均分排名 <b>第 {my_rank} 名</b>"
                    f"，平均分 {my_avg:.1f} 分。\n你可以继续问我「我的成绩」查看各科分数。")
        by = {}
        for st in db["students"]:
            arr = [s for s in db["scores"] if s["student_id"] == st["id"]]
            if arr:
                by[st["id"]] = sum(s["score"] for s in arr) / len(arr)
        ranked = sorted([st for st in db["students"] if st["id"] in by],
                        key=lambda st: by[st["id"]], reverse=True)
        if not ranked:
            return "目前还没有成绩数据，无法排名。"
        t = f"按平均分排名（共 {len(ranked)} 人）：\n"
        for i, st in enumerate(ranked[:8]):
            t += f"{i+1}. {st['name']} — 平均 {by[st['id']]:.1f} 分\n"
        return t
    if has(["及格率", "优秀率", "统计", "整体", "平均成绩", "总体", "全班", "多少人", "几个学生"]):
        sc = db["scores"]
        if not sc:
            return "目前还没有成绩数据。"
        total = len(sc)
        avg = sum(s["score"] for s in sc) / total
        ps = sum(1 for s in sc if s["score"] >= 60) * 100 / total
        es = sum(1 for s in sc if s["score"] >= 90) * 100 / total
        subs = set(s["subject"] for s in sc)
        return (f"系统概况：\n• 学生 {len(db['students'])} 人，成绩记录 {total} 条\n"
                f"• 总平均分 {avg:.1f}\n• 及格率 {ps:.1f}%\n• 优秀率 {es:.1f}%\n"
                f"• 共开设 {len(subs)} 个科目")
    # 科目：按名称长度降序匹配，避免短科目名抢先命中长科目名
    subnames = sorted(set(s["subject"] for s in db["scores"]), key=len, reverse=True)
    for sub in subnames:
        if sub in q:
            arr = [s for s in db["scores"] if s["subject"] == sub]
            mx = max(s["score"] for s in arr); mn = min(s["score"] for s in arr)
            av = sum(s["score"] for s in arr) / len(arr)
            return (f"「{sub}」整体情况：\n• 参考人数 {len(arr)} 人\n• 平均 {av:.1f} 分\n"
                    f"• 最高 {mx:g} 分，最低 {mn:g} 分\n")
    # 学生：按姓名长度降序匹配，避免「张三」抢先命中「张三丰」这类包含关系
    for st in sorted(db["students"], key=lambda s: len(s["name"]), reverse=True):
        if st["name"] in q:
            arr = [s for s in db["scores"] if s["student_id"] == st["id"]]
            if not arr:
                return f"{st['name']} 目前还没有成绩记录。"
            av = sum(s["score"] for s in arr) / len(arr)
            mx = max(s["score"] for s in arr); mn = min(s["score"] for s in arr)
            t = f"{st['name']} 的成绩：共 {len(arr)} 科，平均 {av:.1f} 分，最高 {mx:g}，最低 {mn:g}\n"
            for s in arr:
                t += f"• {s['subject']}：{s['score']:g} 分\n"
            return t
    return ("我不太确定你的问题。你可以问我：\n• 「谁不及格？」\n• 「张三的成绩怎么样？」\n"
            "• 「班级排名」\n• 「高等数学考得怎么样？」\n• 「全班及格率是多少？」\n输入「帮助」查看全部功能。")

# ---------- 个人成绩分析（含学习建议） ----------
def local_analysis(db, sid):
    st = next((s for s in db["students"] if s["id"] == sid), None)
    if not st:
        return {"ok": False, "msg": "未找到该学生"}
    mine = [s for s in db["scores"] if s["student_id"] == sid]
    cnt = len(mine)
    if cnt:
        vals = [s["score"] for s in mine]
        mx, mn = max(vals), min(vals)
        avg = sum(vals) / cnt
        ps = sum(1 for v in vals if v >= 60) * 100 / cnt
        exc = sum(1 for v in vals if v >= 90)
    else:
        mx = mn = avg = ps = exc = 0
    by = {}
    for s in db["students"]:
        arr = [x for x in db["scores"] if x["student_id"] == s["id"]]
        if arr:
            by[s["id"]] = sum(x["score"] for x in arr) / len(arr)
    ids = sorted(by.keys(), key=lambda k: by[k], reverse=True)
    rank = (ids.index(sid) + 1) if sid in ids else 0
    ranked = len(ids)
    subj = {}
    for s in mine:
        subj[s["subject"]] = s["score"]
    subjects = []
    for name, score in subj.items():
        arr = [s["score"] for s in db["scores"] if s["subject"] == name]
        cavg = sum(arr) / len(arr)
        subjects.append({"name": name, "score": score, "class_avg": cavg, "diff": score - cavg})

    advice = []
    def add(t, x): advice.append({"type": t, "text": x})
    if not cnt:
        add("info", "该学生暂无成绩记录，建议先录入成绩后再生成学习建议。")
    else:
        if avg >= 90 and rank == 1:
            add("good", f"整体表现非常突出，平均分 {avg:.1f}，班级第 1 名。建议保持优势，挑战更高难度内容。")
        elif avg >= 90:
            add("good", f"整体表现优秀，平均分 {avg:.1f}，班级第 {rank}/{ranked} 名。知识掌握扎实，保持当前节奏即可。")
        elif avg >= 75:
            add("good", f"整体表现良好，平均分 {avg:.1f}，班级第 {rank}/{ranked} 名。基础较稳，仍有上升空间。")
        elif avg >= 60:
            add("warn", f"整体达到及格水平，平均分 {avg:.1f}，班级第 {rank}/{ranked} 名。建议查漏补缺，争取向良好档迈进。")
        else:
            add("danger", f"平均分 {avg:.1f}，低于及格线，班级第 {rank}/{ranked} 名。需尽快梳理薄弱知识点，制定补强计划。")
        if subjects:
            worst = min(subjects, key=lambda s: s["diff"])
            if worst["diff"] < -3:
                add("danger", f"「{worst['name']}」是当前最薄弱科目：{worst['score']:g} 分，低于班级平均 {abs(worst['diff']):.1f} 分。建议优先安排该科复习，从错题和基础概念入手。")
            fc = sum(1 for s in subjects if s["score"] < 60)
            if fc > 0:
                add("danger", f"有 {fc} 个科目不及格，需重点关注并及时补考。建议先看懂课本例题，再针对性刷题巩固。")
            best = max(subjects, key=lambda s: s["diff"])
            if best["diff"] > 3:
                add("good", f"「{best['name']}」是优势科目：{best['score']:g} 分，高于班级平均 {best['diff']:.1f} 分。可保持学习方法。")
            if len(subjects) >= 2:
                hi = max(s["score"] for s in subjects); lo = min(s["score"] for s in subjects)
                if hi - lo > 20:
                    add("warn", f"各科差距达 {hi-lo:g} 分（最高 {hi:g} / 最低 {lo:g}），存在偏科。建议均衡分配学习时间。")
        for s in subjects:
            tip = None
            if "数学" in s["name"] or "高数" in s["name"]:
                tip = "数学类科目重在理解概念与多练真题，建议整理错题本，每周复盘一次。"
            elif "英语" in s["name"] or "外语" in s["name"]:
                tip = "英语类科目贵在坚持，建议每天背单词、读短文，积累词汇与语感。"
            elif any(k in s["name"].lower() for k in ["c语言", "程序", "编程", "数据结构"]):
                tip = "编程类科目需要多动手实践，建议独立完成课后习题并多写代码。"
            if tip:
                add("info", f"针对「{s['name']}」：{tip}")
    result = {
        "ok": True, "id": st["id"], "name": st["name"],
        "student_no": st.get("student_no", ""), "class_name": st.get("class_name", ""),
        "count": cnt, "avg": avg, "max": mx, "min": mn, "pass_rate": ps,
        "exc_count": exc, "rank": rank, "ranked": ranked,
        "subjects": subjects, "advice": advice,
    }
    return result

# ---------- 路由处理 ----------
def handle_api(method, route, query, body, token):
    with LOCK:
        db = load_db()
        ok = lambda msg=None: {"ok": True, **({"msg": msg} if msg else {})}
        def fail(msg, code=200):
            return {"ok": False, "msg": msg, "_code": code}
        res = fail("接口不存在")

        if route == "/api/login" and method == "POST":
            endpoint = body.get("endpoint", "teacher")   # teacher / student
            u = (body.get("username") or "").strip()
            p = body.get("password") or ""
            if endpoint == "student":
                # 学生端：学号 + 密码
                stu = next((s for s in db["students"]
                            if s.get("student_no") == u and (s.get("password") or "123456") == p), None)
                if stu:
                    tk = "tk" + "".join(random.choices(string.ascii_letters + string.digits, k=24))
                    db["sessions"][tk] = {"username": u, "name": stu["name"], "role": "学生",
                                          "endpoint": "student", "student_id": stu["id"],
                                          "expiry": time.time() + 8 * 3600}
                    save_db(db)
                    res = {"ok": True, "token": tk, "username": u, "role": "学生",
                           "name": stu["name"], "student_id": stu["id"], "endpoint": "student"}
                else:
                    res = fail("学号或密码错误")
            else:
                # 教师端：账号 + 密码
                user = next((x for x in db["users"] if x["username"] == u and x["password"] == p), None)
                if user:
                    tk = "tk" + "".join(random.choices(string.ascii_letters + string.digits, k=24))
                    db["sessions"][tk] = {"username": user["username"], "name": user["username"],
                                          "role": user["role"], "endpoint": "teacher",
                                          "expiry": time.time() + 8 * 3600}
                    save_db(db)
                    res = {"ok": True, "token": tk, "username": user["username"],
                           "role": user["role"], "name": user["username"], "endpoint": "teacher"}
                else:
                    res = fail("用户名或密码错误")

        elif route == "/api/check":
            sess = db["sessions"].get(token)
            res = {"ok": bool(sess and sess["expiry"] > time.time())}

        elif route == "/api/logout" and method == "POST":
            db["sessions"].pop(token, None)
            save_db(db)
            res = ok()

        elif route.startswith("/api/"):
            # 以下需鉴权
            sess = db["sessions"].get(token)
            if not sess or sess["expiry"] <= time.time():
                return fail("登录已过期，请重新登录")
            is_teacher = sess.get("role") in ("管理员", "教师")
            my_sid = sess.get("student_id")
            # 写操作：仅教师端可用（学生端一律拒绝）
            WRITE_ROUTES = (
                ("/api/students", "POST"), ("/api/student", "PUT"), ("/api/student", "DELETE"),
                ("/api/scores", "POST"), ("/api/score", "DELETE"), ("/api/enroll", "POST"),
            )
            if not is_teacher and (route, method) in WRITE_ROUTES:
                return fail("无权限：仅教师可录入或修改成绩", 403)

            if route == "/api/students" and method == "GET":
                kw = query.get("keyword", [""])[0].lower()
                if is_teacher:
                    pool = db["students"]
                else:
                    pool = [s for s in db["students"] if s["id"] == my_sid]
                data = [s for s in pool if not kw or kw in (s["name"] + " " + s["student_no"] + " " + s["class_name"]).lower()]
                res = {"ok": True, "data": data, "total": len(data)}

            elif route == "/api/students" and method == "POST":
                if not body.get("name"):
                    res = fail("姓名不能为空")
                else:
                    st = {"id": db["next_stu"], "name": body["name"], "student_no": body.get("student_no", ""),
                          "gender": body.get("gender", ""), "class_name": body.get("class_name", ""), "phone": body.get("phone", "")}
                    db["next_stu"] += 1
                    db["students"].append(st)
                    save_db(db)
                    res = ok("学生添加成功")

            elif route == "/api/student" and method == "PUT":
                sid = int(query.get("id", ["0"])[0])
                st = next((s for s in db["students"] if s["id"] == sid), None)
                if not st:
                    res = fail("未找到该学生")
                else:
                    if body.get("name"): st["name"] = body["name"]
                    for k in ("student_no", "gender", "class_name", "phone"):
                        st[k] = body.get(k, "")
                    save_db(db)
                    res = ok("学生信息已更新")

            elif route == "/api/student" and method == "DELETE":
                sid = int(query.get("id", ["0"])[0])
                before = len(db["students"])
                db["students"] = [s for s in db["students"] if s["id"] != sid]
                if len(db["students"]) < before:
                    db["scores"] = [s for s in db["scores"] if s["student_id"] != sid]
                    save_db(db)
                    res = ok("学生及其成绩已删除")
                else:
                    res = fail("未找到该学生")

            elif route == "/api/scores" and method == "GET":
                sid = int(query.get("student_id", ["0"])[0])
                subj = query.get("subject", [""])[0]
                pool = db["scores"] if is_teacher else [x for x in db["scores"] if x["student_id"] == my_sid]
                data = [score_full(db, s) for s in pool
                        if (not sid or s["student_id"] == sid) and (not subj or subj in s["subject"])]
                res = {"ok": True, "data": data}

            elif route == "/api/scores" and method == "POST":
                sid = body.get("student_id")
                try:
                    sc = float(body.get("score"))
                except (TypeError, ValueError):
                    sc = -1
                sid = int(sid) if str(sid).isdigit() else 0
                if not sid or not body.get("subject"):
                    res = fail("请选择学生并填写科目")
                elif sc < 0 or sc > 100:
                    res = fail("成绩需在 0-100 之间")
                else:
                    item = {"id": db["next_score"], "student_id": sid, "subject": body["subject"],
                            "score": sc, "term": body.get("term", ""), "exam_date": body.get("exam_date", "")}
                    db["next_score"] += 1
                    db["scores"].append(item)
                    save_db(db)
                    res = ok("成绩录入成功")

            elif route == "/api/score" and method == "DELETE":
                sid = int(query.get("id", ["0"])[0])
                before = len(db["scores"])
                db["scores"] = [s for s in db["scores"] if s["id"] != sid]
                if len(db["scores"]) < before:
                    save_db(db)
                    res = ok("成绩记录已删除")
                else:
                    res = fail("未找到该记录")

            elif route == "/api/enroll" and method == "POST":
                if not body.get("name") or not body.get("subject"):
                    res = fail("姓名和科目不能为空")
                else:
                    try:
                        sc = float(body.get("score"))
                    except (TypeError, ValueError):
                        sc = -1
                    if sc < 0 or sc > 100:
                        res = fail("成绩需在 0-100 之间")
                    else:
                        st = None
                        if body.get("student_no"):
                            st = next((s for s in db["students"] if s["student_no"] == body["student_no"]), None)
                        if not st and not body.get("student_no"):
                            st = next((s for s in db["students"] if s["name"] == body["name"]), None)
                        is_new = False
                        if not st:
                            st = {"id": db["next_stu"], "name": "", "student_no": "", "gender": "", "class_name": "", "phone": ""}
                            db["next_stu"] += 1
                            db["students"].append(st)
                            is_new = True
                        st["name"] = body["name"]
                        for k in ("student_no", "gender", "class_name", "phone"):
                            if body.get(k): st[k] = body[k]
                        db["scores"].append({"id": db["next_score"], "student_id": st["id"],
                            "subject": body["subject"], "score": sc, "term": body.get("term", ""),
                            "exam_date": body.get("exam_date", "")})
                        db["next_score"] += 1
                        save_db(db)
                        res = {"ok": True, "student_id": st["id"], "created": is_new,
                               "msg": "学生及成绩已添加" if is_new else "学生信息已更新，成绩已录入"}

            elif route == "/api/stats" and method == "GET":
                sc = db["scores"] if is_teacher else [x for x in db["scores"] if x["student_id"] == my_sid]
                if sc:
                    avg = sum(s["score"] for s in sc) / len(sc)
                    ps = sum(1 for s in sc if s["score"] >= 60) * 100 / len(sc)
                    es = sum(1 for s in sc if s["score"] >= 90) * 100 / len(sc)
                else:
                    avg = ps = es = 0
                subjmap = {}
                for s in sc:
                    subjmap.setdefault(s["subject"], []).append(s["score"])
                subjects = [{"name": k, "avg": sum(v) / len(v), "count": len(v)} for k, v in subjmap.items()]
                res = {"ok": True, "total_students": 1 if not is_teacher else len(db["students"]),
                       "total_scores": len(sc), "avg": avg, "pass_rate": ps,
                       "excellent_rate": es, "subjects": subjects}

            elif route == "/api/analysis" and method == "GET":
                sid = int(query.get("id", ["0"])[0])
                if not is_teacher:
                    sid = my_sid  # 学生只能查看自己的分析
                res = local_analysis(db, sid)

            elif route == "/api/ai" and method == "POST":
                if is_teacher:
                    res = {"ok": True, "answer": local_ai(db, body.get("question", ""))}
                else:
                    # 学生端 AI 只基于自己的数据，避免泄露他人信息；
                    # 但排名需要从完整数据里算出本人名次（只回名次数字，不泄露他人姓名）
                    sdb = {"students": [s for s in db["students"] if s["id"] == my_sid],
                           "scores": [x for x in db["scores"] if x["student_id"] == my_sid]}
                    by = {}
                    for st in db["students"]:
                        arr = [s["score"] for s in db["scores"] if s["student_id"] == st["id"]]
                        if arr:
                            by[st["id"]] = sum(arr) / len(arr)
                    ranked_ids = sorted(by, key=lambda k: by[k], reverse=True)
                    my_rank = ranked_ids.index(my_sid) + 1 if my_sid in ranked_ids else None
                    my_total = len(ranked_ids)
                    my_avg = by.get(my_sid)
                    question = body.get("question", "")
                    # 学习建议类问题：用完整数据生成个人分析建议（只含本人信息，不泄露他人姓名）
                    advice_keys = ["学习建议", "建议", "薄弱", "我的分析", "怎么提高", "如何改进", "怎么提升"]
                    if any(k in question for k in advice_keys):
                        ana = local_analysis(db, my_sid)
                        items = ana.get("advice", []) if isinstance(ana, dict) else []
                        if items:
                            lines = [x["text"] for x in items]
                            res = {"ok": True, "answer": "给你的学习建议：\n" + "\n".join("• " + x for x in lines)}
                        else:
                            res = {"ok": True, "answer": "你目前还没有成绩记录，暂时无法生成学习建议。"}
                    else:
                        res = {"ok": True, "answer": local_ai(sdb, question,
                               student_mode=True, my_rank=my_rank, my_total=my_total, my_avg=my_avg)}

            elif route == "/api/export" and method == "GET":
                if not is_teacher:
                    return fail("无权限：仅教师可导出数据", 403)
                res = {"students": db["students"], "scores": [score_full(db, s) for s in db["scores"]]}

        return res

# ---------- HTTP 服务 ----------
def response_code(res):
    """根据内部标记决定 HTTP 状态码，并移除内部字段。"""
    code = res.pop("_code", None)
    if code:
        return code
    return 401 if (not res.get("ok") and "登录" in str(res.get("msg", ""))) else 200

class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass  # 静默日志

    def _send(self, code, ctype, body_bytes):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body_bytes)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Headers", "Content-Type, X-Token")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS")
        self.end_headers()
        self.wfile.write(body_bytes)

    def send_json(self, code, obj):
        data = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self._send(code, "application/json; charset=utf-8", data)

    def do_OPTIONS(self):
        self.send_json(200, {"ok": True})

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path == "/" or parsed.path == "/index.html":
            try:
                with open(os.path.join(BASE_DIR, "index.html"), "rb") as f:
                    self._send(200, "text/html; charset=utf-8", f.read())
            except FileNotFoundError:
                self._send(404, "text/plain; charset=utf-8", "index.html 不存在".encode("utf-8"))
            return
        if parsed.path.startswith("/api/"):
            query = parse_qs(parsed.query)
            token = self.headers.get("X-Token", "")
            res = handle_api("GET", parsed.path, query, {}, token)
            code = response_code(res)
            self.send_json(code, res)
            return
        self._send(404, "text/plain; charset=utf-8", b"Not Found")

    def do_POST(self):
        parsed = urlparse(self.path)
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length).decode("utf-8", "replace") if length else ""
        try:
            body = json.loads(raw) if raw else {}
        except Exception:
            body = {}
        token = self.headers.get("X-Token", "")
        res = handle_api("POST", parsed.path, parse_qs(parsed.query), body, token)
        code = response_code(res)
        self.send_json(code, res)

    def do_PUT(self):
        parsed = urlparse(self.path)
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length).decode("utf-8", "replace") if length else ""
        try:
            body = json.loads(raw) if raw else {}
        except Exception:
            body = {}
        token = self.headers.get("X-Token", "")
        res = handle_api("PUT", parsed.path, parse_qs(parsed.query), body, token)
        code = response_code(res)
        self.send_json(code, res)

    def do_DELETE(self):
        parsed = urlparse(self.path)
        token = self.headers.get("X-Token", "")
        res = handle_api("DELETE", parsed.path, parse_qs(parsed.query), {}, token)
        code = response_code(res)
        self.send_json(code, res)

if __name__ == "__main__":
    load_db()  # 确保数据文件存在
    server = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    print(f"服务启动，端口 {PORT}", flush=True)
    server.serve_forever()
