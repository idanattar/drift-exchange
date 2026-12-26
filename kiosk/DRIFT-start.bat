@echo off
rem DRIFT kiosk launcher - opens the memory acquisition kiosk in Chrome, full screen
set URL=https://idanattar.github.io/drift-exchange/drift-collect.html
if not "%~1"=="" set URL=%~1
set CHROME=%ProgramFiles%\Google\Chrome\Application\chrome.exe
if not exist "%CHROME%" set CHROME=%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe
if not exist "%CHROME%" set CHROME=%LocalAppData%\Google\Chrome\Application\chrome.exe
start "" "%CHROME%" --user-data-dir="%LocalAppData%\DRIFT-kiosk" --kiosk --use-fake-ui-for-media-stream --autoplay-policy=no-user-gesture-required --no-first-run --disable-session-crashed-bubble "%URL%"
