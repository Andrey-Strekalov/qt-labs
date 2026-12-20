@echo off
call env.bat
cmake --build build\release
mkdir dist\windows 2>nul
copy /y build\release\PlatformDemo.exe dist\windows\
windeployqt --release --compiler-runtime --dir dist\windows dist\windows\PlatformDemo.exe
echo.
echo Готово. Запускай двойным щелчком: dist\windows\PlatformDemo.exe
pause
