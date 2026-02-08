#include "common.h"
#include "aos.h"
#include "soa.h"
#include "benchmark.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Benchmark context structures */
typedef struct {
    EntitySystemAoS* sys;
    float dt;
} AoSContext;

typedef struct {
    EntitySystemAoS* sys;
    float dt;
    float bound;
} AoSBoundsContext;

typedef struct {
    EntitySystemSoA* sys;
    float dt;
} SoAContext;

typedef struct {
    EntitySystemSoA* sys;
    float dt;
    float bound;
} SoABoundsContext;

typedef struct {
    const EntitySystemAoS* sys;
} AoSEnergyContext;

typedef struct {
    const EntitySystemSoA* sys;
} SoAEnergyContext;

/* Benchmark wrapper functions */
static void bench_aos_update(void* data) {
    AoSContext* ctx = (AoSContext*)data;
    aos_update_positions(ctx->sys, ctx->dt);
}

static void bench_aos_bounds(void* data) {
    AoSBoundsContext* ctx = (AoSBoundsContext*)data;
    aos_update_positions_with_bounds(ctx->sys, ctx->dt, ctx->bound);
}

static void bench_aos_alive(void* data) {
    AoSContext* ctx = (AoSContext*)data;
    aos_update_alive_positions(ctx->sys, ctx->dt);
}

static void bench_aos_energy(void* data) {
    AoSEnergyContext* ctx = (AoSEnergyContext*)data;
    volatile float e = aos_calculate_total_energy(ctx->sys);
    (void)e;
}

static void bench_soa_update(void* data) {
    SoAContext* ctx = (SoAContext*)data;
    soa_update_positions(ctx->sys, ctx->dt);
}

static void bench_soa_interleaved(void* data) {
    SoAContext* ctx = (SoAContext*)data;
    soa_update_positions_interleaved(ctx->sys, ctx->dt);
}

static void bench_soa_bounds(void* data) {
    SoABoundsContext* ctx = (SoABoundsContext*)data;
    soa_update_positions_with_bounds(ctx->sys, ctx->dt, ctx->bound);
}

static void bench_soa_alive(void* data) {
    SoAContext* ctx = (SoAContext*)data;
    soa_update_alive_entities(ctx->sys, ctx->dt);
}

static void bench_soa_energy(void* data) {
    SoAEnergyContext* ctx = (SoAEnergyContext*)data;
    volatile float e = soa_calculate_total_energy(ctx->sys);
    (void)e;
}

/* Memory analysis */
static void print_memory_analysis(const EntitySystemAoS* aos,
                                   const EntitySystemSoA* soa) {
    printf("\nMemory Layout Analysis:\n");
    printf("  Entity struct size (AoS): %zu bytes\n", sizeof(EntityAoS));
    printf("  SIMD width:               %d floats\n", DOD_SIMD_WIDTH);
    printf("  Cache line size:          %d bytes\n", DOD_CACHE_LINE_SIZE);
    printf("\n");
    printf("  AoS total memory:   %.2f MB\n", aos_get_memory_usage(aos) / (1024.0 * 1024.0));
    printf("  SoA total memory:   %.2f MB\n", soa_get_memory_usage(soa) / (1024.0 * 1024.0));
    printf("\n");
    printf("  AoS entities per cache line:   %.2f\n",
           (double)DOD_CACHE_LINE_SIZE / sizeof(EntityAoS));
    printf("  SoA floats per cache line:     %zu\n",
           DOD_CACHE_LINE_SIZE / sizeof(float));
}

