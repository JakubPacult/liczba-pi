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
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <system_error>
#include <thread>
#include <vector>

/// Gorna granica liczby watkow (zabezpieczenie przed bledna wartoscia).
constexpr std::uint64_t kMaxThreads = 1024;

/**
 * @brief Funkcja podcalkowa f(x) = 4 / (1 + x^2).
 * @param x punkt z przedzialu [0, 1]
 * @return wartosc funkcji w punkcie x
 */
static inline double f(double x) { return 4.0 / (1.0 + x * x); }

/**
 * @brief Bezpiecznie wczytuje dodatnia liczbe calkowita z napisu.
 *
 * Odrzuca napisy puste, zaczynajace sie od znaku innego niz cyfra (w tym "-5",
 * ktore strtoull cicho zamienilaby na ogromna liczbe), smieci na koncu
 * (np. "100abc") oraz przekroczenie zakresu (ERANGE).
 *
 * @param s   napis z argumentu wiersza polecen
 * @param out wczytana wartosc (ustawiana tylko przy powodzeniu)
 * @return true, gdy napis jest poprawna liczba
 */
static bool parseU64(const char* s, std::uint64_t& out) {
    if (s == nullptr || !std::isdigit(static_cast<unsigned char>(*s))) return false;
    errno = 0;
    char* end = nullptr;
    const unsigned long long v = std::strtoull(s, &end, 10);
    if (errno == ERANGE || end == s || *end != '\0') return false;
    out = static_cast<std::uint64_t>(v);
    return true;
}

/**
 * @brief Punkt wejscia programu.
 * @param argc liczba argumentow (oczekiwane: 3)
 * @param argv argv[1] = N (liczba podzialow), argv[2] = liczba watkow
 * @return 0 przy powodzeniu, 1 przy blednych argumentach, 2 przy bledzie watkow
 */
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uzycie: " << argv[0] << " <N> <watki>\n";
        return 1;
    }
    std::uint64_t n = 0, req = 0;
    if (!parseU64(argv[1], n) || !parseU64(argv[2], req) || n == 0 || req == 0 ||
        req > kMaxThreads) {
        std::cerr << "Blad: N musi byc liczba calkowita > 0, a liczba watkow "
                     "liczba z zakresu 1.." << kMaxThreads << "\n";
        return 1;
    }
    // Wiecej watkow niz podprzedzialow nie ma sensu (czesc dostalaby 0 pracy).
    const unsigned threads = static_cast<unsigned>(std::min<std::uint64_t>(req, n));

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
    try {
        for (unsigned t = 0; t < threads; ++t) {
            const std::uint64_t len = base + (t < rest ? 1 : 0);
            pool.emplace_back(worker, t, begin, begin + len);
            begin += len;
        }
    } catch (const std::system_error& e) {
        // Nie udalo sie utworzyc watku: dokancz uruchomione, zeby uniknac std::terminate.
        std::cerr << "Blad tworzenia watku: " << e.what() << "\n";
        for (auto& th : pool) th.join();
        return 2;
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