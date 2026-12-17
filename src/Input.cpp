#include "Input.h"

#include <cctype>
#include <cstdlib>
#include <iostream>

namespace Input {

std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    std::size_t last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

bool parseInt(const std::string& text, int& result) {
    if (text.empty()) {
        return false;
    }
    for (char ch : text) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    if (text.size() > 6) {      // zu lang: sicher ausserhalb jedes Bereichs, vermeidet Ueberlauf
        result = 999999;
        return true;
    }
    result = std::stoi(text);
    return true;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nEingabe beendet. Programm wird beendet.\n";
        std::exit(0);
    }
    return line;
}

int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        int value = 0;
        if (!parseInt(trim(readLine(prompt)), value)) {
            std::cout << "Ungültige Eingabe: Bitte eine ganze Zahl eingeben.\n";
        } else if (value < lo || value > hi) {
            std::cout << "Die Zahl muss zwischen " << lo << " und " << hi << " liegen.\n";
        } else {
            return value;
        }
    }
}

}