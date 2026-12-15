#include <charconv>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <system_error>
#include <thread>

bool parsePositiveInteger(std::string_view text, std::uint64_t& number)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end && number > 0;
}

// Sumujemy wartości funkcji w środkach podprzedziałów o indeksach [begin, end).
double sumMidpoints(std::uint64_t begin, std::uint64_t end, double step)
{
    // Całka z tej funkcji na przedziale [0, 1] daje liczbę pi.
    const auto integrand = [](double x) {
        return 4.0 / (1.0 + x * x);
    };

    double sum = 0.0;
    for (std::uint64_t i = begin; i < end; ++i) {
        const double midpoint = (static_cast<double>(i) + 0.5) * step;
        sum += integrand(midpoint);
    }

    return sum;
}

double approximatePi(std::uint64_t intervals)
{
    const double step = 1.0 / static_cast<double>(intervals);
    const std::uint64_t middle = intervals / 2;
    double secondHalf = 0.0;

    // Dodatkowy wątek liczy drugą część przedziału.
    std::thread worker([&secondHalf, middle, intervals, step] {
        secondHalf = sumMidpoints(middle, intervals, step);
    });
    const double firstHalf = sumMidpoints(0, middle, step);

    worker.join();
    return (firstHalf + secondHalf) * step;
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

    try {
        const auto start = std::chrono::steady_clock::now();
        const double pi = approximatePi(intervals);
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;

        std::cout << "Pi: " << std::setprecision(16) << pi << '\n';
        std::cout << "Czas [s]: " << std::fixed << std::setprecision(9) << elapsed.count() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Błąd obliczeń: " << error.what() << '\n';
        return 2;
    }

    return 0;
}
