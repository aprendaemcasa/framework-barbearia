/*
 * valor.h - Tipo genérico de valor usado como chave em todo o framework.
 *
 * Em C não existe tipagem dinâmica; para que as estruturas (tabela hash,
 * árvore AVL, Colecao) funcionem com qualquer atributo, toda chave é
 * representada por um Valor, que pode ser inteiro, real ou texto.
 */
#ifndef VALOR_H
#define VALOR_H

#include <stddef.h>

#define VALOR_TEXTO_MAX 64

typedef enum { V_INT, V_REAL, V_TEXTO } TipoValor;

typedef struct {
    TipoValor tipo;
    long long i;                 /* usado quando tipo == V_INT   */
    double r;                    /* usado quando tipo == V_REAL  */
    char s[VALOR_TEXTO_MAX];     /* usado quando tipo == V_TEXTO */
} Valor;

/* Construtores */
Valor val_int(long long i);
Valor val_real(double r);
Valor val_texto(const char *s);

/* Compara dois valores: <0, 0 ou >0 (como strcmp).
 * Inteiros e reais são comparados numericamente entre si;
 * texto usa ordem lexicográfica de bytes (strcmp). */
int valor_comparar(const Valor *a, const Valor *b);

/* Escreve o valor como texto em buf (para mensagens e depuração). */
void valor_para_texto(const Valor *v, char *buf, size_t n);

#endif
