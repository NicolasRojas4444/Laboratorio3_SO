#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <stdio.h>
#include <stdbool.h>
#include <pthread.h>
#include "paginacion.h"
#include "frame_allocator.h"
#include "tlb.h"

/* Nodo de la cola FIFO global de eviction */
typedef struct EvictionNode {
    int thread_id;
    int vpn;
    int frame_number;
    struct EvictionNode *next;
} EvictionNode;

/* Estado global del sistema de paginación */
static EvictionNode *queue_head = NULL;
static EvictionNode *queue_tail = NULL;
static pthread_mutex_t paging_mutex;

// estos arreglos globales permiten que la eviccion invalide tablas/TLBs de cualquier thread
static PageTable **all_page_tables = NULL;
static TLB **all_tlbs = NULL;
static int num_threads_global;
static bool is_unsafe;
static int page_size;

/*
 * init_paging_system: Inicializa estructuras globales de paginación.
 * Entrada: Config *config.
 * Salida:  ninguna.
 */
void init_paging_system(Config *config) {
    num_threads_global = config->num_threads;
    is_unsafe = config->unsafe;
    page_size = config->page_size;

    all_page_tables = calloc(num_threads_global, sizeof(PageTable*));
    all_tlbs = calloc(num_threads_global, sizeof(TLB*));

    if (!is_unsafe) {
        pthread_mutex_init(&paging_mutex, NULL);
    }
}

/*
 * free_paging_system: Libera estructuras globales de paginación.
 * Entrada: ninguna.
 * Salida:  ninguna.
 */
void free_paging_system(void) {
    // se vacian los nodos que hayan quedado pendientes en la cola
    while (queue_head) {
        EvictionNode *tmp = queue_head;
        queue_head = queue_head->next;
        free(tmp);
    }
    queue_tail = NULL;

    free(all_page_tables);
    free(all_tlbs);
    all_page_tables = NULL;
    all_tlbs = NULL;

    if (!is_unsafe) {
        pthread_mutex_destroy(&paging_mutex);
    }
}

/*
 * init_page_table: Crea tabla de páginas con todas las entradas inválidas.
 * Entrada: int num_pages, int thread_id.
 * Salida:  PageTable* inicializada.
 */
PageTable* init_page_table(int num_pages, int thread_id) {
    PageTable *pt = malloc(sizeof(PageTable));
    if (!pt) return NULL;

    pt->entries = calloc(num_pages, sizeof(PageTableEntry));
    pt->num_pages = num_pages;
    pt->thread_id = thread_id;

    for (int i = 0; i < num_pages; i++) {
        pt->entries[i].valid = 0;
        pt->entries[i].frame_number = INVALID_FRAME;
    }

    if (all_page_tables) {
        all_page_tables[thread_id] = pt;
    }

    return pt;
}

/*
 * register_tlb: Registra la TLB de un thread para invalidación global.
 * Entrada: int thread_id, TLB *tlb.
 * Salida:  ninguna.
 */
void register_tlb(int thread_id, TLB *tlb) {
    if (all_tlbs) {
        all_tlbs[thread_id] = tlb;
    }
}

/*
 * free_page_table: Libera la memoria de una tabla de páginas.
 * Entrada: PageTable *pt.
 * Salida:  ninguna.
 */
void free_page_table(PageTable *pt) {
    if (pt) {
        free(pt->entries);
        free(pt);
    }
}

/*
 * enqueue_page: Agrega una página al final de la cola FIFO de eviction.
 * Entrada: int thread_id, int vpn, int frame.
 * Salida:  ninguna.
 */
static void enqueue_page(int thread_id, int vpn, int frame) {
    EvictionNode *node = malloc(sizeof(EvictionNode));
    node->thread_id = thread_id;
    node->vpn = vpn;
    node->frame_number = frame;
    node->next = NULL;

    if (!queue_tail) {
        queue_head = queue_tail = node;
    } else {
        queue_tail->next = node;
        queue_tail = node;
    }
}

