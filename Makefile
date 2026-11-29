CC=gcc
CFLAGS=-std=c11 -Wall -Wextra -O0 -g -Iinclude
LDFLAGS=-pthread -lrt
COMMON=src/common.c
all: bank_server teller auditor
bank_server: src/bank_server.c $(COMMON) include/common.h
	$(CC) $(CFLAGS) -o $@ src/bank_server.c $(COMMON) $(LDFLAGS)
teller: src/teller.c $(COMMON) include/common.h
	$(CC) $(CFLAGS) -o $@ src/teller.c $(COMMON) $(LDFLAGS)
auditor: src/auditor.c $(COMMON) include/common.h
	$(CC) $(CFLAGS) -o $@ src/auditor.c $(COMMON) $(LDFLAGS)
run: all
	bash scripts/run_demo.sh
test: all
	bash scripts/test.sh
clean:
	rm -f bank_server teller auditor *.o results/*.csv
	-for f in /dev/shm/cse325_g6_bank /dev/shm/sem.cse325_g6_*; do [ ! -e "$$f" ] || rm -f "$$f"; done
.PHONY: all run test clean
