CC      ?= gcc
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -pedantic
LDFLAGS ?=

FRAMEWORK = framework/valor.c framework/vetor.c framework/hash.c framework/avl.c \
            framework/bst.c framework/heap.c framework/grafo.c framework/ordenacao.c \
            framework/busca.c framework/colecao.c
BARBEARIA = barbearia/sistema.c

all: demo testes benchmark

demo: main.c $(FRAMEWORK) $(BARBEARIA)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

testes: testes.c $(FRAMEWORK) $(BARBEARIA)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

benchmark: benchmark.c $(FRAMEWORK) $(BARBEARIA)
	$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=199309L -o $@ $^ $(LDFLAGS)

run: demo
	./demo

test: testes
	./testes

bench: benchmark
	./benchmark

clean:
	rm -f demo testes benchmark *.o *.exe

.PHONY: all run test bench clean
