#include "benchmark.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

void timer_start(Timer* t) {
    clock_gettime(CLOCK_MONOTONIC, &t->start);
}

double timer_elapsed_ms(const Timer* t) {
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double start_ms = t->start.tv_sec * 1000.0 + t->start.tv_nsec / 1000000.0;
    double end_ms = end.tv_sec * 1000.0 + end.tv_nsec / 1000000.0;
    
    return end_ms - start_ms;
}

double timer_elapsed_us(const Timer* t) {
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double start_us = t->start.tv_sec * 1000000.0 + t->start.tv_nsec / 1000.0;
    double end_us = end.tv_sec * 1000000.0 + end.tv_nsec / 1000.0;
    
    return end_us - start_us;
}

void benchmark_result_print(const BenchmarkResult* result) {
    printf("%-35s | %10.3f ms avg | %10.3f ms min | %10.3f ms max | %8.2f GB/s\n",
           result->name,
           result->avg_time_ms,
           result->min_time_ms,
           result->max_time_ms,
           result->bandwidth_gb_s);
}

void benchmark_result_print_compact(const BenchmarkResult* result) {
    printf("%-30s %10.3f ms\n", result->name, result->avg_time_ms);
}

void benchmark_config_init(BenchmarkConfig* config, size_t iterations, size_t warmup) {
    config->iterations = iterations;
    config->warmup = warmup;
}

void benchmark_run(const BenchmarkConfig* config,
                   const char* name,
                   BenchmarkFunc func,
                   void* user_data,
                   size_t data_bytes,
                   BenchmarkResult* result) {
    /* Initialize result */
    memset(result, 0, sizeof(BenchmarkResult));
    strncpy(result->name, name, sizeof(result->name) - 1);
    result->data_size_bytes = data_bytes;
    
    /* Allocate timing array */
    double* times = (double*)malloc(config->iterations * sizeof(double));
    if (!times) {
        fprintf(stderr, "Failed to allocate timing array\n");
        return;
    }
    
    /* Warmup */
    for (size_t i = 0; i < config->warmup; ++i) {
        func(user_data);
    }
    
    /* Collect timing samples */
    Timer t;
    for (size_t i = 0; i < config->iterations; ++i) {
        timer_start(&t);
        func(user_data);
        times[i] = timer_elapsed_ms(&t);
    }
    
    /* Calculate statistics */
    double sum = 0.0;
    double min_t = 1e30;
    double max_t = 0.0;
    
    for (size_t i = 0; i < config->iterations; ++i) {
        sum += times[i];
        if (times[i] < min_t) min_t = times[i];
        if (times[i] > max_t) max_t = times[i];
    }
    
    result->avg_time_ms = sum / config->iterations;
    result->min_time_ms = min_t;
    result->max_time_ms = max_t;
    
    /* Standard deviation */
    double var_sum = 0.0;
    for (size_t i = 0; i < config->iterations; ++i) {
        double diff = times[i] - result->avg_time_ms;
        var_sum += diff * diff;
    }
    result->std_dev_ms = sqrt(var_sum / config->iterations);
    
    /* Bandwidth calculation (GB/s) */
    if (data_bytes > 0 && result->avg_time_ms > 0) {
        double bytes_per_second = data_bytes / (result->avg_time_ms / 1000.0);
        result->bandwidth_gb_s = bytes_per_second / (1024.0 * 1024.0 * 1024.0);
    }
    
    free(times);
}

void suite_init(BenchmarkSuite* suite) {
    suite->count = 0;
}

void suite_add_result(BenchmarkSuite* suite, const BenchmarkResult* result) {
    if (suite->count < BENCHMARK_SUITE_MAX_RESULTS) {
        suite->results[suite->count++] = *result;
    }
}

void suite_print_results(const BenchmarkSuite* suite) {
    for (size_t i = 0; i < suite->count; ++i) {
        benchmark_result_print(&suite->results[i]);
    }
}

void suite_print_comparison(const BenchmarkSuite* suite, const char* baseline) {
    /* Find baseline result */
    const BenchmarkResult* base = NULL;
    for (size_t i = 0; i < suite->count; ++i) {
        if (strstr(suite->results[i].name, baseline) != NULL) {
            base = &suite->results[i];
            break;
        }
    }
    
    if (!base) {
        printf("Baseline '%s' not found.\n", baseline);
        return;
    }
    
    printf("\nComparison vs %s:\n", base->name);
    print_separator('-', 50);
    
    for (size_t i = 0; i < suite->count; ++i) {
        if (&suite->results[i] == base) continue;
        
        double speedup = base->avg_time_ms / suite->results[i].avg_time_ms;
        printf("%-30s %.2fx\n", suite->results[i].name, speedup);
    }
}

void suite_clear(BenchmarkSuite* suite) {
    suite->count = 0;
}

void print_header(const char* title) {
    print_separator('=', 90);
    printf("  %s\n", title);
    print_separator('=', 90);
}

void print_separator(char c, int width) {
    for (int i = 0; i < width; ++i) {
        putchar(c);
    }
    putchar('\n');
}