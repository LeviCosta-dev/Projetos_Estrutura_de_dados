# Explicação da Árvore de Segmentos (`segment_tree.c`) — "rodando" o código passo a passo

As funções são explicadas **na ordem em que são chamadas** durante uma execução real, usando um exemplo do começo ao fim: ler o array, construir a árvore, consultar intervalos, atualizar um elemento e liberar a memória.

---

## 0. A ideia geral

Problema: dado um array, responder muitas vezes a perguntas do tipo *"qual é a soma (ou o mínimo, ou o máximo) dos elementos entre os índices `esq` e `dir`?"*, e também permitir **mudar** o valor de um elemento.

| Abordagem | Consulta | Atualização |
|---|---|---|
| Percorrer o intervalo toda vez | O(n) | O(1) |
| Prefix sums (só serve para soma) | O(1) | O(n) |
| **Árvore de segmentos** | **O(log n)** | **O(log n)** |

A árvore de segmentos é uma árvore binária onde **cada nó guarda o resultado da operação sobre um intervalo** do array:

- A **raiz** guarda o resultado do array inteiro `[0, n-1]`.
- Cada nó divide seu intervalo ao meio: o filho esquerdo cuida da primeira metade e o direito da segunda.
- As **folhas** guardam um único elemento.
- Cada nó interno é a combinação (soma, mínimo ou máximo) dos dois filhos.

Assim, para responder uma consulta, basta combinar **poucos nós** que cobrem o intervalo, em vez de olhar elemento por elemento.

---

## 1. Estruturas e convenções

```c
typedef enum { SOMA = 1, MINIMO = 2, MAXIMO = 3 } TipoOperacao;

typedef struct {
    int *arvore;          // a árvore guardada num vetor
    int n;                // tamanho do array original
    TipoOperacao operacao;
    int valor_neutro;     // elemento neutro da operação
} SegmentTree;
```

### A árvore dentro de um vetor

Em vez de usar ponteiros, a árvore fica num vetor `arvore[]`, com a numeração do tipo "heap":

- A **raiz** é o nó **1** (a posição 0 **não é usada**).
- Os filhos do nó `no` são `2*no` (esquerdo) e `2*no + 1` (direito).
- O pai do nó `i` é `i / 2`.

O vetor é alocado com **`4 * n`** posições. É uma folga segura: com divisão ao meio a árvore pode ficar desbalanceada em altura (nem todas as folhas ficam no mesmo nível), e `4n` garante que nenhum índice estoure. Várias posições ficam **sem uso**.

### O valor neutro

O **valor neutro** é aquele que, combinado com qualquer `a`, devolve `a`. Ele é devolvido quando um nó está **fora** do intervalo da consulta, para "não atrapalhar" o resultado:

| Operação | Neutro | Por quê |
|---|---|---|
| `SOMA` | `0` | `a + 0 = a` |
| `MINIMO` | `INT_MAX` | `min(a, INT_MAX) = a` |
| `MAXIMO` | `INT_MIN` | `max(a, INT_MIN) = a` |

(`INT_MAX` e `INT_MIN` vêm de `<limits.h>`.)

Os valores do enum (1, 2, 3) coincidem com as opções digitadas no menu, por isso o `main` faz `(TipoOperacao)op` direto.

---

## 2. O exemplo usado na simulação

Entrada (digitada no terminal):

```
6
2 5 1 4 9 3
1            <- operação: Soma
1  1  4      <- consultar [1, 4]
1  0  5      <- consultar [0, 5]
2  2  7      <- atualizar índice 2 para 7
1  1  4      <- consultar [1, 4] de novo
3            <- sair
```

Array: `dados = [2, 5, 1, 4, 9, 3]` (`n = 6`).

Compilar e rodar:

```bash
gcc segment_tree.c -o segment_tree
./segment_tree
```

---

## 3. Execução passo a passo

### 3.1 `main` — leitura dos dados

```c
printf("Digite o tamanho do array: ");
if (scanf("%d", &n) != 1 || n <= 0) { return 1; }

int *dados = (int *)malloc(n * sizeof(int));
for (int i = 0; i < n; i++) { scanf("%d", &dados[i]); }
```

- Lê `n = 6`. Se a leitura falhar ou `n <= 0`, o programa sai com código 1.
- Aloca `dados` e lê os 6 elementos: `[2, 5, 1, 4, 9, 3]`.

Depois mostra o menu de operações e lê `op`:

