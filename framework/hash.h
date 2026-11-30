/*
 * hash.h - Tabela hash com encadeamento separado.
 *
 * - Chaves do tipo Valor (inteiro, real ou texto).
 * - Dispersão: método da multiplicação de Knuth para inteiros e
 *   polinômio de Horner (base 31) para textos.
 * - Redimensionamento automático (rehash) quando o fator de carga
 *   alfa = n/m ultrapassa 0,75: a tabela dobra de tamanho.
 * - Inserção, busca e remoção: O(1) no caso médio.
 */
#ifndef HASH_H
#define HASH_H

#include <stddef.h>
#include "valor.h"

#define HASH_CARGA_MAXIMA 0.75

typedef struct NoHash {
    Valor chave;
    void *valor;
    struct NoHash *prox;      /* próximo nó do mesmo balde (colisão) */
} NoHash;

typedef struct {
    NoHash **baldes;          /* vetor de listas encadeadas */
    size_t m;                 /* número de baldes (potência de 2) */
    size_t n;                 /* número de elementos */
    unsigned bits;            /* m = 2^bits */
} TabelaHash;

TabelaHash *hash_criar(size_t capacidade_inicial);
void hash_destruir(TabelaHash *t, void (*liberar_valor)(void *));

/* Insere ou substitui. Retorna 1 se a chave era nova, 0 se substituiu. */
int hash_inserir(TabelaHash *t, const Valor *chave, void *valor);
/* Retorna o valor associado ou NULL. */
void *hash_obter(const TabelaHash *t, const Valor *chave);
/* Remove e retorna o valor (ou NULL se não existia). */
void *hash_remover(TabelaHash *t, const Valor *chave);

/* Percorre todos os pares (ordem arbitrária). */
void hash_para_cada(const TabelaHash *t,
                    void (*f)(const Valor *chave, void *valor, void *ctx),
                    void *ctx);

/* Indicadores usados nos experimentos */
double hash_fator_carga(const TabelaHash *t);
size_t hash_maior_balde(const TabelaHash *t);

#endif
