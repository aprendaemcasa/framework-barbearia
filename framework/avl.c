/* avl.c - Árvore AVL com rotações simples e duplas. */
#include "avl.h"
#include <stdlib.h>

static int altura(const NoAVL *n) { return n ? n->altura : 0; }
static int maior(int a, int b) { return a > b ? a : b; }
static void atualizar(NoAVL *n) { n->altura = 1 + maior(altura(n->esq), altura(n->dir)); }
static int fator(const NoAVL *n) { return altura(n->esq) - altura(n->dir); }

/* Compara o par (chave, desempate) de forma lexicográfica. */
static int comparar_par(const Valor *c1, const Valor *d1, const Valor *c2, const Valor *d2) {
    int r = valor_comparar(c1, c2);
    return r ? r : valor_comparar(d1, d2);
}

/*      y               x
 *     / \             / \
 *    x   C   --->    A   y
 *   / \                 / \
 *  A   B               B   C      (rotação simples à direita) */
static NoAVL *rotacao_direita(NoAVL *y) {
    NoAVL *x = y->esq;
    y->esq = x->dir;
    x->dir = y;
    atualizar(y); atualizar(x);
    return x;
}

static NoAVL *rotacao_esquerda(NoAVL *x) {
    NoAVL *y = x->dir;
    x->dir = y->esq;
    y->esq = x;
    atualizar(x); atualizar(y);
    return y;
}

/* Restaura o fator de balanceamento (-1, 0 ou +1) do nó. */
static NoAVL *balancear(NoAVL *n) {
    atualizar(n);
    int f = fator(n);
    if (f > 1) {                                   /* pesado à esquerda */
        if (fator(n->esq) < 0)                     /* caso esquerda-direita */
            n->esq = rotacao_esquerda(n->esq);
        return rotacao_direita(n);
    }
    if (f < -1) {                                  /* pesado à direita */
        if (fator(n->dir) > 0)                     /* caso direita-esquerda */
            n->dir = rotacao_direita(n->dir);
        return rotacao_esquerda(n);
    }
    return n;
}

ArvoreAVL *avl_criar(void) {
    ArvoreAVL *a = malloc(sizeof *a);
    a->raiz = NULL; a->n = 0;
    return a;
}

static void destruir_no(NoAVL *n) {
    if (!n) return;
    destruir_no(n->esq);
    destruir_no(n->dir);
    free(n);
}

void avl_destruir(ArvoreAVL *a) {
    if (!a) return;
    destruir_no(a->raiz);
    free(a);
}

static NoAVL *inserir(ArvoreAVL *a, NoAVL *n, const Valor *c, const Valor *d, void *v) {
    if (!n) {
        NoAVL *novo = malloc(sizeof *novo);
        novo->chave = *c; novo->desempate = *d; novo->valor = v;
        novo->altura = 1; novo->esq = novo->dir = NULL;
        a->n++;
        return novo;
    }
    int r = comparar_par(c, d, &n->chave, &n->desempate);
    if (r < 0)      n->esq = inserir(a, n->esq, c, d, v);
    else if (r > 0) n->dir = inserir(a, n->dir, c, d, v);
    else { n->valor = v; return n; }
    return balancear(n);
}

void avl_inserir(ArvoreAVL *a, const Valor *chave, const Valor *desempate, void *valor) {
    a->raiz = inserir(a, a->raiz, chave, desempate, valor);
}

/* Remove o menor nó da subárvore e devolve-o em *menor. */
static NoAVL *remover_minimo(NoAVL *n, NoAVL **menor) {
    if (!n->esq) { *menor = n; return n->dir; }
    n->esq = remover_minimo(n->esq, menor);
    return balancear(n);
}

static NoAVL *remover(ArvoreAVL *a, NoAVL *n, const Valor *c, const Valor *d, int *ok) {
    if (!n) return NULL;
    int r = comparar_par(c, d, &n->chave, &n->desempate);
    if (r < 0)      n->esq = remover(a, n->esq, c, d, ok);
    else if (r > 0) n->dir = remover(a, n->dir, c, d, ok);
    else {
        *ok = 1; a->n--;
        NoAVL *esq = n->esq, *dir = n->dir;
        free(n);
        if (!esq) return dir;
        if (!dir) return esq;
        /* dois filhos: o sucessor (menor da direita) ocupa o lugar */
        NoAVL *suc;
        NoAVL *nova_dir = remover_minimo(dir, &suc);
        suc->esq = esq; suc->dir = nova_dir;
        return balancear(suc);
    }
    return balancear(n);
}

int avl_remover(ArvoreAVL *a, const Valor *chave, const Valor *desempate) {
    int ok = 0;
    a->raiz = remover(a, a->raiz, chave, desempate, &ok);
    return ok;
}

void *avl_buscar(const ArvoreAVL *a, const Valor *chave) {
    const NoAVL *n = a->raiz, *achado = NULL;
    while (n) {                        /* descida iterativa, sem recursão */
        int r = valor_comparar(chave, &n->chave);
        if (r < 0) n = n->esq;
        else if (r > 0) n = n->dir;
        else { achado = n; n = n->esq; }   /* continua à esquerda: 1ª ocorrência */
    }
    return achado ? achado->valor : NULL;
}

/* Visita apenas os ramos que podem conter chaves em [lo, hi]. */
static void intervalo(const NoAVL *n, const Valor *lo, const Valor *hi, Vetor *s) {
    if (!n) return;
    int cmp_lo = valor_comparar(&n->chave, lo);
    int cmp_hi = valor_comparar(&n->chave, hi);
    if (cmp_lo >= 0) intervalo(n->esq, lo, hi, s);
    if (cmp_lo >= 0 && cmp_hi <= 0) vetor_add(s, n->valor);
    if (cmp_hi <= 0) intervalo(n->dir, lo, hi, s);
}

void avl_intervalo(const ArvoreAVL *a, const Valor *lo, const Valor *hi, Vetor *saida) {
    intervalo(a->raiz, lo, hi, saida);
}

static void em_ordem(const NoAVL *n, int dec, Vetor *s) {
    if (!n) return;
    em_ordem(dec ? n->dir : n->esq, dec, s);
    vetor_add(s, n->valor);
    em_ordem(dec ? n->esq : n->dir, dec, s);
}

void avl_em_ordem(const ArvoreAVL *a, int decrescente, Vetor *saida) {
    em_ordem(a->raiz, decrescente, saida);
}

int avl_altura(const ArvoreAVL *a) { return altura(a->raiz); }

static int valida(const NoAVL *n) {
    if (!n) return 1;
    int f = fator(n);
    if (f < -1 || f > 1) return 0;
    if (n->altura != 1 + maior(altura(n->esq), altura(n->dir))) return 0;
    if (n->esq && comparar_par(&n->esq->chave, &n->esq->desempate, &n->chave, &n->desempate) >= 0) return 0;
    if (n->dir && comparar_par(&n->dir->chave, &n->dir->desempate, &n->chave, &n->desempate) <= 0) return 0;
    return valida(n->esq) && valida(n->dir);
}

int avl_valida(const ArvoreAVL *a) { return valida(a->raiz); }
