/**
 * @file pi_integral.cpp
 * @brief Wielowatkowe obliczanie liczby PI metoda calkowania numerycznego.
 *
 * Liczymy calke oznaczona: PI = integral_0^1 4/(1+x^2) dx
 * metoda prostokatow (punkt srodkowy). Przedzial [0,1] dzielimy na N
 * rownych podprzedzialow, a prace rozdzielamy na T watkow (std::thread,
 * na systemach POSIX realizowane przez pthread).
 *
 * Uzycie: ./pi_integral <N> <liczba_watkow>
 */
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <thread>
#include <vector>

/// Funkcja podcalkowa f(x) = 4 / (1 + x^2)
static inline double f(double x) { return 4.0 / (1.0 + x * x); }

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uzycie: " << argv[0] << " <N> <watki>\n";
        return 1;
    }
    const std::uint64_t n = std::strtoull(argv[1], nullptr, 10);
    const unsigned threads = static_cast<unsigned>(std::strtoul(argv[2], nullptr, 10));
    if (n == 0 || threads == 0) {
        std::cerr << "N oraz liczba watkow musza byc > 0\n";
        return 1;
    }

    const double h = 1.0 / static_cast<double>(n);   // szerokosc prostokata
    std::vector<double> partial(threads, 0.0);      // wynik czastkowy kazdego watku
    std::vector<std::thread> pool;
    pool.reserve(threads);

    // Lambda: liczy sume dla podprzedzialow o indeksach [begin, end)
    auto worker = [&partial, h](unsigned id, std::uint64_t begin, std::uint64_t end) {
        double local = 0.0;                          // suma lokalna (brak false sharing)
        for (std::uint64_t i = begin; i < end; ++i)
            local += f((static_cast<double>(i) + 0.5) * h);
        partial[id] = local;
    };

    const auto t0 = std::chrono::steady_clock::now();

    const std::uint64_t base = n / threads, rest = n % threads;
    std::uint64_t begin = 0;
    for (unsigned t = 0; t < threads; ++t) {
        const std::uint64_t len = base + (t < rest ? 1 : 0);
        pool.emplace_back(worker, t, begin, begin + len);
        begin += len;
    }
    for (auto& th : pool) th.join();

    double sum = 0.0;
    for (double p : partial) sum += p;
    const double pi = sum * h;

    const auto t1 = std::chrono::steady_clock::now();
    const double sec = std::chrono::duration<double>(t1 - t0).count();

    std::cout << std::setprecision(15)
              << "N=" << n << " watki=" << threads << "\n"
              << "PI=" << pi << "\n"
              << "blad=" << std::abs(pi - 3.14159265358979323846) << "\n"
              << "czas[s]=" << sec << std::endl;
    return 0;
}