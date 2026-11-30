/* bst.c - BST simples (sem balanceamento), implementada de forma iterativa
 * para não estourar a pilha quando a árvore degenera. */
#include "bst.h"
#include <stdlib.h>

void bst_iniciar(ArvoreBST *a) { a->raiz = NULL; a->n = 0; }

void bst_inserir(ArvoreBST *a, long long chave) {
    NoBST **pp = &a->raiz;
    while (*pp) {
        if (chave < (*pp)->chave) pp = &(*pp)->esq;
        else if (chave > (*pp)->chave) pp = &(*pp)->dir;
        else return;                         /* já existe */
    }
    NoBST *novo = malloc(sizeof *novo);
    novo->chave = chave; novo->esq = novo->dir = NULL;
    *pp = novo;
    a->n++;
}

int bst_contem(const ArvoreBST *a, long long chave) {
    const NoBST *n = a->raiz;
    while (n) {
        if (chave == n->chave) return 1;
        n = chave < n->chave ? n->esq : n->dir;
    }
    return 0;
}

/* Altura calculada por níveis com uma fila (BFS). */
long bst_altura(const ArvoreBST *a) {
    if (!a->raiz) return 0;
    NoBST **fila = malloc(sizeof(NoBST *) * (size_t)(a->n + 1));
    long ini = 0, fim = 0, altura = 0;
    fila[fim++] = a->raiz;
    while (ini < fim) {
        long nivel = fim - ini;
        altura++;
        while (nivel--) {
            NoBST *n = fila[ini++];
            if (n->esq) fila[fim++] = n->esq;
            if (n->dir) fila[fim++] = n->dir;
        }
    }
    free(fila);
    return altura;
}

void bst_liberar(ArvoreBST *a) {
    /* libera iterativamente usando uma pilha explícita */
    if (!a->raiz) return;
    NoBST **pilha = malloc(sizeof(NoBST *) * (size_t)(a->n + 1));
    long topo = 0;
    pilha[topo++] = a->raiz;
    while (topo) {
        NoBST *n = pilha[--topo];
        if (n->esq) pilha[topo++] = n->esq;
        if (n->dir) pilha[topo++] = n->dir;
        free(n);
    }
    free(pilha);
    bst_iniciar(a);
}
