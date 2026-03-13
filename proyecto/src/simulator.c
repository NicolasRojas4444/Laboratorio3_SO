#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include "simulator.h"
#include "segmentacion.h"
#include "paginacion.h"
#include "frame_allocator.h"
#include "tlb.h"
#include "workloads.h"

#define DEFAULT_THREADS 1
#define DEFAULT_OPS 1000
#define DEFAULT_SEED 42
#define DEFAULT_SEGMENTS 4
#define DEFAULT_PAGES 64
#define DEFAULT_FRAMES 32
#define DEFAULT_PAGE_SIZE 4096
#define DEFAULT_TLB_SIZE 16

Config global_config;

/*
 * print_usage: Imprime la ayuda de uso del programa.
 * Entrada: const char *prog_name (nombre del ejecutable).
 * Salida:  ninguna (imprime en stdout).
 */
void print_usage(const char *prog_name) {
    printf("Uso: %s --mode {seg|page} [opciones]\n", prog_name);
    printf("Opciones:\n");
    printf("  --threads <n>          Numero de threads (default: %d)\n", DEFAULT_THREADS);
    printf("  --ops-per-thread <n>   Operaciones por thread (default: %d)\n", DEFAULT_OPS);
    printf("  --workload {uniform|80-20} Tipo de workload (default: uniform)\n");
    printf("  --seed <n>             Semilla aleatoria (default: %d)\n", DEFAULT_SEED);
    printf("  --unsafe               Deshabilitar locks\n");
    printf("  --stats                Mostrar estadisticas detalladas\n");
    printf("Segmentacion:\n");
    printf("  --segments <n>         Segmentos por thread (default: %d)\n", DEFAULT_SEGMENTS);
    printf("  --seg-limits <list>    Limites separados por comas\n");
    printf("Paginacion:\n");
    printf("  --pages <n>            Paginas virtuales por thread (default: %d)\n", DEFAULT_PAGES);
    printf("  --frames <n>           Frames fisicos globales (default: %d)\n", DEFAULT_FRAMES);
    printf("  --page-size <n>        Tamano de pagina en bytes (default: %d)\n", DEFAULT_PAGE_SIZE);
    printf("  --tlb-size <n>         Tamano de TLB por thread (default: %d)\n", DEFAULT_TLB_SIZE);
    printf("  --tlb-policy fifo      Politica TLB (default: fifo)\n");
    printf("  --evict-policy fifo    Politica de eviction (default: fifo)\n");
}

/*
 * parse_arguments: Parsea los argumentos de línea de comandos con getopt_long.
 * Entrada: int argc, char *argv[].
 * Salida:  ninguna (modifica global_config). Termina con exit(1) si hay error.
 */