```c
if (op < 1 || op > 3) { printf("Opcao invalida.\n"); free(dados); return 1; }
```

No exemplo, `op = 1` (Soma), válido. Em seguida:

```c
SegmentTree st;
inicializar(&st, dados, n, (TipoOperacao)op);
```

### 3.2 `inicializar`

```c
void inicializar(SegmentTree *st, int *dados, int n, TipoOperacao operacao)
```

1. Guarda `st->n = 6` e `st->operacao = SOMA`.
2. Escolhe o **valor neutro** conforme a operação: `SOMA` → `0`, `MINIMO` → `INT_MAX`, `MAXIMO` → `INT_MIN`. No exemplo, `valor_neutro = 0`.
3. `st->arvore = malloc(4 * n * sizeof(int))` → **24 inteiros** (posições 0 a 23). O `malloc` **não zera** a memória; isso não é problema porque toda posição que será lida é escrita antes, na construção.
4. Se `n > 0`, chama `construir(st, dados, 1, 0, n - 1)`: começa pelo **nó 1**, que cobre o intervalo `[0, 5]`.

---

### 3.3 `construir` (+ `aplicar_operacao`)

```c
void construir(SegmentTree *st, int *dados, int no, int inicio, int fim)
```

A função é **recursiva** e funciona assim:

- **Caso base (folha):** `inicio == fim` → o intervalo tem 1 elemento: `arvore[no] = dados[inicio]` e retorna.
- **Caso recursivo:**
  1. `meio = (inicio + fim) / 2`.
  2. Constrói o filho esquerdo `2*no` no intervalo `[inicio, meio]`.
  3. Constrói o filho direito `2*no + 1` no intervalo `[meio+1, fim]`.
  4. `arvore[no] = aplicar_operacao(arvore[2*no], arvore[2*no+1], operacao)` (combina os filhos **depois** que eles já foram preenchidos).

#### `aplicar_operacao(a, b, operacao)`

É a função que "combina" dois valores:
- `SOMA` → `a + b`
- `MINIMO` → `(a < b) ? a : b`
- `MAXIMO` → `(a > b) ? a : b`
- qualquer outro valor → `0` (nunca acontece, pois o `main` valida a opção).

É a **única** função que sabe qual operação está sendo usada; todo o resto da árvore funciona igual para soma, mínimo e máximo.

#### Simulando `construir` para `[2, 5, 1, 4, 9, 3]`

| # | Chamada (nó) | Intervalo | O que acontece |
|---|---|---|---|
| 1 | nó 1 | `[0,5]` | `meio = 2`; desce para o nó 2 |
| 2 | nó 2 | `[0,2]` | `meio = 1`; desce para o nó 4 |
| 3 | nó 4 | `[0,1]` | `meio = 0`; desce para o nó 8 |
| 4 | nó 8 | `[0,0]` | **folha**: `arvore[8] = dados[0] = 2` |
| 5 | nó 9 | `[1,1]` | **folha**: `arvore[9] = dados[1] = 5` |
| 6 | volta ao nó 4 | `[0,1]` | `arvore[4] = 2 + 5 = 7` |
| 7 | nó 5 | `[2,2]` | **folha**: `arvore[5] = dados[2] = 1` |
| 8 | volta ao nó 2 | `[0,2]` | `arvore[2] = arvore[4] + arvore[5] = 7 + 1 = 8` |
| 9 | nó 3 | `[3,5]` | `meio = 4`; desce para o nó 6 |
| 10 | nó 6 | `[3,4]` | `meio = 3`; desce para o nó 12 |
| 11 | nó 12 | `[3,3]` | **folha**: `arvore[12] = dados[3] = 4` |
| 12 | nó 13 | `[4,4]` | **folha**: `arvore[13] = dados[4] = 9` |
| 13 | volta ao nó 6 | `[3,4]` | `arvore[6] = 4 + 9 = 13` |
| 14 | nó 7 | `[5,5]` | **folha**: `arvore[7] = dados[5] = 3` |
| 15 | volta ao nó 3 | `[3,5]` | `arvore[3] = arvore[6] + arvore[7] = 13 + 3 = 16` |
| 16 | volta ao nó 1 | `[0,5]` | `arvore[1] = arvore[2] + arvore[3] = 8 + 16 = 24` |

(O nó da esquerda é sempre resolvido por completo antes do da direita: a recursão faz um percurso **pós-ordem**.)

#### Árvore construída

