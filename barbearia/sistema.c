/* sistema.c - Regras de negócio da barbearia sobre o framework. */
#include "sistema.h"
#include "../framework/ordenacao.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *status_texto(StatusAgendamento s) {
    switch (s) {
    case AGENDADO: return "agendado";
    case CONCLUIDO: return "concluido";
    default: return "cancelado";
    }
}

static int falhar(Barbearia *b, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b->erro, sizeof b->erro, fmt, ap);
    va_end(ap);
    return -1;
}

/* ================= Extratores (campos -> Valor) ================= */
static Valor cli_id(const void *r)     { return val_int(((const Cliente *)r)->id); }
static Valor cli_nome(const void *r)   { return val_texto(((const Cliente *)r)->nome); }
static Valor cli_tel(const void *r)    { return val_texto(((const Cliente *)r)->telefone); }

static Valor prof_id(const void *r)    { return val_int(((const Profissional *)r)->id); }
static Valor prof_nome(const void *r)  { return val_texto(((const Profissional *)r)->nome); }
static Valor prof_esp(const void *r)   { return val_texto(((const Profissional *)r)->especialidade); }

static Valor serv_cod(const void *r)   { return val_texto(((const Servico *)r)->codigo); }
static Valor serv_preco(const void *r) { return val_real(((const Servico *)r)->preco); }

static Valor ag_id(const void *r)      { return val_int(((const Agendamento *)r)->id); }
static Valor ag_inicio(const void *r)  { return val_texto(((const Agendamento *)r)->inicio); }
static Valor ag_cliente(const void *r) { return val_int(((const Agendamento *)r)->cliente_id); }
static Valor ag_status(const void *r)  { return val_int(((const Agendamento *)r)->status); }
static Valor ag_data(const void *r) {
    Valor v = val_texto(((const Agendamento *)r)->inicio);
    v.s[10] = '\0';                              /* "AAAA-MM-DD" */
    return v;
}
/* Chave composta (profissional, início): "000003|2026-11-30 08:00".
 * O zero à esquerda garante que a ordem de texto seja a ordem numérica. */
static Valor ag_prof_inicio(const void *r) {
    const Agendamento *a = r;
    char buf[VALOR_TEXTO_MAX];
    snprintf(buf, sizeof buf, "%06d|%s", a->profissional_id, a->inicio);
    return val_texto(buf);
}

Barbearia *barbearia_criar(void) {
    Barbearia *b = calloc(1, sizeof *b);
    DefIndice ic[] = {{"nome", cli_nome}, {"telefone", cli_tel}};
    DefIndice ip[] = {{"nome", prof_nome}, {"especialidade", prof_esp}};
    DefIndice is[] = {{"preco", serv_preco}};
    DefIndice ia[] = {{"inicio", ag_inicio}, {"data", ag_data}, {"cliente", ag_cliente},
                      {"prof_inicio", ag_prof_inicio}, {"status", ag_status}};
    b->clientes      = colecao_criar("clientes", cli_id, ic, 2, free);
    b->profissionais = colecao_criar("profissionais", prof_id, ip, 2, free);
    b->servicos      = colecao_criar("servicos", serv_cod, is, 1, free);
    b->agendamentos  = colecao_criar("agendamentos", ag_id, ia, 5, free);
    b->atendimentos  = grafo_criar();
    b->combos        = grafo_criar();
    b->proximo_agendamento = 1;
    return b;
}

void barbearia_destruir(Barbearia *b) {
    if (!b) return;
    colecao_destruir(b->clientes);
    colecao_destruir(b->profissionais);
    colecao_destruir(b->servicos);
    colecao_destruir(b->agendamentos);
    grafo_destruir(b->atendimentos);
    grafo_destruir(b->combos);
    free(b);
}

