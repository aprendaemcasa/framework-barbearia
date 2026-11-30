/*
 * avl.h - Árvore binária de busca balanceada AVL.
 *
 * Cada nó guarda uma chave (Valor), um critério de desempate (Valor,
 * normalmente a chave primária do registro) e um ponteiro para o dado.
 * O desempate permite índices secundários com valores repetidos
 * (ex.: vários clientes com o mesmo nome).
 *
 * Busca, inserção e remoção: O(log n) no pior caso.
 * Percurso in-order: O(n), já em ordem.
 * Consulta por intervalo: O(log n + k).
 */
#ifndef AVL_H
#define AVL_H

#include <stddef.h>
#include "valor.h"
#include "vetor.h"

typedef struct NoAVL {
    Valor chave;
    Valor desempate;
    void *valor;
    int altura;
    struct NoAVL *esq, *dir;
} NoAVL;

typedef struct {
    NoAVL *raiz;
    size_t n;
} ArvoreAVL;

ArvoreAVL *avl_criar(void);
void avl_destruir(ArvoreAVL *a);

/* Insere (chave, desempate). Se o par já existir, substitui o valor. */
void avl_inserir(ArvoreAVL *a, const Valor *chave, const Valor *desempate, void *valor);
/* Remove o par (chave, desempate). Retorna 1 se removeu. */
int avl_remover(ArvoreAVL *a, const Valor *chave, const Valor *desempate);

/* Busca iterativa: primeiro valor com essa chave (ou NULL). */
void *avl_buscar(const ArvoreAVL *a, const Valor *chave);
/* Todos os valores com chave em [lo, hi], em ordem. */
void avl_intervalo(const ArvoreAVL *a, const Valor *lo, const Valor *hi, Vetor *saida);
/* Percurso em ordem simétrica (crescente ou decrescente). */
void avl_em_ordem(const ArvoreAVL *a, int decrescente, Vetor *saida);

int avl_altura(const ArvoreAVL *a);
/* Verifica a propriedade AVL em todos os nós (usada nos testes). */
int avl_valida(const ArvoreAVL *a);

#endif
