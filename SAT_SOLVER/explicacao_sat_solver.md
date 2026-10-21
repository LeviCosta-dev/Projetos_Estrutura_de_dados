# Explicação do `sat_solver.c` — "rodando" o código passo a passo

Este documento segue a **ordem em que as funções são chamadas** durante uma execução real, usando um exemplo pequeno do começo ao fim.

---

## 0. A ideia geral

O programa resolve o problema **SAT**: dada uma fórmula booleana na forma **CNF** (um AND de várias cláusulas, onde cada cláusula é um OR de literais), existe alguma atribuição de `true/false` às variáveis que torne a fórmula verdadeira?

A estratégia usada é **backtracking** (busca em profundidade numa árvore de decisão):

1. Escolhe a próxima variável ainda sem valor.
2. Tenta `true`. Avalia a fórmula parcialmente.
3. Se deu certo (TRUE), terminou. Se deu errado (FALSE), volta e tenta `false`.
4. Se os dois falharam, desfaz a escolha e volta para o nível anterior.

### Convenções de valores

| Constante | Valor | Significado |
|---|---|---|
| `TRUE` | `1` | verdadeiro |
| `FALSE` | `-1` | falso |
| `INDEFINIDO` | `0` | ainda sem valor / depende de outro literal |

Escolher `-1`, `0` e `1` tem um truque elegante: **negar um valor é só trocar o sinal** (`-TRUE == FALSE`, `-FALSE == TRUE`, `-INDEFINIDO == INDEFINIDO`). Isso é usado em `valor_literal`.

---

## 1. Estruturas de dados

```c
typedef struct node { int literal; struct node* next; } node;
typedef struct { node* head; node* tail; } clausula;
typedef struct tree { int literal; bool valor; int interpretacao;
                      struct tree* filho_direita; struct tree* filho_esquerda; } tree;
```

- **`node`**: um elemento da lista encadeada; guarda um literal (ex.: `3` significa x3, `-3` significa ¬x3).
- **`clausula`**: uma lista encadeada de `node`s (um OR de literais). Tem `head` e `tail` para inserir no fim em O(1).
- **`tree`**: um nó da árvore de decisão.
  - `literal`: qual variável foi decidida neste nó (0 na raiz).
  - `valor`: o valor escolhido (`true` = filho esquerdo, `false` = filho direito).
  - `interpretacao`: resultado da avaliação da fórmula neste ponto (`TRUE`, `FALSE` ou `INDEFINIDO`).
  - `filho_esquerda` / `filho_direita`: ramo "variável = true" e ramo "variável = false".

Além disso, a **atribuição atual** fica num array simples `int* atribuicao`, onde `atribuicao[i]` é o valor da variável `i` (a posição 0 não é usada).

---

## 2. O exemplo usado na simulação

Entrada (formato DIMACS CNF), vinda de `stdin`:

```
c exemplo simples
p cnf 3 3
1 -2 0
2 3 0
-1 -3 0
```

Significa 3 variáveis (x1, x2, x3) e 3 cláusulas:

- **C0** = (x1 ∨ ¬x2)
- **C1** = (x2 ∨ x3)
- **C2** = (¬x1 ∨ ¬x3)

Fórmula completa: **(x1 ∨ ¬x2) ∧ (x2 ∨ x3) ∧ (¬x1 ∨ ¬x3)**

Cada cláusula termina com `0` (é o marcador de fim de linha do formato DIMACS).

---

## 3. Execução, função por função

### 3.1 `main` — início

```c
int qnt_literais, qnt_clausulas;
if (ler_cabecalho(&qnt_literais, &qnt_clausulas) == ERRO_LEITURA) { ... }
```

O `main` começa chamando `ler_cabecalho`.

### 3.2 `ler_cabecalho`

Lê `stdin` **linha por linha** com `fgets`:

1. Linha `c exemplo simples` → começa com `'c'` → é comentário → `continue`.
2. Linha `p cnf 3 3` → `sscanf(linha, "p cnf %d %d", ...)` consegue ler 2 números → grava `qnt_literais = 3` e `qnt_clausulas = 3` → retorna `LEITURA_OK`.

