#ifndef DOD_BENCHMARK_H
#define DOD_BENCHMARK_H

#include "common.h"
#include <time.h>

typedef struct {
    struct timespec start;
} Timer;

void timer_start(Timer* t);
double timer_elapsed_ms(const Timer* t);
double timer_elapsed_us(const Timer* t);

typedef struct {
    char name[64];
    double avg_time_ms;
    double min_time_ms;
    double max_time_ms;
    double std_dev_ms;
    size_t data_size_bytes;
    double bandwidth_gb_s;
} BenchmarkResult;

void benchmark_result_print(const BenchmarkResult* result);
void benchmark_result_print_compact(const BenchmarkResult* result);

typedef struct {
    size_t iterations;
    size_t warmup;
} BenchmarkConfig;

void benchmark_config_init(BenchmarkConfig* config, size_t iterations, size_t warmup);

/**
 * Run a benchmark on a function
 * @param config Benchmark configuration
 * @param name Display name for the benchmark
 * @param func Function to benchmark (takes void* user_data)
 * @param user_data Data passed to func
 * @param data_bytes Bytes processed per iteration (for bandwidth calc)
 * @param result Output result structure
 */
typedef void (*BenchmarkFunc)(void* user_data);

void benchmark_run(const BenchmarkConfig* config,
                   const char* name,
                   BenchmarkFunc func,
                   void* user_data,
                   size_t data_bytes,
                   BenchmarkResult* result);

#define BENCHMARK_SUITE_MAX_RESULTS 32

typedef struct {
    BenchmarkResult results[BENCHMARK_SUITE_MAX_RESULTS];
    size_t count;
} BenchmarkSuite;

void suite_init(BenchmarkSuite* suite);
void suite_add_result(BenchmarkSuite* suite, const BenchmarkResult* result);
void suite_print_results(const BenchmarkSuite* suite);
void suite_print_comparison(const BenchmarkSuite* suite, const char* baseline);
void suite_clear(BenchmarkSuite* suite);

void print_header(const char* title);
void print_separator(char c, int width);

#endif /* DOD_BENCHMARK_H */