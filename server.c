/*
 * ============================================================================
 * 学生成绩管理系统 —— 纯 C 语言实现的 HTTP 服务器
 * ============================================================================
 *
 * 【这个程序做了什么】
 * 它本身就是一个网站服务器：启动后在本机 8765 端口监听，浏览器访问
 * http://127.0.0.1:8765 就能看到网页。网页界面是 www/index.html（前端），
 * 而所有"业务逻辑"——登录、学生增删改查、成绩录入、统计排名、成绩分析、
 * AI 问答——全部由本文件的 C 代码完成。
 *
 * 【为什么用 C 也能做网站】
 * 浏览器只认识 HTTP 协议。本程序用 Winsock2（Windows 套接字）自己实现了
 * 一个最小化的 HTTP 服务器：接收浏览器发来的文本请求，解析出方法和路径，
 * 按路径调用对应的函数，再拼出 HTTP 响应文本发回去。整个过程不依赖任何
 * Web 框架，全部是标准 C + Windows API。
 *
 * 【数据怎么保存】
 * 数据在内存里用全局数组存放，每次修改后立刻写回 data/ 目录下的 UTF-8
 * 文本文件（用 | 分隔字段），这样程序关掉再开数据还在。首次启动会预置
 * 一批示例数据（5 名学生、12 条成绩）。
 *
 * 【编译与运行】
 *   编译: cl -nologo -utf-8 -Fe:server.exe server.c
 *   运行: server.exe    然后浏览器打开 http://127.0.0.1:8765
 *   (-utf-8 保证源码里的中文字符串被正确编译)
 * ============================================================================
 */

/* 允许使用 fopen/strcpy 等传统 C 函数而不触发 MSVC 的安全警告 */
#define _CRT_SECURE_NO_WARNINGS

/* 标准 C 库：文件读写、内存分配、字符串处理、时间 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
/* Windows 网络与系统 API：套接字、线程、临界区、控制台 */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
/* 告诉链接器链接 Winsock2 库（网络编程必需） */
#pragma comment(lib, "ws2_32.lib")

#define PORT 8765        /* 服务器监听端口：浏览器访问 http://127.0.0.1:8765 */
#define MAX_REQ 262144   /* 单个 HTTP 请求缓冲区上限 256KB（防止超大请求） */
#define MAX_OUT 524288   /* 单个 HTTP 响应缓冲区上限 512KB（装得下全部数据的 JSON） */
#define DATA_DIR "data"  /* 数据文件存放目录 */

/* ============================================================================
 * 数据结构：把现实中的"学生/成绩/会话/账号"映射成 C 的结构体
 * 每个结构体的字段都定长（固定大小的字符数组），便于用数组统一管理。
 * ============================================================================ */

/* 学生信息 */
typedef struct {
    int id;                  /* 唯一编号，自增，作为学生主键 */
    char name[64];           /* 姓名 */
    char student_no[32];     /* 学号（用于唯一识别学生） */
    char gender[16];         /* 性别 */
    char class_name[64];     /* 班级 */
    char phone[32];          /* 联系电话 */
} Student;

/* 一条成绩记录：通过 student_id 关联到某个学生 */
typedef struct {
    int id;                  /* 成绩记录编号，自增 */
    int student_id;          /* 所属学生的 id（外键，指向 Student.id） */
    char subject[64];        /* 科目名称，如"高等数学" */
    double score;            /* 分数（0-100） */
    char term[32];           /* 学期，如"2024-1" */
    char exam_date[32];      /* 考试日期，如"2025-01-10" */
} Score;

/* 登录会话：保存一次登录的状态，用随机 token 识别 */
typedef struct {
    char token[64];          /* 登录令牌（浏览器后续请求靠它证明身份） */
    char username[64];       /* 登录的账号名 */
    char role[64];           /* 角色："管理员" 或 "教师" */
    time_t expiry;           /* 过期时间（登录有效期 8 小时） */
} Session;

/* 用户账号 */
typedef struct {
    char username[64];       /* 用户名 */
    char password[64];       /* 密码（教学演示用明文，实际项目应加密存储） */
    char role[64];           /* 角色 */
} User;

/* ============================================================================
 * 全局数据：用定长数组当"内存数据库"存放所有数据
 * 说明：static 使这些数组只在本文档内可见；配套的 g_xxx_count 记录当前
 * 实际存了多少条，g_next_xxx_id 是下一个要分配的自增编号。
 * ============================================================================ */
static Student g_students[2000];     /* 学生数组，最多 2000 人 */
static int g_student_count = 0;      /* 当前学生数量 */
static Score g_scores[10000];        /* 成绩数组，最多 10000 条 */
static int g_score_count = 0;        /* 当前成绩条数 */
static Session g_sessions[128];      /* 活动会话数组，最多 128 个 */
static int g_session_count = 0;      /* 当前会话数量 */
static User g_users[32];             /* 账号数组，最多 32 个 */
static int g_user_count = 0;         /* 当前账号数量 */
static CRITICAL_SECTION g_lock;      /* 临界区：多线程下保护全局数据，防止同时写导致错乱 */
static int g_next_student_id = 1;    /* 下一个学生 id（从 1 开始自增） */
static int g_next_score_id = 1;      /* 下一条成绩 id（从 1 开始自增） */

/* ============================================================================
 * 通用工具函数：文件读写、字符串切分等基础操作
 * ============================================================================ */

/*
 * 把整个文件一次性读进内存，返回 malloc 出的缓冲区（用完需 free）。
 * path: 文件路径；out_len: 可选，用于回传文件字节数。
 * 做法：先 seek 到文件末尾算出长度，再分配同样大小的缓冲区读回来，末尾补 '\0'。
 */
static char *read_whole_file(const char *path, long *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, (size_t)n, f);
    buf[r] = '\0';
    fclose(f);
    if (out_len) *out_len = (long)r;
    return buf;
}

/* 把字符串 data 整体覆盖写入文件（二进制方式，避免译文换行符被改写） */
static void write_whole_file(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fwrite(data, 1, strlen(data), f);
    fclose(f);
}

/*
 * 按分隔符切分一行文本（会原地把分隔符改成 '\0'，保留空字段）。
 * 例如 "1|张三|男" 用 '|' 切分后得到三段：{"1","张三","男"}。
 * 返回切出的字段个数；out 存放各字段起始地址，max 是最多切几段。
 * 用于解析 data/*.txt 里用 | 分隔的数据行。
 */
static int split_fields(char *line, char sep, char **out, int max) {
    int n = 0;
    char *p = line;
    out[n++] = p;
    while (n < max && (p = strchr(p, sep)) != NULL) {
        *p = '\0';
        p++;
        out[n++] = p;
    }
    return n;
}

/* 去掉字符串末尾的换行符（\r 和 \n），fgets 读行后会带换行 */
static void trim_crlf(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\r' || s[n-1] == '\n')) s[--n] = '\0';
}

/* ============================================================================
 * 持久化：内存数组 <-> 磁盘文本文件
 * 每次增删改后立即把整个数组重写回 txt 文件，保证"关掉再开数据还在"。
 * 文件格式：一行一条记录，字段用 | 隔开，UTF-8 编码。
 * ============================================================================ */

/* 把全部学生写入 data/students.txt，每行格式：id|姓名|学号|性别|班级|电话 */
static void save_students(void) {
    char buf[MAX_OUT];
    buf[0] = '\0';
    size_t pos = 0;
    for (int i = 0; i < g_student_count; i++) {
        Student *s = &g_students[i];
        pos += (size_t)snprintf(buf + pos, sizeof(buf) - pos,
            "%d|%s|%s|%s|%s|%s\n",
            s->id, s->name, s->student_no, s->gender, s->class_name, s->phone);
    }
    write_whole_file(DATA_DIR "/students.txt", buf);
}

/* 把全部成绩写入 data/scores.txt，每行：id|学生id|科目|分数|学期|考试日期 */
static void save_scores(void) {
    char buf[MAX_OUT];
    buf[0] = '\0';
    size_t pos = 0;
    for (int i = 0; i < g_score_count; i++) {
        Score *s = &g_scores[i];
        pos += (size_t)snprintf(buf + pos, sizeof(buf) - pos,
            "%d|%d|%s|%.2f|%s|%s\n",
            s->id, s->student_id, s->subject, s->score, s->term, s->exam_date);
    }
    write_whole_file(DATA_DIR "/scores.txt", buf);
}

/*
 * 程序启动时从 data/ 目录把三个 txt 文件读回内存数组。
 * 依次加载：账号(users.txt)、学生(students.txt)、成绩(scores.txt)。
 * 同时把各自的"下一个自增 id"设置为现有最大 id + 1，避免编号重复。
 */
