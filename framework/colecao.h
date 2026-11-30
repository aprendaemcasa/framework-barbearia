/*
 * colecao.h - Núcleo do framework: coleção genérica com CRUD.
 *
 * Uma Colecao guarda ponteiros para registros (qualquer struct) e combina:
 *  - uma tabela hash como índice primário (chave única)  -> O(1)
 *  - árvores AVL como índices secundários por atributo  -> O(log n)
 *
 * O framework não conhece os campos dos registros: a aplicação informa
 * funções "extratoras" que devolvem o valor de um campo como Valor.
 * Por isso o mesmo núcleo serve para barbearia, estoque, clínica etc.
 */
#ifndef COLECAO_H
#define COLECAO_H

#include "avl.h"
#include "hash.h"
#include "ordenacao.h"
#include "valor.h"
#include "vetor.h"

#define COLECAO_MAX_INDICES 8

typedef Valor (*Extrator)(const void *registro);

typedef struct {
    const char *campo;      /* nome do índice, ex.: "nome" */
    Extrator extrair;       /* devolve o valor do campo no registro */
} DefIndice;

typedef struct {
    char nome[32];
    Extrator chave_primaria;
    TabelaHash *primario;
    int n_indices;
    DefIndice defs[COLECAO_MAX_INDICES];
    ArvoreAVL *indices[COLECAO_MAX_INDICES];
    void (*liberar)(void *);              /* libera um registro (pode ser NULL) */
} Colecao;

Colecao *colecao_criar(const char *nome, Extrator chave_primaria,
                       const DefIndice *indices, int n_indices,
                       void (*liberar)(void *));
void colecao_destruir(Colecao *c);

/* CREATE: 0 = ok, -1 = chave duplicada */
int colecao_inserir(Colecao *c, void *registro);
/* READ pela chave (tabela hash, O(1)) */
void *colecao_obter(const Colecao *c, Valor chave);
/* READ por atributo indexado (AVL, O(log n + k)). Retorna -1 se o campo
 * não for indexado. Resultados são adicionados em 'saida'. */
int colecao_buscar_por(const Colecao *c, const char *campo, Valor valor, Vetor *saida);
int colecao_buscar_intervalo(const Colecao *c, const char *campo, Valor lo, Valor hi, Vetor *saida);
int colecao_buscar_prefixo(const Colecao *c, const char *campo, const char *prefixo, Vetor *saida);
/* Listagem ordenada por campo indexado (percurso in-order, O(n)) */
int colecao_listar(const Colecao *c, const char *campo, int decrescente, Vetor *saida);
/* Listagem por qualquer critério (campo não indexado): copia e ordena */
void colecao_listar_ordenado(const Colecao *c, Comparador cmp, int decrescente,
                             AlgoritmoOrdenacao alg, Vetor *saida);
/* Todos os registros, sem ordem definida (O(n)) */
void colecao_todos(const Colecao *c, Vetor *saida);

/* UPDATE: retira o registro dos índices, aplica 'alterar' e reindexa.
 * A chave primária não pode ser alterada. 0 = ok, -1 = não encontrado,
 * -2 = tentativa de alterar a chave primária (alteração é desfeita pelo
 * chamador). */
int colecao_atualizar(Colecao *c, Valor chave,
                      void (*alterar)(void *registro, const void *ctx), const void *ctx);
/* DELETE: 0 = ok (registro liberado com 'liberar'), -1 = não encontrado */
int colecao_remover(Colecao *c, Valor chave);

size_t colecao_tamanho(const Colecao *c);
ArvoreAVL *colecao_indice(const Colecao *c, const char *campo);

#endif
