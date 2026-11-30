/*
 * testes.c - Testes automatizados do framework e do sistema.
 * Executar: make test   (ou ./testes)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "framework/avl.h"
#include "framework/busca.h"
#include "framework/colecao.h"
#include "framework/grafo.h"
#include "framework/hash.h"
#include "framework/ordenacao.h"
#include "barbearia/sistema.h"

static int falhas_teste;
#define CHECAR(cond) do { if (!(cond)) { \
    printf("    falhou: %s (linha %d)\n", #cond, __LINE__); falhas_teste++; } } while (0)

/* gerador pseudoaleatório simples (xorshift) para dados reproduzíveis */
static unsigned long long semente = 2026;
static unsigned long long aleatorio(void) {
    semente ^= semente << 13; semente ^= semente >> 7; semente ^= semente << 17;
    return semente;
}

/* ---------------------------------------------------------------- */
static void teste_avl_altura_logaritmica(void) {
    ArvoreAVL *a = avl_criar();
    Valor zero = val_int(0);
    for (int i = 0; i < 10000; i++) {            /* inserção ordenada: pior caso da BST */
        Valor k = val_int(i);
        avl_inserir(a, &k, &zero, NULL);
    }
    CHECAR(a->n == 10000);
    CHECAR(avl_altura(a) <= 20);                 /* 1,44 log2(10000) ~ 19,1 */
    CHECAR(avl_valida(a));
    avl_destruir(a);
}

static void teste_avl_remocao_mantem_ordem(void) {
    ArvoreAVL *a = avl_criar();
    Valor zero = val_int(0);
    static long long chaves[2000];
    for (int i = 0; i < 2000; i++) {
        chaves[i] = i;
        Valor k = val_int(i);
        avl_inserir(a, &k, &zero, &chaves[i]);
    }
    for (int i = 0; i < 2000; i += 2) {          /* remove os pares */
        Valor k = val_int(i);
        CHECAR(avl_remover(a, &k, &zero));
    }
    CHECAR(a->n == 1000);
    CHECAR(avl_valida(a));
    Vetor v; vetor_iniciar(&v);
    avl_em_ordem(a, 0, &v);
    int ok = v.tam == 1000;
    for (size_t i = 0; ok && i < v.tam; i++) ok = *(long long *)v.itens[i] == (long long)(2 * i + 1);
    CHECAR(ok);
    vetor_limpar(&v);
    Valor lo = val_int(100), hi = val_int(120);
    avl_intervalo(a, &lo, &hi, &v);
    CHECAR(v.tam == 10);                         /* 101, 103, ..., 119 */
    vetor_liberar(&v);
    avl_destruir(a);
}

static void teste_hash_redimensiona(void) {
    TabelaHash *t = hash_criar(4);
    static int dados[50000];
    for (int i = 0; i < 50000; i++) {
        dados[i] = i;
        Valor k = val_int(i * 7919LL);
        hash_inserir(t, &k, &dados[i]);
        CHECAR(hash_fator_carga(t) <= HASH_CARGA_MAXIMA);
        if (falhas_teste) break;
    }
    CHECAR(t->n == 50000);
    CHECAR(t->m >= 50000 / HASH_CARGA_MAXIMA);
    int ok = 1;
    for (int i = 0; i < 50000; i++) {
        Valor k = val_int(i * 7919LL);
        int *p = hash_obter(t, &k);
        if (!p || *p != i) { ok = 0; break; }
    }
    CHECAR(ok);
    Valor k = val_int(7919);
    CHECAR(hash_remover(t, &k) == &dados[1]);
    CHECAR(hash_obter(t, &k) == NULL);
    CHECAR(t->n == 49999);
    Valor txt = val_texto("CORTE");
    hash_inserir(t, &txt, &dados[0]);
    CHECAR(hash_obter(t, &txt) == &dados[0]);
    hash_destruir(t, NULL);
}