static void load_data(void) {
    g_student_count = 0;
    g_score_count = 0;
    g_user_count = 0;
    g_next_student_id = 1;
    g_next_score_id = 1;

    /* 账号 */
    char *u = read_whole_file(DATA_DIR "/users.txt", NULL);
    if (u) {
        char line[512];
        FILE *f = fopen(DATA_DIR "/users.txt", "r");
        while (f && fgets(line, sizeof(line), f)) {
            trim_crlf(line);
            if (!line[0]) continue;
            char *fld[8]; int n = split_fields(line, '|', fld, 8);
            if (n >= 2 && g_user_count < 32) {
                User *usr = &g_users[g_user_count++];
                strncpy(usr->username, fld[0], sizeof(usr->username)-1);
                strncpy(usr->password, fld[1], sizeof(usr->password)-1);
                if (n >= 3) strncpy(usr->role, fld[2], sizeof(usr->role)-1);
                else strcpy(usr->role, "教师");
            }
        }
        if (f) fclose(f);
        free(u);
    }

    /* 学生 */
    FILE *f = fopen(DATA_DIR "/students.txt", "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            trim_crlf(line);
            if (!line[0]) continue;
            char *fld[8]; int n = split_fields(line, '|', fld, 8);
            if (n >= 2 && g_student_count < 2000) {
                Student *s = &g_students[g_student_count++];
                s->id = atoi(fld[0]);
                strncpy(s->name, fld[1], sizeof(s->name)-1);
                if (n > 2) strncpy(s->student_no, fld[2], sizeof(s->student_no)-1);
                if (n > 3) strncpy(s->gender, fld[3], sizeof(s->gender)-1);
                if (n > 4) strncpy(s->class_name, fld[4], sizeof(s->class_name)-1);
                if (n > 5) strncpy(s->phone, fld[5], sizeof(s->phone)-1);
                if (s->id >= g_next_student_id) g_next_student_id = s->id + 1;
            }
        }
        fclose(f);
    }

    /* 成绩 */
    f = fopen(DATA_DIR "/scores.txt", "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            trim_crlf(line);
            if (!line[0]) continue;
            char *fld[8]; int n = split_fields(line, '|', fld, 8);
            if (n >= 4 && g_score_count < 10000) {
                Score *s = &g_scores[g_score_count++];
                s->id = atoi(fld[0]);
                s->student_id = atoi(fld[1]);
                strncpy(s->subject, fld[2], sizeof(s->subject)-1);
                s->score = atof(fld[3]);
                if (n > 4) strncpy(s->term, fld[4], sizeof(s->term)-1);
                if (n > 5) strncpy(s->exam_date, fld[5], sizeof(s->exam_date)-1);
                if (s->id >= g_next_score_id) g_next_score_id = s->id + 1;
            }
        }
        fclose(f);
    }
}

/*
 * 首次启动时预置示例数据：2 个账号、5 名学生、12 条成绩。
 * 只在 students.txt 不存在时调用（见 main），所以不会覆盖用户自己录入的数据。
 */
static void seed_data(void) {
    /* 账号 */
    write_whole_file(DATA_DIR "/users.txt",
        "admin|123456|管理员\nteacher|123456|教师\n");

    /* 学生 —— 预置 5 条 */
    write_whole_file(DATA_DIR "/students.txt",
        "1|张三|20240001|男|计算机2401班|13800138001\n"
        "2|李娜|20240002|女|计算机2401班|13800138002\n"
        "3|王强|20240003|男|软件工程2402班|13800138003\n"
        "4|刘洋|20240004|女|软件工程2402班|13800138004\n"
        "5|陈静|20240005|女|人工智能2401班|13800138005\n");

    /* 成绩 —— 预置 12 条 */
    write_whole_file(DATA_DIR "/scores.txt",
        "1|1|高等数学|92|2024-1|2025-01-10\n"
        "2|1|大学英语|85|2024-1|2025-01-10\n"
        "3|1|C语言程序设计|96|2024-1|2025-01-12\n"
        "4|2|高等数学|78|2024-1|2025-01-10\n"
        "5|2|大学英语|91|2024-1|2025-01-10\n"
        "6|2|C语言程序设计|83|2024-1|2025-01-12\n"
        "7|3|高等数学|56|2024-1|2025-01-10\n"
        "8|3|大学英语|72|2024-1|2025-01-10\n"
        "9|3|C语言程序设计|68|2024-1|2025-01-12\n"
        "10|4|高等数学|88|2024-1|2025-01-10\n"
        "11|4|大学英语|95|2024-1|2025-01-10\n"
        "12|5|高等数学|81|2024-1|2025-01-10\n");
}

/* ============================================================================
 * JSON 工具：由于没有引入第三方 JSON 库，这里用字符串查找实现"轻量解析"。
 * 本系统的数据都很简单（一维的键值对），这种写法足够，代码也更直观。
 * ============================================================================ */

/*
 * JSON 字符串转义：把特殊字符转成 JSON 合法写法，否则会破坏 JSON 结构。
 * 例如 " 转成 \"，换行转成 \n。生成 JSON 响应时凡是字符串字段都要先过一遍。
 */
static void json_escape(const char *src, char *dst, size_t dlen) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 6 < dlen; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"') { dst[j++]='\\'; dst[j++]='"'; }
        else if (c == '\\') { dst[j++]='\\'; dst[j++]='\\'; }
        else if (c == '\n') { dst[j++]='\\'; dst[j++]='n'; }
        else if (c == '\r') { dst[j++]='\\'; dst[j++]='r'; }
        else if (c == '\t') { dst[j++]='\\'; dst[j++]='t'; }
        else dst[j++] = (char)c;
    }
    dst[j] = '\0';
}

/*
 * 从 JSON 文本里取出字符串字段的值。
 * 做法：先拼出形如 "key" 的模式串用 strstr 定位，跳过冒号和空白，
 * 然后逐字符读出引号之间的内容，并把 \n \r \t \" 等转义还原。
 * 找到返回 1 并写入 out，没找到返回 0。
 */
static int json_get_string(const char *json, const char *key, char *out, size_t outlen) {
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return 0;
    p++;
    size_t j = 0;
    while (*p && j + 1 < outlen) {
        if (*p == '"') break;
        if (*p == '\\' && p[1]) {
            p++;
            char e = *p;
            if (e == 'n') out[j++] = '\n';
            else if (e == 'r') out[j++] = '\r';
            else if (e == 't') out[j++] = '\t';
            else out[j++] = e;
            p++;
        } else {
            out[j++] = *p++;
        }
    }
    out[j] = '\0';
    return 1;
}

/* 读取以"字符串形式"给出的数字字段（如 {"score":"88"}），内部转成 double */
static int json_get_double(const char *json, const char *key, double *out) {
    char tmp[128];
    if (!json_get_string(json, key, tmp, sizeof(tmp))) return 0;
    *out = atof(tmp);
    return 1;
}

/*
 * 读取数值字段，同时兼容两种写法：
 *   数字字面量 {"student_id":3}  和  字符串数字 {"student_id":"3"}
 * 因为前端不同地方可能用不同写法，这样处理更稳健。最终都用 atof 转成数字。
 */
static int json_get_number(const char *json, const char *key, double *out) {
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p == '"') {                 /* 字符串形式 */
        char tmp[128];
        if (!json_get_string(json, key, tmp, sizeof(tmp))) return 0;
        *out = atof(tmp);
        return 1;
    }
    char num[64];                    /* 数字字面量形式 */
    size_t j = 0;
    while (j < sizeof(num)-1 && (*p == '-' || *p == '+' || *p == '.' ||
           (*p >= '0' && *p <= '9'))) num[j++] = *p++;
    num[j] = '\0';
    if (!j) return 0;
    *out = atof(num);
    return 1;
}

/*
 * URL 解码：把地址栏里的 %XX（十六进制字节）和 + 还原成原字符。
 * 例如 "%E5%BC%A0" 还原成汉字"张"的 UTF-8 字节，'+' 还原成空格。
 * 用于解析 GET 请求查询串里的中文关键字。
 */
static void url_decode(const char *src, char *dst, size_t dlen) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < dlen; i++) {
        if (src[i] == '%' && src[i+1] && src[i+2]) {
            char hex[3] = { src[i+1], src[i+2], 0 };
            dst[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else if (src[i] == '+') dst[j++] = ' ';
        else dst[j++] = src[i];
    }
    dst[j] = 0;
}

/*
 * 从 URL 查询串里取参数值，如从 "id=3&subject=数学" 中取 key="id" 得到 "3"。
 * 做法：按 & 拆成一段段 "键=值"，找到键名匹配的一段，取值部分再 url_decode。
 * 找不到时把 out 置为空串。
 */
static void qs_get(const char *query, const char *key, char *out, size_t outlen) {
    out[0] = '\0';
    if (!query || !*query) return;
    char pat[128];
    snprintf(pat, sizeof(pat), "%s=", key);
    const char *p = query;
    while (p && *p) {
        const char *amp = strchr(p, '&');
        size_t len = amp ? (size_t)(amp - p) : strlen(p);
        if (len > strlen(pat) && strncmp(p, pat, strlen(pat)) == 0) {
            char raw[512];
            size_t n = len - strlen(pat);
            if (n >= sizeof(raw)) n = sizeof(raw)-1;
            memcpy(raw, p + strlen(pat), n);
            raw[n] = 0;
            url_decode(raw, out, outlen);
            return;
        }
        p = amp ? amp + 1 : NULL;
    }
}

/* ============================================================================
 * HTTP 层：解析浏览器请求 + 组装响应
 * 一个 HTTP 请求大致长这样：
 *   POST /api/login HTTP/1.1\r\n        <- 请求行：方法 + 路径
 *   Content-Length: 38\r\n              <- 请求头：正文长度
 *   X-Token: tkxxxx\r\n                 <- 请求头：登录令牌
 *   \r\n
 *   {"username":"admin",...}           <- 请求正文（JSON）
 * parse_request 就是把这段文本拆成下面的 Request 结构。
 * ============================================================================ */

/* 解析后的 HTTP 请求：把方法、路径、查询串、正文、令牌分别装好 */
typedef struct {
    char method[16];             /* 请求方法：GET / POST / PUT / DELETE / OPTIONS */
    char path[256];              /* 请求路径：如 /api/students（不含 ? 后的参数） */
    char query[1024];            /* 查询串：? 后面的部分，如 keyword=张三 */
    char body[MAX_REQ];          /* 请求正文：通常是 JSON 字符串 */
    char token[128];             /* X-Token 请求头的值，用于鉴权 */
    int body_len;                /* 请求正文实际字节数 */
} Request;

/* 从请求头里读出 Content-Length（正文有多少字节），没有则为 0 */
static int content_length(const char *buf) {
    const char *p = strstr(buf, "Content-Length:");
    if (!p) return 0;
    p += 15;
    while (*p == ' ') p++;
    return atoi(p);
}

/*
 * 解析 HTTP 请求：把原始请求文本 buf 拆进 req。
 * 步骤：① 找到 "\r\n\r\n" 区分请求头与正文；
 *       ② 从请求头第一行读出方法和路径；
 *       ③ 把路径里 ? 后的查询串单独存起来；
 *       ④ 提取 X-Token 头；⑤ 按 Content-Length 截取正文。
 */
static void parse_request(char *buf, int len, Request *req) {
    memset(req, 0, sizeof(*req));
    char *hdr_end = strstr(buf, "\r\n\r\n");
    int hlen = hdr_end ? (int)(hdr_end - buf) + 4 : len;

    char first[1024];
    size_t n = (size_t)(hlen < 1023 ? hlen : 1023);
    memcpy(first, buf, n); first[n] = 0;
    sscanf(first, "%15s %255s", req->method, req->path);

    char *q = strchr(req->path, '?');
    if (q) {
        *q = '\0';
        strncpy(req->query, q+1, sizeof(req->query)-1);
    }

    /* X-Token 头 */
    char *t = strstr(buf, "X-Token:");
    if (t && t < hdr_end) {
        t += 8;
        while (*t == ' ') t++;
        char *e = strchr(t, '\r');
        if (e) {
            size_t tl = (size_t)(e - t);
            if (tl >= sizeof(req->token)) tl = sizeof(req->token)-1;
            memcpy(req->token, t, tl);
            req->token[tl] = 0;
        }
    }

    int cl = content_length(buf);
    int blen = len - hlen;
    if (cl > 0 && cl < MAX_REQ && blen > cl) blen = cl;
    if (blen > 0 && blen < MAX_REQ) {
        memcpy(req->body, buf + hlen, (size_t)blen);
        req->body[blen] = 0;
        req->body_len = blen;
    }
}

/*
 * 可靠发送：send 一次不一定能把数据全部发出去，所以循环发送直到发完。
 * s 是客户端套接字，data/len 是要发的数据。
 */
static void send_all(SOCKET s, const char *data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) break;
        sent += n;
    }
}

