/*
 * main.c - Demonstração do Sistema de Gestão de Barbearia / Salão de
 * Beleza construído sobre o framework de coleções.
 *
 * Compilar e executar:  make && ./demo
 */
#include <stdio.h>
#include <string.h>
#include "barbearia/sistema.h"
#include "framework/busca.h"
#include "framework/ordenacao.h"

/* Imprime texto UTF-8 alinhado à esquerda em 'largura' colunas
 * (printf("%-14s") conta bytes, e não caracteres acentuados). */
static void col(const char *s, int largura) {
    int chars = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) chars++;
    printf("%s", s);
    for (int i = chars; i < largura; i++) putchar(' ');
}

static void titulo(const char *t) { printf("\n%s\n", t); }

static const char *nome_cliente(Barbearia *b, int id) {
    Cliente *c = colecao_obter(b->clientes, val_int(id));
    return c ? c->nome : "?";
}
static const char *nome_prof(Barbearia *b, int id) {
    Profissional *p = colecao_obter(b->profissionais, val_int(id));
    return p ? p->nome : "?";
}

static void imprimir_agendamento(Barbearia *b, const Agendamento *a) {
    char fim[6], servs[64] = "";
    hora_fim(a->inicio, a->duracao, fim);
    for (int i = 0; i < a->n_servicos; i++) {
        if (i) strcat(servs, "+");
        strcat(servs, a->servicos[i]);
    }
    printf("  %.5s-%s ", a->inicio + 11, fim);
    col(nome_prof(b, a->profissional_id), 15);
    col(nome_cliente(b, a->cliente_id), 14);
    col(servs, 18);
    printf("R$ %7.2f  %s\n", a->valor, status_texto(a->status));
}

/* comparadores usados com o quick sort e a busca binária */
static int cmp_duracao_nome(const void *x, const void *y) {
    const Servico *a = x, *c = y;
    if (a->duracao != c->duracao) return a->duracao - c->duracao;
    return strcmp(a->nome, c->nome);
}
static int cmp_duracao_chave(const void *elem, const void *chave) {
    return ((const Servico *)elem)->duracao - *(const int *)chave;
}

static void verificar(Barbearia *b, int r, const char *rotulo) {
    if (r < 0) printf("  %s -> %s\n", rotulo, b->erro);
}

