@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo ========================================
echo   学生成绩管理系统 - 正在启动
echo ========================================
echo.

REM 若 server.exe 不存在则用 Visual Studio 的 C 编译器重新编译
if not exist server.exe (
  echo 首次运行，正在编译 C 源码...
  call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
  cl /nologo /utf-8 /Fe:server.exe server.c
  if errorlevel 1 (
    echo 编译失败，请确认已安装 Visual Studio 的"使用 C++ 的桌面开发"组件。
    pause
    exit /b 1
  )
  echo 编译完成。
)

echo 服务地址: http://127.0.0.1:8765
echo 默认账号: admin / 123456
echo 正在打开浏览器...
start "" http://127.0.0.1:8765

echo.
echo 服务器运行中，关闭此窗口或按 Ctrl+C 可停止服务。
server.exe
pause
