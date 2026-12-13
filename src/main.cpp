// main.cpp - точка входа программы.
// Без аргументов -> интерактивное меню.
// С аргументами -> CLI-режим.
#include "Menu.h"

#include <iostream>

int main(int argc, char** argv) {
    try {
        return kruskal::runCli(argc, argv);
    }
    catch (const std::exception& ex) {
        std::cerr << "[FATAL] " << ex.what() << "\n";
        return 2;
    }
}