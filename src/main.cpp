#include "app.hpp"

#include <iostream>

int main() {
    try {
        app::Menu menu;
        menu.start();
    } catch ( const std::exception &e ) {
        std::cerr << "Критическая ошибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}