static void teste_grafo_bfs_dfs_dijkstra(void) {
    Grafo *g = grafo_criar();
    /* A-B(1) B-C(2) A-C(5) C-D(1) ; E isolado */
    grafo_somar_aresta(g, "A", "B", 1);
    grafo_somar_aresta(g, "B", "C", 2);
    grafo_somar_aresta(g, "A", "C", 5);
    grafo_somar_aresta(g, "C", "D", 1);
    grafo_vertice(g, "E");
    int ordem[8], caminho[8], tam;
    CHECAR(grafo_bfs(g, "A", ordem) == 4);
    CHECAR(ordem[0] == grafo_indice(g, "A"));
    CHECAR(ordem[3] == grafo_indice(g, "D"));    /* D está na última camada */
    CHECAR(grafo_dfs(g, "A", ordem) == 4);
    double d = grafo_dijkstra(g, "A", "D", caminho, &tam);
    CHECAR(d == 4.0);                            /* A-B-C-D = 1+2+1 */
    CHECAR(tam == 4);
    CHECAR(grafo_dijkstra(g, "A", "E", caminho, &tam) < 0);
    grafo_somar_aresta(g, "A", "B", 2);          /* peso acumulado = 3 */
    CHECAR(grafo_peso(g, "B", "A") == 3.0);
    int viz[2]; double pesos[2];
    CHECAR(grafo_top_k(g, "A", 1, NULL, viz, pesos) == 1);
    CHECAR(viz[0] == grafo_indice(g, "C") && pesos[0] == 5.0);
    grafo_destruir(g);
}

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}
static int cmp_int_qsort(const void *a, const void *b) {
    return cmp_int(*(void *const *)a, *(void *const *)b);
}

static void teste_ordenacoes_iguais_ao_qsort(void) {
    enum { N = 3000 };
    static int dados[N];
    void *ref[N], *v[N];
    for (int i = 0; i < N; i++) { dados[i] = (int)(aleatorio() % 500); ref[i] = &dados[i]; }
    qsort(ref, N, sizeof(void *), cmp_int_qsort);
    AlgoritmoOrdenacao algs[] = {ORD_MERGE, ORD_QUICK, ORD_HEAP, ORD_INSERTION};
    for (int a = 0; a < 4; a++) {
        for (int dec = 0; dec <= 1; dec++) {
            for (int i = 0; i < N; i++) v[i] = &dados[i];
            ordenar(v, N, cmp_int, dec, algs[a]);
            int ok = 1;
            for (int i = 0; i < N && ok; i++) {
                int esperado = *(int *)ref[dec ? N - 1 - i : i];
                ok = *(int *)v[i] == esperado;
            }
            if (!ok) printf("    %s (%s) divergiu do qsort\n", nome_algoritmo(algs[a]), dec ? "desc" : "asc");
            CHECAR(ok);
        }
    }
}

typedef struct { int chave; int ordem_original; } Par;
static int cmp_par(const void *a, const void *b) { return ((const Par *)a)->chave - ((const Par *)b)->chave; }

static void teste_merge_estavel(void) {
    enum { N = 1000 };
    static Par p[N];
    void *v[N];
    for (int i = 0; i < N; i++) { p[i].chave = (int)(aleatorio() % 10); p[i].ordem_original = i; v[i] = &p[i]; }
    merge_sort(v, N, cmp_par, 0);
    int ok = 1;
    for (int i = 1; i < N && ok; i++) {
        Par *a = v[i - 1], *b = v[i];
        if (a->chave == b->chave && a->ordem_original > b->ordem_original) ok = 0;
    }
    CHECAR(ok);
    for (int i = 0; i < N; i++) v[i] = &p[i];   /* estável também em ordem decrescente */
    merge_sort(v, N, cmp_par, 1);
    for (int i = 1; i < N && ok; i++) {
        Par *a = v[i - 1], *b = v[i];
        if (a->chave < b->chave || (a->chave == b->chave && a->ordem_original > b->ordem_original)) ok = 0;
    }
    CHECAR(ok);
}

static int cmp_int_chave(const void *e, const void *k) { return cmp_int(e, k); }

static void teste_buscas(void) {
    static int dados[] = {1, 3, 3, 3, 5, 8, 13, 21};
    void *v[8];
    for (int i = 0; i < 8; i++) v[i] = &dados[i];
    int k = 3, ausente = 4, grande = 99;
    CHECAR(busca_limite_inferior(v, 8, &k, cmp_int_chave) == 1);
    CHECAR(busca_limite_superior(v, 8, &k, cmp_int_chave) == 4);
    CHECAR(busca_binaria(v, 8, &ausente, cmp_int_chave) == -1);
    CHECAR(busca_binaria(v, 8, &grande, cmp_int_chave) == -1);
    int treze = 13;
    CHECAR(busca_binaria(v, 8, &treze, cmp_int_chave) == 6);
    CHECAR(busca_linear(v, 8, &treze, cmp_int_chave) == 6);
}

/* ---- Colecao genérica (domínio "produtos", sem relação com a barbearia) ---- */
typedef struct { int id; char nome[32]; double preco; } Produto;
static Valor p_id(const void *r) { return val_int(((const Produto *)r)->id); }
static Valor p_nome(const void *r) { return val_texto(((const Produto *)r)->nome); }
static Valor p_preco(const void *r) { return val_real(((const Produto *)r)->preco); }
static void novo_preco(void *r, const void *ctx) { ((Produto *)r)->preco = *(const double *)ctx; }
static Produto *produto(int id, const char *nome, double preco) {
    Produto *p = malloc(sizeof *p);
    p->id = id; snprintf(p->nome, sizeof p->nome, "%s", nome); p->preco = preco;
    return p;
}

