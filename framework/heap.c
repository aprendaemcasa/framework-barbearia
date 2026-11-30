/* heap.c - Heap binário mínimo armazenado em vetor. */
#include "heap.h"
#include <stdlib.h>

void heap_iniciar(HeapMin *h) { h->v = NULL; h->tam = h->cap = 0; }
void heap_liberar(HeapMin *h) { free(h->v); heap_iniciar(h); }

static void trocar(ItemHeap *a, ItemHeap *b) { ItemHeap t = *a; *a = *b; *b = t; }

void heap_inserir(HeapMin *h, double prioridade, int item) {
    if (h->tam == h->cap) {
        h->cap = h->cap ? h->cap * 2 : 16;
        h->v = realloc(h->v, h->cap * sizeof(ItemHeap));
    }
    size_t i = h->tam++;
    h->v[i].prioridade = prioridade; h->v[i].item = item;
    while (i > 0) {                               /* sobe (sift-up) */
        size_t pai = (i - 1) / 2;
        if (h->v[pai].prioridade <= h->v[i].prioridade) break;
        trocar(&h->v[pai], &h->v[i]);
        i = pai;
    }
}

ItemHeap heap_extrair(HeapMin *h) {
    ItemHeap topo = h->v[0];
    h->v[0] = h->v[--h->tam];
    size_t i = 0;
    for (;;) {                                    /* desce (sift-down) */
        size_t e = 2 * i + 1, d = e + 1, menor = i;
        if (e < h->tam && h->v[e].prioridade < h->v[menor].prioridade) menor = e;
        if (d < h->tam && h->v[d].prioridade < h->v[menor].prioridade) menor = d;
        if (menor == i) break;
        trocar(&h->v[i], &h->v[menor]);
        i = menor;
    }
    return topo;
}

const ItemHeap *heap_topo(const HeapMin *h) { return h->tam ? &h->v[0] : NULL; }
