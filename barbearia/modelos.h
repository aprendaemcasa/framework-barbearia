/*
 * modelos.h - Entidades do domínio da barbearia / salão de beleza.
 */
#ifndef MODELOS_H
#define MODELOS_H

#define MAX_SERVICOS_AG 6
#define TAM_CODIGO 12

typedef struct {
    int id;
    char nome[60];
    char telefone[20];        /* formato (99) 99999-9999 */
    char email[60];
} Cliente;

typedef struct {
    int id;
    char nome[60];
    char especialidade[40];
} Profissional;

typedef struct {
    char codigo[TAM_CODIGO];  /* ex.: "CORTE" */
    char nome[60];
    double preco;
    int duracao;              /* minutos */
} Servico;

typedef enum { AGENDADO, CONCLUIDO, CANCELADO } StatusAgendamento;

typedef struct {
    int id;
    int cliente_id;
    int profissional_id;
    char servicos[MAX_SERVICOS_AG][TAM_CODIGO];
    int n_servicos;
    char inicio[17];          /* "AAAA-MM-DD HH:MM": ordem alfabética = cronológica */
    int duracao;              /* soma das durações dos serviços */
    double valor;             /* soma dos preços dos serviços */
    StatusAgendamento status;
} Agendamento;

const char *status_texto(StatusAgendamento s);

#endif
