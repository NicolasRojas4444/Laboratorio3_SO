#!/bin/bash

# Script de pruebas para el simulador de memoria virtual

RED='\033[0;31m'
GREEN='\033[0;32m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BIN="$PROJECT_DIR/simulator"
cd "$PROJECT_DIR"

echo "=== Pruebas del simulador ==="

# assert_fails: Verifica que un comando falle (exit code != 0).
# Entrada: $1 = descripcion, $2..N = comando y argumentos.
# Salida: imprime PASS/FAIL.
assert_fails() {
    local msg=$1
    shift
    local output
    output=$("$@" 2>&1)
    if [ $? -ne 0 ]; then
        echo -e "${GREEN}[PASS]${NC} $msg"
    else
        echo -e "${RED}[FAIL]${NC} $msg (deberia haber fallado)"
        echo "Output: $output"
    fi
}

# assert_succeeds: Verifica que un comando termine exitosamente (exit code == 0).
# Entrada: $1 = descripcion, $2..N = comando y argumentos.
# Salida: imprime PASS/FAIL.
assert_succeeds() {
    local msg=$1
    shift
    local output
    output=$("$@" 2>&1)
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}[PASS]${NC} $msg"
    else
        echo -e "${RED}[FAIL]${NC} $msg (error inesperado)"
        echo "Output: $output"
    fi
}

echo "Pruebas de argumentos invalidos"

assert_fails "Threads negativo" "$BIN" --mode seg --threads -1
assert_fails "Ops negativas" "$BIN" --mode seg --ops-per-thread -100
assert_fails "Page size negativo" "$BIN" --mode page --page-size -4096
assert_fails "TLB size negativo" "$BIN" --mode page --tlb-size -5
assert_fails "Frames negativo" "$BIN" --mode page --frames -10
assert_fails "Limite de segmento negativo" "$BIN" --mode seg --segments 2 --seg-limits 4096,-100
assert_fails "Modo desconocido" "$BIN" --mode invalid_mode
assert_fails "Sin modo especificado" "$BIN" --threads 1

echo ""
echo "Pruebas de ejecucion correcta"

assert_succeeds "Segmentacion basica" "$BIN" --mode seg --threads 1 --ops-per-thread 100 --stats
assert_succeeds "Paginacion basica" "$BIN" --mode page --threads 1 --ops-per-thread 100 --frames 10 --stats
assert_succeeds "Paginacion multihilo (4 threads)" "$BIN" --mode page --threads 4 --ops-per-thread 50 --frames 20 --stats

echo ""
echo "Verificacion de salida"

output=$("$BIN" --mode seg --stats 2>&1)
if echo "$output" | grep -q "========================================"; then
    echo -e "${GREEN}[PASS]${NC} Cabecera correcta en output"
else
    echo -e "${RED}[FAIL]${NC} Cabecera no encontrada en output"
fi

# Con limite de 1 byte, casi todos los accesos generan segfault
output=$("$BIN" --mode seg --segments 1 --seg-limits 1 --ops-per-thread 100 --stats 2>&1)
if echo "$output" | grep -q "segfaults"; then
    echo -e "${GREEN}[PASS]${NC} Segfaults reportados correctamente"
else
    echo -e "${RED}[FAIL]${NC} No se reportan segfaults"
fi

echo ""
echo "=== Pruebas finalizadas ==="
