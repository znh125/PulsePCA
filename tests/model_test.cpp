#include "model.hpp"
#include <iostream>
using namespace pulse;

int main() {
    Trainer training;
    for (int i = 0; i < 21; ++i) {
        training.add({20.0 + i, 90.0 - i});
    }
    auto model = training.fit();
    if (std::abs(model.correlation + 1) > 1e-10 || model.predict({30, 80}).score() > 1e-6) return 1;
    if (model.predict({35, 85}).across < 3 || model.predict({70, 40}).along < 3) return 2;
    Trainer flat;
    for (int i = 0; i < 12; ++i) flat.add({20, double(i)});
    try {
        flat.fit();
        return 3;
    } catch (const std::runtime_error&) {
        std::cout << "Constant channel rejected\n";
    }
    Trainer positive;
    for (int i = 0; i < 21; ++i) positive.add({i / 10., double(i)});
    if (positive.fit().predict({1.5, 15}).across > 1e-5) return 4;
    return 0;
}
