# Simulador de Memoria Virtual Concurrente

Este proyecto implementa un simulador de sistema de memoria virtual que soporta Segmentación y Paginación, utilizando pthreads para simular procesos concurrentes.

## Requisitos
- Compilador compatible con C11 (gcc recomendado)
- Biblioteca pthreads
- Linux/Unix environment

## Estructura del Proyecto
- `src/`: Código fuente (.c)
- `include/`: Archivos de cabecera (.h)
- `out/`: Salida de experimentos y logs

## Instrucciones

### Compilación
Para compilar el proyecto:
```bash
make
```

### Ejecutar Ejemplo por Defecto
```bash
make run
```
Esto ejecuta una simulación básica de segmentación con 1 thread.

### Reproducir Experimentos
Para ejecutar los 3 experimentos obligatorios del laboratorio:
```bash
make reproduce
```
Los resultados se guardarán en la carpeta `out/`:
- `exp1.txt` / `summary_exp1.json`: Segmentación con límites variables.
- `exp2a_sin_tlb.txt` / `summary_exp2a_sin_tlb.json`: Paginación sin TLB.
- `exp2b_con_tlb.txt` / `summary_exp2b_con_tlb.json`: Paginación con TLB 32.
- `exp3a_1thread.txt` / `summary_exp3a_1thread.json`: Thrashing con 1 thread.
- `exp3b_8threads.txt` / `summary_exp3b_8threads.json`: Thrashing con 8 threads.

### Limpieza
```bash
make clean
```

## Modos de Uso

### Segmentación
```bash
./simulator --mode seg --threads <N> --segments <S> --seg-limits <L1,L2...> ...
```

### Paginación
```bash
./simulator --mode page --threads <N> --pages <P> --frames <F> --tlb-size <T> ...
```

## Detalles de Implementación
- **Segmentación**: Valida offsets contra límites de segmento. Genera segfaults si se excede.
- **Paginación**:
  - **TLB**: Cache de traducciones por thread (FIFO).
  - **Page Table**: Mapeo VPN -> Frame.
  - **Page Fault**: Simula 2ms de latencia (nanosleep).
  - **Eviction**: Algoritmo FIFO Global.
  - **Frame Allocator**: Gestión de memoria física compartida.

## Autor
Nicolás Rojas Pinilla y Marco Ortiz Santibañez
Laboratorio 3 - Sistemas Operativos 2/2025