```
                    nó 1  [0,5]  = 24
                  /                    \
        nó 2 [0,2] = 8              nó 3 [3,5] = 16
        /           \                /             \
 nó 4 [0,1] = 7   nó 5 [2,2] = 1  nó 6 [3,4] = 13   nó 7 [5,5] = 3
    /      \                          /       \
nó 8 [0,0]  nó 9 [1,1]          nó 12 [3,3]  nó 13 [4,4]
   = 2         = 5                 = 4          = 9
```

#### O vetor `arvore[]` (24 posições)

| Índice | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 … 23 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Valor | *(não usado)* | **24** | **8** | **16** | **7** | **1** | **13** | **3** | **2** | **5** | *(vazio)* | *(vazio)* | **4** | **9** | *(vazios)* |

Os índices 10 e 11 ficam vazios porque o nó 5 (`[2,2]`) é folha e não tem filhos; e do 14 em diante nunca são usados. É o preço de guardar a árvore num vetor com a regra `2*no` / `2*no+1`.

Conferência: a raiz guarda `24 = 2+5+1+4+9+3` ✔.

---

### 3.4 `main` — o menu

```c
int escolha = 0;
while (escolha != 3) { ... }
```

O laço imprime o menu, lê `escolha` e trata:
- `1` → consultar intervalo;
- `2` → atualizar elemento;
- `3` → sai do laço;
- qualquer outro valor → ignorado (o menu é exibido de novo).

---

### 3.5 Opção 1 — `consultar` (+ `consultar_rec`)

O `main` lê `esq` e `dir` e chama:

```c
int resultado = consultar(&st, esq, dir);
```

`consultar` só faz a chamada inicial: `consultar_rec(st, 1, 0, st->n - 1, esquerda, direita)`, ou seja, começa pela raiz (nó 1, intervalo `[0, n-1]`).

#### Lógica de `consultar_rec`

Para cada nó, com o intervalo `[inicio, fim]` dele e o intervalo pedido `[esquerda, direita]`, há **3 situações**:

| Situação | Teste no código | O que retorna |
|---|---|---|
| **Fora** (sem interseção) | `direita < inicio \|\| esquerda > fim` | `valor_neutro` (não contribui) |
| **Totalmente dentro** | `esquerda <= inicio && fim <= direita` | `arvore[no]` (já tem a resposta pronta do intervalo todo) |
| **Parcial** | (nenhum dos dois) | divide em `[inicio, meio]` e `[meio+1, fim]`, consulta os dois filhos e **combina** com `aplicar_operacao` |

É aqui que a árvore ganha velocidade: nós "totalmente dentro" respondem em O(1) sem descer mais, e nós "fora" são descartados na hora. Em cada nível, no máximo uns 2 a 4 nós caem no caso parcial, então o total de visitas é O(log n).

#### Consulta 1: `consultar(1, 4)` (soma dos índices 1 a 4 = 5 + 1 + 4 + 9 = 19)

| # | Nó | Intervalo | Situação | Retorno |
|---|---|---|---|---|
| 1 | 1 | `[0,5]` | parcial (`1 <= 0` é falso) | `6 + 13 = 19` |
| 2 | 2 | `[0,2]` | parcial | `5 + 1 = 6` |
| 3 | 4 | `[0,1]` | parcial | `0 + 5 = 5` |
| 4 | 8 | `[0,0]` | **fora** (`esquerda=1 > fim=0`) | `0` (neutro) |
| 5 | 9 | `[1,1]` | **dentro** (`1<=1` e `1<=4`) | `arvore[9] = 5` |
| 6 | 5 | `[2,2]` | **dentro** | `arvore[5] = 1` |
| 7 | 3 | `[3,5]` | parcial (`5 <= 4` é falso) | `13 + 0 = 13` |
| 8 | 6 | `[3,4]` | **dentro** (`1<=3` e `4<=4`) | `arvore[6] = 13` |
| 9 | 7 | `[5,5]` | **fora** (`direita=4 < inicio=5`) | `0` (neutro) |

(As chamadas acontecem nessa ordem: o filho esquerdo é consultado antes do direito.)

Montando de baixo para cima:
- nó 4: `0 + 5 = 5`
- nó 2: `5 + 1 = 6`
- nó 3: `13 + 0 = 13`
- nó 1: `6 + 13 = **19**` ✔

Foram **9 chamadas** em vez de percorrer os elementos um por um; e note que o nó 6 devolveu a soma de 2 elementos (4 + 9) de uma vez.

