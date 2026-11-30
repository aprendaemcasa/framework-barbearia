/*
 * benchmark.c - Experimentos de desempenho do framework (seção 3 do relatório).
 *
 *  (i)   busca por chave: lista (linear) x árvore AVL x tabela hash
 *  (ii)  altura: BST simples x AVL com inserção em ordem crescente
 *  (iii) ordenação: insertion, heap, merge, quick e qsort (biblioteca C)
 *  (iv)  busca binária x busca linear em vetor ordenado
 *  (v)   cenário real: 100 mil agendamentos, 20 profissionais
 *
 * Compilar com otimização (-O2) e executar:  make bench
 * Os resultados também são gravados em resultados.csv.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "framework/avl.h"
#include "framework/bst.h"
#include "framework/busca.h"
#include "framework/colecao.h"
#include "framework/hash.h"
#include "framework/ordenacao.h"
#include "barbearia/modelos.h"

static FILE *csv;
static volatile long long sumidouro;     /* impede o compilador de descartar as buscas */

static double agora_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}

/* xorshift64 com semente fixa (2026): dados reproduzíveis */
static unsigned long long semente = 2026;
static unsigned long long aleatorio(void) {
    semente ^= semente << 13; semente ^= semente >> 7; semente ^= semente << 17;
    return semente;
}
static void embaralhar(int *v, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(aleatorio() % (unsigned long long)(i + 1));
        int t = v[i]; v[i] = v[j]; v[j] = t;
    }
}

/* ===================== (i) busca por chave ===================== */
typedef struct { int id; char nome[24]; } Registro;

static int cmp_reg_id(const void *e, const void *k) {
    int a = ((const Registro *)e)->id, b = *(const int *)k;
    return (a > b) - (a < b);
}

static void exp_busca_chave(void) {
    int tamanhos[] = {1000, 10000, 50000, 100000, 1000000};
    printf("\n(i) Busca por chave única - tempo médio por busca (ns)\n");
    printf("%10s %14s %10s %10s %7s %7s %7s\n", "n", "lista", "AVL", "hash", "alt.AVL", "alfa", "balde");
    fprintf(csv, "busca_chave,n,lista_ns,avl_ns,hash_ns,altura_avl,alfa,maior_balde\n");
    for (int t = 0; t < 5; t++) {
        int n = tamanhos[t];
        int *ids = malloc(sizeof(int) * (size_t)n);
        for (int i = 0; i < n; i++) ids[i] = i + 1;
        embaralhar(ids, n);
        Registro *regs = malloc(sizeof(Registro) * (size_t)n);
        void **lista = malloc(sizeof(void *) * (size_t)n);
        ArvoreAVL *avl = avl_criar();
        TabelaHash *hash = hash_criar(16);
        Valor zero = val_int(0);
        for (int i = 0; i < n; i++) {
            regs[i].id = ids[i];
            snprintf(regs[i].nome, sizeof regs[i].nome, "Cliente %d", ids[i]);
            lista[i] = &regs[i];
            Valor k = val_int(ids[i]);
            avl_inserir(avl, &k, &zero, &regs[i]);
            hash_inserir(hash, &k, &regs[i]);
        }
        int nq = 2000, nq_lin = n >= 50000 ? 200 : 2000;
        int *consultas = malloc(sizeof(int) * (size_t)nq);
        for (int i = 0; i < nq; i++) consultas[i] = (int)(aleatorio() % (unsigned long long)n) + 1;

        double melhor_lin = 1e300, melhor_avl = 1e300, melhor_hash = 1e300;
        for (int rep = 0; rep < 5; rep++) {
            double t0 = agora_ns();
            for (int q = 0; q < nq_lin; q++) sumidouro += busca_linear(lista, (size_t)n, &consultas[q], cmp_reg_id);
            double t1 = agora_ns();
            for (int q = 0; q < nq; q++) { Valor k = val_int(consultas[q]); sumidouro += (long long)(size_t)avl_buscar(avl, &k); }
            double t2 = agora_ns();
            for (int q = 0; q < nq; q++) { Valor k = val_int(consultas[q]); sumidouro += (long long)(size_t)hash_obter(hash, &k); }
            double t3 = agora_ns();
            if ((t1 - t0) / nq_lin < melhor_lin) melhor_lin = (t1 - t0) / nq_lin;
            if ((t2 - t1) / nq < melhor_avl) melhor_avl = (t2 - t1) / nq;
            if ((t3 - t2) / nq < melhor_hash) melhor_hash = (t3 - t2) / nq;
        }
        printf("%10d %14.1f %10.1f %10.1f %7d %7.2f %7zu\n", n, melhor_lin, melhor_avl, melhor_hash,
               avl_altura(avl), hash_fator_carga(hash), hash_maior_balde(hash));
        fprintf(csv, "busca_chave,%d,%.2f,%.2f,%.2f,%d,%.3f,%zu\n", n, melhor_lin, melhor_avl, melhor_hash,
                avl_altura(avl), hash_fator_carga(hash), hash_maior_balde(hash));
        free(consultas); avl_destruir(avl); hash_destruir(hash, NULL);
        free(lista); free(regs); free(ids);
    }
}

