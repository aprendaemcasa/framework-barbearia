/*
 * ordenacao.h - Algoritmos de ordenação genéricos sobre vetores de
 * ponteiros (void*), com função de comparação fornecida pelo usuário.
 * Assim qualquer struct pode ser ordenada por qualquer campo.
 *
 *  Insertion : O(n^2), estável, O(1) de memória extra
 *  Merge     : O(n log n), estável, O(n) extra (insertion em sub-listas <= 16)
 *  Quick     : O(n log n) médio, pivô = mediana de três, O(log n) de pilha
 *  Heap      : O(n log n), O(1) extra
 */
#ifndef ORDENACAO_H
#define ORDENACAO_H

#include <stddef.h>

typedef int (*Comparador)(const void *a, const void *b);

typedef enum { ORD_MERGE, ORD_QUICK, ORD_HEAP, ORD_INSERTION } AlgoritmoOrdenacao;

void insertion_sort(void **v, size_t n, Comparador cmp, int decrescente);
void merge_sort(void **v, size_t n, Comparador cmp, int decrescente);
void quick_sort(void **v, size_t n, Comparador cmp, int decrescente);
void heap_sort(void **v, size_t n, Comparador cmp, int decrescente);

/* Fachada: escolhe o algoritmo (padrão do framework: ORD_MERGE). */
void ordenar(void **v, size_t n, Comparador cmp, int decrescente, AlgoritmoOrdenacao alg);

const char *nome_algoritmo(AlgoritmoOrdenacao alg);

#endif
