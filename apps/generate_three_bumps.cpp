#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>

namespace {

double square(double value) {
    return value * value;
}

double sigmoid(double x, double center, double width) {
    return 0.5 * (1.0 + std::tanh((x - center) / width));
}

// Contact geometry from track 5 in demo_VEH_HMMWV_Predictive25D.cpp.
double height(double x, double y) {
    if (x >= 38.0 && x <= 62.0) {
        return 0.35 * std::exp(-0.5 * (square((x - 50.0) / 3.0) + square((y - 1.05) / 1.15)));
    }
    if (x >= 74.0 && x <= 106.0) {
        const double longitudinal = square((x - 90.0) / 4.2);
        return 0.88 * std::exp(-0.5 * (longitudinal + square((y - 1.05) / 1.30)))
             - 0.15 * std::exp(-0.5 * (longitudinal + square((y + 1.10) / 1.40)));
    }
    if (x >= 116.0 && x <= 168.0) {
        const double envelope = sigmoid(x, 123.0, 2.6) * (1.0 - sigmoid(x, 158.0, 3.5));
        const double rise = 2.20 * std::exp(-0.5 * square((y - 0.85) / 1.15));
        const double ditch = 0.90 * (0.5 * (1.0 - std::tanh((y + 1.05) / 0.85)));
        return envelope * (rise - ditch);
    }
    return 0.0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: generate_three_bumps OUTPUT.obj\n";
        return 1;
    }

    std::ofstream mesh(argv[1]);
    mesh.imbue(std::locale::classic());
    mesh << "# Chrono contact mesh: three progressive bumps\n" << std::fixed << std::setprecision(5);

    constexpr int cells_x = 520;
    constexpr int cells_y = 160;
    constexpr int stride = cells_x + 1;
    constexpr double cell_size_m = 0.5;

    for (int row = 0; row <= cells_y; ++row) {
        const double y = -40.0 + row * cell_size_m;
        for (int column = 0; column <= cells_x; ++column) {
            const double x = -20.0 + column * cell_size_m;
            mesh << "v " << x << ' ' << y << ' ' << height(x, y) << '\n';
        }
    }

    for (int row = 0; row < cells_y; ++row) {
        for (int column = 0; column < cells_x; ++column) {
            const int lower_left = row * stride + column + 1;
            const int lower_right = lower_left + 1;
            const int upper_left = lower_left + stride;
            const int upper_right = upper_left + 1;
            mesh << "f " << lower_left << ' ' << lower_right << ' ' << upper_right << '\n'
                 << "f " << lower_left << ' ' << upper_right << ' ' << upper_left << '\n';
        }
    }

    mesh.close();
    if (!mesh) {
        std::cerr << "Could not write terrain mesh: " << argv[1] << '\n';
        return 1;
    }
}
