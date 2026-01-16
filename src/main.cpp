#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

static std::size_t parse_size(const char* s, const char* name) {
    try {
        std::size_t idx = 0;
        unsigned long long v = std::stoull(std::string(s), &idx);
        if (idx != std::string(s).size() || v == 0) throw std::runtime_error("bad");
        return static_cast<std::size_t>(v);
    } catch (...) {
        std::cerr << "Invalid " << name << ": '" << s << "'\n";
        std::exit(2);
    }
}

static double seconds_since(const Clock::time_point& start, const Clock::time_point& end) {
    return std::chrono::duration_cast<std::chrono::duration<double>>(end - start).count();
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <N> [reps]\n\n"
                  << "  N     : matrix is N x N (square)\n"
                  << "  reps  : repetitions for timing (default: 5)\n";
        return 1;
    }

    const std::size_t N = parse_size(argv[1], "N");
    const std::size_t reps = (argc == 3) ? parse_size(argv[2], "reps") : 5;

    // Row-major contiguous storage: a[r*N + c]
    std::vector<double> a;
    try {
        a.resize(N * N);
    } catch (const std::bad_alloc&) {
        std::cerr << "Allocation failed for N=" << N << " (" << (N*N) << " doubles)\n";
        return 3;
    }

    std::mt19937_64 rng(123456789);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    for (double& x : a) x = dist(rng);

    auto sum_by_rows = [&](std::vector<double>& out) {
        out.assign(N, 0.0);
        for (std::size_t r = 0; r < N; ++r) {
            const std::size_t base = r * N;
            double s = 0.0;
            for (std::size_t c = 0; c < N; ++c) {
                s += a[base + c];
            }
            out[r] = s;
        }
    };

    auto sum_by_cols = [&](std::vector<double>& out) {
        out.assign(N, 0.0);
        for (std::size_t c = 0; c < N; ++c) {
            double s = 0.0;
            for (std::size_t r = 0; r < N; ++r) {
                s += a[r * N + c];
            }
            out[c] = s;
        }
    };

    std::vector<double> rows, cols;

    // Warm-up to reduce one-time effects.
    sum_by_rows(rows);
    sum_by_cols(cols);

    auto time_kernel = [&](auto&& kernel, std::vector<double>& out) {
        double best = 1e300;
        double checksum = 0.0;
        for (std::size_t k = 0; k < reps; ++k) {
            auto t0 = Clock::now();
            kernel(out);
            auto t1 = Clock::now();
            best = std::min(best, seconds_since(t0, t1));
            // Prevent the compiler from optimizing the work away.
            checksum += out[(k * 1315423911ULL) % out.size()];
        }
        return std::pair<double,double>{best, checksum};
    };

    auto [t_rows, chk_rows] = time_kernel(sum_by_rows, rows);
    auto [t_cols, chk_cols] = time_kernel(sum_by_cols, cols);

    // Validate that totals match (within floating point noise).
    long double total_rows = 0.0L, total_cols = 0.0L;
    for (double x : rows) total_rows += static_cast<long double>(x);
    for (double x : cols) total_cols += static_cast<long double>(x);
    long double diff = total_rows - total_cols;
    if (diff < 0) diff = -diff;

    const double bytes_read = static_cast<double>(N) * static_cast<double>(N) * sizeof(double);
    const double gib = bytes_read / (1024.0 * 1024.0 * 1024.0);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "N=" << N << " (" << N << "x" << N << ")  reps=" << reps << "\n";
    std::cout << "Data size: " << gib << " GiB (read each timing run)\n\n";

    std::cout << "Row-wise sum (contiguous access):\n";
    std::cout << "  best time: " << t_rows << " s\n";
    std::cout << "  effective read bandwidth: " << (gib / t_rows) << " GiB/s\n";

    std::cout << "\nColumn-wise sum (strided access):\n";
    std::cout << "  best time: " << t_cols << " s\n";
    std::cout << "  effective read bandwidth: " << (gib / t_cols) << " GiB/s\n";

    std::cout << "\nSanity check: |total(rows)-total(cols)| = " << static_cast<double>(diff) << "\n";
    std::cout << "Checksums (ignore): " << chk_rows << "  " << chk_cols << "\n";

    if (diff > 1e-6L * static_cast<long double>(N) * static_cast<long double>(N)) {
        std::cerr << "Warning: totals differ more than expected. (Floating point + accumulation order)\n";
    }

    return 0;
}
