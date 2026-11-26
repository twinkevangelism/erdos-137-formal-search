#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

struct Minimum {
    int value = std::numeric_limits<int>::max();
    int count = 0;
    int first = 0;
};

Minimum merge(Minimum a, Minimum b) {
    if (a.value != b.value) return a.value < b.value ? a : b;
    return {a.value, a.count + b.count, a.first};
}

// Leaf L counts the primes with exponent one in the current product [L,R].
class StartTree {
    struct Node {
        Minimum best;
        int lazy = 0;
    };
    int size;
    std::vector<Node> nodes;

    void build(int id, int lo, int hi) {
        nodes[id].best = {0, hi - lo + 1, lo};
        if (lo == hi) return;
        int mid = (lo + hi) / 2;
        build(2 * id, lo, mid);
        build(2 * id + 1, mid + 1, hi);
    }
    void apply(int id, int delta) {
        nodes[id].best.value += delta;
        nodes[id].lazy += delta;
    }
    void push(int id) {
        int change = nodes[id].lazy;
        if (!change) return;
        apply(2 * id, change);
        apply(2 * id + 1, change);
        nodes[id].lazy = 0;
    }
    void add(int id, int lo, int hi, int left, int right, int delta) {
        if (left <= lo && hi <= right) {
            apply(id, delta);
            return;
        }
        push(id);
        int mid = (lo + hi) / 2;
        if (left <= mid) add(2 * id, lo, mid, left, right, delta);
        if (right > mid) add(2 * id + 1, mid + 1, hi, left, right, delta);
        nodes[id].best = merge(nodes[2 * id].best, nodes[2 * id + 1].best);
    }
    Minimum prefix(int id, int lo, int hi, int right) {
        if (hi <= right) return nodes[id].best;
        push(id);
        int mid = (lo + hi) / 2;
        if (right <= mid) return prefix(2 * id, lo, mid, right);
        return merge(nodes[2 * id].best, prefix(2 * id + 1, mid + 1, hi, right));
    }
public:
    explicit StartTree(int n) : size(n), nodes(4 * n + 4) { build(1, 1, n); }
    void add(int left, int right, int delta) {
        left = std::max(1, left);
        if (left <= right) add(1, 1, size, left, right, delta);
    }
    Minimum prefix(int right) { return prefix(1, 1, size, right); }
};

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) {
        std::cerr << "Usage: erdos137 END [MIN_LENGTH [--rows]]\n";
        return 2;
    }
    const int end = std::stoi(argv[1]);
    const int length = argc >= 3 ? std::stoi(argv[2]) : 3;
    const bool rows = argc == 4 && std::string(argv[3]) == "--rows";
    if (length < 1 || end < length || end > 10000000 || (argc == 4 && !rows)) return 2;
    std::vector<int> factor(end + 1);
    for (int p = 2; p <= end; ++p) {
        if (factor[p]) continue;
        for (int j = p; j <= end; j += p) {
            if (!factor[j]) factor[j] = p;
        }
    }

    StartTree starts(end);
    int minimum = std::numeric_limits<int>::max();
    std::int64_t intervals = 0, powerful = 0, at_minimum = 0;
    int longest_left = 0, longest_right = -1;
    for (int right = 1; right <= end; ++right) {
        for (int remaining = right; remaining > 1;) {
            int p = factor[remaining], previous = right - p;
            // Before appending right, previous was the sole multiple of p for
            // starts in (previous-p, previous]. Remove its old contribution.
            if (previous > 0 && (previous / p) % p != 0)
                starts.add(previous - p + 1, previous, -1);
            // Now right is the sole multiple for starts in (previous, right].
            if ((right / p) % p != 0) starts.add(previous + 1, right, 1);
            do { remaining /= p; } while (remaining % p == 0);
        }
        if (right < length) continue;
        int last_start = right - length + 1;
        Minimum best = starts.prefix(last_start);
        if (best.value < 0) return 1;
        intervals += last_start;
        if (best.value == 0) powerful += best.count;
        if (rows) std::cout << right << ' ' << best.value << ' ' << best.count
                            << ' ' << best.first << '\n';
        if (best.value < minimum) {
            minimum = best.value;
            at_minimum = 0;
            longest_left = 0;
            longest_right = -1;
        }
        if (best.value == minimum) {
            at_minimum += best.count;
            if (right - best.first > longest_right - longest_left) {
                longest_left = best.first;
                longest_right = right;
            }
        }
    }
    std::cout << "end=" << end << " min_length=" << length << " intervals=" << intervals
              << " powerful=" << powerful << " min_singleton_primes=" << minimum
              << " at_minimum=" << at_minimum << " longest_at_minimum=["
              << longest_left << ',' << longest_right << "]\n";
}
