#include <iomanip>
#include <iostream>

int main()
{
    const int intervals = 10'000;
    const double step = 1.0 / intervals;

    // Całka z tej funkcji na przedziale [0, 1] daje liczbę pi.
    const auto integrand = [](double x) {
        return 4.0 / (1.0 + x * x);
    };

    double sum = 0.0;
    for (int i = 0; i < intervals; ++i) {
        const double midpoint = (i + 0.5) * step;
        sum += integrand(midpoint);
    }

    std::cout << "Pi: " << std::setprecision(16) << sum * step << '\n';
    return 0;
}
