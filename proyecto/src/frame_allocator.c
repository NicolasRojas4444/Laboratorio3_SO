#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "frame_allocator.h"

static int *frames;           /* Arreglo de estado: 0 = libre, 1 = ocupado */
static int total_frames;
static int free_count;
static bool is_unsafe;
static pthread_mutex_t alloc_mutex;

/*
 * init_frame_allocator: Inicializa el administrador de frames.
 * Entrada: int num_frames, bool unsafe.
 * Salida:  ninguna.
 */
void init_frame_allocator(int num_frames, bool unsafe) {
    total_frames = num_frames;
    free_count = num_frames;
    is_unsafe = unsafe;

    frames = calloc(num_frames, sizeof(int));

    if (!unsafe) {
        pthread_mutex_init(&alloc_mutex, NULL);
    }
}

/*
 * free_frame_allocator: Libera los recursos del administrador.
 * Entrada: ninguna.
 * Salida:  ninguna.
 */
void free_frame_allocator(void) {
    if (frames) free(frames);
    if (!is_unsafe) {
        pthread_mutex_destroy(&alloc_mutex);
    }
}

/*
 * allocate_frame: Busca y asigna el primer frame libre.
 * Entrada: ninguna.
 * Salida:  número del frame asignado, o -1 si no hay libres.
 */
int allocate_frame(void) {
    if (!is_unsafe) pthread_mutex_lock(&alloc_mutex);

    int frame = -1;
    if (free_count > 0) {
        // recorre linealmente hasta encontrar el primer slot libre
        for (int i = 0; i < total_frames; i++) {
            if (frames[i] == 0) {
                frames[i] = 1;
                frame = i;
                free_count--;
                break;
            }
        }
    }

    if (!is_unsafe) pthread_mutex_unlock(&alloc_mutex);
    return frame;
}

/*
 * release_frame: Marca un frame como libre.
 * Entrada: int frame_number.
 * Salida:  ninguna.
 */
void release_frame(int frame_number) {
    if (frame_number < 0 || frame_number >= total_frames) return;

    if (!is_unsafe) pthread_mutex_lock(&alloc_mutex);

    if (frames[frame_number] != 0) {
        frames[frame_number] = 0;
        free_count++;
    }

    if (!is_unsafe) pthread_mutex_unlock(&alloc_mutex);
}

/*
 * get_free_frames_count: Retorna la cantidad de frames libres.
 * Entrada: ninguna.
 * Salida:  int.
 */
int get_free_frames_count(void) {
    return free_count;
}
