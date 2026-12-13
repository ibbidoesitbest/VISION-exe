#pragma once
#include <iostream>
#include <string>

namespace UI {
    const std::string RESET  = "\033[0m";
    const std::string BOLD   = "\033[1m";
    const std::string CYAN   = "\033[36m";
    const std::string RED    = "\033[31m";
    const std::string GREEN  = "\033[32m";
    const std::string YELLOW = "\033[33m";

    inline void printBootBanner() {
        std::cout << CYAN << BOLD
                  << "==============================================\n"
                  << "   VISION.exe // SYSTEM RECOVERY TERMINAL     \n"
                  << "==============================================\n"
                  << RESET;
    }

    inline void printModuleHeader(const std::string& title, const std::string& alert) {
        std::cout << "\n" << YELLOW << BOLD << ">>> " << title << RESET << "\n";
        std::cout << RED << "[ALERT] " << alert << RESET << "\n\n";
    }
}