Saída:

```
Digite o indice inicial (0 a 5): 1
Digite o indice final (0 a 5): 4
Resultado da consulta: 19
```

#### Consulta 2: `consultar(0, 5)` (o array inteiro)

Na raiz: `esquerda <= inicio` (0 ≤ 0) e `fim <= direita` (5 ≤ 5) → **totalmente dentro**, retorna `arvore[1] = 24` **numa única chamada**.

```
Resultado da consulta: 24
```

---

### 3.6 Opção 2 — `atualizar` (+ `atualizar_rec`)

O `main` lê `idx` e `val` e chama `atualizar(&st, idx, val)`, que faz `atualizar_rec(st, 1, 0, st->n - 1, indice, valor)` (começa na raiz).

#### Lógica de `atualizar_rec`

1. **Folha** (`inicio == fim`): é o elemento procurado → `arvore[no] = valor`.
2. Senão, calcula `meio` e **desce só por um lado**: esquerdo se `indice <= meio`, direito caso contrário.
3. Ao **voltar** da recursão, recalcula o nó: `arvore[no] = aplicar_operacao(arvore[2*no], arvore[2*no+1], operacao)`.

Só os nós do **caminho da raiz até a folha** mudam; o resto da árvore permanece intacto. Isso dá O(log n).

#### Atualização: `atualizar(2, 7)` (o elemento `1` vira `7`)

| # | Nó | Intervalo | O que acontece |
|---|---|---|---|
| 1 | 1 | `[0,5]` | `meio = 2`; `indice (2) <= 2` → desce à **esquerda** (nó 2) |
| 2 | 2 | `[0,2]` | `meio = 1`; `2 <= 1`? não → desce à **direita** (nó 5) |
| 3 | 5 | `[2,2]` | **folha**: `arvore[5] = 7` |
| 4 | volta ao nó 2 | | `arvore[2] = arvore[4] + arvore[5] = 7 + 7 = 14` |
| 5 | volta ao nó 1 | | `arvore[1] = arvore[2] + arvore[3] = 14 + 16 = 30` |

Só os nós **5, 2 e 1** mudaram (3 de 11):

```
                    nó 1  [0,5]  = 30      (era 24)
                  /                    \
        nó 2 [0,2] = 14 (era 8)      nó 3 [3,5] = 16
        /           \                /             \
 nó 4 [0,1] = 7   nó 5 [2,2] = 7   nó 6 [3,4] = 13   nó 7 [5,5] = 3
                    (era 1)
```

Conferência: `2+5+7+4+9+3 = 30` ✔.

Saída:

```
Digite o indice a atualizar (0 a 5): 2
Digite o novo valor: 7
Valor atualizado com sucesso.
```

#### Consultando de novo: `consultar(1, 4)`

O percurso é **idêntico** ao da primeira consulta (mesmos 9 nós), mas agora o nó 5 devolve `7`:
- nó 4: `0 + 5 = 5`
- nó 2: `5 + 7 = 12`
- nó 3: `13 + 0 = 13` (nó 6 e nó 7 não foram afetados pela atualização)
- nó 1: `12 + 13 = **25**` ✔ (`5 + 7 + 4 + 9`)

```
Resultado da consulta: 25
```

---

### 3.7 Opção 3 — sair e `liberar`

`escolha == 3` encerra o laço `while`. Depois:

```c
liberar(&st);   // free(st->arvore)
free(dados);
return 0;
```

`liberar` libera o vetor da árvore. Como a árvore é **um único bloco** de memória (vetor), um único `free` basta, sem recursão. `dados` (alocado no `main`) é liberado em separado.

---

## 4. Transcrição completa da execução

```
Digite o tamanho do array: 6
Digite os 6 elementos do array separados por espaco: 2 5 1 4 9 3

Escolha o tipo de operacao:
1 - Soma
2 - Minimo
3 - Maximo
Opcao (1/2/3): 1

--- MENU ---
1 - Consultar intervalo
2 - Atualizar elemento
3 - Sair
Escolha uma opcao: 1
Digite o indice inicial (0 a 5): 1
Digite o indice final (0 a 5): 4
Resultado da consulta: 19

[menu]
Escolha uma opcao: 1
Digite o indice inicial (0 a 5): 0
Digite o indice final (0 a 5): 5
Resultado da consulta: 24

[menu]
Escolha uma opcao: 2
Digite o indice a atualizar (0 a 5): 2
Digite o novo valor: 7
Valor atualizado com sucesso.

[menu]
Escolha uma opcao: 1
Digite o indice inicial (0 a 5): 1
Digite o indice final (0 a 5): 4
Resultado da consulta: 25

[menu]
Escolha uma opcao: 3
```

