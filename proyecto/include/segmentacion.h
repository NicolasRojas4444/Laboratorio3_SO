#ifndef SEGMENTACION_H
#define SEGMENTACION_H

#include <stdint.h>
#include "simulator.h"

/* Entrada de la tabla de segmentos: base física y límite */
typedef struct {
    uint64_t base;
    uint64_t limit;
} SegmentEntry;

/* Tabla de segmentos de un thread */
typedef struct {
    SegmentEntry *entries;
    int num_segments;
} SegmentTable;

/*
 * init_segment_table: Crea e inicializa la tabla de segmentos.
 * Entrada: int num_segments (cantidad de segmentos),
 *          int *limits (arreglo de límites por segmento, puede ser NULL).
 * Salida:  SegmentTable* con las entradas inicializadas.
 */
SegmentTable* init_segment_table(int num_segments, int *limits);

/*
 * free_segment_table: Libera la memoria de la tabla de segmentos.
 * Entrada: SegmentTable *table.
 * Salida:  ninguna.
 */
void free_segment_table(SegmentTable *table);

/*
 * translate_segment_address: Traduce dirección virtual a física en segmentación.
 * Entrada: SegmentTable *table, int seg_id, uint64_t offset, uint64_t *pa.
 * Salida:  0 si la traducción fue exitosa (PA escrita en *pa),
 *          -1 si hubo violación de límite (segfault).
 */
int translate_segment_address(SegmentTable *table, int seg_id, uint64_t offset, uint64_t *pa);

#endif /* SEGMENTACION_H */