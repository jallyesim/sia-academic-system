#include "models/Grade.hpp"

namespace sia {
namespace models {

std::string predikatFromNilai(double nilaiAngka) {
    if (nilaiAngka >= 85.0) {
        return "A";
    }
    if (nilaiAngka >= 70.0) {
        return "B";
    }
    if (nilaiAngka >= 55.0) {
        return "C";
    }
    if (nilaiAngka >= 40.0) {
        return "D";
    }
    return "E";
}

double bobotFromPredikat(const std::string& predikat) {
    if (predikat == "A") {
        return 4.0;
    }
    if (predikat == "B") {
        return 3.0;
    }
    if (predikat == "C") {
        return 2.0;
    }
    if (predikat == "D") {
        return 1.0;
    }
    return 0.0;
}

}  // namespace models
}  // namespace sia
