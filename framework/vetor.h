/*
 * vetor.h - Vetor dinâmico de ponteiros (void*).
 * Usado para devolver resultados de buscas e listagens.
 * Inserção no fim com custo amortizado O(1) (dobra a capacidade).
 */
#ifndef VETOR_H
#define VETOR_H

#include <stddef.h>

typedef struct {
    void **itens;
    size_t tam;
    size_t cap;
} Vetor;

void vetor_iniciar(Vetor *v);
void vetor_add(Vetor *v, void *item);
void vetor_limpar(Vetor *v);     /* tam = 0, mantém a memória */
void vetor_liberar(Vetor *v);    /* libera o array (não os itens) */

#endif