void parse_arguments(int argc, char *argv[]) {
    global_config.mode = -1;
    global_config.num_threads = DEFAULT_THREADS;
    global_config.ops_per_thread = DEFAULT_OPS;
    global_config.workload = WORKLOAD_UNIFORM;
    global_config.seed = DEFAULT_SEED;
    global_config.unsafe = false;
    global_config.show_stats = false;

    global_config.num_segments = DEFAULT_SEGMENTS;
    global_config.seg_limits = NULL;

    global_config.num_pages = DEFAULT_PAGES;
    global_config.num_frames = DEFAULT_FRAMES;
    global_config.page_size = DEFAULT_PAGE_SIZE;
    global_config.tlb_size = DEFAULT_TLB_SIZE;

    struct option long_options[] = {
        {"mode", required_argument, 0, 'm'},
        {"threads", required_argument, 0, 't'},
        {"ops-per-thread", required_argument, 0, 'o'},
        {"workload", required_argument, 0, 'w'},
        {"seed", required_argument, 0, 's'},
        {"unsafe", no_argument, 0, 'u'},
        {"stats", no_argument, 0, 'S'},
        {"segments", required_argument, 0, 1000},
        {"seg-limits", required_argument, 0, 1001},
        {"pages", required_argument, 0, 2000},
        {"frames", required_argument, 0, 2001},
        {"page-size", required_argument, 0, 2002},
        {"tlb-size", required_argument, 0, 2003},
        {"tlb-policy", required_argument, 0, 2004},
        {"evict-policy", required_argument, 0, 2005},
        {0, 0, 0, 0}
    };

    int opt;
    int option_index = 0;
    while ((opt = getopt_long(argc, argv, "m:t:o:w:s:uS", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'm':
                if (strcmp(optarg, "seg") == 0) global_config.mode = MODE_SEGMENTATION;
                else if (strcmp(optarg, "page") == 0) global_config.mode = MODE_PAGINATION;
                else { fprintf(stderr, "Error: modo invalido: %s\n", optarg); exit(1); }
                break;
            case 't': global_config.num_threads = atoi(optarg); break;
            case 'o': global_config.ops_per_thread = atoi(optarg); break;
            case 'w':
                if (strcmp(optarg, "uniform") == 0) global_config.workload = WORKLOAD_UNIFORM;
                else if (strcmp(optarg, "80-20") == 0) global_config.workload = WORKLOAD_80_20;
                else { fprintf(stderr, "Error: workload invalido: %s\n", optarg); exit(1); }
                break;
            case 's': global_config.seed = atoi(optarg); break;
            case 'u': global_config.unsafe = true; break;
            case 'S': global_config.show_stats = true; break;
            case 1000: global_config.num_segments = atoi(optarg); break;
            case 1001: {
                if (global_config.seg_limits) free(global_config.seg_limits);
                global_config.seg_limits = malloc(sizeof(int) * 1024);
                char *token = strtok(optarg, ",");
                int idx = 0;
                while (token != NULL && idx < 1024) {
                    int val = atoi(token);
                    if (val < 0) {
                        fprintf(stderr, "Error: limite de segmento negativo: %d\n", val);
                        exit(1);
                    }
                    global_config.seg_limits[idx++] = val;
                    token = strtok(NULL, ",");
                }
                break;
            }
            case 2000: global_config.num_pages = atoi(optarg); break;
            case 2001: global_config.num_frames = atoi(optarg); break;
            case 2002: global_config.page_size = atoi(optarg); break;
            case 2003: global_config.tlb_size = atoi(optarg); break;
            case 2004: break; /* solo fifo */
            case 2005: break; /* solo fifo */
            default: print_usage(argv[0]); exit(1);
        }
    }

    if (global_config.num_threads <= 0) { fprintf(stderr, "Error: threads debe ser > 0\n"); exit(1); }
    if (global_config.ops_per_thread <= 0) { fprintf(stderr, "Error: ops-per-thread debe ser > 0\n"); exit(1); }
    if (global_config.num_segments <= 0) { fprintf(stderr, "Error: segments debe ser > 0\n"); exit(1); }
    if (global_config.num_pages <= 0) { fprintf(stderr, "Error: pages debe ser > 0\n"); exit(1); }
    if (global_config.num_frames <= 0) { fprintf(stderr, "Error: frames debe ser > 0\n"); exit(1); }
    if (global_config.page_size <= 0) { fprintf(stderr, "Error: page-size debe ser > 0\n"); exit(1); }
    if (global_config.tlb_size < 0) { fprintf(stderr, "Error: tlb-size no puede ser negativo\n"); exit(1); }

    if ((int)global_config.mode == -1) {
        fprintf(stderr, "Error: --mode es requerido\n");
        exit(1);
    }
}

/*
 * get_time_ns: Obtiene el tiempo actual en nanosegundos (reloj monótono).
 * Entrada: ninguna.
 * Salida:  double con el tiempo en nanosegundos.
 */
double get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

/*
 * thread_function: Función ejecutada por cada thread de simulación.
 * Genera direcciones virtuales y las traduce según el modo configurado.
 * Entrada: void *arg (ThreadArgs* con id, config y métricas).
 * Salida:  NULL.
 */
void* thread_function(void *arg) {
    ThreadArgs *args = (ThreadArgs*)arg;

    // cada thread deriva su propia semilla para que rand_r no dependa de orden de ejecucion
    unsigned int thread_seed = args->config->seed + args->thread_id;

    if (args->config->mode == MODE_SEGMENTATION) {
        SegmentTable *seg_table = init_segment_table(args->config->num_segments, args->config->seg_limits);

        for (int i = 0; i < args->config->ops_per_thread; i++) {
            SegAddress addr = generate_seg_address(args->config, &thread_seed);

            double start = get_time_ns();
            uint64_t pa;
            int res = translate_segment_address(seg_table, addr.seg_id, addr.offset, &pa);
            double end = get_time_ns();

            args->seg_metrics.total_translation_time_ns += (end - start);

            if (res == 0) args->seg_metrics.translations_ok++;
            else args->seg_metrics.segfaults++;
        }

        free_segment_table(seg_table);
    } else {
        PageTable *pt = init_page_table(args->config->num_pages, args->thread_id);
        TLB *tlb = init_tlb(args->config->tlb_size);

        register_tlb(args->thread_id, tlb);

        // se guardan aca porque si se liberan dentro del thread otro puede hacer evict sobre memoria ya liberada
        args->page_table = pt;
        args->tlb = tlb;

        for (int i = 0; i < args->config->ops_per_thread; i++) {
            uint64_t va = generate_page_address(args->config, &thread_seed);
            uint64_t vpn = va / args->config->page_size;
            uint64_t offset = va % args->config->page_size;

            double start = get_time_ns();
            uint64_t pa;
            translate_page_address(pt, tlb, vpn, offset, &pa, &args->page_metrics, args->thread_id);
            double end = get_time_ns();

            args->page_metrics.total_translation_time_ns += (end - start);
        }
    }

    return NULL;
}

/*
 * print_stats: Imprime el reporte de estadísticas en consola según el formato requerido.
 * Entrada: ThreadArgs *args, double runtime_sec.
 * Salida:  ninguna (imprime en stdout).
 */
void print_stats(ThreadArgs *args, double runtime_sec) {
    unsigned long total_ops = global_config.num_threads * global_config.ops_per_thread;
    const char *mode_str = (global_config.mode == MODE_SEGMENTATION) ? "SEGMENTACIÓN" : "PAGINACIÓN";
    const char *wl_str = (global_config.workload == WORKLOAD_UNIFORM) ? "uniform" : "80-20";

    printf("========================================\n");
    printf("SIMULADOR DE MEMORIA VIRTUAL\n");
    printf("Modo: %s\n", mode_str);
    printf("========================================\n");

    printf("Configuración:\n");
    printf("  Threads: %d\n", global_config.num_threads);
    printf("  Ops por thread: %d\n", global_config.ops_per_thread);
    printf("  Workload: %s\n", wl_str);
    printf("  Seed: %d\n", global_config.seed);

    if (global_config.mode == MODE_SEGMENTATION) {
        printf("  Segmentos: %d\n", global_config.num_segments);
        printf("  Límites: ");
        for (int i = 0; i < global_config.num_segments; i++) {
            int lim = (global_config.seg_limits) ? global_config.seg_limits[i] : 4096;
            printf("%d%s", lim, (i < global_config.num_segments - 1) ? "," : "");
        }
        printf("\n");
    } else {
        printf("  Páginas: %d\n", global_config.num_pages);
        printf("  Frames: %d\n", global_config.num_frames);
        printf("  Tamaño de página: %d\n", global_config.page_size);
        printf("  TLB size: %d\n", global_config.tlb_size);
        printf("  TLB policy: fifo\n");
        printf("  Evict policy: fifo\n");
    }

    printf("\nMétricas Globales:\n");

    if (global_config.mode == MODE_SEGMENTATION) {
        unsigned long total_ok = 0, total_sf = 0;
        double total_time = 0;
        for (int i = 0; i < global_config.num_threads; i++) {
            total_ok += args[i].seg_metrics.translations_ok;
            total_sf += args[i].seg_metrics.segfaults;
            total_time += args[i].seg_metrics.total_translation_time_ns;
        }
        printf("  translations_ok: %lu\n", total_ok);
        printf("  segfaults: %lu\n", total_sf);
        printf("  avg_translation_time_ns: %.2f\n", total_time / total_ops);
        printf("  throughput_ops_sec: %.2f\n", (double)total_ops / runtime_sec);
    } else {
        unsigned long total_hits = 0, total_misses = 0, total_faults = 0, total_evictions = 0;
        double total_time = 0;
        for (int i = 0; i < global_config.num_threads; i++) {
            total_hits += args[i].page_metrics.tlb_hits;
            total_misses += args[i].page_metrics.tlb_misses;
            total_faults += args[i].page_metrics.page_faults;
            total_evictions += args[i].page_metrics.evictions;
            total_time += args[i].page_metrics.total_translation_time_ns;
        }
        double hit_rate = (total_hits + total_misses > 0)
                          ? (double)total_hits / (total_hits + total_misses) : 0;
        printf("  tlb_hits: %lu\n", total_hits);
        printf("  tlb_misses: %lu\n", total_misses);
        printf("  hit_rate: %.4f\n", hit_rate);
        printf("  page_faults: %lu\n", total_faults);
        printf("  evictions: %lu\n", total_evictions);
        printf("  avg_translation_time_ns: %.2f\n", total_time / total_ops);
        printf("  throughput_ops_sec: %.2f\n", (double)total_ops / runtime_sec);
    }

    printf("\nMétricas por Thread:\n");
    for (int i = 0; i < global_config.num_threads; i++) {
        if (global_config.mode == MODE_SEGMENTATION) {
            printf("  Thread %d: translations_ok=%lu, segfaults=%lu, avg_time_ns=%.2f\n",
                   i,
                   args[i].seg_metrics.translations_ok,
                   args[i].seg_metrics.segfaults,
                   args[i].seg_metrics.total_translation_time_ns / global_config.ops_per_thread);
        } else {
            printf("  Thread %d: tlb_hits=%lu, tlb_misses=%lu, page_faults=%lu, evictions=%lu, avg_time_ns=%.2f\n",
                   i,
                   args[i].page_metrics.tlb_hits,
                   args[i].page_metrics.tlb_misses,
                   args[i].page_metrics.page_faults,
                   args[i].page_metrics.evictions,
                   args[i].page_metrics.total_translation_time_ns / global_config.ops_per_thread);
        }
    }

    printf("\nTiempo total: %.4f segundos\n", runtime_sec);
    printf("Throughput: %.2f ops/seg\n", (double)total_ops / runtime_sec);
    printf("========================================\n");
}

/*
 * print_json_summary: Genera el archivo out/summary.json con configuración y métricas.
 * Entrada: ThreadArgs *args, double runtime_sec.
 * Salida:  ninguna (escribe archivo out/summary.json).
 */
void print_json_summary(ThreadArgs *args, double runtime_sec) {
    mkdir("out", 0755);
    FILE *fp = fopen("out/summary.json", "w");
    if (!fp) return;

    unsigned long total_ops = global_config.num_threads * global_config.ops_per_thread;
    const char *wl_str = (global_config.workload == WORKLOAD_UNIFORM) ? "uniform" : "80-20";

    fprintf(fp, "{\n");
    fprintf(fp, "  \"mode\": \"%s\",\n", global_config.mode == MODE_SEGMENTATION ? "seg" : "page");
    fprintf(fp, "  \"config\": {\n");
    fprintf(fp, "    \"threads\": %d,\n", global_config.num_threads);
    fprintf(fp, "    \"ops_per_thread\": %d,\n", global_config.ops_per_thread);
    fprintf(fp, "    \"workload\": \"%s\",\n", wl_str);
    fprintf(fp, "    \"seed\": %d,\n", global_config.seed);
    fprintf(fp, "    \"unsafe\": %s", global_config.unsafe ? "true" : "false");

    if (global_config.mode == MODE_SEGMENTATION) {
        fprintf(fp, ",\n    \"segments\": %d,\n", global_config.num_segments);
        fprintf(fp, "    \"seg_limits\": [");
        for (int i = 0; i < global_config.num_segments; i++) {
            int lim = (global_config.seg_limits) ? global_config.seg_limits[i] : 4096;
            fprintf(fp, "%d%s", lim, (i < global_config.num_segments - 1) ? ", " : "");
        }
        fprintf(fp, "]\n");
    } else {
        fprintf(fp, ",\n    \"pages\": %d,\n", global_config.num_pages);
        fprintf(fp, "    \"frames\": %d,\n", global_config.num_frames);
        fprintf(fp, "    \"page_size\": %d,\n", global_config.page_size);
        fprintf(fp, "    \"tlb_size\": %d,\n", global_config.tlb_size);
        fprintf(fp, "    \"tlb_policy\": \"fifo\",\n");
        fprintf(fp, "    \"evict_policy\": \"fifo\"\n");
    }
    fprintf(fp, "  },\n");

    fprintf(fp, "  \"metrics\": {\n");

    if (global_config.mode == MODE_SEGMENTATION) {
        unsigned long total_ok = 0, total_sf = 0;
        double total_time = 0;
        for (int i = 0; i < global_config.num_threads; i++) {
            total_ok += args[i].seg_metrics.translations_ok;
            total_sf += args[i].seg_metrics.segfaults;
            total_time += args[i].seg_metrics.total_translation_time_ns;
        }
        fprintf(fp, "    \"translations_ok\": %lu,\n", total_ok);
        fprintf(fp, "    \"segfaults\": %lu,\n", total_sf);
        fprintf(fp, "    \"avg_translation_time_ns\": %.2f,\n", total_time / total_ops);
        fprintf(fp, "    \"throughput_ops_sec\": %.2f\n", (double)total_ops / runtime_sec);
    } else {
        unsigned long total_hits = 0, total_misses = 0, total_faults = 0, total_evictions = 0;
        double total_time = 0;
        for (int i = 0; i < global_config.num_threads; i++) {
            total_hits += args[i].page_metrics.tlb_hits;
            total_misses += args[i].page_metrics.tlb_misses;
            total_faults += args[i].page_metrics.page_faults;
            total_evictions += args[i].page_metrics.evictions;
            total_time += args[i].page_metrics.total_translation_time_ns;
        }
        double hit_rate = (total_hits + total_misses > 0)
                          ? (double)total_hits / (total_hits + total_misses) : 0;
        fprintf(fp, "    \"tlb_hits\": %lu,\n", total_hits);
        fprintf(fp, "    \"tlb_misses\": %lu,\n", total_misses);
        fprintf(fp, "    \"hit_rate\": %.4f,\n", hit_rate);
        fprintf(fp, "    \"page_faults\": %lu,\n", total_faults);
        fprintf(fp, "    \"evictions\": %lu,\n", total_evictions);
        fprintf(fp, "    \"avg_translation_time_ns\": %.2f,\n", total_time / total_ops);
        fprintf(fp, "    \"throughput_ops_sec\": %.2f\n", (double)total_ops / runtime_sec);
    }

    fprintf(fp, "  },\n");
    fprintf(fp, "  \"runtime_sec\": %.4f\n", runtime_sec);
    fprintf(fp, "}\n");

    fclose(fp);
}

/*
 * main: Punto de entrada del simulador. Parsea argumentos, crea threads,
 *       espera su finalización e imprime resultados.
 * Entrada: int argc, char *argv[].
 * Salida:  0 si éxito.
 */
int main(int argc, char *argv[]) {
    parse_arguments(argc, argv);

    if (global_config.mode == MODE_PAGINATION) {
        init_frame_allocator(global_config.num_frames, global_config.unsafe);
        init_paging_system(&global_config);
    }

    double start_time = get_time_ns();

    pthread_t *threads = malloc(sizeof(pthread_t) * global_config.num_threads);
    ThreadArgs *args = malloc(sizeof(ThreadArgs) * global_config.num_threads);

    for (int i = 0; i < global_config.num_threads; i++) {
        args[i].thread_id = i;
        args[i].config = &global_config;
        args[i].page_table = NULL;
        args[i].tlb = NULL;
        memset(&args[i].seg_metrics, 0, sizeof(SegMetrics));
        memset(&args[i].page_metrics, 0, sizeof(PageMetrics));

        pthread_create(&threads[i], NULL, thread_function, &args[i]);
    }

    for (int i = 0; i < global_config.num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    double end_time = get_time_ns();
    double runtime_sec = (end_time - start_time) / 1e9;

    if (global_config.show_stats) {
        print_stats(args, runtime_sec);
    }

    print_json_summary(args, runtime_sec);

    // se libera aca y no dentro de cada thread para que la eviccion no toque memoria ya liberada
    if (global_config.mode == MODE_PAGINATION) {
        for (int i = 0; i < global_config.num_threads; i++) {
            if (args[i].page_table) free_page_table(args[i].page_table);
            if (args[i].tlb) free_tlb(args[i].tlb);
        }
        free_frame_allocator();
        free_paging_system();
    }

    free(threads);
    free(args);
    if (global_config.seg_limits) free(global_config.seg_limits);

    return 0;
}