/*
 * 发送一个完整的 HTTP 响应 = 响应头 + 响应正文。
 * code: 状态码（200 成功 / 401 未登录 / 404 不存在 / 405 方法不支持）。
 * ctype: 内容类型（如 application/json）。body: 正文内容。
 * 响应头里带了 CORS 相关字段，允许浏览器跨域访问（方便调试和部署）。
 */
static void respond(SOCKET s, int code, const char *ctype, const char *body) {
    char header[512];
    const char *reason = (code == 200) ? "OK" : (code == 401) ? "Unauthorized"
                       : (code == 404) ? "Not Found" : (code == 405) ? "Method Not Allowed" : "Bad Request";
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "Cache-Control: no-store\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Headers: Content-Type, X-Token\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "\r\n",
        code, reason, ctype, strlen(body));
    send_all(s, header, hlen);
    send_all(s, body, (int)strlen(body));
}

/* 便捷函数：以 JSON 格式发送响应（前端所有接口都返回 JSON） */
static void respond_json(SOCKET s, int code, const char *json) {
    respond(s, code, "application/json; charset=utf-8", json);
}

/* ============================================================================
 * 鉴权：验证浏览器发来的 token 是否是一个有效（未过期）的登录会话
 * 流程：登录成功 -> 服务器发一个 token 给浏览器 -> 浏览器每次请求都带上它
 *       -> 服务器在这里查表确认身份。这是 Web 开发最常见的"会话保持"原理。
 * ============================================================================ */

/* 检查 token 是否存在于会话表且未过期：有效返回 1，否则返回 0 */
static int check_auth(const char *token) {
    if (!token[0]) return 0;
    time_t now = time(NULL);
    for (int i = 0; i < g_session_count; i++) {
        if (strcmp(g_sessions[i].token, token) == 0 && g_sessions[i].expiry > now) return 1;
    }
    return 0;
}

/*
 * 登录成功后创建一个新会话：生成一个随机 token，记录账号和角色，
 * 有效期 8 小时（time+8*3600 秒），并把 token 返回给调用者。
 * 会话表满了就从头覆盖（所以最多同时支持 128 个登录）。
 * 注意：写会话表也要加临界区锁，因为多个线程可能同时登录。
 */
static const char *new_session(const char *username, const char *role) {
    char token[64];
    snprintf(token, sizeof(token), "tk%08lx%08lx",
             (unsigned long)time(NULL), (unsigned long)rand());
    EnterCriticalSection(&g_lock);
    if (g_session_count >= 128) g_session_count = 0;
    Session *s = &g_sessions[g_session_count++];
    strncpy(s->token, token, sizeof(s->token)-1);
    strncpy(s->username, username, sizeof(s->username)-1);
    strncpy(s->role, role, sizeof(s->role)-1);
    s->expiry = time(NULL) + 8 * 3600;
    LeaveCriticalSection(&g_lock);
    static char out[64];
    strncpy(out, token, sizeof(out)-1);
    return out;
}

/* ============================================================================
 * 业务 API：每个 api_xxx 函数对应一个具体功能，由 route() 按路径分发调用。
 * 它们统一做三件事：解析请求 -> 操作全局数据 -> 返回 JSON 响应。
 * ============================================================================ */

/*
 * 登录接口 POST /api/login
 * 从请求正文取 username/password，与 g_users 里的账号逐一比对；
 * 成功则创建会话并返回 token、用户名、角色，失败返回错误信息。
 */
static void api_login(SOCKET s, Request *req) {
    char user[64] = {0}, pass[64] = {0};
    json_get_string(req->body, "username", user, sizeof(user));
    json_get_string(req->body, "password", pass, sizeof(pass));
    User *found = NULL;
    for (int i = 0; i < g_user_count; i++) {
        if (strcmp(g_users[i].username, user) == 0 && strcmp(g_users[i].password, pass) == 0) {
            found = &g_users[i]; break;
        }
    }
    char out[1024];
    if (!found) {
        snprintf(out, sizeof(out), "{\"ok\":false,\"msg\":\"用户名或密码错误\"}");
        respond_json(s, 200, out);
        return;
    }
    const char *tok = new_session(found->username, found->role);
    snprintf(out, sizeof(out),
        "{\"ok\":true,\"token\":\"%s\",\"username\":\"%s\",\"role\":\"%s\"}",
        tok, found->username, found->role);
    respond_json(s, 200, out);
}

/* 检查登录状态 GET /api/check：前端刷新页面时用它判断 token 是否还有效 */
static void api_check(SOCKET s, Request *req) {
    char out[256];
    int ok = check_auth(req->token);
    snprintf(out, sizeof(out), "{\"ok\":%s}", ok ? "true" : "false");
    respond_json(s, 200, out);
}

/* 退出登录 POST /api/logout：把当前 token 从会话表里清除，使其立即失效 */
static void api_logout(SOCKET s, Request *req) {
    EnterCriticalSection(&g_lock);
    for (int i = 0; i < g_session_count; i++) {
        if (strcmp(g_sessions[i].token, req->token) == 0) {
            g_sessions[i].token[0] = 0;
            break;
        }
    }
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, "{\"ok\":true}");
}

/*
 * 把一条 Student 转成 JSON 片段（如 {"id":1,"name":"张三",...}）。
 * 所有字符串字段都要先 json_escape，防止姓名里的引号破坏 JSON。
 */
static void student_to_json(Student *st, char *out, size_t len) {
    char name[256], no[128], gender[64], cls[256], phone[128];
    json_escape(st->name, name, sizeof(name));
    json_escape(st->student_no, no, sizeof(no));
    json_escape(st->gender, gender, sizeof(gender));
    json_escape(st->class_name, cls, sizeof(cls));
    json_escape(st->phone, phone, sizeof(phone));
    snprintf(out, len,
        "{\"id\":%d,\"name\":\"%s\",\"student_no\":\"%s\",\"gender\":\"%s\",\"class_name\":\"%s\",\"phone\":\"%s\"}",
        st->id, name, no, gender, cls, phone);
}

/*
 * 学生列表 GET /api/students
 * 可选查询参数 keyword：按姓名/学号/班级模糊搜索（不区分英文大小写）。
 * 把所有（或匹配的学生）拼成 {"ok":true,"data":[...],"total":n} 返回。
 */
static void api_students_list(SOCKET s, Request *req) {
    char keyword[128] = {0};
    qs_get(req->query, "keyword", keyword, sizeof(keyword));
    char out[MAX_OUT];
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "{\"ok\":true,\"data\":[");
    int first = 1;
    for (int i = 0; i < g_student_count; i++) {
        Student *st = &g_students[i];
        if (keyword[0]) {
            char needle[128];
            strncpy(needle, keyword, sizeof(needle)-1);
            needle[sizeof(needle)-1] = '\0';
            _strlwr_s(needle, sizeof(needle));
            char hay[512];
            snprintf(hay, sizeof(hay), "%s %s %s", st->name, st->student_no, st->class_name);
            _strlwr_s(hay, sizeof(hay));
            if (!strstr(hay, needle)) continue;
        }
        char one[1024];
        student_to_json(st, one, sizeof(one));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "%s%s", first ? "" : ",", one);
        first = 0;
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "],\"total\":%d}", g_student_count);
    respond_json(s, 200, out);
}

/*
 * 添加学生 POST /api/students
 * 从正文取各字段，分配一个新 id 后追加到数组末尾，写回文件。
 * 姓名为空则拒绝。整段操作加临界区锁，保证多线程下数据一致。
 */
