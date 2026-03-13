#ifndef PAGINACION_H
#define PAGINACION_H

#include <stdint.h>
#include "simulator.h"
#include "tlb.h"

#define INVALID_FRAME -1

/* Entrada de la tabla de páginas */
typedef struct {
    int64_t frame_number;  /* Número de frame físico (INVALID_FRAME si no está en memoria) */
    int valid;             /* 1 si la página está cargada, 0 si no */
    int referenced;        /* Bit de referencia (uso futuro) */
    int dirty;             /* Bit de modificación (uso futuro) */
} PageTableEntry;

/* Tabla de páginas de un thread */
typedef struct {
    PageTableEntry *entries;
    int num_pages;
    int thread_id;         /* Identificador del thread dueño */
} PageTable;

/*
 * init_paging_system: Inicializa estructuras globales del sistema de paginación.
 * Entrada: Config *config (configuración global).
 * Salida:  ninguna (inicializa estado interno global).
 */
void init_paging_system(Config *config);

/*
 * free_paging_system: Libera las estructuras globales del sistema de paginación.
 * Entrada: ninguna.
 * Salida:  ninguna.
 */
void free_paging_system(void);

/*
 * init_page_table: Crea e inicializa la tabla de páginas para un thread.
 * Entrada: int num_pages (cantidad de páginas virtuales),
 *          int thread_id (identificador del thread).
 * Salida:  PageTable* con todas las entradas inválidas.
 */
PageTable* init_page_table(int num_pages, int thread_id);

/*
 * free_page_table: Libera la memoria de una tabla de páginas.
 * Entrada: PageTable *table.
 * Salida:  ninguna.
 */
void free_page_table(PageTable *table);

/*
 * register_tlb: Registra la TLB de un thread en el arreglo global.
 * Entrada: int thread_id, TLB *tlb.
 * Salida:  ninguna.
 */
void register_tlb(int thread_id, TLB *tlb);

/*
 * translate_page_address: Traduce dirección virtual a física en paginación.
 * Entrada: PageTable *pt, TLB *tlb, uint64_t vpn, uint64_t offset,
 *          uint64_t *pa (salida), PageMetrics *metrics, int thread_id.
 * Salida:  0 si éxito (PA escrita en *pa), -1 si fallo crítico.
 */
int translate_page_address(PageTable *pt, TLB *tlb, uint64_t vpn, uint64_t offset, uint64_t *pa, PageMetrics *metrics, int thread_id);

#endif /* PAGINACION_H */