/* ===================== (ii) altura BST x AVL ===================== */
static void exp_altura(void) {
    int tamanhos[] = {100, 500, 1000, 2000, 5000, 10000};
    printf("\n(ii) Altura com inserção em ordem crescente\n%8s %12s %10s\n", "n", "BST simples", "AVL");
    fprintf(csv, "altura,n,bst,avl\n");
    for (int t = 0; t < 6; t++) {
        int n = tamanhos[t];
        ArvoreBST bst; bst_iniciar(&bst);
        ArvoreAVL *avl = avl_criar();
        Valor zero = val_int(0);
        for (int i = 1; i <= n; i++) {
            bst_inserir(&bst, i);
            Valor k = val_int(i);
            avl_inserir(avl, &k, &zero, NULL);
        }
        printf("%8d %12ld %10d\n", n, bst_altura(&bst), avl_altura(avl));
        fprintf(csv, "altura,%d,%ld,%d\n", n, bst_altura(&bst), avl_altura(avl));
        bst_liberar(&bst); avl_destruir(avl);
    }
}

/* ===================== (iii) ordenação ===================== */
static int cmp_valor(const void *a, const void *b) {
    double x = ((const Agendamento *)a)->valor, y = ((const Agendamento *)b)->valor;
    return (x > y) - (x < y);
}
static int cmp_valor_qsort(const void *a, const void *b) {
    return cmp_valor(*(void *const *)a, *(void *const *)b);
}

static void exp_ordenacao(void) {
    int tamanhos[] = {1000, 5000, 10000, 50000, 100000};
    const char *nomes[] = {"insertion", "heap", "merge", "quick", "qsort(C)"};
    AlgoritmoOrdenacao algs[] = {ORD_INSERTION, ORD_HEAP, ORD_MERGE, ORD_QUICK};
    printf("\n(iii) Ordenação por valor do atendimento (ms)\n%8s", "n");
    for (int a = 0; a < 5; a++) printf(" %11s", nomes[a]);
    printf("\n");
    fprintf(csv, "ordenacao,n,insertion_ms,heap_ms,merge_ms,quick_ms,qsort_ms\n");
    for (int t = 0; t < 5; t++) {
        int n = tamanhos[t];
        Agendamento *ags = calloc((size_t)n, sizeof(Agendamento));
        void **base = malloc(sizeof(void *) * (size_t)n), **v = malloc(sizeof(void *) * (size_t)n);
        for (int i = 0; i < n; i++) {
            ags[i].id = i + 1;
            ags[i].valor = 15.0 + (double)(aleatorio() % 20000) / 100.0;   /* R$ 15,00 a R$ 214,99 */
            base[i] = &ags[i];
        }
        double res[5];
        printf("%8d", n);
        fprintf(csv, "ordenacao,%d", n);
        for (int a = 0; a < 5; a++) {
            int reps = (a == 0 && n >= 50000) ? 1 : 3;
            double melhor = 1e300;
            for (int r = 0; r < reps; r++) {
                memcpy(v, base, sizeof(void *) * (size_t)n);
                double t0 = agora_ns();
                if (a < 4) ordenar(v, (size_t)n, cmp_valor, 0, algs[a]);
                else qsort(v, (size_t)n, sizeof(void *), cmp_valor_qsort);
                double dt = (agora_ns() - t0) / 1e6;
                if (dt < melhor) melhor = dt;
            }
            for (int i = 1; i < n; i++)                       /* confere a ordenação */
                if (cmp_valor(v[i - 1], v[i]) > 0) { printf("\nERRO: %s não ordenou\n", nomes[a]); exit(1); }
            res[a] = melhor;
            printf(" %11.2f", melhor);
            fprintf(csv, ",%.3f", melhor);
            fflush(stdout);
        }
        (void)res;
        printf("\n");
        fprintf(csv, "\n");
        free(ags); free(base); free(v);
    }
}

