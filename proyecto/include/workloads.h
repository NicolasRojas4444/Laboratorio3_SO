#ifndef WORKLOADS_H
#define WORKLOADS_H

#include <stdint.h>
#include "simulator.h"

/* Dirección virtual de segmentación (seg_id, offset) */
typedef struct {
    int seg_id;
    uint64_t offset;
} SegAddress;

/*
 * generate_seg_address: Genera una dirección virtual para modo segmentación.
 * Entrada: Config *config (configuración global),
 *          unsigned int *seed (semilla para rand_r del thread).
 * Salida:  SegAddress con seg_id y offset. El offset puede exceder el límite
 *          del segmento para producir segfaults controlados.
 */
SegAddress generate_seg_address(Config *config, unsigned int *seed);

/*
 * generate_page_address: Genera una dirección virtual para modo paginación.
 * Entrada: Config *config (configuración global),
 *          unsigned int *seed (semilla para rand_r del thread).
 * Salida:  uint64_t con la dirección virtual VA = VPN * page_size + offset.
 */
uint64_t generate_page_address(Config *config, unsigned int *seed);

#endif /* WORKLOADS_H */