/* Benchmark 1: Basic Position Update */
static void run_benchmark1(EntitySystemAoS* aos, EntitySystemSoA* soa,
                           BenchmarkConfig* config) {
    print_header("BENCHMARK 1: Basic Position Update");
    printf("Operation: pos += velocity * dt\n\n");

    float dt = 0.016f;
    size_t n = aos_get_count(aos);

    size_t aos_bytes = n * sizeof(EntityAoS);
    size_t soa_bytes = n * 6 * sizeof(float);

    BenchmarkSuite suite;
    suite_init(&suite);
    BenchmarkResult result;

    AoSContext aos_ctx = {aos, dt};
    benchmark_run(config, "AoS - Position Update", bench_aos_update, &aos_ctx, aos_bytes, &result);
    suite_add_result(&suite, &result);

    SoAContext soa_ctx = {soa, dt};
    benchmark_run(config, "SoA - Position Update", bench_soa_update, &soa_ctx, soa_bytes, &result);
    suite_add_result(&suite, &result);

    benchmark_run(config, "SoA - Interleaved", bench_soa_interleaved, &soa_ctx, soa_bytes, &result);
    suite_add_result(&suite, &result);

    suite_print_results(&suite);
    suite_print_comparison(&suite, "AoS");
}

/* Benchmark 2: Bounds Checking */
static void run_benchmark2(EntitySystemAoS* aos, EntitySystemSoA* soa, 
                           BenchmarkConfig* config) {
    print_header("BENCHMARK 2: Position Update with Bounds");
    printf("Tests branch prediction impact\n\n");
    
    /* Re-initialize to reset positions */
    aos_populate(aos, aos_get_count(aos), 42);
    soa_populate(soa, soa_get_count(soa), 42);
    
    float dt = 0.016f;
    float bound = 500.0f;
    size_t n = aos_get_count(aos);
    
    size_t aos_bytes = n * sizeof(EntityAoS);
    size_t soa_bytes = n * 6 * sizeof(float);
    
    BenchmarkSuite suite;
    suite_init(&suite);
    BenchmarkResult result;
    
    AoSBoundsContext aos_ctx = {aos, dt, bound};
    benchmark_run(config, "AoS - Branching", bench_aos_bounds, &aos_ctx, aos_bytes, &result);
    suite_add_result(&suite, &result);
    
    SoABoundsContext soa_ctx = {soa, dt, bound};
    benchmark_run(config, "SoA - Branchless", bench_soa_bounds, &soa_ctx, soa_bytes, &result);
    suite_add_result(&suite, &result);
    
    suite_print_results(&suite);
    suite_print_comparison(&suite, "AoS");
}

/* Benchmark 3: Conditional Processing */
static void run_benchmark3(EntitySystemAoS* aos, EntitySystemSoA* soa, 
                           BenchmarkConfig* config) {
    print_header("BENCHMARK 3: Conditional Processing");
    printf("Processing only entities with health > 0 (50%% alive)\n\n");
    
    /* Set ~50% of entities as dead */
    unsigned int seed = 123;
    size_t n = aos_get_count(aos);
    
    for (size_t i = 0; i < n; ++i) {
        seed = seed * 1103515245 + 12345;
        int alive = (seed >> 16) & 1;
        aos->entities[i].health = alive ? 50 : 0;
    }
    
    seed = 123;
    for (size_t i = 0; i < n; ++i) {
        seed = seed * 1103515245 + 12345;
        int alive = (seed >> 16) & 1;
        soa->combat.health[i] = alive ? 50 : 0;
        soa->alive_mask[i] = alive ? 1 : 0;
    }
    
    float dt = 0.016f;
    size_t aos_bytes = n * sizeof(EntityAoS);
    size_t soa_bytes = n * 6 * sizeof(float) + n;
    
    BenchmarkSuite suite;
    suite_init(&suite);
    BenchmarkResult result;
    
    AoSContext aos_ctx = {aos, dt};
    benchmark_run(config, "AoS - Conditional Branch", bench_aos_alive, &aos_ctx, aos_bytes, &result);
    suite_add_result(&suite, &result);
    
    SoAContext soa_ctx = {soa, dt};
    benchmark_run(config, "SoA - Mask Multiplication", bench_soa_alive, &soa_ctx, soa_bytes, &result);
    suite_add_result(&suite, &result);
    
    suite_print_results(&suite);
    suite_print_comparison(&suite, "AoS");
}

