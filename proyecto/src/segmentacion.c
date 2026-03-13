#include <stdio.h>
#include <stdlib.h>
#include "segmentacion.h"

/*
 * init_segment_table: Crea e inicializa la tabla de segmentos.
 * Asigna bases físicas consecutivas separadas por 0x10000 para evitar solapamiento.
 * Entrada: int num_segments, int *limits (arreglo de límites, puede ser NULL).
 * Salida:  SegmentTable* con las entradas inicializadas.
 */
SegmentTable* init_segment_table(int num_segments, int *limits) {
    SegmentTable *table = malloc(sizeof(SegmentTable));
    if (!table) return NULL;

    table->num_segments = num_segments;
    table->entries = malloc(sizeof(SegmentEntry) * num_segments);
    if (!table->entries) {
        free(table);
        return NULL;
    }

    // se arranca en 0x1000 y se separa cada segmento por 0x10000 para que no se pisen
    uint64_t current_base = 0x1000;

    for (int i = 0; i < num_segments; i++) {
        table->entries[i].base = current_base;

        if (limits && limits[i] > 0) {
            table->entries[i].limit = limits[i];
        } else {
            table->entries[i].limit = 4096;
        }

        current_base += 0x10000;
    }

    return table;
}

/*
 * free_segment_table: Libera la memoria de la tabla de segmentos.
 * Entrada: SegmentTable *table.
 * Salida:  ninguna.
 */
void free_segment_table(SegmentTable *table) {
    if (table) {
        free(table->entries);
        free(table);
    }
}

/*
 * translate_segment_address: Traduce dirección virtual (seg_id, offset) a física.
 * Verifica que offset < limit[seg_id]. Si se excede, retorna segfault.
 * Entrada: SegmentTable *table, int seg_id, uint64_t offset, uint64_t *pa.
 * Salida:  0 si éxito (PA = base + offset escrita en *pa), -1 si segfault.
 */
int translate_segment_address(SegmentTable *table, int seg_id, uint64_t offset, uint64_t *pa) {
    if (!table || seg_id < 0 || seg_id >= table->num_segments) {
        return -1;
    }

    SegmentEntry *entry = &table->entries[seg_id];

    if (offset >= entry->limit) {
        return -1;
    }

    *pa = entry->base + offset;
    return 0;
}
