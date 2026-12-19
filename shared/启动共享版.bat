@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo ============================================
echo   学生成绩管理系统 - Python 共享版
echo ============================================
echo.
where python >nul 2>nul
if errorlevel 1 (
    echo [错误] 未找到 Python，请先安装 Python 3 并加入 PATH。
    pause
    exit /b 1
)
echo 正在启动服务，浏览器即将打开 http://127.0.0.1:3000
start "" http://127.0.0.1:3000
python main.py
pause
