/* grafo.c - Grafo ponderado com lista de adjacência. */
#include "grafo.h"
#include "heap.h"
#include <float.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

Grafo *grafo_criar(void) {
    Grafo *g = malloc(sizeof *g);
    g->v = NULL; g->n = g->cap = 0;
    g->indice = hash_criar(16);
    return g;
}

void grafo_destruir(Grafo *g) {
    if (!g) return;
    for (int i = 0; i < g->n; i++) {
        Aresta *a = g->v[i].adj;
        while (a) { Aresta *p = a->prox; free(a); a = p; }
    }
    free(g->v);
    hash_destruir(g->indice, NULL);
    free(g);
}

int grafo_indice(const Grafo *g, const char *rotulo) {
    Valor k = val_texto(rotulo);
    void *p = hash_obter(g->indice, &k);
    return p ? (int)((intptr_t)p - 1) : -1;
}

int grafo_vertice(Grafo *g, const char *rotulo) {
    int i = grafo_indice(g, rotulo);
    if (i >= 0) return i;
    if (g->n == g->cap) {
        g->cap = g->cap ? g->cap * 2 : 16;
        g->v = realloc(g->v, (size_t)g->cap * sizeof(Vertice));
    }
    i = g->n++;
    strncpy(g->v[i].rotulo, rotulo, VALOR_TEXTO_MAX - 1);
    g->v[i].rotulo[VALOR_TEXTO_MAX - 1] = '\0';
    g->v[i].adj = NULL;
    Valor k = val_texto(rotulo);
    hash_inserir(g->indice, &k, (void *)(intptr_t)(i + 1));
    return i;
}

const char *grafo_rotulo(const Grafo *g, int i) { return g->v[i].rotulo; }

static void somar_direcionado(Grafo *g, int a, int b, double peso) {
    for (Aresta *e = g->v[a].adj; e; e = e->prox)
        if (e->destino == b) { e->peso += peso; return; }
    Aresta *e = malloc(sizeof *e);
    e->destino = b; e->peso = peso;
    e->prox = g->v[a].adj;
    g->v[a].adj = e;
}

void grafo_somar_aresta(Grafo *g, const char *a, const char *b, double peso) {
    int ia = grafo_vertice(g, a), ib = grafo_vertice(g, b);
    somar_direcionado(g, ia, ib, peso);
    if (ia != ib) somar_direcionado(g, ib, ia, peso);
}

double grafo_peso(const Grafo *g, const char *a, const char *b) {
    int ia = grafo_indice(g, a), ib = grafo_indice(g, b);
    if (ia < 0 || ib < 0) return 0;
    for (Aresta *e = g->v[ia].adj; e; e = e->prox)
        if (e->destino == ib) return e->peso;
    return 0;
}

/* Busca em largura: fila, explora por camadas. */
int grafo_bfs(const Grafo *g, const char *origem, int *ordem) {
    int s = grafo_indice(g, origem);
    if (s < 0) return 0;
    char *visitado = calloc((size_t)g->n, 1);
    int ini = 0, fim = 0;
    ordem[fim++] = s; visitado[s] = 1;          /* 'ordem' funciona como fila */
    while (ini < fim) {
        int u = ordem[ini++];
        for (Aresta *e = g->v[u].adj; e; e = e->prox)
            if (!visitado[e->destino]) {
                visitado[e->destino] = 1;
                ordem[fim++] = e->destino;
            }
    }
    free(visitado);
    return fim;
}

/* Busca em profundidade iterativa: pilha explícita. */
int grafo_dfs(const Grafo *g, const char *origem, int *ordem) {
    int s = grafo_indice(g, origem);
    if (s < 0) return 0;
    char *visitado = calloc((size_t)g->n, 1);
    int *pilha = malloc(sizeof(int) * (size_t)(g->n * 2 + 1));
    int topo = 0, k = 0;
    /* pilha pode receber o mesmo vértice mais de uma vez; o tamanho
     * máximo é limitado por |E|, por isso cresce sob demanda */
    int cap = g->n * 2 + 1;
    pilha[topo++] = s;
    while (topo) {
        int u = pilha[--topo];
        if (visitado[u]) continue;
        visitado[u] = 1;
        ordem[k++] = u;
        for (Aresta *e = g->v[u].adj; e; e = e->prox)
            if (!visitado[e->destino]) {
                if (topo == cap) { cap *= 2; pilha = realloc(pilha, sizeof(int) * (size_t)cap); }
                pilha[topo++] = e->destino;
            }
    }
    free(pilha); free(visitado);
    return k;
}

double grafo_dijkstra(const Grafo *g, const char *origem, const char *destino,
                      int *caminho, int *tam) {
    int s = grafo_indice(g, origem), t = grafo_indice(g, destino);
    *tam = 0;
    if (s < 0 || t < 0) return -1;
    double *dist = malloc(sizeof(double) * (size_t)g->n);
    int *ant = malloc(sizeof(int) * (size_t)g->n);
    for (int i = 0; i < g->n; i++) { dist[i] = DBL_MAX; ant[i] = -1; }
    HeapMin h; heap_iniciar(&h);
    dist[s] = 0; heap_inserir(&h, 0, s);
    while (h.tam) {
        ItemHeap it = heap_extrair(&h);
        int u = it.item;
        if (it.prioridade > dist[u]) continue;   /* entrada desatualizada */
        if (u == t) break;
        for (Aresta *e = g->v[u].adj; e; e = e->prox) {
            double nd = dist[u] + e->peso;
            if (nd < dist[e->destino]) {         /* relaxamento */
                dist[e->destino] = nd;
                ant[e->destino] = u;
                heap_inserir(&h, nd, e->destino);
            }
        }
    }
    double resp = dist[t] == DBL_MAX ? -1 : dist[t];
    if (resp >= 0) {                             /* reconstrói o caminho */
        int n = 0;
        for (int v = t; v != -1; v = ant[v]) caminho[n++] = v;
        for (int i = 0; i < n / 2; i++) { int x = caminho[i]; caminho[i] = caminho[n-1-i]; caminho[n-1-i] = x; }
        *tam = n;
    }
    heap_liberar(&h); free(dist); free(ant);
    return resp;
}

int grafo_top_k(const Grafo *g, const char *rotulo, int k, const char *prefixo,
                int *vizinhos, double *pesos) {
    int u = grafo_indice(g, rotulo);
    if (u < 0 || k <= 0) return 0;
    HeapMin h; heap_iniciar(&h);           /* heap mínimo com no máximo k itens */
    size_t lp = prefixo ? strlen(prefixo) : 0;
    for (Aresta *e = g->v[u].adj; e; e = e->prox) {
        if (lp && strncmp(g->v[e->destino].rotulo, prefixo, lp) != 0) continue;
        if ((int)h.tam < k) heap_inserir(&h, e->peso, e->destino);
        else if (e->peso > heap_topo(&h)->prioridade) {
            heap_extrair(&h);
            heap_inserir(&h, e->peso, e->destino);
        }
    }
    int n = (int)h.tam;
    for (int i = n - 1; i >= 0; i--) {     /* extrai do menor para o maior */
        ItemHeap it = heap_extrair(&h);
        vizinhos[i] = it.item; pesos[i] = it.prioridade;
    }
    heap_liberar(&h);
    return n;
}