/*
 * perform_evict_page_fifo: Desaloja la página más antigua de la cola FIFO.
 * Invalida la entrada en la tabla de páginas y TLB de la víctima.
 * El frame se reutiliza directamente sin pasar por el allocator.
 * Entrada: ninguna.
 * Salida:  número del frame liberado, o -1 si la cola está vacía.
 */
static int perform_evict_page_fifo(void) {
    if (!queue_head) return -1;

    EvictionNode *victim = queue_head;
    queue_head = queue_head->next;
    if (!queue_head) queue_tail = NULL;

    int victim_frame = victim->frame_number;
    int victim_tid = victim->thread_id;
    int victim_vpn = victim->vpn;

    // si el thread_id quedo corrupto se descarta el nodo
    if (victim_tid < 0 || victim_tid >= num_threads_global) {
        free(victim);
        return -1;
    }

    // se marca la pagina como invalida en la tabla del thread que la tenia
    if (all_page_tables && all_page_tables[victim_tid]) {
        if (victim_vpn < all_page_tables[victim_tid]->num_pages) {
            all_page_tables[victim_tid]->entries[victim_vpn].valid = 0;
            all_page_tables[victim_tid]->entries[victim_vpn].frame_number = INVALID_FRAME;
        }
    }

    // tambien se limpia de la TLB para que no quede un mapeo fantasma
    if (all_tlbs && all_tlbs[victim_tid]) {
        tlb_invalidate(all_tlbs[victim_tid], victim_vpn);
    }

    free(victim);
    return victim_frame;
}

/*
 * translate_page_address: Traduce dirección virtual a física en paginación.
 * Flujo: TLB lookup -> tabla de páginas -> page fault (si es necesario).
 * Entrada: PageTable *pt, TLB *tlb, uint64_t vpn, uint64_t offset,
 *          uint64_t *pa, PageMetrics *metrics, int thread_id.
 * Salida:  0 si éxito (PA escrita en *pa), -1 si fallo crítico.
 */
int translate_page_address(PageTable *pt, TLB *tlb, uint64_t vpn, uint64_t offset,
                           uint64_t *pa, PageMetrics *metrics, int thread_id) {
    int64_t cached_frame = tlb_lookup(tlb, vpn);
    if (cached_frame != -1) {
        metrics->tlb_hits++;
        *pa = (cached_frame * (uint64_t)page_size) + offset;
        return 0;
    }

    metrics->tlb_misses++;

    if (!is_unsafe) pthread_mutex_lock(&paging_mutex);

    int64_t frame = -1;
    if (pt->entries[vpn].valid) {
        // la pagina ya esta en memoria, solo faltaba en la TLB
        frame = pt->entries[vpn].frame_number;
        tlb_insert(tlb, vpn, frame);
    } else {
        metrics->page_faults++;

        frame = allocate_frame();

        if (frame == -1) {
            // no quedan frames libres, se desaloja la mas antigua
            metrics->evictions++;
            frame = perform_evict_page_fifo();
        }

        // se suelta el lock durante el nanosleep para no bloquear a otros threads
        if (!is_unsafe) pthread_mutex_unlock(&paging_mutex);

        struct timespec sleep_time;
        sleep_time.tv_sec = 0;
        sleep_time.tv_nsec = 2000000; // 2ms de latencia simulada de disco
        nanosleep(&sleep_time, NULL);

        if (!is_unsafe) pthread_mutex_lock(&paging_mutex);

        if (frame != -1) {
            pt->entries[vpn].frame_number = frame;
            pt->entries[vpn].valid = 1;

            // se registra en la cola FIFO para futura eviccion
            enqueue_page(thread_id, vpn, frame);
            tlb_insert(tlb, vpn, frame);
        }
    }

    if (!is_unsafe) pthread_mutex_unlock(&paging_mutex);

    if (frame != -1) {
        *pa = (frame * (uint64_t)page_size) + offset;
        return 0;
    }
    return -1;
}
