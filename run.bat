@echo off
g++ -std=c++17 -Wall -g -Iinclude main.cpp src/*.cpp -o airline.exe
if %errorlevel%==0 airline.exe
