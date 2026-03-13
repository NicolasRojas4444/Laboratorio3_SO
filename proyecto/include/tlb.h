#ifndef TLB_H
#define TLB_H

#include <stdint.h>

/* Entrada de la TLB: mapeo VPN -> frame */
typedef struct {
    uint64_t vpn;
    uint64_t frame_number;
    int valid;
} TLBEntry;

/* Translation Lookaside Buffer con reemplazo FIFO */
typedef struct {
    TLBEntry *entries;
    int size;        /* Capacidad máxima */
    int next_index;  /* Próxima posición de inserción (FIFO circular) */
    int count;       /* Entradas válidas actuales */
} TLB;

/*
 * init_tlb: Crea e inicializa una TLB vacía.
 * Entrada: int size (capacidad máxima, 0 para deshabilitar).
 * Salida:  TLB* inicializada.
 */
TLB* init_tlb(int size);

/*
 * free_tlb: Libera la memoria de la TLB.
 * Entrada: TLB *tlb.
 * Salida:  ninguna.
 */
void free_tlb(TLB *tlb);

/*
 * tlb_lookup: Busca una traducción en la TLB.
 * Entrada: TLB *tlb, uint64_t vpn.
 * Salida:  frame_number si hay hit, -1 si hay miss.
 */
int64_t tlb_lookup(TLB *tlb, uint64_t vpn);

/*
 * tlb_insert: Inserta una traducción en la TLB con política FIFO.
 *             Si el VPN ya existe, actualiza el frame. Si no, reemplaza FIFO.
 * Entrada: TLB *tlb, uint64_t vpn, uint64_t frame_number.
 * Salida:  ninguna.
 */
void tlb_insert(TLB *tlb, uint64_t vpn, uint64_t frame_number);

/*
 * tlb_invalidate: Invalida la entrada asociada a un VPN en la TLB.
 * Entrada: TLB *tlb, uint64_t vpn.
 * Salida:  ninguna.
 */
void tlb_invalidate(TLB *tlb, uint64_t vpn);

#endif /* TLB_H */