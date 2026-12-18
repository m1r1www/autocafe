#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
g++ -std=c++20 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp base_product.cpp coffee_product.cpp snack_product.cpp sandwich_product.cpp instant_meal_product.cpp ingredient.cpp vending_machine.cpp machine_operator.cpp payment.cpp file_storage.cpp -o autocafe
./autocafe