/* Benchmark 4: Read-Only Operations */
static void run_benchmark4(const EntitySystemAoS* aos, const EntitySystemSoA* soa,
                           BenchmarkConfig* config) {
    print_header("BENCHMARK 4: Read-Only Operations");
    printf("Calculating total kinetic energy\n\n");

    size_t n = aos_get_count(aos);
    size_t aos_bytes = n * sizeof(EntityAoS);
    size_t soa_bytes = n * 3 * sizeof(float);

    BenchmarkSuite suite;
    suite_init(&suite);
    BenchmarkResult result;

    AoSEnergyContext aos_ctx = {aos};
    benchmark_run(config, "AoS - Energy Calculation", bench_aos_energy,
                  (void*)&aos_ctx, aos_bytes, &result);
    suite_add_result(&suite, &result);

    SoAEnergyContext soa_ctx = {soa};
    benchmark_run(config, "SoA - Energy Calculation", bench_soa_energy,
                  (void*)&soa_ctx, soa_bytes, &result);
    suite_add_result(&suite, &result);

    suite_print_results(&suite);
    suite_print_comparison(&suite, "AoS");
}

/* Print summary */
static void print_summary(void) {
    print_header("SUMMARY & ANALYSIS");
    
    printf("\n"
           "Key Findings:\n"
           "-------------\n"
           "\n"
           "1. CACHE EFFICIENCY\n"
           "   - AoS loads entire struct even when only position/velocity needed\n"
           "   - SoA loads only required data, improving cache utilization\n"
           "   - Result: SoA typically 2-5x faster for streaming operations\n"
           "\n"
           "2. BRANCH PREDICTION\n"
           "   - Random conditional branches hurt AoS significantly\n"
           "   - SoA enables branchless operations using masks\n"
           "   - Predictable memory access patterns help CPU prefetching\n"
           "\n"
           "3. SIMD VECTORIZATION\n"
           "   - SoA layout enables automatic compiler vectorization\n"
           "   - Contiguous same-type data is ideal for SIMD instructions\n"
           "   - AoSoA provides good balance of locality and vectorization\n"
           "\n"
           "4. HOT/COLD DATA SEPARATION\n"
           "   - SoA naturally separates frequently-accessed (hot) data\n"
           "   - Cold data doesn't pollute cache during physics updates\n"
           "\n"
           "When to Use Each Pattern:\n"
           "-------------------------\n"
           "- AoS: Accessing all fields together, small datasets, code clarity\n"
           "- SoA: Bulk processing, SIMD operations, large streaming datasets\n"
           "\n");
}

int main(int argc, char* argv[]) {
    /* Parse command line arguments */
    size_t entity_count = DOD_DEFAULT_ENTITY_COUNT;
    size_t iterations = DOD_BENCHMARK_ITERATIONS;
    
    if (argc > 1) {
        entity_count = (size_t)atol(argv[1]);
    }
    if (argc > 2) {
        iterations = (size_t)atol(argv[2]);
    }
    
    print_header("DATA-ORIENTED DESIGN: AoS vs SoA BENCHMARK (C)");
    printf("Entities: %zu | Iterations: %zu\n", entity_count, iterations);
    print_separator('-', 90);
    
    /* Initialize systems */
    printf("\nInitializing entity systems...\n");
    
    EntitySystemAoS aos;
    EntitySystemSoA soa;
    
    aos_init(&aos);
    soa_init(&soa);

    aos_populate(&aos, entity_count, 42);
    soa_populate(&soa, entity_count, 42);

    print_memory_analysis(&aos, &soa);
    print_separator('-', 90);
    
    /* Create benchmark config */
    BenchmarkConfig config;
    benchmark_config_init(&config, iterations, DOD_WARMUP_ITERATIONS);
    
    /* Run all benchmarks */
    run_benchmark1(&aos, &soa, &config);
    run_benchmark2(&aos, &soa, &config);
    run_benchmark3(&aos, &soa, &config);
    run_benchmark4(&aos, &soa, &config);
    
    print_summary();
    
    /* Cleanup */
    aos_free(&aos);
    soa_free(&soa);
    
    return 0;
}