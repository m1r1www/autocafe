@echo off
chcp 65001 > nul
cd /d "%~dp0"
g++ -std=c++20 -m64 -O2 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -static -static-libgcc -static-libstdc++ main.cpp base_product.cpp coffee_product.cpp snack_product.cpp sandwich_product.cpp instant_meal_product.cpp ingredient.cpp vending_machine.cpp machine_operator.cpp payment.cpp file_storage.cpp -o autocafe.exe
if errorlevel 1 (
    echo.
    echo Ошибка сборки. Проверьте сообщения компилятора.
    pause
    exit /b 1
)
autocafe.exe
