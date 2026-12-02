@echo off
g++ -std=c++17 -Wall -Iinclude server/web_server.cpp src/*.cpp -o server.exe -lws2_32
if %errorlevel%==0 (start http://localhost:8080 & server.exe)
