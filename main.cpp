/**
 * @file
 * @brief Przybliżanie liczby pi metodą punktu środkowego.
 */

#include <charconv>
#include <chrono>
#include <cstdint>
#include <deque>
#include <exception>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

/**
 * @brief Odczytuje dodatnią liczbę całkowitą zapisaną cyframi dziesiętnymi.
 * @param text Tekst argumentu z wiersza poleceń.
 * @param[out] number Odczytana wartość, jeśli funkcja zwróci true.
 * @return true, jeśli cały tekst jest poprawną liczbą z zakresu uint64_t.
 */
bool parsePositiveInteger(std::string_view text, std::uint64_t& number)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end && number > 0;
}

/**
 * @brief Sumuje wartości funkcji w środkach wybranych podprzedziałów.
 * @param begin Indeks pierwszego podprzedziału.
 * @param end Indeks za ostatnim podprzedziałem.
 * @param step Szerokość podprzedziału.
 * @return Suma wartości funkcji w wyznaczonych punktach.
 */
double sumMidpoints(std::uint64_t begin, std::uint64_t end, double step)
{
    // Całka z tej funkcji na przedziale [0, 1] daje liczbę pi.
    const auto integrand = [](double x) {
        return 4.0 / (1.0 + x * x);
    };

    double sum = 0.0;
    double roundingError = 0.0;
    for (std::uint64_t i = begin; i < end; ++i) {
        const double midpoint = (static_cast<double>(i) + 0.5) * step;

        // Sumowanie Kahana uwzględnia błąd zaokrąglenia z poprzedniego kroku.
        const double correctedValue = integrand(midpoint) - roundingError;
        const double nextSum = sum + correctedValue;
        roundingError = (nextSum - sum) - correctedValue;
        sum = nextSum;
    }

    return sum;
}

/**
 * @brief Przybliża liczbę pi przez całkowanie funkcji 4/(1+x²) na [0, 1].
 * @param intervals Liczba podprzedziałów.
 * @param threadCount Liczba wątków obliczeniowych.
 * @pre Oba parametry są większe od zera.
 * @return Wynik metody punktu środkowego.
 * @exception std::system_error Błąd uruchamiania wątku.
 * @exception std::bad_alloc Błąd alokacji pamięci.
 */
double approximatePi(std::uint64_t intervals, std::uint64_t threadCount)
{
    const double step = 1.0 / static_cast<double>(intervals);
    const std::uint64_t blockSize = intervals / threadCount;
    const std::uint64_t remainder = intervals % threadCount;
    std::deque<double> partialSums;
    std::vector<std::thread> workers;

    const auto joinWorkers = [&workers] {
        for (auto& worker : workers) {
            worker.join();
        }
    };

    try {
        std::uint64_t begin = 0;
        for (std::uint64_t index = 0; index < threadCount; ++index) {
            // Pierwsze wątki dostają po jednym podprzedziale z reszty dzielenia.
            const std::uint64_t length = blockSize + (index < remainder ? 1 : 0);
            const std::uint64_t end = begin + length;

            // Dopisywanie do deque zachowuje referencje do wcześniejszych sum.
            double& partialSum = partialSums.emplace_back(0.0);
            workers.emplace_back([&partialSum, begin, end, step] {
                partialSum = sumMidpoints(begin, end, step);
            });
            begin = end;
        }
    } catch (...) {
        // Jeśli start się nie uda, czekamy na już uruchomione wątki.
        joinWorkers();
        throw;
    }

    joinWorkers();
    const long double total = std::accumulate(partialSums.begin(), partialSums.end(), 0.0L);
    return static_cast<double>(total * step);
}

/**
 * @brief Odczytuje argumenty i wypisuje przybliżenie pi oraz czas obliczeń.
 * @param argc Liczba elementów tablicy argv.
 * @param argv Nazwa programu, liczba podprzedziałów i liczba wątków.
 * @retval 0 Poprawne zakończenie obliczeń.
 * @retval 1 Nieprawidłowe argumenty.
 * @retval 2 Błąd podczas obliczeń.
 */
int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Użycie: " << argv[0] << " <liczba_podprzedziałów> <liczba_wątków>\n";
        return 1;
    }

    // Typ 64-bitowy pozwala podać np. 3 miliardy podprzedziałów.
    std::uint64_t intervals = 0;
    if (!parsePositiveInteger(argv[1], intervals)) {
        std::cerr << "Podaj liczbę podprzedziałów jako dodatnią liczbę całkowitą.\n";
        return 1;
    }

    std::uint64_t threadCount = 0;
    if (!parsePositiveInteger(argv[2], threadCount)) {
        std::cerr << "Podaj liczbę wątków jako dodatnią liczbę całkowitą.\n";
        return 1;
    }

    try {
        const auto start = std::chrono::steady_clock::now();
        const double pi = approximatePi(intervals, threadCount);
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;

        std::cout << "Pi: " << std::setprecision(16) << pi << '\n';
        std::cout << "Czas [s]: " << std::fixed << std::setprecision(9) << elapsed.count() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Błąd obliczeń: " << error.what() << '\n';
        return 2;
    }

    return 0;
}