Se o arquivo acabasse sem achar a linha `p cnf`, o `while` terminaria e retornaria `ERRO_LEITURA`.

> Observação: o `sscanf` lê de uma **string** (a `linha` que o `fgets` já pegou), por isso ele funciona aqui sem consumir mais nada do `stdin`.

### 3.3 Volta ao `main` — caso trivial

```c
if (qnt_clausulas == 0) { printf("\nSAT!\n"); return 0; }
```

Uma fórmula sem cláusulas é trivialmente satisfazível (AND de nada = verdadeiro). No nosso exemplo, `qnt_clausulas = 3`, então segue.

### 3.4 `main` — alocando a atribuição

```c
int* atribuicao = (int*) calloc(qnt_literais + 1, sizeof(int));
```

- `calloc` zera tudo, e `0 == INDEFINIDO`. Então todas as variáveis começam sem valor.
- O `+ 1` faz a variável `n` ficar no índice `n`.

Estado agora:

```
índice:      0  1  2  3
atribuicao: [0, 0, 0, 0]     (índice 0 nunca é usado)
```

### 3.5 `inicializar_clausula`

```c
clausula c[qnt_clausulas];      // array de 3 cláusulas (VLA na pilha)
inicializar_clausula(c, qnt_clausulas);
```

Coloca `head = NULL` e `tail = NULL` em cada uma das 3 cláusulas. Todas começam vazias.

### 3.6 `ler_clausulas` (+ `pular_comentarios` + `adicionar_na_clausula`)

`ler_clausulas` preenche as listas. Para cada cláusula `i`, fica num `while (1)` lendo inteiros até achar o `0`.

**Para cada número lido**, ela chama primeiro `pular_comentarios()`:

#### `pular_comentarios`

Lê caractere por caractere com `getc`:
- Se for espaço, tab, `\n` ou `\r` → descarta e continua.
- Se for `'c'` → descarta a linha inteira (até `\n`).
- Qualquer outro caractere (um dígito ou `-`) → devolve com `ungetc` e sai, para o `scanf` conseguir ler o número em seguida.

#### Leitura da cláusula 0: `1 -2 0`

| Passo | `scanf` leu | O que acontece |
|---|---|---|
| 1 | `1` | não é 0 → `adicionar_na_clausula(&c[0], 1)`; `flag = 0` |
| 2 | `-2` | `adicionar_na_clausula(&c[0], -2)` |
| 3 | `0` | `aux == 0` e `flag == 0` → `break` (fim da cláusula) |

A variável `flag` serve para detectar **cláusula vazia**: se o primeiro número lido já for `0` (`aux == 0 && flag`), a cláusula não tem literais — é um OR de nada, que é sempre falso, e então a fórmula inteira é UNSAT; por isso retorna `CLAUSULA_VAZIA` imediatamente.

#### `adicionar_na_clausula`

Cria um `node` com `malloc`, preenche `literal` e `next = NULL`:
- Se a lista está vazia (`head == NULL`), `head` e `tail` apontam para o novo nó.
- Senão, `tail->next = aux` e `tail = aux` (insere no fim).

Resultado depois de ler tudo:

```
c[0]: [1] -> [-2] -> NULL
c[1]: [2] -> [3]  -> NULL
c[2]: [-1] -> [-3] -> NULL
```

`ler_clausulas` retorna `LEITURA_OK`.

### 3.7 `main` — checagens de status

```c
if (status == ERRO_LEITURA)   { ... libera tudo ... return 1; }
if (status == CLAUSULA_VAZIA) { printf("UNSAT!"); ... return 0; }
```

Nenhuma das duas acontece no nosso exemplo, então a execução continua.

### 3.8 `criar_subtree` (+ `inicializar_tree`) — a raiz

```c
tree *t = criar_subtree(0, true);
```

`criar_subtree` faz `malloc` de um `tree`, chama `inicializar_tree` (filhos `NULL`, `interpretacao = INDEFINIDO`, `literal = 0`, `valor = true`) e depois sobrescreve `literal` e `valor` com os parâmetros recebidos. A raiz usa `literal = 0` porque ainda **nenhuma decisão** foi tomada.