---

## 5. Ordem das chamadas (resumo)

```
main
 ├─ inicializar
 │    └─ construir (recursiva)
 │         └─ aplicar_operacao   (uma vez por nó interno)
 ├─ consultar                      (opção 1)
 │    └─ consultar_rec (recursiva)
 │         └─ aplicar_operacao   (combina os resultados dos filhos)
 ├─ atualizar                      (opção 2)
 │    └─ atualizar_rec (recursiva)
 │         └─ aplicar_operacao   (recalcula os nós do caminho)
 └─ liberar                        (ao sair)
```

---

## 6. O mesmo exemplo com `MINIMO` (o papel do valor neutro)

Com `op = 2`, `valor_neutro = INT_MAX`. A construção usa `min` em vez de `+`:

| Nó | Intervalo | Valor |
|---|---|---|
| 8, 9, 5, 12, 13, 7 (folhas) | | 2, 5, 1, 4, 9, 3 |
| 4 | `[0,1]` | `min(2, 5) = 2` |
| 2 | `[0,2]` | `min(2, 1) = 1` |
| 6 | `[3,4]` | `min(4, 9) = 4` |
| 3 | `[3,5]` | `min(4, 3) = 3` |
| 1 | `[0,5]` | `min(1, 3) = 1` |

Consulta `consultar(1, 4)` (mínimo de `5, 1, 4, 9`), com a **mesma** sequência de nós da seção 3.5:
- nó 8 (fora): retorna `INT_MAX`; nó 9 (dentro): `5` → nó 4: `min(INT_MAX, 5) = 5`
- nó 5 (dentro): `1` → nó 2: `min(5, 1) = 1`
- nó 6 (dentro): `4`; nó 7 (fora): `INT_MAX` → nó 3: `min(4, INT_MAX) = 4`
- nó 1: `min(1, 4) = **1**` ✔

Se o neutro fosse `0` (como na soma), `min(0, 5)` daria `0` e a resposta sairia **errada**. Por isso cada operação precisa do seu elemento neutro: `0` para soma, `INT_MAX` para mínimo e `INT_MIN` para máximo.

---

## 7. Pontos de atenção no código

Alguns detalhes úteis para conhecer ou melhorar (nenhum impede o funcionamento nos casos normais):

1. **Índices não são validados.**
   - Em `atualizar`, um índice fora de `[0, n-1]` **não dá erro**: a descida segue sempre para o mesmo lado e acaba **sobrescrevendo silenciosamente** o último elemento (índice maior que `n-1`) ou o primeiro (índice negativo).
   - Em `consultar`, um intervalo parcialmente fora do array funciona como se fosse "cortado" nas bordas, e um intervalo invertido (`esq > dir`) devolve o valor neutro (`0` na soma, `INT_MAX` no mínimo), que pode ser confundido com um resultado real.
2. **O array `dados` não é atualizado.** `atualizar` só altera a árvore; `dados` guarda os valores originais e só serve para a construção. Se for reutilizado depois de atualizações, estará desatualizado.
3. **`malloc` sem verificação.** `dados` e `st->arvore` não são testados contra `NULL`.
4. **`scanf` sem checagem** (exceto a leitura de `n`). Uma entrada inválida (letra onde se espera número) pode deixar o menu repetindo a mesma opção.
5. **Estouro de `int`.** Na soma, valores grandes podem passar de `INT_MAX` (comportamento indefinido em C).
6. **Memória `4n`.** É uma folga segura, mas desperdiça espaço: um tamanho de `2 * (menor potência de 2 ≥ n)` já bastaria. O `malloc` também não zera, mas todas as posições lidas foram escritas antes, então não há leitura de lixo.
7. **`inicializar` testa `n > 0`** antes de construir, mas o `main` já sai antes se `n <= 0`; é uma proteção extra caso a função seja usada em outro lugar.
8. **Complexidade:** construção O(n), consulta O(log n), atualização O(log n), memória O(n). A profundidade da recursão é de ~log₂(n), então não há risco de estourar a pilha.
9. **Opção inválida no menu** (por exemplo, 7) é ignorada em silêncio: o menu apenas é exibido de novo.
