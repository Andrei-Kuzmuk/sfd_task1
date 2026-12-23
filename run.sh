#!/bin/bash


# Форматирование кода
find . \( -name '*.cpp' -o -name '*.h' \) -exec clang-format -i {} +

# компиляция
g++ ./main.cpp -o ./main -O2
# запуск
./main

exit 0