/*
 * grafo.h - Grafo não direcionado e ponderado, com lista de adjacência.
 *
 * Os vértices são identificados por um rótulo de texto (ex.: "C:1" para
 * o cliente 1, "P:2" para o profissional 2). Uma tabela hash interna
 * converte rótulo -> índice do vértice em O(1).
 *
 * Espaço: O(|V| + |E|).  BFS e DFS: O(|V| + |E|).
 * Dijkstra com heap: O((|V| + |E|) log |V|).
 * Top-k vizinhos com heap de tamanho k: O(d log k).
 */
#ifndef GRAFO_H
#define GRAFO_H

#include "hash.h"

typedef struct Aresta {
    int destino;
    double peso;
    struct Aresta *prox;
} Aresta;

typedef struct {
    char rotulo[VALOR_TEXTO_MAX];
    Aresta *adj;
} Vertice;

typedef struct {
    Vertice *v;
    int n, cap;
    TabelaHash *indice;      /* rótulo -> índice + 1 */
} Grafo;

Grafo *grafo_criar(void);
void grafo_destruir(Grafo *g);

int grafo_vertice(Grafo *g, const char *rotulo);           /* obtém ou cria */
int grafo_indice(const Grafo *g, const char *rotulo);      /* -1 se não existe */
const char *grafo_rotulo(const Grafo *g, int i);

/* Soma 'peso' à aresta a-b (cria a aresta se não existir). */
void grafo_somar_aresta(Grafo *g, const char *a, const char *b, double peso);
double grafo_peso(const Grafo *g, const char *a, const char *b);  /* 0 se não há */

/* Percursos: preenchem 'ordem' (tamanho >= g->n) e retornam a quantidade
 * de vértices visitados, incluindo a origem. */
int grafo_bfs(const Grafo *g, const char *origem, int *ordem);
int grafo_dfs(const Grafo *g, const char *origem, int *ordem);

/* Caminho mínimo (pesos não negativos). Retorna a distância ou -1 se
 * inalcançável; 'caminho' recebe os índices e *tam o comprimento. */
double grafo_dijkstra(const Grafo *g, const char *origem, const char *destino,
                      int *caminho, int *tam);

/* Os k vizinhos de maior peso (opcionalmente só os cujo rótulo começa
 * com 'prefixo'). Retorna quantos foram encontrados, em ordem
 * decrescente de peso. */
int grafo_top_k(const Grafo *g, const char *rotulo, int k, const char *prefixo,
                int *vizinhos, double *pesos);

#endif