static void api_student_add(SOCKET s, Request *req) {
    char name[64]={0}, no[32]={0}, gender[16]={0}, cls[64]={0}, phone[32]={0};
    json_get_string(req->body, "name", name, sizeof(name));
    json_get_string(req->body, "student_no", no, sizeof(no));
    json_get_string(req->body, "gender", gender, sizeof(gender));
    json_get_string(req->body, "class_name", cls, sizeof(cls));
    json_get_string(req->body, "phone", phone, sizeof(phone));
    if (!name[0]) { respond_json(s, 200, "{\"ok\":false,\"msg\":\"姓名不能为空\"}"); return; }
    EnterCriticalSection(&g_lock);
    Student *st = &g_students[g_student_count++];
    st->id = g_next_student_id++;
    strncpy(st->name, name, sizeof(st->name)-1);
    strncpy(st->student_no, no, sizeof(st->student_no)-1);
    strncpy(st->gender, gender, sizeof(st->gender)-1);
    strncpy(st->class_name, cls, sizeof(st->class_name)-1);
    strncpy(st->phone, phone, sizeof(st->phone)-1);
    save_students();
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, "{\"ok\":true,\"msg\":\"学生添加成功\"}");
}

/*
 * 修改学生 PUT /api/student?id=xxx
 * 用查询串里的 id 找到学生（找不到则报错），再用正文里的新值覆盖各字段。
 */
static void api_student_update(SOCKET s, Request *req) {
    char idstr[32]={0}, name[64]={0}, no[32]={0}, gender[16]={0}, cls[64]={0}, phone[32]={0};
    qs_get(req->query, "id", idstr, sizeof(idstr));
    int id = atoi(idstr);
    json_get_string(req->body, "name", name, sizeof(name));
    json_get_string(req->body, "student_no", no, sizeof(no));
    json_get_string(req->body, "gender", gender, sizeof(gender));
    json_get_string(req->body, "class_name", cls, sizeof(cls));
    json_get_string(req->body, "phone", phone, sizeof(phone));
    EnterCriticalSection(&g_lock);
    Student *st = NULL;
    for (int i = 0; i < g_student_count; i++) if (g_students[i].id == id) { st = &g_students[i]; break; }
    if (!st) {
        LeaveCriticalSection(&g_lock);
        respond_json(s, 200, "{\"ok\":false,\"msg\":\"未找到该学生\"}"); return;
    }
    if (name[0]) strncpy(st->name, name, sizeof(st->name)-1);
    strncpy(st->student_no, no, sizeof(st->student_no)-1);
    strncpy(st->gender, gender, sizeof(st->gender)-1);
    strncpy(st->class_name, cls, sizeof(st->class_name)-1);
    strncpy(st->phone, phone, sizeof(st->phone)-1);
    save_students();
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, "{\"ok\":true,\"msg\":\"学生信息已更新\"}");
}

/*
 * 删除学生 DELETE /api/student?id=xxx
 * 先从学生数组移除该元素（后面的元素整体前移一位），
 * 再顺带删除该学生的所有成绩记录，最后两个文件都重写。
 */
static void api_student_delete(SOCKET s, Request *req) {
    char idstr[32]={0};
    qs_get(req->query, "id", idstr, sizeof(idstr));
    int id = atoi(idstr);
    EnterCriticalSection(&g_lock);
    int found = -1;
    for (int i = 0; i < g_student_count; i++) if (g_students[i].id == id) { found = i; break; }
    if (found >= 0) {
        for (int i = found; i < g_student_count-1; i++) g_students[i] = g_students[i+1];
        g_student_count--;
        /* 同时删除该学生成绩 */
        int w = 0;
        for (int i = 0; i < g_score_count; i++) {
            if (g_scores[i].student_id != id) g_scores[w++] = g_scores[i];
        }
        g_score_count = w;
        save_students(); save_scores();
    }
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, found >= 0 ? "{\"ok\":true,\"msg\":\"学生及其成绩已删除\"}"
                                    : "{\"ok\":false,\"msg\":\"未找到该学生\"}");
}

/* 根据学生 id 查姓名，找不到返回"未知学生"（拼成绩 JSON 时会用到） */
static const char *student_name(int id) {
    for (int i = 0; i < g_student_count; i++) if (g_students[i].id == id) return g_students[i].name;
    return "未知学生";
}

/*
 * 把一条 Score 转成 JSON。注意额外加了 student_name 字段：
 * 成绩本身只存 student_id，但表格要显示姓名，所以这里实时查出来一并返回。
 */
static void score_to_json(Score *sc, char *out, size_t len) {
    char subj[256], term[128], date[128], sname[256];
    json_escape(sc->subject, subj, sizeof(subj));
    json_escape(sc->term, term, sizeof(term));
    json_escape(sc->exam_date, date, sizeof(date));
    const char *nm = student_name(sc->student_id);
    json_escape(nm, sname, sizeof(sname));
    snprintf(out, len,
        "{\"id\":%d,\"student_id\":%d,\"student_name\":\"%s\",\"subject\":\"%s\",\"score\":%.2f,\"term\":\"%s\",\"exam_date\":\"%s\"}",
        sc->id, sc->student_id, sname, subj, sc->score, term, date);
}

/*
 * 成绩列表 GET /api/scores
 * 支持两个可选筛选参数：student_id（只看某学生）、subject（按科目精确匹配）。
 */
static void api_scores_list(SOCKET s, Request *req) {
    char sid[32]={0}, subject[128]={0};
    qs_get(req->query, "student_id", sid, sizeof(sid));
    qs_get(req->query, "subject", subject, sizeof(subject));
    int filter_id = atoi(sid);
    char out[MAX_OUT];
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "{\"ok\":true,\"data\":[");
    int first = 1;
    for (int i = 0; i < g_score_count; i++) {
        Score *sc = &g_scores[i];
        if (filter_id && sc->student_id != filter_id) continue;
        if (subject[0] && strcmp(sc->subject, subject) != 0) continue;
        char one[1024];
        score_to_json(sc, one, sizeof(one));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "%s%s", first ? "" : ",", one);
        first = 0;
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "]}");
    respond_json(s, 200, out);
}

/*
 * 单独录入一条成绩 POST /api/scores
 * 用 json_get_number 取 student_id 和 score，兼容数字和字符串两种 JSON 写法。
 * 必须选了学生、填了科目才受理。
 */
static void api_score_add(SOCKET s, Request *req) {
    char sid[32]={0}, subject[64]={0}, term[32]={0}, date[32]={0};
    double score = 0;
    double idd = 0;
    json_get_number(req->body, "student_id", &idd);
    json_get_string(req->body, "subject", subject, sizeof(subject));
    json_get_string(req->body, "term", term, sizeof(term));
    json_get_string(req->body, "exam_date", date, sizeof(date));
    json_get_number(req->body, "score", &score);
    int id = (int)idd;
    if (!id || !subject[0]) { respond_json(s, 200, "{\"ok\":false,\"msg\":\"请选择学生并填写科目\"}"); return; }
    EnterCriticalSection(&g_lock);
    Score *sc = &g_scores[g_score_count++];
    sc->id = g_next_score_id++;
    sc->student_id = id;
    strncpy(sc->subject, subject, sizeof(sc->subject)-1);
    sc->score = score;
    strncpy(sc->term, term, sizeof(sc->term)-1);
    strncpy(sc->exam_date, date, sizeof(sc->exam_date)-1);
    save_scores();
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, "{\"ok\":true,\"msg\":\"成绩录入成功\"}");
}

/*
 * 一步到位录入 POST /api/enroll：学生信息 + 成绩一次填完。
 *
 * 【业务规则】按"学号"判断学生是否已存在：
 *   - 学号已存在 -> 复用该学生，用表单信息更新其资料，再追加一条成绩；
 *   - 学号不存在 -> 自动新建一个学生，再录入成绩。
 *   若表单没填学号，则退而按"姓名"匹配。
 *
 * 【校验】姓名和科目不能空，成绩必须在 0-100 之间，数组不能超上限。
 * 【返回】学生 id、成绩 id，以及 created 标记（是新建还是复用）。
 * 这是本系统最常用、逻辑也最完整的一个接口，适合课堂重点讲解。
 */
static void api_enroll(SOCKET s, Request *req) {
    char name[64]={0}, no[32]={0}, gender[16]={0}, cls[64]={0}, phone[32]={0};
    char subject[64]={0}, term[32]={0}, date[32]={0};
    double score = 0;
    json_get_string(req->body, "name", name, sizeof(name));
    json_get_string(req->body, "student_no", no, sizeof(no));
    json_get_string(req->body, "gender", gender, sizeof(gender));
    json_get_string(req->body, "class_name", cls, sizeof(cls));
    json_get_string(req->body, "phone", phone, sizeof(phone));
    json_get_string(req->body, "subject", subject, sizeof(subject));
    json_get_string(req->body, "term", term, sizeof(term));
    json_get_string(req->body, "exam_date", date, sizeof(date));
    json_get_number(req->body, "score", &score);

    if (!name[0] || !subject[0]) {
        respond_json(s, 200, "{\"ok\":false,\"msg\":\"姓名和科目不能为空\"}"); return;
    }
    if (score < 0 || score > 100) {
        respond_json(s, 200, "{\"ok\":false,\"msg\":\"成绩需在 0-100 之间\"}"); return;
    }

    EnterCriticalSection(&g_lock);
    Student *st = NULL;
    int is_new = 0;
    /* 学号优先匹配；未填学号时按姓名匹配 */
    if (no[0]) {
        for (int i = 0; i < g_student_count; i++)
            if (strcmp(g_students[i].student_no, no) == 0) { st = &g_students[i]; break; }
    } else {
        for (int i = 0; i < g_student_count; i++)
            if (strcmp(g_students[i].name, name) == 0) { st = &g_students[i]; break; }
    }
    if (!st) {
        if (g_student_count >= 2000) {
            LeaveCriticalSection(&g_lock);
            respond_json(s, 200, "{\"ok\":false,\"msg\":\"学生数量已达上限\"}"); return;
        }
        st = &g_students[g_student_count++];
        memset(st, 0, sizeof(*st));
        st->id = g_next_student_id++;
        is_new = 1;
    }
    /* 用表单信息更新/填充学生资料 */
    strncpy(st->name, name, sizeof(st->name)-1);
    if (no[0]) strncpy(st->student_no, no, sizeof(st->student_no)-1);
    if (gender[0]) strncpy(st->gender, gender, sizeof(st->gender)-1);
    if (cls[0]) strncpy(st->class_name, cls, sizeof(st->class_name)-1);
    if (phone[0]) strncpy(st->phone, phone, sizeof(st->phone)-1);

    if (g_score_count >= 10000) {
        save_students();
        LeaveCriticalSection(&g_lock);
        respond_json(s, 200, "{\"ok\":false,\"msg\":\"成绩记录已达上限\"}"); return;
    }
    Score *sc = &g_scores[g_score_count++];
    sc->id = g_next_score_id++;
    sc->student_id = st->id;
    strncpy(sc->subject, subject, sizeof(sc->subject)-1);
    sc->score = score;
    strncpy(sc->term, term, sizeof(sc->term)-1);
    strncpy(sc->exam_date, date, sizeof(sc->exam_date)-1);

    save_students();
    save_scores();
    int sid = st->id, scid = sc->id;
    LeaveCriticalSection(&g_lock);

    char out[512];
    snprintf(out, sizeof(out),
        "{\"ok\":true,\"student_id\":%d,\"score_id\":%d,\"created\":%s,\"msg\":\"%s\"}",
        sid, scid, is_new ? "true" : "false",
        is_new ? "学生及成绩已添加" : "学生信息已更新，成绩已录入");
    respond_json(s, 200, out);
}

