/*
 * sistema.h - Sistema de Gestão de Barbearia / Salão de Beleza.
 *
 * Camada de aplicação: apenas declara as coleções, os índices e as
 * regras de negócio, reutilizando o núcleo do framework sem criar
 * nenhuma estrutura de dados nova.
 *
 * Convenção de retorno: 0 (ou id >= 1) = sucesso; -1 = erro, com a
 * mensagem disponível em b->erro.
 */
#ifndef SISTEMA_H
#define SISTEMA_H

#include "../framework/colecao.h"
#include "../framework/grafo.h"
#include "modelos.h"

typedef struct {
    Colecao *clientes;
    Colecao *profissionais;
    Colecao *servicos;
    Colecao *agendamentos;
    Grafo *atendimentos;      /* cliente -- profissional (peso = nº de atendimentos) */
    Grafo *combos;            /* serviço -- serviço (peso = vezes contratados juntos) */
    int proximo_agendamento;
    char erro[160];
} Barbearia;

Barbearia *barbearia_criar(void);
void barbearia_destruir(Barbearia *b);

/* ---- CREATE ---- */
int cadastrar_cliente(Barbearia *b, int id, const char *nome, const char *telefone, const char *email);
int cadastrar_profissional(Barbearia *b, int id, const char *nome, const char *especialidade);
int cadastrar_servico(Barbearia *b, const char *codigo, const char *nome, double preco, int duracao);
/* Retorna o id do agendamento ou -1 (conflito de horário, dado inválido...) */
int agendar(Barbearia *b, int cliente_id, int profissional_id,
            const char *const *servicos, int n_servicos, const char *inicio);

/* ---- UPDATE ---- */
int atualizar_telefone(Barbearia *b, int cliente_id, const char *telefone);
int remarcar(Barbearia *b, int agendamento_id, const char *novo_inicio);
int cancelar(Barbearia *b, int agendamento_id);
int concluir(Barbearia *b, int agendamento_id);   /* atualiza os grafos */

/* ---- DELETE ---- */
int remover_cliente(Barbearia *b, int cliente_id);

/* ---- READ / consultas ---- */
void agenda_do_dia(const Barbearia *b, const char *data, Vetor *saida);
void agenda_profissional(const Barbearia *b, int profissional_id, const char *data, Vetor *saida);
void clientes_por_prefixo(const Barbearia *b, const char *prefixo, Vetor *saida);

/* Relatório de faturamento no intervalo [de, ate] (datas AAAA-MM-DD).
 * Preenche ids/valores por profissional em ordem decrescente de valor
 * (merge sort). Retorna o número de profissionais no relatório. */
int faturamento(const Barbearia *b, const char *de, const char *ate,
                double *total, int *qtd, int *prof_ids, double *valores, int max);

/* ---- Recomendações (grafos) ---- */
int profissional_preferido(const Barbearia *b, int cliente_id, int *prof_id, int *atendimentos);
int servicos_relacionados(const Barbearia *b, const char *codigo, int k,
                          const char **codigos, int *vezes);
int clientes_na_rede(const Barbearia *b, int profissional_id, int *clientes, int max);

/* ---- utilidades de data ---- */
long minutos_desde_epoca(const char *data_hora);      /* "AAAA-MM-DD HH:MM" */
void hora_fim(const char *inicio, int duracao, char *buf); /* "HH:MM" */
int telefone_valido(const char *t);

#endif