static void teste_colecao_crud(void) {
    DefIndice idx[] = {{"nome", p_nome}, {"preco", p_preco}};
    Colecao *c = colecao_criar("produtos", p_id, idx, 2, free);
    CHECAR(colecao_inserir(c, produto(1, "Pomada", 35.0)) == 0);
    CHECAR(colecao_inserir(c, produto(2, "Shampoo", 28.0)) == 0);
    CHECAR(colecao_inserir(c, produto(3, "Gel", 35.0)) == 0);
    Produto *dup = produto(1, "Duplicado", 1);
    CHECAR(colecao_inserir(c, dup) == -1);        /* chave duplicada rejeitada */
    free(dup);
    CHECAR(((Produto *)colecao_obter(c, val_int(2)))->preco == 28.0);
    Vetor v; vetor_iniciar(&v);
    colecao_buscar_por(c, "preco", val_real(35.0), &v);
    CHECAR(v.tam == 2);                           /* valores repetidos no índice */
    vetor_limpar(&v);
    colecao_buscar_intervalo(c, "preco", val_real(20), val_real(30), &v);
    CHECAR(v.tam == 1 && ((Produto *)v.itens[0])->id == 2);
    CHECAR(colecao_buscar_por(c, "inexistente", val_int(0), &v) == -1);
    vetor_liberar(&v);
    colecao_destruir(c);
}

static void teste_colecao_indices_consistentes(void) {
    DefIndice idx[] = {{"nome", p_nome}, {"preco", p_preco}};
    Colecao *c = colecao_criar("produtos", p_id, idx, 2, free);
    colecao_inserir(c, produto(1, "Pomada", 35.0));
    colecao_inserir(c, produto(2, "Shampoo", 28.0));
    colecao_inserir(c, produto(3, "Gel", 15.0));
    double p = 39.9;
    CHECAR(colecao_atualizar(c, val_int(1), novo_preco, &p) == 0);
    Vetor v; vetor_iniciar(&v);
    colecao_buscar_por(c, "preco", val_real(35.0), &v);
    CHECAR(v.tam == 0);                           /* valor antigo saiu do índice */
    colecao_buscar_por(c, "preco", val_real(39.9), &v);
    CHECAR(v.tam == 1);
    CHECAR(colecao_remover(c, val_int(2)) == 0);
    CHECAR(colecao_remover(c, val_int(2)) == -1);
    vetor_limpar(&v);
    colecao_listar(c, "nome", 0, &v);
    CHECAR(v.tam == 2 && strcmp(((Produto *)v.itens[0])->nome, "Gel") == 0);
    vetor_limpar(&v);
    colecao_listar(c, "preco", 1, &v);           /* decrescente */
    CHECAR(v.tam == 2 && ((Produto *)v.itens[0])->id == 1);
    CHECAR(avl_valida(colecao_indice(c, "nome")) && colecao_indice(c, "nome")->n == 2);
    vetor_liberar(&v);
    colecao_destruir(c);
}

/* ---- Regras de negócio da barbearia ---- */
static Barbearia *montar(void) {
    Barbearia *b = barbearia_criar();
    cadastrar_servico(b, "CORTE", "Corte de cabelo", 35, 30);
    cadastrar_servico(b, "BARBA", "Barba completa", 25, 20);
    cadastrar_profissional(b, 1, "Carlos Lima", "Barbeiro");
    cadastrar_cliente(b, 1, "Rafael Costa", "(99) 98111-2233", "");
    cadastrar_cliente(b, 2, "Bruno Alves", "(99) 98333-4455", "");
    return b;
}

static void teste_conflito_de_horario(void) {
    Barbearia *b = montar();
    const char *cb[] = {"CORTE", "BARBA"}, *c[] = {"CORTE"};
    int id = agendar(b, 1, 1, cb, 2, "2026-11-30 08:00");      /* 08:00-08:50 */
    CHECAR(id == 1);
    CHECAR(agendar(b, 2, 1, c, 1, "2026-11-30 08:20") == -1);  /* sobreposto */
    CHECAR(agendar(b, 2, 1, c, 1, "2026-11-30 07:40") == -1);  /* 07:40-08:10 */
    CHECAR(agendar(b, 2, 1, c, 1, "2026-11-30 08:50") > 0);    /* apenas encosta: ok */
    CHECAR(agendar(b, 2, 1, c, 1, "2026-11-30 07:30") > 0);    /* 07:30-08:00: ok */
    CHECAR(cancelar(b, id) == 0);
    CHECAR(agendar(b, 2, 1, c, 1, "2026-11-30 08:10") > 0);    /* horário liberado */
    Agendamento *a = colecao_obter(b->agendamentos, val_int(1));
    CHECAR(a->duracao == 50 && a->valor == 60.0);              /* cálculo automático */
    barbearia_destruir(b);
}

