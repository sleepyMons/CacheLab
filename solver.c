/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

static int find_associativity(int b)
{
    static const int candidates[] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
    uint32_t stride = (uint32_t)(1u << b) * 512u;

    for (unsigned c = 0; c < sizeof(candidates) / sizeof(candidates[0]); c++) {
        int n = candidates[c];
        cache_flush();
        cache_load(0);
        for (int pass = 0; pass < 128; pass++) {
            for (int i = 1; i <= n; i++)
                cache_load((uint32_t)i * stride);
        }
        if (!cache_load(0))
            return n;
    }
    return 16;
}

static int find_set_bits(int b, int E)
{
    uint32_t block_size = (uint32_t)(1u << b);

    for (int s = 0; s <= 9; s++) {
        uint32_t stride = block_size * (uint32_t)(1u << s);
        cache_flush();
        cache_load(0);
        for (int pass = 0; pass < 128; pass++) {
            for (int i = 1; i <= E; i++)
                cache_load((uint32_t)i * stride);
        }
        if (!cache_load(0))
            return s;
    }
    return 9;
}

static int policy_probe(int b, int s, int E, int trial, int target)
{
    uint32_t block_size = (uint32_t)(1u << b);
    uint32_t set_stride = block_size * (uint32_t)(1u << s);
    uint32_t base = (uint32_t)(trial + 1) * set_stride;

    cache_flush();
    for (int i = 0; i < E + 3; i++)
        cache_load(block_size * (uint32_t)(1 + i * (1u << s)));

    for (int i = 0; i < E; i++)
        cache_load(base + (uint32_t)i * set_stride);
    cache_load(base);
    cache_load(base + (uint32_t)E * set_stride);
    return cache_load(base + (uint32_t)target * set_stride);
}

static int find_policy(int b, int s, int E)
{
    int lru = 1;
    int fifo = 1;

    if (E == 1)
        return POLICY_LRU;

    for (int trial = 0; trial < 24; trial++) {
        int oldest = policy_probe(b, s, E, trial, 0);
        int second = policy_probe(b, s, E, trial, 1);
        if (oldest != 1 || second != 0)
            lru = 0;
        if (oldest != 0 || second != 1)
            fifo = 0;
    }
    if (lru)
        return POLICY_LRU;
    if (fifo)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;
    int s, E, policy, write_allocate;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    E = find_associativity(b);
    s = find_set_bits(b, E);
    policy = find_policy(b, s, E);

    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    report(b, s, E, policy, write_allocate);
}
