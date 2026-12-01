@echo off

set CXX=g++
set EXE=palgen.exe
::set OPT=-g0 -O0
set OPT=-s -O3

cls
chcp 65001 1>NUL
del %EXE% 2>NUL
del result.ppm 2>NUL

%CXX% -Wall -std=c++20 -pipe ^
-I. ^
%OPT% ^
*.cpp ^
-o %EXE% ^
-static

%EXE%
start result.ppm