### 3.9 `sat` — o coração do programa

```c
int decisao = sat(t, c, qnt_clausulas, atribuicao, qnt_literais);
```

`sat` é recursiva. Em cada chamada ela faz:

1. Avalia a fórmula com `avaliar_formula`.
2. Se já é `TRUE` ou `FALSE` → para e retorna.
3. Se é `INDEFINIDO` → escolhe uma variável livre, tenta `true`, depois `false`.

Antes de simular, veja as três funções de apoio que ela chama.

#### `valor_literal(literal, atribuicao)`

```c
if (literal < 0) return -atribuicao[-literal];
return atribuicao[literal];
```

Devolve o valor de um **literal** (não de uma variável). Para um literal negativo, pega o valor da variável e **inverte o sinal**.

Exemplos com `atribuicao = [_, 1, 0, -1]` (x1=TRUE, x2=indef, x3=FALSE):
- `valor_literal(1)` → `1` (TRUE)
- `valor_literal(-1)` → `-1` (FALSE)
- `valor_literal(-2)` → `-0 = 0` (INDEFINIDO)
- `valor_literal(-3)` → `-(-1) = 1` (TRUE)

#### `avaliar_clausula(c, atribuicao)`

Avalia **um OR** de forma parcial. Percorre os literais:
- Achou algum `TRUE` → a cláusula inteira é `TRUE` (retorna na hora).
- Viu algum `INDEFINIDO` → marca `flag = true`.
- Terminou o laço: se `flag` → `INDEFINIDO`; senão (todos `FALSE`) → `FALSE`.

#### `avaliar_formula(c, qnt_clausulas, atribuicao)`

Avalia **o AND** de todas as cláusulas:
- Achou alguma cláusula `FALSE` → a fórmula é `FALSE` (retorna na hora; esse ramo não tem mais jeito).
- Viu alguma `INDEFINIDO` → marca `flag`.
- Terminou: se `flag` → `INDEFINIDO`; senão (todas `TRUE`) → `TRUE`.

#### `proximo_literal_livre(atribuicao, qnt_literais)`

Varre de `1` até `qnt_literais` e devolve o **primeiro índice com valor `INDEFINIDO`**. Retorna `0` se não houver nenhum (na prática isso não ocorre dentro de `sat`, porque, com todas as variáveis definidas, a fórmula já seria `TRUE` ou `FALSE`).

---

## 4. Simulação completa de `sat`

Vou numerar as chamadas pela profundidade na árvore.

### Chamada 1 — raiz (nenhuma variável decidida)

`atribuicao = [_, 0, 0, 0]`

| Cláusula | Literais | Valores | Resultado |
|---|---|---|---|
| C0 (x1 ∨ ¬x2) | 1, -2 | 0, 0 | INDEFINIDO |
| C1 (x2 ∨ x3) | 2, 3 | 0, 0 | INDEFINIDO |
| C2 (¬x1 ∨ ¬x3) | -1, -3 | 0, 0 | INDEFINIDO |

Fórmula = `INDEFINIDO` → `t->interpretacao = INDEFINIDO`.
`proximo_literal_livre` → **1**.

```c
atribuicao[1] = TRUE;
t->filho_esquerda = criar_subtree(1, true);
sat(t->filho_esquerda, ...);   // desce
```

### Chamada 2 — nó (x1 = true)

`atribuicao = [_, 1, 0, 0]`

| Cláusula | Valores dos literais | Resultado |
|---|---|---|
| C0 | `1` → TRUE | **TRUE** |
| C1 | 0, 0 | INDEFINIDO |
| C2 | `-1` → FALSE, `-3` → 0 | INDEFINIDO |

Fórmula = `INDEFINIDO`. Próximo livre → **2**.

```c
atribuicao[2] = TRUE;
t->filho_esquerda = criar_subtree(2, true);
sat(...);   // desce
```

### Chamada 3 — nó (x1 = true, x2 = true)

`atribuicao = [_, 1, 1, 0]`

| Cláusula | Valores dos literais | Resultado |
|---|---|---|
| C0 | `1` → TRUE | TRUE |
| C1 | `2` → TRUE | TRUE |
| C2 | `-1` → FALSE, `-3` → 0 | INDEFINIDO |