/* 删除一条成绩 DELETE /api/score?id=xxx：按 id 找到后从数组移除并重写文件 */
static void api_score_delete(SOCKET s, Request *req) {
    char idstr[32]={0};
    qs_get(req->query, "id", idstr, sizeof(idstr));
    int id = atoi(idstr);
    EnterCriticalSection(&g_lock);
    int found = -1;
    for (int i = 0; i < g_score_count; i++) if (g_scores[i].id == id) { found = i; break; }
    if (found >= 0) {
        for (int i = found; i < g_score_count-1; i++) g_scores[i] = g_scores[i+1];
        g_score_count--;
        save_scores();
    }
    LeaveCriticalSection(&g_lock);
    respond_json(s, 200, found >= 0 ? "{\"ok\":true,\"msg\":\"成绩记录已删除\"}"
                                    : "{\"ok\":false,\"msg\":\"未找到该记录\"}");
}

/*
 * 全局统计 GET /api/stats
 * 计算：学生总数、成绩条数、总平均分、及格率(>=60)、优秀率(>=90)，
 * 以及每个科目的平均分和参考人数。
 * 注意科目平均分的实现：先扫描所有成绩收集"不重复的科目名"，
 * 再对每个科目第二次扫描求平均。这是典型的"去重 + 分组统计"写法。
 */
static void api_stats(SOCKET s, Request *req) {
    (void)req;
    double sum = 0, cnt = 0, pass = 0, excellent = 0;
    for (int i = 0; i < g_score_count; i++) {
        sum += g_scores[i].score; cnt++;
        if (g_scores[i].score >= 60) pass++;
        if (g_scores[i].score >= 90) excellent++;
    }
    double avg = cnt ? sum / cnt : 0;
    double pass_rate = cnt ? pass * 100.0 / cnt : 0;
    double exc_rate = cnt ? excellent * 100.0 / cnt : 0;

    /* 科目平均分：先收集科目名 */
    char subjects[32][64]; int sub_cnt = 0;
    for (int i = 0; i < g_score_count && sub_cnt < 32; i++) {
        int dup = 0;
        for (int j = 0; j < sub_cnt; j++) if (strcmp(subjects[j], g_scores[i].subject) == 0) { dup=1; break; }
        if (!dup) { strncpy(subjects[sub_cnt++], g_scores[i].subject, 63); subjects[sub_cnt-1][63]=0; }
    }

    char out[MAX_OUT];
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos,
        "{\"ok\":true,\"total_students\":%d,\"total_scores\":%d,\"avg\":%.1f,\"pass_rate\":%.2f,\"excellent_rate\":%.2f,\"subjects\":[",
        g_student_count, g_score_count, avg, pass_rate, exc_rate);
    for (int i = 0; i < sub_cnt; i++) {
        double s = 0, c = 0;
        for (int j = 0; j < g_score_count; j++) {
            if (strcmp(g_scores[j].subject, subjects[i]) == 0) { s += g_scores[j].score; c++; }
        }
        char esc[256]; json_escape(subjects[i], esc, sizeof(esc));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos,
            "%s{\"name\":\"%s\",\"avg\":%.1f,\"count\":%d}",
            i ? "," : "", esc, c ? s/c : 0, (int)c);
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "]}");
    respond_json(s, 200, out);
}

/*
 * 学生个人成绩分析 GET /api/analysis?id=xxx
 *
 * 【这是全程序最综合的一个函数，做了四件事】
 *   1. 个人指标：该生的平均分、最高/最低分、及格率、优秀科目数；
 *   2. 班级排名：算出每个学生的平均分，降序排序后看该生排第几；
 *   3. 科目对比：该生每一科分数 vs 全班该科平均分，算出差值；
 *   4. 学习建议：根据上述数据，用一套"如果…就…"规则生成文字建议。
 *
 * 返回值是一个较大的 JSON：既有指标数字，也有 subjects 数组和 advice 数组。
 */
