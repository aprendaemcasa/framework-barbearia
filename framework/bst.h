/*
 * bst.h - Árvore binária de busca SEM balanceamento.
 * Existe apenas para comparação experimental com a AVL (seção 3.3):
 * com inserções ordenadas ela degenera em lista (altura = n).
 */
#ifndef BST_H
#define BST_H

typedef struct NoBST {
    long long chave;
    struct NoBST *esq, *dir;
} NoBST;

typedef struct { NoBST *raiz; long n; } ArvoreBST;

void bst_iniciar(ArvoreBST *a);
void bst_inserir(ArvoreBST *a, long long chave);   /* iterativa */
int bst_contem(const ArvoreBST *a, long long chave);
long bst_altura(const ArvoreBST *a);               /* iterativa (por níveis) */
void bst_liberar(ArvoreBST *a);

#endif
