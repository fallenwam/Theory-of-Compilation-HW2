@echo off
rem Usage: selfcheck <your submission zip file>
where python >nul 2>nul
if %errorlevel%==0 (
    python "%~dp0selfcheck.py" %*
) else (
    py "%~dp0selfcheck.py" %*
)
