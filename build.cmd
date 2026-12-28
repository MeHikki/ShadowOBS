@echo off
cd /d "%~dp0"
where cl >nul || exit /b 1
if errorlevel 1 exit /b 1
cd /d "%~dp0"
if not exist "%OBS_BIN%\obs.dll" exit /b 1
for %%d in (obs obs-frontend-api) do (
 echo LIBRARY %%d.dll>%%d.def
 echo EXPORTS>>%%d.def
 for /f "tokens=4" %%s in ('dumpbin /exports "%OBS_BIN%\%%d.dll" ^| findstr /R " obs_ config_get_ config_set_string config_set_bool config_set_int config_save_safe bfree blog"') do echo %%s>>%%d.def
 lib /nologo /machine:x64 /def:%%d.def /out:%%d.lib || exit /b 1
)
rc /nologo controls.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /LD %* ShadowOBS.cpp controls.res obs.lib obs-frontend-api.lib /link /out:ShadowOBS.dll

if errorlevel 1 exit /b 1
rc /nologo setup.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT setup.cpp setup.res user32.lib advapi32.lib version.lib ole32.lib shell32.lib /Fe:ShadowOBS-Setup.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'"

