CC = gcc
CFLAGS = -std=c11 -pthread -Wall -Wextra -I./include
LDFLAGS = -pthread -lm

SRC_DIR = src
OBJ_DIR = obj
OUT_DIR = out
BIN = simulator

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

all: $(BIN)

$(BIN): $(OBJS) | $(OUT_DIR)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

run: all
	./$(BIN) --mode seg --threads 1 --ops-per-thread 1000 --workload uniform --stats

reproduce: all
	@echo "Experimento 1: Segmentacion con segfaults controlados"
	./$(BIN) --mode seg --threads 1 --workload uniform \
		--ops-per-thread 10000 --segments 4 \
		--seg-limits 1024,2048,4096,8192 --seed 100 --stats > out/exp1.txt
	cp out/summary.json out/summary_exp1.json
	@echo ""
	@echo "Experimento 2a: Paginacion sin TLB"
	./$(BIN) --mode page --threads 1 --workload 80-20 \
		--ops-per-thread 50000 --pages 128 --frames 64 \
		--page-size 4096 --tlb-size 0 --tlb-policy fifo --seed 200 --stats > out/exp2a_sin_tlb.txt
	cp out/summary.json out/summary_exp2a_sin_tlb.json
	@echo ""
	@echo "Experimento 2b: Paginacion con TLB 32"
	./$(BIN) --mode page --threads 1 --workload 80-20 \
		--ops-per-thread 50000 --pages 128 --frames 64 \
		--page-size 4096 --tlb-size 32 --tlb-policy fifo --seed 200 --stats > out/exp2b_con_tlb.txt
	cp out/summary.json out/summary_exp2b_con_tlb.json
	@echo ""
	@echo "Experimento 3a: Thrashing con 1 thread"
	./$(BIN) --mode page --threads 1 --workload uniform \
		--ops-per-thread 10000 --pages 64 --frames 8 \
		--page-size 4096 --tlb-size 16 --seed 300 --stats > out/exp3a_1thread.txt
	cp out/summary.json out/summary_exp3a_1thread.json
	@echo ""
	@echo "Experimento 3b: Thrashing con 8 threads"
	./$(BIN) --mode page --threads 8 --workload uniform \
		--ops-per-thread 10000 --pages 64 --frames 8 \
		--page-size 4096 --tlb-size 16 --seed 300 --stats > out/exp3b_8threads.txt
	cp out/summary.json out/summary_exp3b_8threads.json

clean:
	rm -rf $(OBJ_DIR) $(BIN) out/*.json out/*.txt

.PHONY: all run reproduce clean