/*
 * busca.h - Métodos de busca em vetores de ponteiros.
 *
 * O comparador recebe (elemento, chave) e devolve <0, 0 ou >0,
 * permitindo buscar por qualquer campo de uma struct.
 *
 *  busca_linear          : O(n), qualquer vetor
 *  busca_binaria         : O(log n), vetor ordenado
 *  busca_limite_inferior : 1ª posição com elemento >= chave
 *  busca_limite_superior : 1ª posição com elemento >  chave
 *  -> [inferior, superior) contém todas as ocorrências: O(log n + k)
 */
#ifndef BUSCA_H
#define BUSCA_H

#include <stddef.h>

typedef int (*ComparadorChave)(const void *elemento, const void *chave);

long busca_linear(void *const *v, size_t n, const void *chave, ComparadorChave cmp);
long busca_binaria(void *const *v, size_t n, const void *chave, ComparadorChave cmp);
size_t busca_limite_inferior(void *const *v, size_t n, const void *chave, ComparadorChave cmp);
size_t busca_limite_superior(void *const *v, size_t n, const void *chave, ComparadorChave cmp);

#endif
