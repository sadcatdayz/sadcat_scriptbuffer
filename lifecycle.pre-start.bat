@echo off
rem sadcat_scriptbuffer - Copyright (c) 2026 sadcat
rem Licensed under the PolyForm Noncommercial License 1.0.0 (see LICENSE).
rem
rem CFTools Architect pre-start hook (example): copies sadcat_scriptbuffer's hid.dll next to
rem DayZServer_x64.exe before every start, so a server update or reinstall cannot leave it out.
rem Put this file in Architect's lifecycle_hooks directory and set SBP_DLL to where you keep hid.dll.
rem You still need -scriptBufferMB=64 and your -serverMod= mods on the server's launch line.

set "SBP_DLL=C:\sadcat_scriptbuffer\hid.dll"

if not exist "%SBP_DLL%" (
    echo sadcat_scriptbuffer: %SBP_DLL% not found, server starts with the vanilla 32 MiB buffers
    exit /b 0
)
copy /Y "%SBP_DLL%" "%CF_SERVER_ROOT%\hid.dll" >nul
echo sadcat_scriptbuffer: hid.dll copied to %CF_SERVER_ROOT%
exit /b 0
