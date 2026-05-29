@echo off
REM Build script for Windows (uses g++ from MSYS2 / MinGW).
REM Produces:
REM   bin\trading.exe      - console menu front-end
REM   bin\trading_web.exe  - browser (web) front-end

setlocal
if not exist bin mkdir bin

REM Core classes shared by both front-ends (all .cpp except the two mains).
set CORE=src\Instrument.cpp src\Position.cpp src\Portfolio.cpp src\Client.cpp src\Order.cpp src\Trade.cpp src\OrderBook.cpp src\TradingPlatform.cpp

echo Building terminal front-end...
g++ -std=c++17 -Wall -Wextra -Isrc %CORE% src\main.cpp -o bin\trading.exe
if %errorlevel% neq 0 ( echo Terminal build FAILED. & exit /b %errorlevel% )

echo Building web front-end...
g++ -std=c++17 -Wall -Wextra -Isrc %CORE% src\web_main.cpp -o bin\trading_web.exe -lws2_32
if %errorlevel% neq 0 ( echo Web build FAILED. & exit /b %errorlevel% )

echo.
echo Build OK.
echo   Console UI :  bin\trading.exe
echo   Web UI     :  bin\trading_web.exe   (then open http://localhost:8080)
endlocal
