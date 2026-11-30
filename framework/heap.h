/*
 * heap.h - Heap binário mínimo (fila de prioridade) de pares
 * (prioridade, item). Usado pelo Dijkstra e pelo top-k do grafo.
 * Inserir e extrair: O(log n).
 */
#ifndef HEAP_H
#define HEAP_H

#include <stddef.h>

typedef struct { double prioridade; int item; } ItemHeap;

typedef struct {
    ItemHeap *v;
    size_t tam, cap;
} HeapMin;

void heap_iniciar(HeapMin *h);
void heap_liberar(HeapMin *h);
void heap_inserir(HeapMin *h, double prioridade, int item);
ItemHeap heap_extrair(HeapMin *h);           /* remove o menor */
const ItemHeap *heap_topo(const HeapMin *h); /* consulta o menor */

#endif
