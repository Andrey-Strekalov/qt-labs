@echo off
setlocal

rem Подхватываем пути окружения, если запускаем из корня проекта.
if exist env.bat call env.bat

set BUILD_DIR=build\release
set DIST_DIR=dist\windows

rmdir /s /q "%DIST_DIR%" 2>nul
mkdir "%DIST_DIR%"

copy /y "%BUILD_DIR%\DeployDemo.exe" "%DIST_DIR%\" >nul || goto :error
windeployqt --release --compiler-runtime --dir "%DIST_DIR%" "%DIST_DIR%\DeployDemo.exe" || goto :error

echo Дистрибутив готов: %DIST_DIR%
endlocal
exit /b 0

:error
echo Развёртывание не выполнено
endlocal
exit /b 1
