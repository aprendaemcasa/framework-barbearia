/* colecao.c - Coleção genérica: hash (primário) + AVL (secundários). */
#include "colecao.h"
#include <stdlib.h>
#include <string.h>

Colecao *colecao_criar(const char *nome, Extrator chave_primaria,
                       const DefIndice *indices, int n_indices,
                       void (*liberar)(void *)) {
    Colecao *c = calloc(1, sizeof *c);
    strncpy(c->nome, nome, sizeof c->nome - 1);
    c->chave_primaria = chave_primaria;
    c->primario = hash_criar(16);
    c->liberar = liberar;
    if (n_indices > COLECAO_MAX_INDICES) n_indices = COLECAO_MAX_INDICES;
    c->n_indices = n_indices;
    for (int i = 0; i < n_indices; i++) {
        c->defs[i] = indices[i];
        c->indices[i] = avl_criar();
    }
    return c;
}

void colecao_destruir(Colecao *c) {
    if (!c) return;
    for (int i = 0; i < c->n_indices; i++) avl_destruir(c->indices[i]);
    hash_destruir(c->primario, c->liberar);
    free(c);
}

static int achar_indice(const Colecao *c, const char *campo) {
    for (int i = 0; i < c->n_indices; i++)
        if (strcmp(c->defs[i].campo, campo) == 0) return i;
    return -1;
}

ArvoreAVL *colecao_indice(const Colecao *c, const char *campo) {
    int i = achar_indice(c, campo);
    return i < 0 ? NULL : c->indices[i];
}

/* Insere o registro em todos os índices secundários. O desempate é a
 * chave primária, o que permite valores repetidos no mesmo índice. */
static void indexar(Colecao *c, void *r, const Valor *pk) {
    for (int i = 0; i < c->n_indices; i++) {
        Valor v = c->defs[i].extrair(r);
        avl_inserir(c->indices[i], &v, pk, r);
    }
}

static void desindexar(Colecao *c, void *r, const Valor *pk) {
    for (int i = 0; i < c->n_indices; i++) {
        Valor v = c->defs[i].extrair(r);
        avl_remover(c->indices[i], &v, pk);
    }
}

int colecao_inserir(Colecao *c, void *registro) {
    Valor pk = c->chave_primaria(registro);
    if (hash_obter(c->primario, &pk)) return -1;      /* chave duplicada */
    hash_inserir(c->primario, &pk, registro);
    indexar(c, registro, &pk);
    return 0;
}

void *colecao_obter(const Colecao *c, Valor chave) {
    return hash_obter(c->primario, &chave);
}

int colecao_buscar_por(const Colecao *c, const char *campo, Valor valor, Vetor *saida) {
    return colecao_buscar_intervalo(c, campo, valor, valor, saida);
}

int colecao_buscar_intervalo(const Colecao *c, const char *campo, Valor lo, Valor hi, Vetor *saida) {
    int i = achar_indice(c, campo);
    if (i < 0) return -1;
    avl_intervalo(c->indices[i], &lo, &hi, saida);
    return 0;
}

/* Prefixo = intervalo [prefixo, prefixo + 0xFF]: toda cadeia que começa
 * com o prefixo está entre esses dois limites na ordem lexicográfica. */
int colecao_buscar_prefixo(const Colecao *c, const char *campo, const char *prefixo, Vetor *saida) {
    Valor lo = val_texto(prefixo), hi = val_texto(prefixo);
    size_t n = strlen(hi.s);
    if (n < VALOR_TEXTO_MAX - 1) { hi.s[n] = (char)0xFF; hi.s[n + 1] = '\0'; }
    return colecao_buscar_intervalo(c, campo, lo, hi, saida);
}

int colecao_listar(const Colecao *c, const char *campo, int decrescente, Vetor *saida) {
    int i = achar_indice(c, campo);
    if (i < 0) return -1;
    avl_em_ordem(c->indices[i], decrescente, saida);
    return 0;
}

static void coletar(const Valor *k, void *v, void *ctx) { (void)k; vetor_add((Vetor *)ctx, v); }

void colecao_todos(const Colecao *c, Vetor *saida) {
    hash_para_cada(c->primario, coletar, saida);
}

void colecao_listar_ordenado(const Colecao *c, Comparador cmp, int decrescente,
                             AlgoritmoOrdenacao alg, Vetor *saida) {
    size_t ini = saida->tam;
    colecao_todos(c, saida);
    ordenar(saida->itens + ini, saida->tam - ini, cmp, decrescente, alg);
}

int colecao_atualizar(Colecao *c, Valor chave,
                      void (*alterar)(void *, const void *), const void *ctx) {
    void *r = hash_obter(c->primario, &chave);
    if (!r) return -1;
    desindexar(c, r, &chave);          /* valores antigos saem dos índices */
    alterar(r, ctx);
    Valor nova = c->chave_primaria(r);
    int status = valor_comparar(&nova, &chave) == 0 ? 0 : -2;
    indexar(c, r, &chave);             /* reindexa com os valores novos */
    return status;
}

int colecao_remover(Colecao *c, Valor chave) {
    void *r = hash_obter(c->primario, &chave);
    if (!r) return -1;
    desindexar(c, r, &chave);
    hash_remover(c->primario, &chave);
    if (c->liberar) c->liberar(r);
    return 0;
}

size_t colecao_tamanho(const Colecao *c) { return c->primario->n; }
