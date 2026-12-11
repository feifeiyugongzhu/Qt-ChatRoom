@echo off
rem ============================================================
rem  实验四 一键录屏：双击我，约 30 秒后自动停止并打开视频
rem  视频输出到 ..\demo\chatroom-demo.mp4
rem ============================================================
if not "%~1"=="run" (
    start "recorder" /min cmd /c ""%~f0" run"
    exit /b
)

cd /d "%~dp0"
if not exist "%~dp0..\demo" mkdir "%~dp0..\demo"

set "BASH=D:\Git\bin\bash.exe"
if not exist "%BASH%" set "BASH=D:\workbudd\WorkBuddy\versions\5.12.3\resources\vendor\PortableGit\usr\bin\bash.exe"
if not exist "%BASH%" (
    echo bash not found. Install Git for Windows or edit record_demo.bat. > "%~dp0..\demo\record_log.txt"
    exit /b 1
)

"%BASH%" "%~dp0record_demo.sh" > "%~dp0..\demo\record_log.txt" 2>&1
start "" "%~dp0..\demo\chatroom-demo.mp4"
exit /b
