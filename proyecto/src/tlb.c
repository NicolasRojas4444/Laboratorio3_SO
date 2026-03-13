#include <stdlib.h>
#include <stdio.h>
#include "tlb.h"

/*
 * init_tlb: Crea e inicializa una TLB vacía.
 * Entrada: int size (capacidad máxima, 0 para deshabilitar).
 * Salida:  TLB* inicializada con todas las entradas inválidas.
 */
TLB* init_tlb(int size) {
    TLB *tlb = malloc(sizeof(TLB));
    if (!tlb) return NULL;

    if (size > 0) {
        tlb->entries = calloc(size, sizeof(TLBEntry));
        if (!tlb->entries) {
            free(tlb);
            return NULL;
        }
    } else {
        tlb->entries = NULL;
    }

    tlb->size = size;
    tlb->next_index = 0;
    tlb->count = 0;
    return tlb;
}

/*
 * free_tlb: Libera la memoria de la TLB.
 * Entrada: TLB *tlb.
 * Salida:  ninguna.
 */
void free_tlb(TLB *tlb) {
    if (tlb) {
        free(tlb->entries);
        free(tlb);
    }
}

/*
 * tlb_lookup: Busca una traducción VPN -> frame en la TLB.
 * Entrada: TLB *tlb, uint64_t vpn.
 * Salida:  frame_number si hay hit, -1 si hay miss.
 */
int64_t tlb_lookup(TLB *tlb, uint64_t vpn) {
    if (!tlb || tlb->size == 0) return -1;

    for (int i = 0; i < tlb->size; i++) {
        if (tlb->entries[i].valid && tlb->entries[i].vpn == vpn) {
            return tlb->entries[i].frame_number;
        }
    }
    return -1;
}

/*
 * tlb_insert: Inserta una traducción en la TLB con política FIFO.
 *             Si el VPN ya existe, actualiza el frame directamente.
 *             Si no, reemplaza la entrada más antigua.
 * Entrada: TLB *tlb, uint64_t vpn, uint64_t frame_number.
 * Salida:  ninguna.
 */
void tlb_insert(TLB *tlb, uint64_t vpn, uint64_t frame_number) {
    if (!tlb || tlb->size == 0) return;

    // si el VPN ya estaba, solo se actualiza el frame y se evita un duplicado
    for (int i = 0; i < tlb->size; i++) {
        if (tlb->entries[i].valid && tlb->entries[i].vpn == vpn) {
            tlb->entries[i].frame_number = frame_number;
            return;
        }
    }

    // next_index funciona como puntero circular, siempre apunta a la entrada mas vieja
    int idx = tlb->next_index;
    tlb->entries[idx].vpn = vpn;
    tlb->entries[idx].frame_number = frame_number;
    tlb->entries[idx].valid = 1;

    tlb->next_index = (tlb->next_index + 1) % tlb->size;

    if (tlb->count < tlb->size) {
        tlb->count++;
    }
}

/*
 * tlb_invalidate: Invalida todas las entradas asociadas a un VPN.
 * Entrada: TLB *tlb, uint64_t vpn.
 * Salida:  ninguna.
 */
void tlb_invalidate(TLB *tlb, uint64_t vpn) {
    if (!tlb || tlb->size == 0) return;

    for (int i = 0; i < tlb->size; i++) {
        if (tlb->entries[i].valid && tlb->entries[i].vpn == vpn) {
            tlb->entries[i].valid = 0;
        }
    }
}