static void teste_remarcacao_e_exclusao(void) {
    Barbearia *b = montar();
    const char *c[] = {"CORTE"};
    int a1 = agendar(b, 1, 1, c, 1, "2026-11-30 09:00");
    agendar(b, 2, 1, c, 1, "2026-11-30 10:00");
    CHECAR(remarcar(b, a1, "2026-11-30 10:15") == -1);         /* conflita com 10:00-10:30 */
    CHECAR(remarcar(b, a1, "2026-11-30 09:10") == 0);          /* pode conflitar consigo mesmo */
    Vetor v; vetor_iniciar(&v);
    agenda_profissional(b, 1, "2026-11-30", &v);
    CHECAR(v.tam == 2 && strcmp(((Agendamento *)v.itens[0])->inicio, "2026-11-30 09:10") == 0);
    vetor_liberar(&v);
    CHECAR(remover_cliente(b, 1) == -1);                       /* tem agendamento aberto */
    CHECAR(concluir(b, a1) == 0);
    CHECAR(remover_cliente(b, 1) == 0);
    CHECAR(colecao_tamanho(b->clientes) == 1);
    CHECAR(cadastrar_cliente(b, 5, "X", "99999-0000", "") == -1);   /* telefone inválido */
    barbearia_destruir(b);
}

static void teste_grafos_da_barbearia(void) {
    Barbearia *b = montar();
    cadastrar_profissional(b, 2, "Juliana Rocha", "Cabeleireira");
    const char *cb[] = {"CORTE", "BARBA"}, *c[] = {"CORTE"};
    concluir(b, agendar(b, 1, 1, cb, 2, "2026-11-20 08:00"));
    concluir(b, agendar(b, 1, 1, cb, 2, "2026-11-27 08:00"));
    concluir(b, agendar(b, 1, 2, c, 1, "2026-11-28 08:00"));
    int prof, at;
    CHECAR(profissional_preferido(b, 1, &prof, &at) == 0 && prof == 1 && at == 2);
    const char *cods[2]; int vezes[2];
    CHECAR(servicos_relacionados(b, "CORTE", 2, cods, vezes) == 1);
    CHECAR(strcmp(cods[0], "BARBA") == 0 && vezes[0] == 2);
    int clientes[4];
    CHECAR(clientes_na_rede(b, 2, clientes, 4) == 1 && clientes[0] == 1);
    barbearia_destruir(b);
}

int main(void) {
    struct { const char *nome; void (*f)(void); } testes[] = {
        {"AVL mantém altura logarítmica com inserção ordenada", teste_avl_altura_logaritmica},
        {"AVL: remoções preservam a ordem e o intervalo", teste_avl_remocao_mantem_ordem},
        {"Tabela hash redimensiona e mantém alfa <= 0,75", teste_hash_redimensiona},
        {"Grafo: BFS, DFS, Dijkstra e top-k", teste_grafo_bfs_dfs_dijkstra},
        {"Ordenações iguais ao qsort (crescente e decrescente)", teste_ordenacoes_iguais_ao_qsort},
        {"Merge sort é estável", teste_merge_estavel},
        {"Busca binária, limites e busca linear", teste_buscas},
        {"Colecao: CRUD e rejeição de chave duplicada", teste_colecao_crud},
        {"Colecao: índices consistentes após update/delete", teste_colecao_indices_consistentes},
        {"Barbearia: conflito de horário", teste_conflito_de_horario},
        {"Barbearia: remarcação e exclusão", teste_remarcacao_e_exclusao},
        {"Barbearia: grafos e recomendações", teste_grafos_da_barbearia},
    };
    int n = (int)(sizeof testes / sizeof testes[0]), ok = 0;
    for (int i = 0; i < n; i++) {
        falhas_teste = 0;
        testes[i].f();
        printf("[%s] %02d - %s\n", falhas_teste ? "FALHOU" : "  OK  ", i + 1, testes[i].nome);
        if (!falhas_teste) ok++;
    }
    printf("\n%d de %d testes passaram.\n", ok, n);
    return ok == n ? 0 : 1;
}
