/* ordenacao.c - Insertion, merge, quick e heap sort genéricos.
 * O parâmetro 'sinal' (+1 ou -1) inverte a comparação para ordem
 * decrescente sem perder a estabilidade do merge e do insertion. */
#include "ordenacao.h"
#include <stdlib.h>
#include <string.h>

#define LIMIAR_INSERTION 16

#define CMP(a, b) (sinal * cmp((a), (b)))

static void trocar(void **a, void **b) { void *t = *a; *a = *b; *b = t; }

/* ---------------- Insertion sort ---------------- */
static void insertion(void **v, size_t ini, size_t fim, Comparador cmp, int sinal) {
    for (size_t i = ini + 1; i < fim; i++) {
        void *x = v[i];
        size_t j = i;
        while (j > ini && CMP(v[j - 1], x) > 0) {   /* '>' mantém estabilidade */
            v[j] = v[j - 1];
            j--;
        }
        v[j] = x;
    }
}

void insertion_sort(void **v, size_t n, Comparador cmp, int decrescente) {
    insertion(v, 0, n, cmp, decrescente ? -1 : 1);
}

/* ---------------- Merge sort ---------------- */
static void merge_rec(void **v, void **aux, size_t ini, size_t fim, Comparador cmp, int sinal) {
    if (fim - ini <= LIMIAR_INSERTION) {           /* híbrido: sub-lista curta */
        insertion(v, ini, fim, cmp, sinal);
        return;
    }
    size_t meio = ini + (fim - ini) / 2;
    merge_rec(v, aux, ini, meio, cmp, sinal);
    merge_rec(v, aux, meio, fim, cmp, sinal);
    if (CMP(v[meio - 1], v[meio]) <= 0) return;   /* já está em ordem */
    /* intercalação */
    memcpy(aux + ini, v + ini, (fim - ini) * sizeof(void *));
    size_t i = ini, j = meio, k = ini;
    while (i < meio && j < fim)
        v[k++] = CMP(aux[j], aux[i]) < 0 ? aux[j++] : aux[i++];  /* empate: esquerda */
    while (i < meio) v[k++] = aux[i++];
    while (j < fim)  v[k++] = aux[j++];
}

void merge_sort(void **v, size_t n, Comparador cmp, int decrescente) {
    if (n < 2) return;
    void **aux = malloc(n * sizeof(void *));
    merge_rec(v, aux, 0, n, cmp, decrescente ? -1 : 1);
    free(aux);
}

/* ---------------- Quick sort ---------------- */
/* Coloca a mediana de v[ini], v[meio], v[fim-1] na posição fim-1 */
static void mediana_de_tres(void **v, size_t ini, size_t fim, Comparador cmp, int sinal) {
    size_t meio = ini + (fim - ini) / 2, ult = fim - 1;
    if (CMP(v[meio], v[ini]) < 0) trocar(&v[meio], &v[ini]);
    if (CMP(v[ult], v[ini]) < 0)  trocar(&v[ult], &v[ini]);
    if (CMP(v[ult], v[meio]) < 0) trocar(&v[ult], &v[meio]);
    trocar(&v[meio], &v[ult]);                     /* pivô no fim */
}

static void quick_rec(void **v, size_t ini, size_t fim, Comparador cmp, int sinal) {
    while (fim - ini > 1) {
        mediana_de_tres(v, ini, fim, cmp, sinal);
        void *pivo = v[fim - 1];
        size_t i = ini;
        for (size_t j = ini; j < fim - 1; j++)     /* partição de Lomuto */
            if (CMP(v[j], pivo) < 0) trocar(&v[i++], &v[j]);
        trocar(&v[i], &v[fim - 1]);
        /* recursão na parte menor e laço na maior: pilha O(log n) */
        if (i - ini < fim - (i + 1)) { quick_rec(v, ini, i, cmp, sinal); ini = i + 1; }
        else                         { quick_rec(v, i + 1, fim, cmp, sinal); fim = i; }
    }
}

void quick_sort(void **v, size_t n, Comparador cmp, int decrescente) {
    quick_rec(v, 0, n, cmp, decrescente ? -1 : 1);
}

/* ---------------- Heap sort ---------------- */
static void descer(void **v, size_t i, size_t n, Comparador cmp, int sinal) {
    for (;;) {
        size_t e = 2 * i + 1, d = e + 1, maior = i;
        if (e < n && CMP(v[e], v[maior]) > 0) maior = e;
        if (d < n && CMP(v[d], v[maior]) > 0) maior = d;
        if (maior == i) return;
        trocar(&v[i], &v[maior]);
        i = maior;
    }
}

void heap_sort(void **v, size_t n, Comparador cmp, int decrescente) {
    int sinal = decrescente ? -1 : 1;
    if (n < 2) return;
    for (size_t i = n / 2; i-- > 0;) descer(v, i, n, cmp, sinal);  /* heap máximo */
    for (size_t fim = n - 1; fim > 0; fim--) {
        trocar(&v[0], &v[fim]);                    /* maior vai para o fim */
        descer(v, 0, fim, cmp, sinal);
    }
}

void ordenar(void **v, size_t n, Comparador cmp, int decrescente, AlgoritmoOrdenacao alg) {
    switch (alg) {
    case ORD_QUICK:     quick_sort(v, n, cmp, decrescente); break;
    case ORD_HEAP:      heap_sort(v, n, cmp, decrescente); break;
    case ORD_INSERTION: insertion_sort(v, n, cmp, decrescente); break;
    case ORD_MERGE:
    default:            merge_sort(v, n, cmp, decrescente); break;
    }
}

const char *nome_algoritmo(AlgoritmoOrdenacao alg) {
    switch (alg) {
    case ORD_QUICK: return "quick sort";
    case ORD_HEAP: return "heap sort";
    case ORD_INSERTION: return "insertion sort";
    default: return "merge sort";
    }
}
