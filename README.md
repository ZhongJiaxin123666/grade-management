# 学生成绩管理系统

一个基于 **C 语言后端 + 网页前端** 实现的学生成绩管理系统。支持教师端与学生端分端登录、学生与成绩的增删改查、成绩统计图表、个人成绩分析、学习建议以及右侧悬浮的本地智能助手。项目同时提供本地运行版本和多人共享的在线版本。

---

## 一、功能特性

### 教师端

- 账号密码登录（默认账号：`admin / 123456`、`teacher / 123456`）
- 学生信息的新增、修改、删除、查询
- 成绩录入、修改、删除，支持「新增学生 + 录入成绩」一步完成
- 成绩概览：平均分、最高分、最低分、及格率、科目柱状图
- 学生个人成绩分析与学习建议
- 本地智能助手（页面右侧悬浮，可问答成绩、排名、统计、建议）
- 数据导出

### 学生端

- **学号 + 密码** 登录（线上演示账号：`20260003 / 123456`，对应王强）
- 只能查看 **自己的成绩和排名**，看不到他人信息
- 个人成绩分析与学习建议
- 本地智能助手
- **没有**录入、修改、删除、导出等教师功能（前端隐藏入口，后端接口强制 403 拦截）

### 本地智能助手

基于关键词意图识别的规则式助手，不依赖外部大模型接口，支持：

- 问候与寒暄
- 成绩查询、平均分查询
- 排名查询（学生端由服务端用完整数据计算本人名次，只回本人结果）
- 不及格科目查询
- 全班统计与科目分析
- 学习建议

---

## 二、目录结构

```text
.
├── server.c             C 语言 HTTP 服务器源码（含详细中文注释）
├── server.exe           Windows 下已编译好的可执行程序
├── 启动系统.bat          双击启动本地服务并打开浏览器
├── www/
│   └── index.html       本地 C 版网页前端（内联 CSS/JS，无外部依赖）
├── data/
│   ├── students.txt     学生信息（本地 C 版）
│   ├── scores.txt       成绩记录（本地 C 版）
│   └── users.txt        教师端账号
├── shared/
│   ├── server.py        多人共享版后端（Python 标准库，ThreadingHTTPServer）
│   ├── main.py          部署平台入口（与 server.py 内容一致）
│   └── index.html       共享版网页前端
├── online/
│   └── index.html       单机离线版（数据存浏览器 localStorage）
├── screenshots/         功能演示截图
└── build_online.py      由本地前端生成 online/index.html 的构建脚本
```

---

## 三、运行方式

### 方式 1：本地 C 语言版（Windows）

1. 双击 `启动系统.bat`。
2. 若 `server.exe` 不存在，脚本会调用 Visual Studio 的 `cl.exe` 自动编译 `server.c`（需安装「使用 C++ 的桌面开发」组件）。
3. 浏览器自动打开 `http://127.0.0.1:8765`。
3. 用教师账号 `admin / 123456` 登录，或用学生学号登录。

> 服务需保持运行；关闭命令行窗口或按 `Ctrl + C` 即停止服务。局域网内其他设备可用 `http://<本机IP>:8765` 访问，需放行防火墙 8765 端口。

### 方式 2：单机离线网页版

直接用浏览器打开 `online/index.html`。数据保存在浏览器 `localStorage` 中，不上传服务器，适合离线演示。

### 方式 3：多人共享在线版

访问：

```text
https://grade-shared.app.workbuddy.host/?sharecode=JHGLO7IV5J
```

**注意：链接必须携带 `?sharecode=JHGLO7IV5J` 参数，否则接口请求会被拒绝（403）。** 所有人共用同一份数据，教师录入后其他人刷新即可看到最新数据。

> 当前在线演示（本人重新部署版）：`https://grade-shared-py.app.workbuddy.host/?sharecode=CF7T76YGNJ`

### 方式 4：Python 共享版本地一键运行（零依赖）

`shared/` 目录是一份**可直接运行**的部署文件：`main.py`（后端）+ `index.html`（前端）+ `data.json`（初始数据）。只用 Python 标准库，无需安装任何第三方包。

```bash
cd shared
python main.py
# 浏览器打开 http://127.0.0.1:3000
```

- 默认端口 `3000`，可用环境变量修改：`PORT=8080 python main.py`。
- Windows 用户可直接双击 `shared/启动共享版.bat` 一键启动并打开浏览器。
- 数据保存在 `shared/data.json`，删除该文件后重启会自动生成初始数据（30 名学生、87 条成绩）。
- 需部署到线上时，把 `shared/` 目录作为项目根目录，入口为 `main.py`。

---

## 四、技术架构

| 层次 | 技术 |
| --- | --- |
| 前端 | 单文件 HTML + 内联 CSS / 原生 JavaScript / 内联 SVG 图表 |
| 本地后端 | C 语言 + Winsock2，多线程处理请求，`CRITICAL_SECTION` 保护共享数据 |
| 在线后端 | Python 标准库 `ThreadingHTTPServer`，服务端统一保存 `data.json` |
| 数据持久化 | 本地版用 `data/*.txt`（`|` 分隔）；在线版用服务端 JSON 文件 |
| 会话鉴权 | 登录生成 token，前端存 `sessionStorage`，请求头带 `X-Token` |
| 权限控制 | 前端按角色隐藏入口，后端接口二次校验，越权返回 403 |
| JSON 处理 | 未引入第三方库，自实现轻量解析与转义函数 |

平均分统一保留一位小数（后端 `%.1f`，前端 `toFixed(1)`）。

---

## 五、演示账号

| 端 | 账号 | 密码 |
| --- | --- | --- |
| 教师端 | `admin` / `teacher` | `123456` |
| 学生端（线上） | `20260003` 等 `20260001`~`20260030` | `123456` |

在线版预置 30 名学生、87 条成绩记录，学号为 `20260001` ~ `20260030`。

---

## 六、功能截图

<table>
  <tr>
    <td><img src="screenshots/shot_login.png" width="420" alt="登录页"></td>
    <td><img src="screenshots/shot_main.png" width="420" alt="主界面"></td>
  </tr>
  <tr>
    <td><img src="screenshots/shot_students.png" width="420" alt="学生管理"></td>
    <td><img src="screenshots/shot_scores.png" width="420" alt="成绩管理"></td>
  </tr>
  <tr>
    <td><img src="screenshots/shot_analysis.png" width="420" alt="成绩分析"></td>
    <td><img src="screenshots/shot_advice.png" width="420" alt="学习建议"></td>
  </tr>
  <tr>
    <td><img src="screenshots/shot_ai.png" width="420" alt="AI 助手"></td>
    <td><img src="screenshots/shot_enroll_modal.png" width="420" alt="成绩录入"></td>
  </tr>
</table>

---

## 七、说明

- 本地 C 版 `data/` 中为早期示例数据（5 人、2024 学号）；线上共享版已扩充为 30 人、2026 学号。两者数据互不干扰。
- 本项目为 C 语言课程设计作品，供课堂演示与学习交流使用。
