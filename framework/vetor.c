/* vetor.c - Vetor dinâmico de ponteiros. */
#include "vetor.h"
#include <stdio.h>
#include <stdlib.h>

void vetor_iniciar(Vetor *v) {
    v->itens = NULL; v->tam = 0; v->cap = 0;
}

void vetor_add(Vetor *v, void *item) {
    if (v->tam == v->cap) {
        size_t nova = v->cap ? v->cap * 2 : 8;
        void **p = realloc(v->itens, nova * sizeof(void *));
        if (!p) { perror("realloc"); exit(1); }
        v->itens = p; v->cap = nova;
    }
    v->itens[v->tam++] = item;
}

void vetor_limpar(Vetor *v) { v->tam = 0; }

void vetor_liberar(Vetor *v) {
    free(v->itens);
    vetor_iniciar(v);
}