Fórmula = `INDEFINIDO`. Próximo livre → **3**.

```c
atribuicao[3] = TRUE;
t->filho_esquerda = criar_subtree(3, true);
sat(...);   // desce
```

### Chamada 4 — nó (x1 = true, x2 = true, x3 = true)

`atribuicao = [_, 1, 1, 1]`

| Cláusula | Valores dos literais | Resultado |
|---|---|---|
| C0 | `1` → TRUE | TRUE |
| C1 | `2` → TRUE | TRUE |
| C2 | `-1` → FALSE, `-3` → FALSE | **FALSE** |

`avaliar_formula` encontra C2 = FALSE → fórmula = **FALSE**.
`sat` retorna `FALSE` **sem expandir mais** (isso é a "poda": não adianta testar mais nada abaixo deste ponto).

### Voltando para a Chamada 3 — backtracking

O filho esquerdo (x3 = true) falhou, então o código tenta o ramo direito:

```c
atribuicao[3] = FALSE;
t->filho_direita = criar_subtree(3, false);
interpretacao_parcial = sat(t->filho_direita, ...);
```

### Chamada 5 — nó (x1 = true, x2 = true, x3 = false)

`atribuicao = [_, 1, 1, -1]`

| Cláusula | Valores dos literais | Resultado |
|---|---|---|
| C0 | `1` → TRUE | TRUE |
| C1 | `2` → TRUE | TRUE |
| C2 | `-1` → FALSE, `-3` → `-(-1)` = TRUE | **TRUE** |

Todas TRUE → fórmula = **TRUE** → `sat` retorna `TRUE`.

### Subindo a pilha

- Chamada 3 recebe `TRUE` do filho direito → `if (interpretacao_parcial == TRUE) return TRUE;`
- Chamada 2 recebe `TRUE` do filho esquerdo → retorna `TRUE`.
- Chamada 1 recebe `TRUE` do filho esquerdo → retorna `TRUE`.

Note que, ao encontrar `TRUE`, **a `atribuicao` não é desfeita** — ela fica guardada com a solução encontrada: `[_, 1, 1, -1]`.

### Árvore final construída

```
                 (raiz, INDEF)
                      |
                 x1 = true (INDEF)
                      |
                 x2 = true (INDEF)
                 /            \
        x3 = true (FALSE)   x3 = false (TRUE)  <-- solução
```

Os ramos `x1 = false` e `x2 = false` **nunca foram criados**, porque a busca achou uma solução antes de precisar deles.

---

## 5. De volta ao `main` — imprimindo o resultado

```c
if (decisao == TRUE)
{
    printf("\nSAT!\n");
    for (int i = 1; i <= qnt_literais; i++)
    {
        if (atribuicao[i] == TRUE) printf("%d = 1\n", i);
        else                       printf("%d = 0\n", i);
    }
}
```

Saída do programa:

```

SAT!
1 = 1
2 = 1
3 = 0
```

Verificando manualmente com x1 = 1, x2 = 1, x3 = 0:
- C0 = (1 ∨ ¬1) = (1 ∨ 0) = **1** ✔
- C1 = (1 ∨ 0) = **1** ✔
- C2 = (¬1 ∨ ¬0) = (0 ∨ 1) = **1** ✔

> Detalhe: o `else` imprime `0` para qualquer variável que não seja `TRUE`. Variáveis que ficaram `INDEFINIDO` (não foram necessárias para a solução) também saem como `0`, o que é válido, pois qualquer valor serve para elas.

---

## 6. Limpeza de memória

```c
liberar_tree(t);
liberar_clausulas(c, qnt_clausulas);
free(atribuicao);
```

### `liberar_tree`

Recursão em **pós-ordem**: libera o filho direito, depois o esquerdo, e por último o próprio nó (os filhos precisam ser liberados antes do pai, senão você perde o ponteiro para eles). Se `t == NULL`, retorna (caso base).

### `liberar_clausulas` → `liberar_clausula`