/* ================= Utilidades de data ================= */
/* Dias desde 1970-01-01 (algoritmo "days from civil", H. Hinnant). */
static long dias_civis(int a, int m, int d) {
    a -= m <= 2;
    long era = (a >= 0 ? a : a - 399) / 400;
    long aoe = a - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = aoe * 365 + aoe / 4 - aoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static int data_hora_valida(const char *s) {
    int a, m, d, h, mi;
    if (!s || strlen(s) != 16) return 0;
    if (sscanf(s, "%4d-%2d-%2d %2d:%2d", &a, &m, &d, &h, &mi) != 5) return 0;
    return m >= 1 && m <= 12 && d >= 1 && d <= 31 && h >= 0 && h < 24 && mi >= 0 && mi < 60;
}

long minutos_desde_epoca(const char *s) {
    int a, m, d, h, mi;
    sscanf(s, "%4d-%2d-%2d %2d:%2d", &a, &m, &d, &h, &mi);
    return dias_civis(a, m, d) * 1440L + h * 60L + mi;
}

void hora_fim(const char *inicio, int duracao, char *buf) {
    long t = minutos_desde_epoca(inicio) + duracao;
    long no_dia = ((t % 1440) + 1440) % 1440;
    sprintf(buf, "%02ld:%02ld", no_dia / 60, no_dia % 60);
}

/* Telefone no padrão (99) 99999-9999 */
int telefone_valido(const char *t) {
    const char *mascara = "(##) #####-####";
    if (!t || strlen(t) != strlen(mascara)) return 0;
    for (size_t i = 0; mascara[i]; i++) {
        if (mascara[i] == '#') { if (!isdigit((unsigned char)t[i])) return 0; }
        else if (t[i] != mascara[i]) return 0;
    }
    return 1;
}

/* ================= CREATE ================= */
int cadastrar_cliente(Barbearia *b, int id, const char *nome, const char *telefone, const char *email) {
    if (!nome || !*nome) return falhar(b, "Nome do cliente obrigatório");
    if (!telefone_valido(telefone)) return falhar(b, "Telefone inválido: %s", telefone);
    Cliente *c = calloc(1, sizeof *c);
    c->id = id;
    snprintf(c->nome, sizeof c->nome, "%s", nome);
    snprintf(c->telefone, sizeof c->telefone, "%s", telefone);
    snprintf(c->email, sizeof c->email, "%s", email ? email : "");
    if (colecao_inserir(b->clientes, c) < 0) { free(c); return falhar(b, "Cliente #%d já existe", id); }
    return 0;
}

int cadastrar_profissional(Barbearia *b, int id, const char *nome, const char *especialidade) {
    Profissional *p = calloc(1, sizeof *p);
    p->id = id;
    snprintf(p->nome, sizeof p->nome, "%s", nome);
    snprintf(p->especialidade, sizeof p->especialidade, "%s", especialidade);
    if (colecao_inserir(b->profissionais, p) < 0) { free(p); return falhar(b, "Profissional #%d já existe", id); }
    return 0;
}

int cadastrar_servico(Barbearia *b, const char *codigo, const char *nome, double preco, int duracao) {
    if (preco < 0 || duracao <= 0) return falhar(b, "Preço/duração inválidos");
    Servico *s = calloc(1, sizeof *s);
    snprintf(s->codigo, sizeof s->codigo, "%s", codigo);
    snprintf(s->nome, sizeof s->nome, "%s", nome);
    s->preco = preco; s->duracao = duracao;
    if (colecao_inserir(b->servicos, s) < 0) { free(s); return falhar(b, "Serviço %s já existe", codigo); }
    return 0;
}

/* Verifica sobreposição consultando SOMENTE os atendimentos do
 * profissional naquele dia (intervalo no índice composto da AVL):
 * O(log n + k) em vez de percorrer todos os agendamentos. */
static int verificar_conflito(Barbearia *b, int prof, const char *inicio, int duracao, int ignorar_id) {
    char lo[VALOR_TEXTO_MAX], hi[VALOR_TEXTO_MAX];
    snprintf(lo, sizeof lo, "%06d|%.10s", prof, inicio);
    snprintf(hi, sizeof hi, "%06d|%.10s\xff", prof, inicio);
    Vetor v; vetor_iniciar(&v);
    colecao_buscar_intervalo(b->agendamentos, "prof_inicio", val_texto(lo), val_texto(hi), &v);
    long ini1 = minutos_desde_epoca(inicio), fim1 = ini1 + duracao;
    int conflito = 0;
    for (size_t i = 0; i < v.tam && !conflito; i++) {
        Agendamento *a = v.itens[i];
        if (a->id == ignorar_id || a->status == CANCELADO) continue;
        long ini2 = minutos_desde_epoca(a->inicio), fim2 = ini2 + a->duracao;
        if (ini1 < fim2 && ini2 < fim1) {          /* intervalos se sobrepõem */
            char f[6]; hora_fim(a->inicio, a->duracao, f);
            falhar(b, "Horário indisponível: conflito com agendamento #%d (%.5s - %s)",
                   a->id, a->inicio + 11, f);
            conflito = 1;
        }
    }
    vetor_liberar(&v);
    return conflito;
}

int agendar(Barbearia *b, int cliente_id, int profissional_id,
            const char *const *servicos, int n_servicos, const char *inicio) {
    if (!colecao_obter(b->clientes, val_int(cliente_id)))
        return falhar(b, "Cliente #%d não encontrado", cliente_id);
    if (!colecao_obter(b->profissionais, val_int(profissional_id)))
        return falhar(b, "Profissional #%d não encontrado", profissional_id);
    if (n_servicos < 1 || n_servicos > MAX_SERVICOS_AG)
        return falhar(b, "Informe de 1 a %d serviços", MAX_SERVICOS_AG);
    if (!data_hora_valida(inicio)) return falhar(b, "Data/hora inválida: %s", inicio);

    Agendamento *a = calloc(1, sizeof *a);
    for (int i = 0; i < n_servicos; i++) {        /* duração e valor automáticos */
        Servico *s = colecao_obter(b->servicos, val_texto(servicos[i]));
        if (!s) { free(a); return falhar(b, "Serviço %s não encontrado", servicos[i]); }
        snprintf(a->servicos[i], TAM_CODIGO, "%s", s->codigo);
        a->duracao += s->duracao;
        a->valor += s->preco;
    }
    a->n_servicos = n_servicos;
    if (verificar_conflito(b, profissional_id, inicio, a->duracao, 0)) { free(a); return -1; }
    a->id = b->proximo_agendamento++;
    a->cliente_id = cliente_id;
    a->profissional_id = profissional_id;
    snprintf(a->inicio, sizeof a->inicio, "%s", inicio);
    a->status = AGENDADO;
    colecao_inserir(b->agendamentos, a);
    return a->id;
}

/* ================= UPDATE ================= */
static void alterar_telefone(void *r, const void *ctx) {
    snprintf(((Cliente *)r)->telefone, sizeof ((Cliente *)r)->telefone, "%s", (const char *)ctx);
}
static void alterar_inicio(void *r, const void *ctx) {
    snprintf(((Agendamento *)r)->inicio, sizeof ((Agendamento *)r)->inicio, "%s", (const char *)ctx);
}
static void alterar_status(void *r, const void *ctx) {
    ((Agendamento *)r)->status = *(const StatusAgendamento *)ctx;
}

int atualizar_telefone(Barbearia *b, int cliente_id, const char *telefone) {
    if (!telefone_valido(telefone)) return falhar(b, "Telefone inválido: %s", telefone);
    if (colecao_atualizar(b->clientes, val_int(cliente_id), alterar_telefone, telefone) < 0)
        return falhar(b, "Cliente #%d não encontrado", cliente_id);
    return 0;
}

int remarcar(Barbearia *b, int id, const char *novo_inicio) {
    Agendamento *a = colecao_obter(b->agendamentos, val_int(id));
    if (!a) return falhar(b, "Agendamento #%d não encontrado", id);
    if (a->status != AGENDADO) return falhar(b, "Agendamento #%d não está em aberto", id);
    if (!data_hora_valida(novo_inicio)) return falhar(b, "Data/hora inválida: %s", novo_inicio);
    if (verificar_conflito(b, a->profissional_id, novo_inicio, a->duracao, id)) return -1;
    colecao_atualizar(b->agendamentos, val_int(id), alterar_inicio, novo_inicio);  /* reindexa */
    return 0;
}

int cancelar(Barbearia *b, int id) {
    Agendamento *a = colecao_obter(b->agendamentos, val_int(id));
    if (!a) return falhar(b, "Agendamento #%d não encontrado", id);
    if (a->status != AGENDADO) return falhar(b, "Agendamento #%d não está em aberto", id);
    StatusAgendamento s = CANCELADO;
    colecao_atualizar(b->agendamentos, val_int(id), alterar_status, &s);
    return 0;
}

int concluir(Barbearia *b, int id) {
    Agendamento *a = colecao_obter(b->agendamentos, val_int(id));
    if (!a) return falhar(b, "Agendamento #%d não encontrado", id);
    if (a->status != AGENDADO) return falhar(b, "Agendamento #%d não está em aberto", id);
    StatusAgendamento s = CONCLUIDO;
    colecao_atualizar(b->agendamentos, val_int(id), alterar_status, &s);
    /* grafo de atendimentos: cliente -- profissional */
    char c[16], p[16];
    snprintf(c, sizeof c, "C:%d", a->cliente_id);
    snprintf(p, sizeof p, "P:%d", a->profissional_id);
    grafo_somar_aresta(b->atendimentos, c, p, 1);
    /* grafo de serviços: cada par contratado junto ganha +1 */
    for (int i = 0; i < a->n_servicos; i++) {
        grafo_vertice(b->combos, a->servicos[i]);
        for (int j = i + 1; j < a->n_servicos; j++)
            grafo_somar_aresta(b->combos, a->servicos[i], a->servicos[j], 1);
    }
    return 0;
}

/* ================= DELETE ================= */
int remover_cliente(Barbearia *b, int cliente_id) {
    if (!colecao_obter(b->clientes, val_int(cliente_id)))
        return falhar(b, "Cliente #%d não encontrado", cliente_id);
    Vetor v; vetor_iniciar(&v);
    colecao_buscar_por(b->agendamentos, "cliente", val_int(cliente_id), &v);
    int abertos = 0;
    for (size_t i = 0; i < v.tam; i++)
        if (((Agendamento *)v.itens[i])->status == AGENDADO) abertos++;
    vetor_liberar(&v);
    if (abertos) return falhar(b, "Cliente #%d possui %d agendamento(s) em aberto", cliente_id, abertos);
    colecao_remover(b->clientes, val_int(cliente_id));
    return 0;
}

/* ================= READ / consultas ================= */
void agenda_do_dia(const Barbearia *b, const char *data, Vetor *saida) {
    char lo[32], hi[32];
    snprintf(lo, sizeof lo, "%.10s 00:00", data);
    snprintf(hi, sizeof hi, "%.10s 23:59", data);
    colecao_buscar_intervalo(b->agendamentos, "inicio", val_texto(lo), val_texto(hi), saida);
}

void agenda_profissional(const Barbearia *b, int prof, const char *data, Vetor *saida) {
    char lo[VALOR_TEXTO_MAX], hi[VALOR_TEXTO_MAX];
    snprintf(lo, sizeof lo, "%06d|%.10s", prof, data);
    snprintf(hi, sizeof hi, "%06d|%.10s\xff", prof, data);
    colecao_buscar_intervalo(b->agendamentos, "prof_inicio", val_texto(lo), val_texto(hi), saida);
}

void clientes_por_prefixo(const Barbearia *b, const char *prefixo, Vetor *saida) {
    colecao_buscar_prefixo(b->clientes, "nome", prefixo, saida);
}

typedef struct { int prof; double valor; } Parcial;
static int cmp_parcial(const void *x, const void *y) {
    double a = ((const Parcial *)x)->valor, c = ((const Parcial *)y)->valor;
    return (a > c) - (a < c);
}

int faturamento(const Barbearia *b, const char *de, const char *ate,
                double *total, int *qtd, int *prof_ids, double *valores, int max) {
    char lo[32], hi[32];
    snprintf(lo, sizeof lo, "%.10s 00:00", de);
    snprintf(hi, sizeof hi, "%.10s 23:59", ate);
    Vetor v; vetor_iniciar(&v);
    colecao_buscar_intervalo(b->agendamentos, "inicio", val_texto(lo), val_texto(hi), &v);
    TabelaHash *por_prof = hash_criar(16);        /* agrega por profissional */
    Vetor parciais; vetor_iniciar(&parciais);
    *total = 0; *qtd = 0;
    for (size_t i = 0; i < v.tam; i++) {
        Agendamento *a = v.itens[i];
        if (a->status == CANCELADO) continue;
        *total += a->valor; (*qtd)++;
        Valor k = val_int(a->profissional_id);
        Parcial *p = hash_obter(por_prof, &k);
        if (!p) {
            p = calloc(1, sizeof *p); p->prof = a->profissional_id;
            hash_inserir(por_prof, &k, p);
            vetor_add(&parciais, p);
        }
        p->valor += a->valor;
    }
    merge_sort(parciais.itens, parciais.tam, cmp_parcial, 1);   /* decrescente */
    int n = 0;
    for (size_t i = 0; i < parciais.tam && n < max; i++, n++) {
        prof_ids[n] = ((Parcial *)parciais.itens[i])->prof;
        valores[n] = ((Parcial *)parciais.itens[i])->valor;
    }
    hash_destruir(por_prof, free);
    vetor_liberar(&parciais);
    vetor_liberar(&v);
    return n;
}

/* ================= Recomendações ================= */
int profissional_preferido(const Barbearia *b, int cliente_id, int *prof, int *atendimentos) {
    char c[16]; int viz; double peso;
    snprintf(c, sizeof c, "C:%d", cliente_id);
    if (grafo_top_k(b->atendimentos, c, 1, "P:", &viz, &peso) == 0) return -1;
    *prof = atoi(grafo_rotulo(b->atendimentos, viz) + 2);
    *atendimentos = (int)peso;
    return 0;
}

int servicos_relacionados(const Barbearia *b, const char *codigo, int k,
                          const char **codigos, int *vezes) {
    int viz[32]; double pesos[32];
    if (k > 32) k = 32;
    int n = grafo_top_k(b->combos, codigo, k, NULL, viz, pesos);
    for (int i = 0; i < n; i++) {
        codigos[i] = grafo_rotulo(b->combos, viz[i]);
        vezes[i] = (int)pesos[i];
    }
    return n;
}

int clientes_na_rede(const Barbearia *b, int prof, int *clientes, int max) {
    char p[16];
    snprintf(p, sizeof p, "P:%d", prof);
    const Grafo *g = b->atendimentos;
    if (g->n == 0) return 0;
    int *ordem = malloc(sizeof(int) * (size_t)g->n);
    int total = grafo_bfs(g, p, ordem), n = 0;
    for (int i = 0; i < total && n < max; i++) {
        const char *r = grafo_rotulo(g, ordem[i]);
        if (r[0] == 'C') clientes[n++] = atoi(r + 2);
    }
    free(ordem);
    return n;
}
