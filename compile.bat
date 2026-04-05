@echo off
REM Set compiler and directories
set CC=cl
set SRC_DIR=src
set INC_DIR=include
set BUILD_DIR=build
set LIB_DIR=lib
set EXEC_NAME=unix-file-subsystem.exe
set LIBRARY=TextFileWindow.lib
set USER32_LIB=user32.lib
set GDI32_LIB=gdi32.lib

REM Create build directory if it doesn't exist
if not exist %BUILD_DIR% mkdir %BUILD_DIR%

REM Compilation: Compile all source files to object files in the build directory
echo Compiling source files...
for %%f in (%SRC_DIR%\*.c) do (
    %CC% /c /I %INC_DIR% %%f /Fo%BUILD_DIR%\%%~nf.obj
)

REM Check if the compilation was successful
if %ERRORLEVEL% neq 0 (
    echo Compilation failed!
    pause
    exit /b %ERRORLEVEL%
)

REM Linking: Link the object files to create the executable
echo Linking object files...
%CC% /Fe:%BUILD_DIR%\%EXEC_NAME% %BUILD_DIR%\*.obj %LIB_DIR%\%LIBRARY% %USER32_LIB% %GDI32_LIB%

REM Check if the linking was successful
if %ERRORLEVEL% neq 0 (
    echo Linking failed!
    pause
    exit /b %ERRORLEVEL%
)

echo Build completed successfully! Executable created at %BUILD_DIR%\%EXEC_NAME%
pause