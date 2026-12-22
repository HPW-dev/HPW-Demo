@echo off

::set CXX=D:\dev\mingw64\bin\g++
set EXE=test.exe
::set OPT=-s -Ofast -march=x86-64 -mtune=generic -flto=auto
::set OPT=-g -O0
set OPT=-g0 -O0

cls
chcp 65001 1>NUL
del %EXE% 2>NUL

echo [RUN] Compiling %EXE%...
%CXX% -Wall -std=c++26 -pipe -m64 ^
-I. ^
%OPT% ^
-static ^
*.cpp ^
-o %EXE% ^
-lstdc++exp

if %ERRORLEVEL% == 0 (
  echo [RUN] Starting %EXE%...
  %EXE%
  echo [RUN] Exit code: %ERRORLEVEL%
)
