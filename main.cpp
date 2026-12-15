#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <system_error>

bool parsePositiveInteger(std::string_view text, std::uint64_t& number)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end && number > 0;
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Użycie: " << argv[0] << " <liczba_podprzedziałów>\n";
        return 1;
    }

    // Typ 64-bitowy pozwala podać np. 3 miliardy podprzedziałów.
    std::uint64_t intervals = 0;
    if (!parsePositiveInteger(argv[1], intervals)) {
        std::cerr << "Podaj liczbę podprzedziałów jako dodatnią liczbę całkowitą.\n";
        return 1;
    }

    const double step = 1.0 / static_cast<double>(intervals);

    // Całka z tej funkcji na przedziale [0, 1] daje liczbę pi.
    const auto integrand = [](double x) {
        return 4.0 / (1.0 + x * x);
    };

    double sum = 0.0;
    for (std::uint64_t i = 0; i < intervals; ++i) {
        const double midpoint = (static_cast<double>(i) + 0.5) * step;
        sum += integrand(midpoint);
    }

    std::cout << "Pi: " << std::setprecision(16) << sum * step << '\n';
    return 0;
}
