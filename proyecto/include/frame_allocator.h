#ifndef FRAME_ALLOCATOR_H
#define FRAME_ALLOCATOR_H

#include <stdbool.h>
#include "simulator.h"

/*
 * init_frame_allocator: Inicializa el administrador de frames físicos.
 * Entrada: int num_frames (cantidad total de frames),
 *          bool unsafe (true para deshabilitar locks).
 * Salida:  ninguna (inicializa estado interno).
 */
void init_frame_allocator(int num_frames, bool unsafe);

/*
 * free_frame_allocator: Libera los recursos del administrador de frames.
 * Entrada: ninguna.
 * Salida:  ninguna.
 */
void free_frame_allocator(void);

/*
 * allocate_frame: Solicita un frame libre.
 * Entrada: ninguna.
 * Salida:  número de frame asignado, o -1 si no hay frames libres.
 */
int allocate_frame(void);

/*
 * release_frame: Libera un frame previamente asignado.
 * Entrada: int frame_number.
 * Salida:  ninguna.
 */
void release_frame(int frame_number);

/*
 * get_free_frames_count: Retorna la cantidad de frames libres.
 * Entrada: ninguna.
 * Salida:  int con la cantidad de frames disponibles.
 */
int get_free_frames_count(void);

#endif /* FRAME_ALLOCATOR_H */