static void api_student_analysis(SOCKET s, Request *req) {
    char idstr[32] = {0};
    qs_get(req->query, "id", idstr, sizeof(idstr));
    int id = atoi(idstr);

    Student *st = NULL;
    for (int i = 0; i < g_student_count; i++) if (g_students[i].id == id) { st = &g_students[i]; break; }
    if (!st) { respond_json(s, 200, "{\"ok\":false,\"msg\":\"未找到该学生\"}"); return; }

    /* 该生成绩指标 */
    int cnt = 0; double sum = 0, mx = -1, mn = 101, pass = 0, exc = 0;
    for (int i = 0; i < g_score_count; i++) {
        if (g_scores[i].student_id != id) continue;
        double v = g_scores[i].score;
        sum += v; cnt++;
        if (v > mx) mx = v;
        if (v < mn) mn = v;
        if (v >= 60) pass++;
        if (v >= 90) exc++;
    }
    double avg = cnt ? sum / cnt : 0;
    double pass_rate = cnt ? pass * 100.0 / cnt : 0;
    if (cnt == 0) { mx = 0; mn = 0; }

    /* 班级排名：按每名学生平均分从高到低 */
    int rank = 0, ranked = 0;
    if (cnt > 0 && g_student_count > 0) {
        double avgs[2000]; int ids[2000]; int n = 0;
        for (int i = 0; i < g_student_count; i++) {
            double s = 0; int c = 0;
            for (int j = 0; j < g_score_count; j++)
                if (g_scores[j].student_id == g_students[i].id) { s += g_scores[j].score; c++; }
            if (c > 0) { avgs[n] = s / c; ids[n] = g_students[i].id; n++; }
        }
        /* 简单选择排序（降序） */
        for (int i = 0; i < n; i++) {
            int best = i;
            for (int j = i + 1; j < n; j++) if (avgs[j] > avgs[best]) best = j;
            if (best != i) {
                double t = avgs[i]; avgs[i] = avgs[best]; avgs[best] = t;
                int ti = ids[i]; ids[i] = ids[best]; ids[best] = ti;
            }
        }
        ranked = n;
        for (int i = 0; i < n; i++) if (ids[i] == id) { rank = i + 1; break; }
    }

    /* 该生各科：成绩 / 班级该科平均 / 差值 */
    char subj[32][64]; double myscore[32], classavg[32]; int sub_cnt = 0;
    for (int i = 0; i < g_score_count && sub_cnt < 32; i++) {
        if (g_scores[i].student_id != id) continue;
        int dup = 0;
        for (int j = 0; j < sub_cnt; j++) if (strcmp(subj[j], g_scores[i].subject) == 0) { dup = 1; break; }
        if (!dup) {
            strncpy(subj[sub_cnt], g_scores[i].subject, sizeof(subj[0])-1);
            subj[sub_cnt][sizeof(subj[0])-1] = 0;
            myscore[sub_cnt] = g_scores[i].score;
            sub_cnt++;
        }
    }

    char out[MAX_OUT];
    size_t pos = 0;
    char name[256]; json_escape(st->name, name, sizeof(name));
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos,
        "{\"ok\":true,\"id\":%d,\"name\":\"%s\",\"student_no\":\"%s\",\"class_name\":\"%s\","
        "\"count\":%d,\"avg\":%.1f,\"max\":%.2f,\"min\":%.2f,\"pass_rate\":%.2f,"
        "\"exc_count\":%d,\"rank\":%d,\"ranked\":%d,\"subjects\":[",
        st->id, name, st->student_no, st->class_name,
        cnt, avg, mx, mn, pass_rate, (int)exc, rank, ranked);

    for (int i = 0; i < sub_cnt; i++) {
        double csum = 0; int ccnt = 0;
        for (int j = 0; j < g_score_count; j++)
            if (strcmp(g_scores[j].subject, subj[i]) == 0) { csum += g_scores[j].score; ccnt++; }
        double cavg = ccnt ? csum / ccnt : 0;
        classavg[i] = cavg;
        char esc[256]; json_escape(subj[i], esc, sizeof(esc));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos,
            "%s{\"name\":\"%s\",\"score\":%.2f,\"class_avg\":%.1f,\"diff\":%.1f}",
            i ? "," : "", esc, myscore[i], cavg, myscore[i] - cavg);
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "],\"advice\":[");

    /* ---- 学习建议（根据数据规则生成） ---- */
    typedef struct { const char *type; char text[512]; } Advice;
    Advice adv[16]; int an = 0;

    if (cnt == 0) {
        snprintf(adv[an].text, sizeof(adv[0].text), "该学生暂无成绩记录，建议先录入成绩后再生成学习建议。");
        adv[an].type = "info"; an++;
    } else {
        /* 1. 总体定位 */
        if (avg >= 90 && rank == 1) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "整体表现非常突出，平均分 %.1f，班级第 1 名。建议保持优势，并尝试挑战更高难度的拓展内容。", avg);
            adv[an].type = "good";
        } else if (avg >= 90) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "整体表现优秀，平均分 %.1f，班级第 %d/%d 名。知识掌握扎实，保持当前节奏即可。", avg, rank, ranked);
            adv[an].type = "good";
        } else if (avg >= 75) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "整体表现良好，平均分 %.1f，班级第 %d/%d 名。基础较稳，仍有上升空间。", avg, rank, ranked);
            adv[an].type = "good";
        } else if (avg >= 60) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "整体达到及格水平，平均分 %.1f，班级第 %d/%d 名。建议查漏补缺，争取向良好档迈进。", avg, rank, ranked);
            adv[an].type = "warn";
        } else {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "平均分 %.1f，低于及格线，班级第 %d/%d 名。需要尽快梳理薄弱知识点，制定补强计划。", avg, rank, ranked);
            adv[an].type = "danger";
        }
        an++;

        /* 2. 最薄弱科目（低于班级平均最多） */
        int wi = -1; double worst = 0;
        for (int i = 0; i < sub_cnt; i++) {
            double diff = myscore[i] - classavg[i];
            if (wi < 0 || diff < worst) { worst = diff; wi = i; }
        }
        if (wi >= 0 && worst < -3) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "「%s」是当前最薄弱科目：%.0f 分，低于班级平均 %.1f 分。建议优先安排该科的复习时间，从错题和基础概念入手。",
                subj[wi], myscore[wi], -worst);
            adv[an].type = "danger"; an++;
        }

        /* 3. 不及格科目 */
        int fc = 0;
        for (int i = 0; i < sub_cnt; i++) if (myscore[i] < 60) fc++;
        if (fc > 0) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "有 %d 个科目不及格，需重点关注并及时补考。建议先看懂课本例题，再针对性刷题巩固。", fc);
            adv[an].type = "danger"; an++;
        }

        /* 4. 优势科目 */
        int bi = -1; double best = 0;
        for (int i = 0; i < sub_cnt; i++) {
            double diff = myscore[i] - classavg[i];
            if (bi < 0 || diff > best) { best = diff; bi = i; }
        }
        if (bi >= 0 && best > 3) {
            snprintf(adv[an].text, sizeof(adv[0].text),
                "「%s」是优势科目：%.0f 分，高于班级平均 %.1f 分。可保持学习方法，并帮助同学共同进步。",
                subj[bi], myscore[bi], best);
            adv[an].type = "good"; an++;
        }

        /* 5. 偏科提示 */
        if (sub_cnt >= 2) {
            double mx2 = -1, mn2 = 101;
            for (int i = 0; i < sub_cnt; i++) {
                if (myscore[i] > mx2) mx2 = myscore[i];
                if (myscore[i] < mn2) mn2 = myscore[i];
            }
            if (mx2 - mn2 > 20) {
                snprintf(adv[an].text, sizeof(adv[0].text),
                    "各科差距达 %.0f 分（最高 %.0f / 最低 %.0f），存在偏科。建议均衡分配学习时间，重点帮扶低分科目。",
                    mx2 - mn2, mx2, mn2);
                adv[an].type = "warn"; an++;
            }
        }

        /* 6. 针对具体科目的学习建议 */
        const char *kMath[] = {"数学","高数"};
        const char *kEng[]  = {"英语","外语"};
        const char *kProg[] = {"c语言","程序","编程","数据结构"};
        for (int i = 0; i < sub_cnt && an < 16; i++) {
            const char *tip = NULL;
            char sublower[64];
            strncpy(sublower, subj[i], sizeof(sublower)-1); sublower[sizeof(sublower)-1]=0;
            _strlwr_s(sublower, sizeof(sublower));   /* 仅影响 ASCII 字母，中文 UTF-8 字节不变 */
            if (has_any(sublower, kMath, 2)) tip = "数学类科目重在理解概念与多练真题，建议整理错题本，每周复盘一次。";
            else if (has_any(sublower, kEng, 2)) tip = "英语类科目贵在坚持，建议每天背单词、读短文，积累词汇与语感。";
            else if (has_any(sublower, kProg, 4)) tip = "编程类科目需要多动手实践，建议独立完成课后习题并多写代码。";
            if (tip && an < 16) {
                snprintf(adv[an].text, sizeof(adv[0].text), "针对「%s」：%s", subj[i], tip);
                adv[an].type = "info"; an++;
            }
        }
    }

    for (int i = 0; i < an; i++) {
        char esc[600];
        json_escape(adv[i].text, esc, sizeof(esc));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos,
            "%s{\"type\":\"%s\",\"text\":\"%s\"}",
            i ? "," : "", adv[i].type, esc);
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "]}");
    respond_json(s, 200, out);
}

/* 导出全部数据 JSON */
static void api_export(SOCKET s, Request *req) {
    (void)req;
    char out[MAX_OUT];
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "{\"students\":[");
    for (int i = 0; i < g_student_count; i++) {
        char one[1024]; student_to_json(&g_students[i], one, sizeof(one));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "%s%s", i?",":"", one);
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "],\"scores\":[");
    for (int i = 0; i < g_score_count; i++) {
        char one[1024]; score_to_json(&g_scores[i], one, sizeof(one));
        pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "%s%s", i?",":"", one);
    }
    pos += (size_t)snprintf(out + pos, sizeof(out)-pos, "]}");
    respond_json(s, 200, out);
}

/* ============================================================================
 * 本地 AI 助手（规则版）
 * ----------------------------------------------------------------------------
 * 这里没有调用任何外部大模型，而是用"关键词匹配 + 预设回答"实现智能问答：
 * 把用户问题转成小写，看它包含哪些关键词，命中哪个意图就用哪段逻辑回答。
 * 例如问题里有"不及格"就列出所有不及格记录，有"排名"就计算并排序。
 * 优点：不联网、零成本、响应快、结果可控；缺点：只能回答预设范围内的问题。
 * ============================================================================ */

/* 判断字符串 text 是否包含 keys 数组里的任意一个关键词（包含则返回 1） */
static int has_any(const char *text, const char *keys[], int n) {
    for (int i = 0; i < n; i++) if (strstr(text, keys[i])) return 1;
    return 0;
}

/* 把助手的回答包装成统一 JSON 并回给浏览器。
 * 回答文本里可能包含引号、换行、反斜杠，必须先 json_escape() 转义，
 * 否则会破坏 JSON 结构导致前端解析失败；<b> 标签由前端渲染成加粗。 */
static void ai_reply(SOCKET s, const char *answer) {
    char esc[8192];                       /* 转义后的回答文本缓冲区 */
    json_escape(answer, esc, sizeof(esc));/* 转义引号 / 反斜杠 / 控制字符 */
    char out[8448];                       /* 完整 JSON 响应缓冲区 */
    snprintf(out, sizeof(out), "{\"ok\":true,\"answer\":\"%s\"}", esc);
    respond_json(s, 200, out);
}

/* AI 助手接口：POST /api/ai，请求体为 {"question":"用户问题"}。
 * 实现思路是"关键词意图识别"：把问题转成小写后依次匹配 7 类意图，
 * 命中即生成回答并立即返回；都没命中则给出引导式默认回复。
 * 全程在本地完成，不访问任何外部模型服务，因此无需联网、无调用费用。 */
