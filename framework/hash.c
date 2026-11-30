/* hash.c - Tabela hash com encadeamento separado e rehash. */
#include "hash.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Constante de Knuth: 2^64 / phi (razão áurea). */
#define KNUTH_64 11400714819323198485ull

/* Função de dispersão: devolve um índice em [0, m). */
static size_t dispersar(const TabelaHash *t, const Valor *k) {
    uint64_t h;
    if (k->tipo == V_TEXTO) {
        /* Método de Horner: h = s[0]*31^(n-1) + ... + s[n-1] */
        h = 0;
        for (const unsigned char *p = (const unsigned char *)k->s; *p; p++)
            h = h * 31u + *p;
    } else if (k->tipo == V_INT) {
        h = (uint64_t)k->i;
    } else {
        double r = k->r;
        memcpy(&h, &r, sizeof h);
    }
    /* Método da multiplicação: usa os 'bits' mais significativos de h*A */
    return (size_t)((h * KNUTH_64) >> (64 - t->bits));
}

TabelaHash *hash_criar(size_t capacidade_inicial) {
    TabelaHash *t = malloc(sizeof *t);
    unsigned bits = 3;
    while (((size_t)1 << bits) < capacidade_inicial) bits++;
    t->bits = bits;
    t->m = (size_t)1 << bits;
    t->n = 0;
    t->baldes = calloc(t->m, sizeof(NoHash *));
    return t;
}

void hash_destruir(TabelaHash *t, void (*liberar_valor)(void *)) {
    if (!t) return;
    for (size_t i = 0; i < t->m; i++) {
        NoHash *no = t->baldes[i];
        while (no) {
            NoHash *prox = no->prox;
            if (liberar_valor) liberar_valor(no->valor);
            free(no);
            no = prox;
        }
    }
    free(t->baldes);
    free(t);
}

/* Rehash: dobra o número de baldes e redistribui os nós (O(n)),
 * mantendo o custo amortizado da inserção em O(1). */
static void redimensionar(TabelaHash *t) {
    size_t m_antigo = t->m;
    NoHash **antigos = t->baldes;
    t->bits++;
    t->m = (size_t)1 << t->bits;
    t->baldes = calloc(t->m, sizeof(NoHash *));
    for (size_t i = 0; i < m_antigo; i++) {
        NoHash *no = antigos[i];
        while (no) {
            NoHash *prox = no->prox;
            size_t j = dispersar(t, &no->chave);
            no->prox = t->baldes[j];
            t->baldes[j] = no;
            no = prox;
        }
    }
    free(antigos);
}

int hash_inserir(TabelaHash *t, const Valor *chave, void *valor) {
    size_t i = dispersar(t, chave);
    for (NoHash *no = t->baldes[i]; no; no = no->prox) {
        if (valor_comparar(&no->chave, chave) == 0) {
            no->valor = valor;          /* chave já existia: substitui */
            return 0;
        }
    }
    NoHash *novo = malloc(sizeof *novo);
    novo->chave = *chave;
    novo->valor = valor;
    novo->prox = t->baldes[i];          /* insere no início do balde */
    t->baldes[i] = novo;
    t->n++;
    if ((double)t->n / (double)t->m > HASH_CARGA_MAXIMA)
        redimensionar(t);
    return 1;
}

void *hash_obter(const TabelaHash *t, const Valor *chave) {
    size_t i = dispersar(t, chave);
    for (NoHash *no = t->baldes[i]; no; no = no->prox)
        if (valor_comparar(&no->chave, chave) == 0)
            return no->valor;
    return NULL;
}

void *hash_remover(TabelaHash *t, const Valor *chave) {
    size_t i = dispersar(t, chave);
    NoHash **pp = &t->baldes[i];
    while (*pp) {
        NoHash *no = *pp;
        if (valor_comparar(&no->chave, chave) == 0) {
            void *v = no->valor;
            *pp = no->prox;
            free(no);
            t->n--;
            return v;
        }
        pp = &no->prox;
    }
    return NULL;
}

void hash_para_cada(const TabelaHash *t,
                    void (*f)(const Valor *, void *, void *), void *ctx) {
    for (size_t i = 0; i < t->m; i++)
        for (NoHash *no = t->baldes[i]; no; no = no->prox)
            f(&no->chave, no->valor, ctx);
}

double hash_fator_carga(const TabelaHash *t) {
    return (double)t->n / (double)t->m;
}

size_t hash_maior_balde(const TabelaHash *t) {
    size_t maior = 0;
    for (size_t i = 0; i < t->m; i++) {
        size_t c = 0;
        for (NoHash *no = t->baldes[i]; no; no = no->prox) c++;
        if (c > maior) maior = c;
    }
    return maior;
}
