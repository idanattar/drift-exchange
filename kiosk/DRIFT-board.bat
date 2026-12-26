@echo off
rem DRIFT exchange board - for the separate projector
set CHROME=%ProgramFiles%\Google\Chrome\Application\chrome.exe
if not exist "%CHROME%" set CHROME=%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe
if not exist "%CHROME%" set CHROME=%LocalAppData%\Google\Chrome\Application\chrome.exe
start "" "%CHROME%" --user-data-dir="%LocalAppData%\DRIFT-board" --kiosk --no-first-run --disable-session-crashed-bubble "https://idanattar.github.io/drift-exchange/drift-board.html?kiosk=1"