int main(void) {
    Barbearia *b = barbearia_criar();
    Vetor v; vetor_iniciar(&v);

    printf("=== Sistema de Gestão de Barbearia / Salão de Beleza (framework em C) ===\n");

    /* ---------------- CREATE ---------------- */
    cadastrar_servico(b, "CORTE", "Corte de cabelo", 35.0, 30);
    cadastrar_servico(b, "BARBA", "Barba completa", 25.0, 20);
    cadastrar_servico(b, "SOBR", "Design de sobrancelha", 15.0, 15);
    cadastrar_servico(b, "PROG", "Escova progressiva", 120.0, 90);
    cadastrar_servico(b, "HIDR", "Hidratação capilar", 45.0, 40);
    cadastrar_servico(b, "MANI", "Manicure", 30.0, 40);
    cadastrar_servico(b, "PEDI", "Pedicure", 35.0, 45);
    cadastrar_servico(b, "PIGM", "Pigmentação de barba", 40.0, 30);

    cadastrar_profissional(b, 1, "Carlos Lima", "Barbeiro");
    cadastrar_profissional(b, 2, "Juliana Rocha", "Cabeleireira");
    cadastrar_profissional(b, 3, "Patrícia Melo", "Manicure");

    cadastrar_cliente(b, 1, "Rafael Costa", "(99) 98111-2233", "rafael@email.com");
    cadastrar_cliente(b, 2, "Ana Beatriz", "(99) 98222-3344", "ana.b@email.com");
    cadastrar_cliente(b, 3, "Bruno Alves", "(99) 98333-4455", "bruno@email.com");
    cadastrar_cliente(b, 4, "Diego Santos", "(99) 98444-5566", "diego@email.com");
    cadastrar_cliente(b, 5, "Camila Dias", "(99) 98555-6677", "camila@email.com");
    cadastrar_cliente(b, 6, "Ana Clara", "(99) 98666-7788", "ana.c@email.com");

    titulo("[CREATE] Cadastros");
    printf("  %zu serviços, %zu profissionais, %zu clientes\n",
           colecao_tamanho(b->servicos), colecao_tamanho(b->profissionais),
           colecao_tamanho(b->clientes));
    verificar(b, cadastrar_cliente(b, 1, "Rafael Duplicado", "(99) 98000-0000", ""), "Chave duplicada");
    verificar(b, cadastrar_cliente(b, 9, "Pedro", "9999-0000", ""), "Dado inválido");

    const char *corte_barba[] = {"CORTE", "BARBA"};
    const char *prog[] = {"PROG"};
    const char *corte[] = {"CORTE"};
    const char *mani_pedi[] = {"MANI", "PEDI"};
    const char *completo[] = {"CORTE", "BARBA", "SOBR"};
    const char *hidr[] = {"HIDR"};
    const char *mani[] = {"MANI"};

    agendar(b, 1, 1, corte_barba, 2, "2026-11-30 08:00");   /* #1 */
    agendar(b, 2, 2, prog, 1, "2026-11-30 08:30");          /* #2 */
    agendar(b, 3, 1, corte, 1, "2026-11-30 09:00");         /* #3 */
    agendar(b, 6, 3, mani_pedi, 2, "2026-11-30 09:00");     /* #4 */
    agendar(b, 4, 1, completo, 3, "2026-11-30 10:30");      /* #5 (será remarcado) */
    agendar(b, 5, 2, hidr, 1, "2026-11-30 10:30");          /* #6 */
    agendar(b, 1, 1, corte_barba, 2, "2026-11-23 14:00");   /* #7 (semana anterior) */
    agendar(b, 3, 1, corte_barba, 2, "2026-12-05 09:00");   /* #8 */
    agendar(b, 5, 3, mani, 1, "2026-12-02 15:00");          /* #9 (será cancelado) */
    printf("  %zu agendamentos registrados\n", colecao_tamanho(b->agendamentos));

    titulo("Tentativa de agendamento em horário ocupado");
    if (agendar(b, 3, 1, corte, 1, "2026-11-30 08:20") < 0)
        printf("  Bloqueado -> %s\n", b->erro);

    /* ---------------- UPDATE ---------------- */
    titulo("[UPDATE] Atualizações");
    if (atualizar_telefone(b, 4, "(99) 99444-0000") == 0)
        printf("  Telefone de Diego atualizado: %s\n",
               ((Cliente *)colecao_obter(b->clientes, val_int(4)))->telefone);
    if (remarcar(b, 5, "2026-11-30 10:00") == 0)
        printf("  Agendamento #5 remarcado para 10:00 (índices reindexados)\n");
    if (cancelar(b, 9) == 0) printf("  Agendamento #9 cancelado\n");
    concluir(b, 7); concluir(b, 1); concluir(b, 3); concluir(b, 5);
    printf("  Agendamentos #7, #1, #3 e #5 concluídos (grafos atualizados)\n");

    /* ---------------- READ ---------------- */
    titulo("Agenda de 30/11/2026 (intervalo na árvore AVL)");
    vetor_limpar(&v);
    agenda_do_dia(b, "2026-11-30", &v);
    for (size_t i = 0; i < v.tam; i++) imprimir_agendamento(b, v.itens[i]);

    titulo("Agenda de Carlos Lima em 30/11 (índice composto profissional + horário)");
    vetor_limpar(&v);
    agenda_profissional(b, 1, "2026-11-30", &v);
    for (size_t i = 0; i < v.tam; i++) imprimir_agendamento(b, v.itens[i]);

    titulo("Busca por prefixo do nome 'Ana' (índice AVL)");
    vetor_limpar(&v);
    clientes_por_prefixo(b, "Ana", &v);
    for (size_t i = 0; i < v.tam; i++) {
        Cliente *c = v.itens[i];
        printf("  #%d %s - %s\n", c->id, c->nome, c->telefone);
    }

    titulo("Busca por chave (tabela hash): serviço 'HIDR'");
    Servico *s = colecao_obter(b->servicos, val_texto("HIDR"));
    if (s) printf("  %s - R$ %.2f - %d min\n", s->nome, s->preco, s->duracao);

    titulo("Serviços entre R$ 30 e R$ 45 (intervalo no índice de preço)");
    vetor_limpar(&v);
    colecao_buscar_intervalo(b->servicos, "preco", val_real(30), val_real(45), &v);
    for (size_t i = 0; i < v.tam; i++) {
        Servico *x = v.itens[i];
        printf("  R$ %6.2f  %s\n", x->preco, x->nome);
    }

    titulo("Clientes em ordem alfabética (percurso in-order da AVL)");
    vetor_limpar(&v);
    colecao_listar(b->clientes, "nome", 0, &v);
    for (size_t i = 0; i < v.tam; i++) printf("  %s\n", ((Cliente *)v.itens[i])->nome);

    titulo("Serviços por duração - quick sort + busca binária (40 min)");
    vetor_limpar(&v);
    colecao_listar_ordenado(b->servicos, cmp_duracao_nome, 0, ORD_QUICK, &v);
    int alvo = 40;
    size_t ini = busca_limite_inferior(v.itens, v.tam, &alvo, cmp_duracao_chave);
    size_t fim = busca_limite_superior(v.itens, v.tam, &alvo, cmp_duracao_chave);
    printf("  %d min -> [", alvo);
    for (size_t i = ini; i < fim; i++)
        printf("%s'%s'", i > ini ? ", " : "", ((Servico *)v.itens[i])->nome);
    printf("]\n");

    /* ---------------- DELETE ---------------- */
    titulo("[DELETE] Exclusões");
    verificar(b, remover_cliente(b, 3), "Remover Bruno");
    cadastrar_cliente(b, 7, "Cliente Teste", "(99) 98777-8899", "");
    if (remover_cliente(b, 7) == 0)
        printf("  Cliente #7 removido; total de clientes: %zu\n", colecao_tamanho(b->clientes));

    /* ---------------- Relatórios ---------------- */
    titulo("Relatórios");
    double total; int qtd, ids[8]; double valores[8];
    int n = faturamento(b, "2026-11-01", "2026-12-31", &total, &qtd, ids, valores, 8);
    printf("  Faturamento nov-dez: R$ %.2f em %d atendimentos\n", total, qtd);
    for (int i = 0; i < n; i++) {
        printf("   ");
        col(nome_prof(b, ids[i]), 15);
        printf(" R$ %7.2f\n", valores[i]);
    }

    /* ---------------- Grafos ---------------- */
    titulo("Recomendações (grafo)");
    int prof, at;
    if (profissional_preferido(b, 1, &prof, &at) == 0)
        printf("  Profissional preferido de Rafael: %s (%d atendimentos)\n", nome_prof(b, prof), at);
    const char *cods[4]; int vezes[4];
    int k = servicos_relacionados(b, "CORTE", 3, cods, vezes);
    printf("  Quem faz CORTE também costuma levar: [");
    for (int i = 0; i < k; i++) {
        Servico *x = colecao_obter(b->servicos, val_texto(cods[i]));
        printf("%s('%s', %d)", i ? ", " : "", x ? x->nome : cods[i], vezes[i]);
    }
    printf("]\n");
    int clientes[16];
    int nc = clientes_na_rede(b, 1, clientes, 16);
    printf("  Clientes na rede do Carlos (BFS): [");
    for (int i = 0; i < nc; i++) printf("%s'%s'", i ? ", " : "", nome_cliente(b, clientes[i]));
    printf("]\n");

    vetor_liberar(&v);
    barbearia_destruir(b);
    return 0;
}