static void api_ai(SOCKET s, Request *req) {
    char q[512] = {0};                    /* 用户原始问题（UTF-8 中文） */
    /* 正常情况请求体是 JSON；若前端把问题放在 query 里，则退回 URL 解码读取 */
    if (!json_get_string(req->body, "question", q, sizeof(q))) {
        url_decode(req->body, q, sizeof(q));
    }
    /* 去掉开头的空格，避免用户输入" 谁不及格 "时匹配不到关键词 */
    while (*q == ' ') memmove(q, q+1, strlen(q));
    if (!q[0]) { ai_reply(s, "你好，我是成绩助手。请问想了解什么？"); return; }

    char ans[8192];                       /* 累积拼接的回答文本 */
    ans[0] = '\0';
    size_t ap = 0;                        /* 写入位置游标，snprintf 返回长度后推进 */
    char lower[512];                      /* 问题的小写副本：英文关键词不区分大小写 */
    strncpy(lower, q, sizeof(lower)-1); lower[sizeof(lower)-1]=0;
    _strlwr_s(lower, sizeof(lower));      /* 中文不受影响，只把 A-Z 转为 a-z */

    /* 意图 1：问候与帮助——命中后直接返回功能清单，不需要读取成绩数据 */
    const char *kHelp[] = {"帮助","你好","您好","嗨","hi","hello","能做什么","功能","你是谁","帮助我"};
    if (has_any(lower, kHelp, 10)) {
        snprintf(ans, sizeof(ans),
            "你好！我是本系统的「成绩助手」，可以帮你：\n"
            "• 查询学生成绩（如「张三的成绩」）\n"
            "• 查找不及格科目（如「谁不及格」）\n"
            "• 查看班级排名与平均分\n"
            "• 查询某科目的整体情况\n"
            "• 统计学生数量、及格率\n"
            "直接输入问题即可，例如：「谁的成绩最好？」");
        ai_reply(s, ans); return;
    }

    /* 意图 2：不及格查询——先统计不及格人次，再逐条列出明细。
     * 为防止回答过长，最多显示 15 条，其余用"还有 N 条未显示"概括。 */
    const char *kFail[] = {"不及格","挂科","没及格","低于60","不及格科目","差的","红"};
    if (has_any(lower, kFail, 7)) {
        int n = 0;                        /* 不及格记录总条数 */
        for (int i = 0; i < g_score_count; i++) if (g_scores[i].score < 60) n++;
        if (n == 0) { ai_reply(s, "好消息！目前系统里没有不及格的科目，大家都过关了。"); return; }
        ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap, "目前共有 <b>%d 人次</b>不及格：\n", n);
        int shown = 0;                    /* 已经输出的条数，用于截断保护 */
        for (int i = 0; i < g_score_count && shown < 15; i++) {
            if (g_scores[i].score >= 60) continue;
            ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap,
                "• %s 的%s <b>%.0f 分</b>\n", student_name(g_scores[i].student_id),
                g_scores[i].subject, g_scores[i].score);
            shown++;
        }
        if (n > shown) ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap, "…还有 %d 条未显示", n-shown);
        ai_reply(s, ans); return;
    }

    /* 意图 3：排名查询——先为每个学生计算平均分，再用选择排序降序排列，最后输出前 8 名。
     * avgs[] 与 ids[] 两个数组下标一一对应，避免改动原始 g_scores 数据。 */
    const char *kRank[] = {"排名","最好","第一","最高","优秀","厉害","拔尖","名次","谁强"};
    if (has_any(lower, kRank, 9)) {
        double avgs[2000];                /* 每个学生的平均分 */
        int ids[2000];                    /* 与 avgs 对应的学生 id */
        int n = 0;                        /* 有成绩记录的学生人数 */
        for (int i = 0; i < g_student_count; i++) {
            double sum=0; int c=0;
            for (int j = 0; j < g_score_count; j++)
                if (g_scores[j].student_id == g_students[i].id) { sum+=g_scores[j].score; c++; }
            if (c>0) { avgs[n]=sum/c; ids[n]=g_students[i].id; n++; }
        }
        if (!n) { ai_reply(s, "目前还没有成绩数据，无法排名。"); return; }
        for (int i=0;i<n;i++){ int best=i; for(int j=i+1;j<n;j++) if(avgs[j]>avgs[best]) best=j;
            if(best!=i){double t=avgs[i];avgs[i]=avgs[best];avgs[best]=t;int ti=ids[i];ids[i]=ids[best];ids[best]=ti;} }
        ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap, "按平均分排名（共 %d 人）：\n", n);
        for (int i = 0; i < n && i < 8; i++) {
            ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap,
                "%d. %s — 平均 <b>%.1f 分</b>\n", i+1, student_name(ids[i]), avgs[i]);
        }
        ai_reply(s, ans); return;
    }

    /* 意图 4：整体统计——一次性算出总平均分、及格率（>=60）、优秀率（>=90）与科目数。
     * 及格率 / 优秀率的分母都是成绩记录条数，而不是学生人数。 */
    const char *kStat[] = {"及格率","优秀率","统计","整体","平均成绩","总体","全班","全部学生","多少人","几个学生"};
    if (has_any(lower, kStat, 10)) {
        double sum=0;                     /* 所有成绩之和 */
        int cnt=0, pass=0, exc=0;         /* 记录数 / 及格数 / 优秀数 */
        for (int i=0;i<g_score_count;i++){ sum+=g_scores[i].score; cnt++;
            if(g_scores[i].score>=60)pass++; if(g_scores[i].score>=90)exc++; }
        if (!cnt) { ai_reply(s, "目前还没有成绩数据。"); return; }
        ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap,
            "系统概况：\n• 学生 <b>%d</b> 人，成绩记录 <b>%d</b> 条\n"
            "• 总平均分 <b>%.1f</b>\n• 及格率 <b>%.1f%%</b>\n• 优秀率 <b>%.1f%%</b>\n",
            g_student_count, g_score_count, sum/cnt,
            pass*100.0/cnt, exc*100.0/cnt);
        /* 统计科目数：遍历成绩记录，遇到新的科目名就加入 sub 数组（手工去重） */
        char sub[32][64]; int sc=0;
        for(int i=0;i<g_score_count&&sc<32;i++){int dup=0;for(int j=0;j<sc;j++)if(strcmp(sub[j],g_scores[i].subject)==0){dup=1;break;}
            if(!dup){strncpy(sub[sc++],g_scores[i].subject,63);sub[sc-1][63]=0;}}
        ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap, "• 共开设 %d 个科目", sc);
        ai_reply(s, ans); return;
    }

    /* 意图 5：单科目查询——从已有成绩记录里反推出所有科目名，
     * 再看用户问题里是否包含其中某个科目名；命中后给出该科目的平均分与最高最低分。 */
    {
        char sub[32][64]; int sc=0;       /* 去重后的科目名列表及其数量 */
        for(int i=0;i<g_score_count&&sc<32;i++){int dup=0;for(int j=0;j<sc;j++)if(strcmp(sub[j],g_scores[i].subject)==0){dup=1;break;}
            if(!dup){strncpy(sub[sc++],g_scores[i].subject,63);sub[sc-1][63]=0;}}
        int hit=-1;                       /* 命中的科目下标，-1 表示未命中 */
        for(int i=0;i<sc;i++) if(strstr(q, sub[i])) { hit=i; break; }
        if(hit>=0){
            double sum=0, mx=-1, mn=101;  /* 总分、最高分（初始 -1）、最低分（初始 101） */
            int c=0;                      /* 该科目的成绩条数 */
            for(int i=0;i<g_score_count;i++) if(strcmp(g_scores[i].subject,sub[hit])==0){
                sum+=g_scores[i].score;c++;if(g_scores[i].score>mx)mx=g_scores[i].score;
                if(g_scores[i].score<mn)mn=g_scores[i].score; }
            ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap,
                "「%s」整体情况：\n• 参考人数 %d 人\n• 平均 <b>%.1f 分</b>\n• 最高 %.0f 分，最低 %.0f 分\n",
                sub[hit], c, sum/c, mx, mn);
            ai_reply(s, ans); return;
        }
    }

    /* 意图 6：按学生姓名查询——用问题文本包含学生姓名来识别对象，
     * 找到后汇总该生的科目数、平均分、最高最低分并逐科列出成绩。 */
    {
        Student *found=NULL;              /* 命中的学生，NULL 表示问题里没有姓名 */
        for(int i=0;i<g_student_count;i++) if(strstr(q, g_students[i].name)) { found=&g_students[i]; break; }
        if(found){
            int c=0;double sum=0,mx=-1,mn=101;  /* 科目数 / 总分 / 最高分 / 最低分 */
            for(int j=0;j<g_score_count;j++) if(g_scores[j].student_id==found->id){
                c++;sum+=g_scores[j].score;if(g_scores[j].score>mx)mx=g_scores[j].score;
                if(g_scores[j].score<mn)mn=g_scores[j].score; }
            if(!c){ snprintf(ans,sizeof(ans),"%s 目前还没有成绩记录。",found->name); }
            else{
                ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap,
                    "%s 的成绩：共 %d 科，平均 <b>%.1f 分</b>，最高 %.0f，最低 %.0f\n",
                    found->name, c, sum/c, mx, mn);
                for(int j=0;j<g_score_count&&j<c;j++) if(g_scores[j].student_id==found->id)
                    ap += (size_t)snprintf(ans+ap, sizeof(ans)-ap, "• %s：%.0f 分\n", g_scores[j].subject, g_scores[j].score);
            }
            ai_reply(s, ans); return;
        }
    }

    /* 意图 7：兜底回答——以上意图都没命中时，给出示例问题引导用户继续提问 */
    snprintf(ans, sizeof(ans),
        "我不太确定你的问题。你可以这样问我：\n"
        "• 「谁不及格？」\n• 「张三的成绩怎么样？」\n• 「班级排名」\n"
        "• 「高等数学考得怎么样？」\n• 「全班及格率是多少？」\n输入「帮助」查看全部功能。");
    ai_reply(s, ans);
}

/* ============================================================================
 * 路由分发：根据请求路径 + HTTP 方法把请求交给对应处理函数。
 * ----------------------------------------------------------------------------
 * 处理顺序：
 *   1) 非 /api/ 开头的路径 → 当作静态文件，从 www/ 目录读取；
 *   2) /api/login、/api/check → 登录相关，无需鉴权；
 *   3) 其余 /api/ 接口 → 先校验 X-Token，未登录统一返回 401；
 *   4) 按"路径 + 方法"二级匹配，方法不匹配返回 405，路径不存在返回 404。
 * 这种写法等价于一张手写的路由表，逻辑集中、便于逐条核对权限。
 * ============================================================================ */