/* ===================== (iv) busca binária x linear ===================== */
static int cmp_int_chave(const void *e, const void *k) {
    int a = *(const int *)e, b = *(const int *)k;
    return (a > b) - (a < b);
}

static void exp_busca_binaria(void) {
    int tamanhos[] = {1000, 10000, 100000, 1000000};
    printf("\n(iv) Busca em vetor ordenado - tempo médio (ns)\n%10s %14s %10s %10s\n", "n", "linear", "binária", "ganho");
    fprintf(csv, "binaria,n,linear_ns,binaria_ns,ganho\n");
    for (int t = 0; t < 4; t++) {
        int n = tamanhos[t];
        int *dados = malloc(sizeof(int) * (size_t)n);
        void **v = malloc(sizeof(void *) * (size_t)n);
        for (int i = 0; i < n; i++) { dados[i] = 2 * i; v[i] = &dados[i]; }
        int nq = 2000, nq_lin = n >= 1000000 ? 100 : (n >= 100000 ? 200 : 2000);
        int *q = malloc(sizeof(int) * (size_t)nq);
        for (int i = 0; i < nq; i++) q[i] = 2 * (int)(aleatorio() % (unsigned long long)n);
        double ml = 1e300, mb = 1e300;
        for (int rep = 0; rep < 5; rep++) {
            double t0 = agora_ns();
            for (int i = 0; i < nq_lin; i++) sumidouro += busca_linear(v, (size_t)n, &q[i], cmp_int_chave);
            double t1 = agora_ns();
            for (int i = 0; i < nq; i++) sumidouro += busca_binaria(v, (size_t)n, &q[i], cmp_int_chave);
            double t2 = agora_ns();
            if ((t1 - t0) / nq_lin < ml) ml = (t1 - t0) / nq_lin;
            if ((t2 - t1) / nq < mb) mb = (t2 - t1) / nq;
        }
        printf("%10d %14.1f %10.1f %9.0fx\n", n, ml, mb, ml / mb);
        fprintf(csv, "binaria,%d,%.2f,%.2f,%.1f\n", n, ml, mb, ml / mb);
        free(dados); free(v); free(q);
    }
}

/* ===================== (v) cenário real ===================== */
static Valor ag_id(const void *r) { return val_int(((const Agendamento *)r)->id); }
static Valor ag_inicio(const void *r) { return val_texto(((const Agendamento *)r)->inicio); }
static Valor ag_prof_inicio(const void *r) {
    char buf[VALOR_TEXTO_MAX];
    snprintf(buf, sizeof buf, "%06d|%s", ((const Agendamento *)r)->profissional_id, ((const Agendamento *)r)->inicio);
    return val_texto(buf);
}

