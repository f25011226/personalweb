@echo off
chcp 65001 >nul
cd /d "%~dp0"
title 提交并推送

echo.
echo ============================================
echo   一、当前有哪些改动
echo ============================================
git status --short
echo.

git add -A
git diff --cached --quiet
if errorlevel 1 goto askmsg

echo 没有需要提交的改动，仓库已经是保存好的状态。
echo.
pause
exit /b 0

:askmsg
echo ============================================
echo   二、这次改了什么？
echo ============================================
set "MSG="
set /p "MSG=输入一句说明（直接回车则用「日常更新」）："
if not defined MSG set "MSG=日常更新"

echo.
echo ============================================
echo   三、提交
echo ============================================
git commit -m "%MSG%"
if errorlevel 1 goto fail

echo.
echo ============================================
echo   四、推送到 GitHub
echo ============================================
git push
if errorlevel 1 goto pushfail

echo.
echo [完成] 已保存并推送到 GitHub。
echo.
pause
exit /b 0

:fail
echo.
echo [失败] 提交没有成功，上面是错误信息。
echo 把窗口里的内容发给 AI，或翻看「使用说明.md」第五节。
echo.
pause
exit /b 1

:pushfail
echo.
echo [失败] 推送没有成功，常见原因：
echo   1) GitHub 上有你本地没有的改动 —— 先双击「拉取更新.bat」
echo   2) 凭据过期 —— 见「使用说明.md」第五节
echo.
pause
exit /b 1