static void route(SOCKET s, Request *req) {
    const char *p = req->path;            /* 本次请求的路径，如 /api/students */

    /* 静态文件服务：只接受 www/ 下的简单文件名。
     * 逐个检查路径分隔符与 ".."，防止 ../../etc/passwd 这类目录穿越攻击。 */
    if (p[0] == '/' && strncmp(p, "/api/", 5) != 0) {
        const char *name = p + 1;         /* 去掉开头的 '/' 得到文件名 */
        if (!*name) name = "index.html";  /* 访问根路径时默认首页 */
        int safe = 1;                     /* 安全标志：路径是否合法 */
        for (const char *c = name; *c; c++) {
            if (*c == '/' || *c == '\\' || (*c == '.' && c[1] == '.')) { safe = 0; break; }
        }
        if (safe) {
            char filepath[512];           /* 拼接后的完整磁盘路径 */
            snprintf(filepath, sizeof(filepath), "www/%s", name);
            char *html = read_whole_file(filepath, NULL);  /* 一次性读出文件内容 */
            if (html) {
                /* 根据扩展名选择 MIME 类型，保证浏览器正确解析 CSS / JS / 图片 */
                const char *ctype = "text/html; charset=utf-8";
                const char *dot = strrchr(name, '.');
                if (dot && strcmp(dot, ".css") == 0) ctype = "text/css; charset=utf-8";
                else if (dot && strcmp(dot, ".js") == 0) ctype = "application/javascript; charset=utf-8";
                else if (dot && strcmp(dot, ".png") == 0) ctype = "image/png";
                else if (dot && strcmp(dot, ".svg") == 0) ctype = "image/svg+xml";
                respond(s, 200, ctype, html);
                free(html);
                return;
            }
            if (strcmp(p, "/") == 0) {
                respond(s, 404, "text/plain; charset=utf-8", "页面文件不存在，请确认 www/index.html");
                return;
            }
        }
    }

    /* 登录与登录态检查必须放在鉴权之前，否则用户永远无法登录 */
    if (strcmp(p, "/api/login") == 0 && strcmp(req->method, "POST") == 0) { api_login(s, req); return; }
    if (strcmp(p, "/api/check") == 0) { api_check(s, req); return; }

    /* 统一鉴权关卡：以下所有接口都要求请求头携带有效且未过期的 X-Token */
    if (!check_auth(req->token)) {
        respond_json(s, 401, "{\"ok\":false,\"msg\":\"登录已过期，请重新登录\"}");
        return;
    }

    /* ---------- 以下为业务接口：同一路径用 HTTP 方法区分"读"和"写" ---------- */

    /* 退出登录：让当前 token 立即失效 */
    if (strcmp(p, "/api/logout") == 0 && strcmp(req->method, "POST") == 0) { api_logout(s, req); return; }

    /* 学生集合：GET 查询全部学生；POST 新增一个学生 */
    if (strcmp(p, "/api/students") == 0) {
        if (strcmp(req->method, "GET") == 0) api_students_list(s, req);
        else if (strcmp(req->method, "POST") == 0) api_student_add(s, req);
        else respond_json(s, 405, "{\"ok\":false,\"msg\":\"不支持的方法\"}");
        return;
    }
    /* 单个学生：PUT 修改信息；DELETE 删除学生及其成绩 */
    if (strcmp(p, "/api/student") == 0) {
        if (strcmp(req->method, "PUT") == 0) api_student_update(s, req);
        else if (strcmp(req->method, "DELETE") == 0) api_student_delete(s, req);
        else respond_json(s, 405, "{\"ok\":false,\"msg\":\"不支持的方法\"}");
        return;
    }
    /* 成绩集合：GET 查询成绩（可按学生筛选）；POST 单独录入一条成绩 */
    if (strcmp(p, "/api/scores") == 0) {
        if (strcmp(req->method, "GET") == 0) api_scores_list(s, req);
        else if (strcmp(req->method, "POST") == 0) api_score_add(s, req);
        else respond_json(s, 405, "{\"ok\":false,\"msg\":\"不支持的方法\"}");
        return;
    }
    /* 一站式录入：一个请求同时完成"建学生 + 录成绩" */
    if (strcmp(p, "/api/enroll") == 0 && strcmp(req->method, "POST") == 0) { api_enroll(s, req); return; }
    /* 删除单条成绩 */
    if (strcmp(p, "/api/score") == 0 && strcmp(req->method, "DELETE") == 0) { api_score_delete(s, req); return; }
    /* 全班统计、个人分析、AI 问答、成绩导出 */
    if (strcmp(p, "/api/stats") == 0 && strcmp(req->method, "GET") == 0) { api_stats(s, req); return; }
    if (strcmp(p, "/api/analysis") == 0 && strcmp(req->method, "GET") == 0) { api_student_analysis(s, req); return; }
    if (strcmp(p, "/api/ai") == 0 && strcmp(req->method, "POST") == 0) { api_ai(s, req); return; }
    if (strcmp(p, "/api/export") == 0 && strcmp(req->method, "GET") == 0) { api_export(s, req); return; }

    /* 路径走到这里仍未匹配，说明客户端请求了不存在的接口 */
    respond_json(s, 404, "{\"ok\":false,\"msg\":\"接口不存在\"}");
}

/* ============================================================================
 * 客户端线程：每个浏览器连接由一个独立线程处理，线程之间互不阻塞。
 * ----------------------------------------------------------------------------
 * HTTP 是"一问一答"协议，所以本函数只处理一个请求就结束：
 *   1) 循环 recv() 收数据，直到收到完整请求；
 *   2) 用 "\r\n\r\n" 定位请求头结束位置，再从 Content-Length 得知正文长度；
 *   3) 把原始字节交给 parse_request() 解析成 Request 结构；
 *   4) 交给 route() 分发处理，最后释放缓冲区并关闭套接字。
 * 注意 sock 以整数形式通过 LPVOID 传入，需要 (intptr_t) 中转避免 64 位截断。
 * ============================================================================ */
static DWORD WINAPI client_thread(LPVOID param) {
    SOCKET s = (SOCKET)(intptr_t)param;   /* 还原主线程传进来的客户端套接字 */
    char *buf = (char *)malloc(MAX_REQ + 4096);  /* 请求缓冲区：最多 MAX_REQ 字节 */
    if (!buf) { closesocket(s); return 0; }      /* 内存不足时直接关闭连接 */
    int total = 0;                        /* 当前已收到的字节数 */

    /* 分块接收：TCP 是字节流，一次 recv 不一定能拿到完整请求 */
    while (total < MAX_REQ) {
        int n = recv(s, buf + total, 8192, 0);
        if (n <= 0) break;                /* 对端关闭或出错，停止接收 */
        total += n;
        buf[total] = 0;                   /* 补 '\0'，方便后用 strstr 查找 */
        char *he = strstr(buf, "\r\n\r\n");  /* 空行标志请求头结束 */
        if (he) {
            int hlen = (int)(he - buf) + 4;   /* 请求头长度（含结尾空行） */
            int cl = content_length(buf);     /* 从头部读出正文长度 */
            if (total >= hlen + cl) break;    /* 头 + 正文都收齐了才退出循环 */
        }
    }

    if (total > 0) {
        Request req;
        parse_request(buf, total, &req);  /* 解析方法 / 路径 / 头部 / 正文 / token */
        /* 浏览器的跨域预检请求：不含业务数据，直接回 200 并带上 CORS 头 */
        if (strcmp(req.method, "OPTIONS") == 0) {
            respond_json(s, 200, "{\"ok\":true}");
        } else {
            route(s, &req);               /* 正常请求交给路由分发 */
        }
    }
    free(buf);                            /* 释放本线程独占的缓冲区 */
    closesocket(s);                       /* 一个连接处理完即关闭 */
    return 0;
}

/* ============================================================================
 * 程序入口：初始化环境 → 加载数据 → 启动监听 → 无限循环接收客户端连接。
 * ----------------------------------------------------------------------------
 * 主线程只负责 accept()，收到连接后立刻交给 client_thread() 处理，
 * 因此一个慢请求不会阻塞其它用户；主线程本身不解析任何 HTTP 内容。
 * ============================================================================ */
int main(void) {
    /* 控制台输出 UTF-8，保证中文提示不乱码；关闭缓冲区便于即时看到日志 */
    SetConsoleOutputCP(CP_UTF8);
    setvbuf(stdout, NULL, _IONBF, 0);
    InitializeCriticalSection(&g_lock);   /* 初始化保护全局数组的临界区 */
    srand((unsigned)time(NULL));          /* 随机数种子（用于生成 token） */

    CreateDirectoryA(DATA_DIR, NULL);     /* 确保 data/ 目录存在 */
    CreateDirectoryA("www", NULL);        /* 确保网页目录存在 */

    /* 首次启动或数据文件缺失时写入示例数据，避免页面空白 */
    FILE *f = fopen(DATA_DIR "/students.txt", "r");
    if (!f) { seed_data(); }
    else fclose(f);
    load_data();                          /* 把文本文件载入内存数组 */

    /* 初始化 Winsock 2.2：Windows 下使用网络功能必须先调用 */
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        printf("WSAStartup 失败\n"); return 1;
    }

    /* 创建 TCP 监听套接字（AF_INET = IPv4，SOCK_STREAM = TCP） */
    SOCKET listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock == INVALID_SOCKET) {
        printf("创建套接字失败\n"); WSACleanup(); return 1;
    }
    /* 允许端口被 TIME_WAIT 状态的旧连接占用后立即重用，便于反复重启调试 */
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    /* 绑定地址：INADDR_ANY 表示监听本机所有网卡（含局域网 IP） */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);          /* htons：主机字节序转网络字节序 */

    if (bind(listen_sock, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("端口 %d 绑定失败（可能被占用）\n", PORT);
        closesocket(listen_sock); WSACleanup(); return 1;
    }
    /*  backlog = 16：最多缓存 16 个待处理连接 */
    if (listen(listen_sock, 16) == SOCKET_ERROR) {
        printf("监听失败\n"); closesocket(listen_sock); WSACleanup(); return 1;
    }

    printf("========================================\n");
    printf("  学生成绩管理系统 - C 语言服务器已启动\n");
    printf("  访问地址: http://127.0.0.1:%d\n", PORT);
    printf("  默认账号: admin / 123456\n");
    printf("  按 Ctrl+C 停止服务\n");
    printf("========================================\n");

    /* 主循环：接收连接 → 创建线程 → 继续等待下一个，永不主动退出 */
    while (1) {
        SOCKET client = accept(listen_sock, NULL, NULL);
        if (client == INVALID_SOCKET) continue;
        /* 把套接字值转换成指针传入线程；线程内再转换回来 */
        HANDLE th = CreateThread(NULL, 0, client_thread, (LPVOID)(intptr_t)client, 0, NULL);
        if (th) CloseHandle(th);          /* 线程句柄不再使用，立即释放 */
        else closesocket(client);         /* 创建线程失败时关闭连接，避免泄漏 */
    }

    /* 以下是理论上的退出清理；主循环不死时不会执行到 */
    closesocket(listen_sock);
    WSACleanup();
    DeleteCriticalSection(&g_lock);
    return 0;
}