static const int DIAS_MES[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
static void data_do_dia(int dia_do_ano, char *buf) {   /* 0..364 -> "2026-MM-DD" */
    int m = 0;
    while (dia_do_ano >= DIAS_MES[m]) dia_do_ano -= DIAS_MES[m++];
    sprintf(buf, "2026-%02d-%02d", m + 1, dia_do_ano + 1);
}

static void exp_cenario_real(void) {
    enum { N = 100000, PROFS = 20 };
    DefIndice idx[] = {{"inicio", ag_inicio}, {"prof_inicio", ag_prof_inicio}};
    Colecao *c = colecao_criar("agendamentos", ag_id, idx, 2, NULL);
    Agendamento *ags = calloc(N, sizeof(Agendamento));
    for (int i = 0; i < N; i++) {
        char data[11];
        data_do_dia((int)(aleatorio() % 365), data);
        int slot = (int)(aleatorio() % 24);                    /* 08:00 a 19:30 */
        ags[i].id = i + 1;
        ags[i].cliente_id = (int)(aleatorio() % 5000) + 1;
        ags[i].profissional_id = (int)(aleatorio() % PROFS) + 1;
        snprintf(ags[i].inicio, sizeof ags[i].inicio, "%s %02d:%02d", data, 8 + slot / 2, (slot % 2) * 30);
        ags[i].duracao = 30;
        ags[i].valor = 35;
    }
    double t0 = agora_ns();
    for (int i = 0; i < N; i++) colecao_inserir(c, &ags[i]);
    double ins = (agora_ns() - t0) / N;

    /* consultas: agenda de um profissional em um dia */
    enum { NQ = 2000, NQ_SCAN = 50 };
    static int qprof[NQ]; static char qdata[NQ][11];
    for (int i = 0; i < NQ; i++) {
        qprof[i] = (int)(aleatorio() % PROFS) + 1;
        data_do_dia((int)(aleatorio() % 365), qdata[i]);
    }
    Vetor v; vetor_iniciar(&v);
    double melhor_idx = 1e300, melhor_scan = 1e300;
    long total_encontrado = 0;
    for (int rep = 0; rep < 5; rep++) {
        total_encontrado = 0;
        t0 = agora_ns();
        for (int i = 0; i < NQ; i++) {
            char lo[VALOR_TEXTO_MAX], hi[VALOR_TEXTO_MAX];
            snprintf(lo, sizeof lo, "%06d|%.10s", qprof[i], qdata[i]);
            snprintf(hi, sizeof hi, "%06d|%.10s\xff", qprof[i], qdata[i]);
            vetor_limpar(&v);
            colecao_buscar_intervalo(c, "prof_inicio", val_texto(lo), val_texto(hi), &v);
            total_encontrado += (long)v.tam;
        }
        double dt = (agora_ns() - t0) / NQ;
        if (dt < melhor_idx) melhor_idx = dt;
    }
    /* varredura completa: percorre todos os registros da coleção */
    Vetor todos; vetor_iniciar(&todos);
    colecao_todos(c, &todos);
    long conf_scan = 0;
    for (int rep = 0; rep < 3; rep++) {
        conf_scan = 0;
        t0 = agora_ns();
        for (int i = 0; i < NQ_SCAN; i++) {
            vetor_limpar(&v);
            for (size_t j = 0; j < todos.tam; j++) {
                Agendamento *a = todos.itens[j];
                if (a->profissional_id == qprof[i] && strncmp(a->inicio, qdata[i], 10) == 0)
                    vetor_add(&v, a);
            }
            conf_scan += (long)v.tam;
        }
        double dt = (agora_ns() - t0) / NQ_SCAN;
        if (dt < melhor_scan) melhor_scan = dt;
    }
    /* remoção de 10 mil agendamentos aleatórios */
    int *ordem = malloc(sizeof(int) * N);
    for (int i = 0; i < N; i++) ordem[i] = i + 1;
    embaralhar(ordem, N);
    t0 = agora_ns();
    for (int i = 0; i < 10000; i++) colecao_remover(c, val_int(ordem[i]));
    double rem = (agora_ns() - t0) / 10000;

    double media = (double)total_encontrado / NQ;
    printf("\n(v) Cenário real: %d agendamentos, %d profissionais\n", N, PROFS);
    printf("  Inserção (hash + 2 índices AVL)        %10.2f µs\n", ins / 1000);
    printf("  Agenda prof./dia - intervalo na AVL    %10.2f µs  (média de %.1f atendimentos)\n", melhor_idx / 1000, media);
    printf("  Agenda prof./dia - varredura completa  %10.2f µs\n", melhor_scan / 1000);
    printf("  Ganho do índice                        %10.0fx\n", melhor_scan / melhor_idx);
    printf("  Remoção (hash + índices)               %10.2f µs\n", rem / 1000);
    printf("  Altura do índice composto: %d\n", avl_altura(colecao_indice(c, "prof_inicio")));
    fprintf(csv, "cenario,insercao_us,intervalo_us,varredura_us,remocao_us,media_resultados\n");
    fprintf(csv, "cenario,%.3f,%.3f,%.3f,%.3f,%.2f\n", ins / 1000, melhor_idx / 1000, melhor_scan / 1000, rem / 1000, media);
    (void)conf_scan;
    free(ordem); vetor_liberar(&v); vetor_liberar(&todos);
    colecao_destruir(c); free(ags);
}

int main(void) {
    csv = fopen("resultados.csv", "w");
    if (!csv) { perror("resultados.csv"); return 1; }
    printf("Benchmark do framework (semente 2026)\n");
    exp_busca_chave();
    exp_altura();
    exp_ordenacao();
    exp_busca_binaria();
    exp_cenario_real();
    fclose(csv);
    printf("\nResultados gravados em resultados.csv (soma de controle %lld)\n", (long long)(sumidouro & 0xFFFF));
    return 0;
}
