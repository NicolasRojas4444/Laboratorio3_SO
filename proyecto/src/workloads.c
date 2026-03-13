#include <stdlib.h>
#include <time.h>
#include "workloads.h"

/*
 * rand_range: Genera un entero aleatorio en el rango [min, max).
 * Entrada: int min, int max, unsigned int *seed (semilla para rand_r).
 * Salida:  int en [min, max). Si min >= max, retorna min.
 */
static int rand_range(int min, int max, unsigned int *seed) {
    if (min >= max) return min;
    return min + (rand_r(seed) % (max - min));
}

/*
 * rand_80_20: Genera un índice con distribución 80-20 (localidad).
 * Entrada: int range (rango total), unsigned int *seed.
 * Salida:  int en [0, range). 80% de las veces cae en el primer 20% del rango.
 */
static int rand_80_20(int range, unsigned int *seed) {
    if (range <= 0) return 0;

    int hot_range = range * 0.2;
    if (hot_range == 0) hot_range = 1; // minimo 1 para que siempre haya zona caliente

    if (rand_r(seed) % 100 < 80) {
        return rand_range(0, hot_range, seed);
    } else {
        return rand_range(hot_range, range, seed);
    }
}

/*
 * generate_seg_address: Genera dirección virtual para segmentación.
 * El offset se genera en [0, max_limit) donde max_limit es el mayor
 * límite de todos los segmentos, para que accesos a segmentos con
 * límites pequeños puedan producir segfaults.
 * Entrada: Config *config, unsigned int *seed.
 * Salida:  SegAddress con seg_id y offset.
 */
SegAddress generate_seg_address(Config *config, unsigned int *seed) {
    SegAddress addr;

    if (config->workload == WORKLOAD_UNIFORM) {
        addr.seg_id = rand_range(0, config->num_segments, seed);
    } else {
        addr.seg_id = rand_80_20(config->num_segments, seed);
    }

    // se busca el limite mas grande para usar como techo del offset
    int max_limit = 4096;
    for (int i = 0; i < config->num_segments; i++) {
        int lim = (config->seg_limits && i < config->num_segments)
                  ? config->seg_limits[i] : 4096;
        if (lim > max_limit) max_limit = lim;
    }

    // al generar en [0, max_limit), los segmentos chicos reciben offsets que exceden su limite
    addr.offset = rand_range(0, max_limit, seed);

    return addr;
}

/*
 * generate_page_address: Genera dirección virtual para paginación.
 * Entrada: Config *config, unsigned int *seed.
 * Salida:  uint64_t con VA = VPN * page_size + offset.
 */
uint64_t generate_page_address(Config *config, unsigned int *seed) {
    int vpn;

    if (config->workload == WORKLOAD_UNIFORM) {
        vpn = rand_range(0, config->num_pages, seed);
    } else {
        vpn = rand_80_20(config->num_pages, seed);
    }

    int offset = rand_range(0, config->page_size, seed);

    return ((uint64_t)vpn * config->page_size) + offset;
}
