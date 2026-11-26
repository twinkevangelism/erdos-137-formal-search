#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <syncstream>
#include <thread>
#include <string_view>
#include <vector>

using U64 = std::uint64_t;
constexpr U64 max_u64 = std::numeric_limits<U64>::max();

U64 isqrt(U64 n) {
    U64 r = static_cast<U64>(std::sqrt(static_cast<double>(n)));
    // double may round UINT64_MAX up to 2^64.
    r = std::min(r, U64{UINT32_MAX});
    while (r * r > n) --r;
    while (r < UINT32_MAX && (r + 1) * (r + 1) <= n) ++r;
    return r;
}

U64 parse(std::string_view s) {
    U64 value = 0;
    const auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (error != std::errc{} || end != s.data() + s.size())
        throw std::runtime_error("expected an unsigned integer");
    return value;
}

std::vector<U64> coefficients(U64 bound) {
    unsigned limit = 0;
    while (U64{limit + 1} * (limit + 1) <= bound / (limit + 1)) ++limit;
    std::vector<bool> squarefree(limit + 1, true);
    for (unsigned d = 3; d * d <= limit; d += 2) {
        const unsigned square = d * d;
        for (unsigned m = square; m <= limit; m += square) squarefree[m] = false;
    }
    std::vector<U64> result;
    for (unsigned b = 1; b <= limit; b += 2) {
        if (!squarefree[b]) continue;
        for (U64 c = U64{b} * b * b;; c *= 2) {
            result.push_back(c);
            if (c > bound / 2) break;
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

// A center c can pass the odd-prime test at p iff none of c-1,c,c+1
// is a multiple of p with exponent exactly one. Make role masks for
// x=c-1, x=c, and x=c+1, in that order.
template<unsigned Mod, unsigned... Primes>
std::array<std::uint8_t, Mod> make_wheel() {
    const auto passes = [](unsigned center, unsigned p) {
        unsigned residue = center % (p * p);
        return (residue % p != 0 || residue == 0)
            && ((residue + 1) % p != 0 || residue + 1 == p * p)
            && ((residue + p - 1) % p != 0 || residue == 1);
    };
    std::array<std::uint8_t, Mod> mask{};
    for (unsigned residue = 0; residue < Mod; ++residue) {
        for (unsigned role = 0; role < 3; ++role) {
            unsigned center = residue + Mod + 1 - role;
            if ((passes(center, Primes) && ...)) mask[residue] |= 1U << role;
        }
    }
    return mask;
}

constexpr unsigned mod1 = 9 * 25 * 49;
constexpr unsigned mod2 = 121 * 169;
constexpr unsigned mod3 = 289 * 361;
constexpr unsigned mod4 = 529 * 841;
const auto wheel1 = make_wheel<mod1, 3, 5, 7>();
const auto wheel2 = make_wheel<mod2, 11, 13>();
const auto wheel3 = make_wheel<mod3, 17, 19>();
const auto wheel4 = make_wheel<mod4, 23, 29>();

struct Totals {
    U64 generated = 0;
    std::array<U64, 3> roles{};
    U64 candidates = 0;       // Eligible centers in the middle role.
    U64 adjacent_pairs = 0;   // Centers in both left and middle roles.
    U64 power_two_rejects = 0;
    U64 hits = 0;
    U64 blocks = 0;
};

template<bool Wheel>
void search_block(U64 lo, U64 hi, const std::vector<U64>& bases, Totals& stats,
                  bool show_roles) {
    std::array<std::vector<U64>, 3> roles;
    const U64 first_x = lo - 1;
    const U64 last_x = hi + 1;
    for (U64 base : bases) {
        if (base > last_x) break;
        U64 upper = isqrt(last_x / base);
        U64 lower = (isqrt((first_x - 1) / base) + 1) | 1;
        if (lower > upper) continue;
        stats.generated += (upper - lower) / 2 + 1;
        U64 x = base * lower * lower;
        for (U64 a = lower;; a += 2) {
            unsigned mask = 7;
            if constexpr (Wheel) {
                mask = wheel1[x % mod1];
                if (mask) mask &= wheel2[x % mod2];
                if (mask) mask &= wheel3[x % mod3];
                if (mask) mask &= wheel4[x % mod4];
            }
            if ((mask & 1) && x < hi) roles[0].push_back(x + 1);
            if ((mask & 2) && x >= lo && x <= hi) roles[1].push_back(x);
            if ((mask & 4) && x > lo) roles[2].push_back(x - 1);
            if (upper - a < 2) break;
            x += 4 * base * (a + 1);
        }
    }

    for (unsigned role = 0; role < 3; ++role) {
        auto& r = roles[role];
        stats.roles[role] += r.size();
        std::sort(r.begin(), r.end());
        if (std::adjacent_find(r.begin(), r.end()) != r.end())
            throw std::runtime_error("duplicate center within one role");
        if (show_roles) {
            for (U64 c : r) std::cout << "role " << role << ' ' << c << '\n';
        }
    }
    std::size_t left = 0, right = 0;
    for (U64 c : roles[1]) {
        const bool enough_twos = (c & 3) != 2;
        stats.candidates += enough_twos;
        while (left < roles[0].size() && roles[0][left] < c) ++left;
        if (left == roles[0].size() || roles[0][left] != c) continue;
        ++stats.adjacent_pairs;
        while (right < roles[2].size() && roles[2][right] < c) ++right;
        if (right == roles[2].size() || roles[2][right] != c) continue;
        std::osyncstream(std::cout) << (enough_twos ? "hit " : "fails_at_2 ") << c - 1 << ' '
                  << c << ' ' << c + 1 << '\n';
        if (enough_twos) ++stats.hits;
        else ++stats.power_two_rejects;
    }
    ++stats.blocks;
}

int main(int argc, char** argv) {
    try {
        if (argc < 2 || argc > 5) throw std::runtime_error("usage");
        U64 bound = parse(argv[1]);
        U64 step = argc >= 3 ? parse(argv[2]) : 10000000;
        U64 thread_count = argc >= 4 ? parse(argv[3]) : 1;
        std::string_view mode = argc == 5 ? argv[4] : "";
        if (bound < 3 || step == 0 || step > UINT32_MAX
            || thread_count == 0 || thread_count > 256
            || (mode != "" && mode != "--check" && mode != "--check-wheel")
            || (!mode.empty() && thread_count != 1)) throw std::runtime_error("usage");
        const auto begin = std::chrono::steady_clock::now();
        const auto bases = coefficients(bound);
        const U64 root_ceiling = isqrt(bound - 2) + 1;
        const U64 block_count = (root_ceiling + step - 1) / step;
        std::atomic<U64> next_block{0}, done{0};
        std::vector<Totals> partial(thread_count);
        std::vector<std::exception_ptr> errors(thread_count);
        std::vector<std::jthread> threads;
        for (U64 worker = 0; worker < thread_count; ++worker) {
            threads.emplace_back([&, worker] {
                try {
                    Totals& stats = partial[worker];
                    for (;;) {
                        U64 i = next_block.fetch_add(1, std::memory_order_relaxed);
                        if (i >= block_count) break;
                        U64 root = i * step;
                        U64 lo = std::max<U64>(2, root * root + 1);
                        U64 hi = i + 1 == block_count ? bound - 1
                                                      : (root + step) * (root + step);
                        if (hi < lo) continue;
                        if (mode == "--check") search_block<false>(lo, hi, bases, stats, true);
                        else search_block<true>(lo, hi, bases, stats, !mode.empty());
                        U64 finished = done.fetch_add(1, std::memory_order_relaxed) + 1;
                        if (block_count >= 32 && finished % 32 == 0) {
                            const std::chrono::duration<double> elapsed =
                                std::chrono::steady_clock::now() - begin;
                            std::osyncstream(std::cerr) << "blocks_finished=" << finished
                                << '/' << block_count << " seconds=" << elapsed.count() << '\n';
                        }
                    }
                } catch (...) {
                    errors[worker] = std::current_exception();
                    next_block.store(block_count, std::memory_order_relaxed);
                }
            });
        }
        for (auto& thread : threads) thread.join();
        for (auto const& error : errors) if (error) std::rethrow_exception(error);
        Totals stats;
        for (const Totals& part : partial) {
            stats.generated += part.generated;
            for (unsigned i = 0; i < 3; ++i) stats.roles[i] += part.roles[i];
            stats.candidates += part.candidates;
            stats.adjacent_pairs += part.adjacent_pairs;
            stats.power_two_rejects += part.power_two_rejects;
            stats.hits += part.hits;
            stats.blocks += part.blocks;
        }
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - begin;
        std::cout << "endpoint=" << bound << " blocks=" << stats.blocks
                  << " generated_with_overlap=" << stats.generated
                  << " role_counts=" << stats.roles[0] << ',' << stats.roles[1] << ','
                  << stats.roles[2] << " candidates=" << stats.candidates
                  << " adjacent_pairs=" << stats.adjacent_pairs
                  << " fails_at_2=" << stats.power_two_rejects << " hits=" << stats.hits
                  << " seconds=" << elapsed.count() << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what()
                  << "\nUsage: erdos137_triples ENDPOINT [ROOT_STEP [THREADS [--check|--check-wheel]]]"
                  << '\n';
        return 2;
    }
}
