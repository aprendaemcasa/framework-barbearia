# Framework para Gerenciamento Eficiente de Coleções de Dados — Barbearia / Salão de Beleza (C)

TDE 02 — Estrutura de Dados — UNIFACEMA — ADS 2026.2  
Prof. Nayron Morais Almeida

**Equipe:** André de Sousa, Lucas Mendes, Mateus Leandro, Marcos Vinicius, Wanderson Emanuel

Framework reutilizável, escrito em **C (C99)** sem bibliotecas externas, que combina
tabela hash, árvore AVL, grafo ponderado, algoritmos de ordenação e busca binária,
aplicado a um Sistema de Gestão de Barbearia / Salão de Beleza.

## Estrutura

```
framework/            núcleo genérico (não conhece a barbearia)
  valor.c/h           tipo genérico de chave (inteiro, real ou texto)
  vetor.c/h           vetor dinâmico de ponteiros
  hash.c/h            tabela hash: encadeamento separado, rehash em alfa > 0,75
  avl.c/h             árvore AVL: rotações, remoção, in-order, intervalo
  bst.c/h             BST sem balanceamento (só para comparação experimental)
  heap.c/h            heap mínimo (fila de prioridade)
  grafo.c/h           grafo ponderado: lista de adjacência, BFS, DFS, Dijkstra, top-k
  ordenacao.c/h       insertion, merge (híbrido), quick (mediana de 3), heap sort
  busca.c/h           busca linear, binária, limite inferior/superior
  colecao.c/h         Colecao: CRUD com hash (primário) + AVL (secundários)
barbearia/
  modelos.h           Cliente, Profissional, Servico, Agendamento
  sistema.c/h         regras de negócio (conflito de horário, relatórios, grafos)
main.c                programa de demonstração
testes.c              12 testes automatizados
benchmark.c           5 experimentos de desempenho (gera resultados.csv)
resultados/           saídas usadas no relatório (demo, testes e benchmark)
```

## Como compilar e executar

Requer apenas um compilador C (gcc ou clang) e `make`.

```bash
make          # compila demo, testes e benchmark
./demo        # demonstração do sistema (CRUD, agenda, relatórios, grafos)
./testes      # 12 testes automatizados
./benchmark   # experimentos de desempenho (~20 s)
```

Sem `make`:

```bash
gcc -std=c99 -O2 -o demo main.c framework/*.c barbearia/sistema.c
gcc -std=c99 -O2 -o testes testes.c framework/*.c barbearia/sistema.c
gcc -std=c99 -O2 -D_POSIX_C_SOURCE=199309L -o benchmark benchmark.c framework/*.c barbearia/sistema.c
```

No Windows, use MinGW/MSYS2 (`gcc`) ou o WSL. O benchmark usa `clock_gettime`.

## Exemplo de uso da Colecao em outro domínio

```c
typedef struct { int id; char nome[32]; double preco; } Produto;
Valor p_id(const void *r)    { return val_int(((const Produto *)r)->id); }
Valor p_nome(const void *r)  { return val_texto(((const Produto *)r)->nome); }
Valor p_preco(const void *r) { return val_real(((const Produto *)r)->preco); }

DefIndice idx[] = {{"nome", p_nome}, {"preco", p_preco}};
Colecao *produtos = colecao_criar("produtos", p_id, idx, 2, free);
colecao_inserir(produtos, novo_produto(1, "Pomada", 35.0));            /* CREATE          */
colecao_obter(produtos, val_int(1));                                    /* hash, O(1)      */
colecao_buscar_por(produtos, "preco", val_real(35.0), &res);            /* AVL, O(log n)   */
colecao_buscar_intervalo(produtos, "preco", val_real(20), val_real(50), &res);
colecao_listar(produtos, "nome", 0, &res);                              /* in-order        */
colecao_atualizar(produtos, val_int(1), novo_preco, &preco);            /* UPDATE (reindexa) */
colecao_remover(produtos, val_int(1));                                  /* DELETE          */
```
