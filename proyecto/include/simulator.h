#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <stdint.h>
#include <pthread.h>
#include <stdbool.h>

/* Modos de operación del simulador */
typedef enum {
    MODE_SEGMENTATION,
    MODE_PAGINATION
} SimulationMode;

/* Tipos de workload disponibles */
typedef enum {
    WORKLOAD_UNIFORM,
    WORKLOAD_80_20
} WorkloadType;

/* Configuración global del simulador, parseada desde la línea de comandos */
typedef struct {
    SimulationMode mode;
    int num_threads;
    int ops_per_thread;
    WorkloadType workload;
    int seed;
    bool unsafe;
    bool show_stats;

    /* Parámetros de segmentación */
    int num_segments;
    int *seg_limits;     /* Arreglo de límites por segmento */

    /* Parámetros de paginación */
    int num_pages;
    int num_frames;
    int page_size;
    int tlb_size;
} Config;

/* Métricas de segmentación recopiladas por cada thread */
typedef struct {
    unsigned long translations_ok;
    unsigned long segfaults;
    double total_translation_time_ns;
} SegMetrics;

/* Métricas de paginación recopiladas por cada thread */
typedef struct {
    unsigned long tlb_hits;
    unsigned long tlb_misses;
    unsigned long page_faults;
    unsigned long evictions;
    double total_translation_time_ns;
} PageMetrics;

/* Argumentos pasados a cada thread de simulación */
typedef struct {
    int thread_id;
    Config *config;
    SegMetrics seg_metrics;
    PageMetrics page_metrics;
    void *page_table;  /* PageTable* del thread (para liberar tras join) */
    void *tlb;         /* TLB* del thread (para liberar tras join) */
} ThreadArgs;

#endif /* SIMULATOR_H */