`liberar_clausulas` percorre o array e chama `liberar_clausula` para cada cláusula. `liberar_clausula` anda pela lista guardando `proximo = atual->next` **antes** de dar `free(atual)`, para não perder o resto da lista.

O array `c[]` em si é um VLA na pilha, então **não** precisa de `free`. Já `atribuicao` veio de `calloc`, então precisa.

---

## 7. Ordem em que as funções foram chamadas (resumo)

```
main
 ├─ ler_cabecalho
 ├─ calloc (atribuicao)
 ├─ inicializar_clausula
 ├─ ler_clausulas
 │    ├─ pular_comentarios      (antes de cada número)
 │    └─ adicionar_na_clausula  (para cada literal)
 ├─ criar_subtree
 │    └─ inicializar_tree
 ├─ sat  (recursiva)
 │    ├─ avaliar_formula
 │    │    └─ avaliar_clausula
 │    │         └─ valor_literal
 │    ├─ proximo_literal_livre
 │    ├─ criar_subtree (filho esquerdo / direito)
 │    └─ sat (chamadas recursivas)
 ├─ printf do resultado
 ├─ liberar_tree
 ├─ liberar_clausulas
 │    └─ liberar_clausula
 └─ free(atribuicao)
```

---

## 8. Segundo exemplo rápido: caso UNSAT

Entrada:

```
p cnf 1 2
1 0
-1 0
```

Fórmula: **(x1) ∧ (¬x1)** — impossível.

1. `ler_cabecalho`: `qnt_literais = 1`, `qnt_clausulas = 2`.
2. `ler_clausulas`: `c[0] = [1]`, `c[1] = [-1]`.
3. `sat` na raiz: C0 = INDEF, C1 = INDEF → fórmula INDEF. Próximo livre = 1.
4. `atribuicao[1] = TRUE` → filho esquerdo. Avaliação: C0 = TRUE, C1 = (`-1` → FALSE) = FALSE → fórmula **FALSE**.
5. Backtracking: `atribuicao[1] = FALSE` → filho direito. Avaliação: C0 = (`1` → FALSE) = FALSE → fórmula **FALSE**.
6. Os dois filhos falharam, então: `atribuicao[1] = INDEFINIDO` (desfaz a decisão) e `return FALSE`.
7. `main` recebe `FALSE` → imprime `UNSAT!`.

Essa linha `atribuicao[literal_livre] = INDEFINIDO;` no final de `sat` é essencial: quando um nó falha nos dois ramos, a variável precisa **voltar a ficar livre** para que o nível acima possa tentar outra coisa sem "lixo" de decisões antigas.

---

## 9. Pontos de atenção no código

Alguns detalhes que vale conhecer (não impedem o programa de funcionar nos casos comuns):

1. **Falha de `malloc` em `adicionar_na_clausula`** é ignorada silenciosamente (só dá `return`), então o literal some e a cláusula fica errada sem aviso.
2. **`criar_subtree` pode retornar `NULL`** e `sat` não verifica antes de chamar `sat(t->filho_esquerda, ...)`. Com pouca memória, isso derrubaria o programa.
3. **Campo `valor` da árvore** é guardado mas não é lido em nenhum lugar; a busca usa só o array `atribuicao`. Serve como registro da decisão.
4. **`pular_comentarios` trata qualquer `'c'`** como início de comentário, o que funciona para o formato DIMACS, mas qualquer outro caractere inesperado no meio das cláusulas faria o `scanf` falhar e retornar `ERRO_LEITURA`.
5. **Complexidade**: no pior caso são 2ⁿ ramos (n = número de variáveis), e cada nó reavalia **todas** as cláusulas do zero em `avaliar_formula`. Para formulas grandes isso fica lento; otimizações clássicas são propagação unitária (DPLL) e heurísticas de escolha de variável.
6. **Árvore na memória**: como cada decisão cria um nó que só é liberado no fim, a árvore cresce com o número de nós visitados. Como o estado real da busca está em `atribuicao`, os nós poderiam ser liberados mais cedo se a árvore só servisse para visualização.
7. **VLA `clausula c[qnt_clausulas]`** fica na pilha; para valores muito grandes de cláusulas pode estourar a pilha. Alocar com `malloc` seria mais seguro.
