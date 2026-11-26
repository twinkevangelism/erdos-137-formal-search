#define main generator_main
#include "erdos137_triples.cpp"
#undef main

int main() {
    const auto bases = coefficients(max_u64);
    Totals stats;
    search_block<false>(max_u64 - 400, max_u64 - 1, bases, stats, true);
}
