/* busca.c - Busca linear e variações da busca binária. */
#include "busca.h"

long busca_linear(void *const *v, size_t n, const void *chave, ComparadorChave cmp) {
    for (size_t i = 0; i < n; i++)
        if (cmp(v[i], chave) == 0) return (long)i;
    return -1;
}

size_t busca_limite_inferior(void *const *v, size_t n, const void *chave, ComparadorChave cmp) {
    size_t lo = 0, hi = n;                /* intervalo [lo, hi) */
    while (lo < hi) {
        size_t meio = lo + (hi - lo) / 2;
        if (cmp(v[meio], chave) < 0) lo = meio + 1;
        else hi = meio;
    }
    return lo;
}

size_t busca_limite_superior(void *const *v, size_t n, const void *chave, ComparadorChave cmp) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t meio = lo + (hi - lo) / 2;
        if (cmp(v[meio], chave) <= 0) lo = meio + 1;
        else hi = meio;
    }
    return lo;
}

long busca_binaria(void *const *v, size_t n, const void *chave, ComparadorChave cmp) {
    size_t i = busca_limite_inferior(v, n, chave, cmp);
    return (i < n && cmp(v[i], chave) == 0) ? (long)i : -1;
}
