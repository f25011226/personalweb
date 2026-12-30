@echo off
chcp 65001 >nul
cd /d "%~dp0"
title 拉取更新

echo.
echo 正在从 GitHub 拉取最新内容...
echo.
git pull --rebase
if errorlevel 1 goto fail

echo.
echo [完成] 本地已经是 GitHub 上的最新版本。
echo.
pause
exit /b 0

:fail
echo.
echo [失败] 拉取没有成功。可能是：
echo   1) 本地有未提交的改动挡住了 —— 先双击「提交并推送.bat」
echo   2) 有文件冲突 —— 翻「使用说明.md」第五节
echo   3) 网络或凭据问题
echo.
pause
exit /b 1
