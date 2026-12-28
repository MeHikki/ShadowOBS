@echo off
cd /d "%~dp0"
where cl >nul || exit /b 1
rc /nologo controls.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /MT test.cpp controls.res && test.exe


