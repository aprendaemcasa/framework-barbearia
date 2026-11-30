/* valor.c - Implementação do tipo genérico Valor. */
#include "valor.h"
#include <stdio.h>
#include <string.h>

Valor val_int(long long i) {
    Valor v;
    v.tipo = V_INT; v.i = i; v.r = (double)i; v.s[0] = '\0';
    return v;
}

Valor val_real(double r) {
    Valor v;
    v.tipo = V_REAL; v.r = r; v.i = (long long)r; v.s[0] = '\0';
    return v;
}

Valor val_texto(const char *s) {
    Valor v;
    v.tipo = V_TEXTO; v.i = 0; v.r = 0;
    strncpy(v.s, s ? s : "", VALOR_TEXTO_MAX - 1);
    v.s[VALOR_TEXTO_MAX - 1] = '\0';
    return v;
}

int valor_comparar(const Valor *a, const Valor *b) {
    if (a->tipo == V_TEXTO || b->tipo == V_TEXTO) {
        if (a->tipo != b->tipo)          /* números vêm antes de textos */
            return a->tipo == V_TEXTO ? 1 : -1;
        return strcmp(a->s, b->s);
    }
    if (a->tipo == V_INT && b->tipo == V_INT)
        return (a->i > b->i) - (a->i < b->i);
    return (a->r > b->r) - (a->r < b->r);
}

void valor_para_texto(const Valor *v, char *buf, size_t n) {
    switch (v->tipo) {
    case V_INT:   snprintf(buf, n, "%lld", v->i); break;
    case V_REAL:  snprintf(buf, n, "%.2f", v->r); break;
    case V_TEXTO: snprintf(buf, n, "%s", v->s);   break;
    }
}
