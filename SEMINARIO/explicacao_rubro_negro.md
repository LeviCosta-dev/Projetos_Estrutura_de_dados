# Explicação da Árvore Rubro-Negra (`rubro_negro.c`) — "rodando" o código passo a passo

As funções são explicadas **na ordem em que são chamadas** durante uma execução real, usando um exemplo do começo ao fim: criar a árvore, inserir valores (com recoloração e rotações), buscar, exibir e remover (com os ajustes de remoção).

---

## 0. A ideia geral

Uma **árvore rubro-negra** é uma árvore binária de busca que se **autobalanceia** usando uma cor (vermelho ou preto) em cada nó. Em vez de manter alturas exatas (como na AVL), ela garante cinco regras:

1. Todo nó é **vermelho** ou **preto**.
2. A **raiz** é preta.
3. Todas as folhas "vazias" (NIL) são pretas.
4. Um nó **vermelho** nunca tem filho vermelho (não existem dois vermelhos seguidos).
5. Todo caminho de um nó até suas folhas NIL tem o **mesmo número de nós pretos** (a "altura negra").

Essas regras garantem que o caminho mais longo seja no máximo **2× o mais curto**, então a altura fica em **O(log n)** e busca, inserção e remoção são O(log n).

Toda inserção ou remoção pode **quebrar** alguma regra, e o código restaura as regras com **recolorações** e **rotações**:

- `inserir` insere como numa BST comum (nó novo **vermelho**) e chama `ajustar_insercao`.
- `remover` remove como numa BST comum e chama `ajustar_remocao` se a remoção deixou um nó preto "faltando".

---

## 1. Estruturas e convenções

```c
typedef enum { VERMELHO, PRETO } Cor;

typedef struct No {
    int valor;
    Cor cor;
    struct No *esquerda;
    struct No *direita;
    struct No *pai;
} No;

typedef struct {
    No *raiz;
    No *nulo;
} ArvoreRubroNegro;
```

- `No` tem ponteiro para o **pai**, o que facilita subir na árvore durante os ajustes.
- `ArvoreRubroNegro` guarda a `raiz` e um nó especial `nulo`.

### O nó sentinela `nulo`

Em vez de usar `NULL` para "sem filho", **todos** os filhos ausentes apontam para o **mesmo nó `nulo`**, que é sempre **PRETO**. Isso é uma vantagem enorme:

- Cumpre a regra 3 automaticamente (as folhas NIL são pretas).
- Permite escrever `irmao->esquerda->cor` sem se preocupar com `NULL` (o `nulo` tem cor).
- Árvore vazia = `raiz == nulo`.
- O pai da raiz também é `nulo` (por isso `x->pai == arvore->nulo` significa "x é a raiz").

---

## 2. O exemplo usado na simulação

Entrada (digitada no terminal):

```
7
10 20 30 15 5 25 28
4        <- exibir
3  15    <- buscar 15
2  20    <- remover 20
2  5     <- remover 5
2  10    <- remover 10
2  15    <- remover 15
2  99    <- remover 99 (não existe)
4        <- exibir
5        <- sair
```

Compilar e rodar:

```bash
gcc rubro_negro.c -o rubro_negro
./rubro_negro
```

Notação usada nos desenhos: `valor(P)` = preto, `valor(V)` = vermelho, `·` = nó `nulo`.

---

## 3. Execução passo a passo

### 3.1 `main` → `criar_arvore`

```c
ArvoreRubroNegro *arvore = criar_arvore();
```

`criar_arvore`:

1. `malloc` da struct `ArvoreRubroNegro`.
2. `malloc` do nó `nulo` e preenche: `cor = PRETO`, `esquerda = direita = pai = NULL` (o `valor` fica sem inicializar, pois nunca é lido).
3. `raiz = nulo` (árvore vazia).

Estado: `raiz → nulo`.

### 3.2 `main` — leitura inicial

```c
if (scanf("%d", &n) != 1 || n <= 0) { liberar_arvore(arvore); return 1; }
```

Se a leitura falhar ou `n <= 0`, libera a árvore e sai com código 1. No exemplo, `n = 7`. Depois um laço lê 7 valores e chama `inserir(arvore, valor)` para cada um: **10, 20, 30, 15, 5, 25, 28**.

---

### 3.3 `inserir`

```c
void inserir(ArvoreRubroNegro *arvore, int valor)
```

Funciona em 4 etapas:

**(1) Criar o nó.** `malloc`, `valor` recebido, **`cor = VERMELHO`**, `esquerda = direita = pai = nulo`.

> Por que vermelho? Inserir um nó vermelho **não altera a altura negra** (regra 5). O único risco é violar a regra 4 (vermelho com pai vermelho), que é mais fácil de consertar.

**(2) Descer como numa BST.** Usa dois ponteiros: `x` desce pela árvore e `y` guarda o pai do ponto de inserção. Se `valor < x->valor` vai para a esquerda, senão para a direita (**valores iguais vão para a direita**). Para quando `x == nulo`.

**(3) Pendurar o nó.** `no->pai = y`; se `y == nulo` o nó vira a raiz; senão vira filho esquerdo ou direito de `y`.

**(4) Atalhos antes de ajustar:**
- `no->pai == nulo` → o nó é a **raiz**: pinta de **PRETO** e retorna.
- `no->pai->pai == nulo` → o pai é a **raiz** (que é preta) → nenhuma regra foi violada, retorna.
- Caso contrário, chama `ajustar_insercao(arvore, no)`.

#### Inserindo 10

`x = raiz = nulo`, o laço nem roda; `y = nulo`. `no->pai = nulo` → vira a raiz, e o atalho pinta de PRETO.

```
10(P)
```

#### Inserindo 20

Desce: `20 < 10`? não → direita (que é `nulo`). `y = 10`. O 20 vira filho direito de 10. O pai (10) é a raiz, então `no->pai->pai == nulo` → retorna sem ajustar (pai é preto).

```
10(P)
   \
   20(V)
```

#### Inserindo 30

Desce: 10 → direita 20 → direita `nulo`. O 30 vira filho direito de 20. Agora `no->pai->pai` é o 10 (≠ `nulo`), então chama `ajustar_insercao(arvore, 30)`.

---

### 3.4 `ajustar_insercao` (+ `rotacionar_esquerda` / `rotacionar_direita`)

```c
void ajustar_insercao(ArvoreRubroNegro *arvore, No *k)
```

`k` é o nó recém-inserido (vermelho). O laço roda **enquanto o pai de `k` for VERMELHO** (violação da regra 4). Como o pai é vermelho, ele **não pode ser a raiz**, então existe um **avô** (preto). O código separa em dois lados simétricos:

- `k->pai == k->pai->pai->esquerda` → o pai é filho **esquerdo** do avô.
- senão → o pai é filho **direito** (versão espelhada).

Em cada lado, olha-se o **tio** (o outro filho do avô):

| Caso | Condição | O que faz |
|---|---|---|
| **1** | Tio **vermelho** | Pai e tio ficam **pretos**, avô fica **vermelho**, e `k = avô` (o problema "sobe" e o laço repete). |
| **2** | Tio **preto**, `k` é filho do lado "de dentro" (triângulo) | `k = pai` e **rotaciona o pai** (para transformar em linha reta, caso 3). |
| **3** | Tio **preto**, `k` é filho do lado "de fora" (linha reta) | Pai fica **preto**, avô fica **vermelho**, **rotaciona o avô**. Resolve de vez. |

No fim, `if (k == raiz) break;` evita subir além da raiz, e `arvore->raiz->cor = PRETO` garante a regra 2 (a recoloração do caso 1 pode ter deixado a raiz vermelha).

No lado esquerdo, o caso 2 é `k == k->pai->direita` → `rotacionar_esquerda(pai)`, e o caso 3 usa `rotacionar_direita(avô)`. No lado direito, tudo é espelhado.

#### As rotações

Uma **rotação** reorganiza 2 nós mantendo a ordem da BST (a ordem em-ordem não muda), mudando só quem é pai de quem.

```
rotacionar_esquerda(x)                  rotacionar_direita(y)

   x                    y                    y                x
    \                  / \                  / \                \
     y        =>      x   C                x   C     =>   A     y
    / \                \                  / \                  / \
   B   C                B                A   B                B   C
```

`rotacionar_esquerda(arvore, x)`:

```c
No *y = x->direita;                 // y vai subir
x->direita = y->esquerda;           // subárvore B passa a ser filho direito de x
if (y->esquerda != nulo) y->esquerda->pai = x;   // atualiza o pai de B (se B existe)
y->pai = x->pai;                    // y assume o lugar de x perante o pai de x
if (x->pai == nulo)            arvore->raiz = y;        // x era a raiz
else if (x == x->pai->esquerda) x->pai->esquerda = y;
else                            x->pai->direita = y;
y->esquerda = x;                    // x desce para a esquerda de y
x->pai = y;
```

`rotacionar_direita(arvore, y)` é a **imagem espelhada** (troque esquerda por direita), e nela o nó que sobe é `x = y->esquerda`.

#### Voltando ao 30 (linha reta, tio preto)

Estado antes do ajuste: `10(P) → 20(V) → 30(V)` (dois vermelhos seguidos: 20 e 30).

`k = 30`. O pai (20) é VERMELHO, então entra no laço.
- `20 == 20->pai->esquerda`? O avô é 10, e `10->esquerda` é `nulo`, então **não** → ramo do **lado direito**.
- `tio = 10->esquerda = nulo` (PRETO) → casos 2 ou 3.
- `k == k->pai->esquerda`? 30 não é filho esquerdo de 20 → não é triângulo → **caso 3 (linha reta)**.
- `20->cor = PRETO`, `10->cor = VERMELHO`, `rotacionar_esquerda(arvore, 10)`.

Dentro da rotação (`x = 10`, `y = 20`): `10->direita = 20->esquerda = nulo`; `y->pai = x->pai = nulo`; como `x->pai == nulo`, `raiz = 20`; `20->esquerda = 10`; `10->pai = 20`.

Depois: o pai de `k` (20) agora é preto → o `while` termina. `raiz->cor = PRETO`.

```
   20(P)
  /     \
10(V)   30(V)
```

#### Inserindo 15 (tio vermelho, caso 1)

Desce: 20 → esquerda 10 → direita `nulo`. O 15 vira filho direito de 10 (vermelho): dois vermelhos seguidos (10 e 15).

```
   20(P)
  /     \
10(V)   30(V)
   \
   15(V)
```

`ajustar_insercao(k = 15)`:
- O pai (10) é VERMELHO. É filho esquerdo de 20 → lado esquerdo.
- `tio = 20->direita = 30`, que é **VERMELHO** → **caso 1**:
  - `10->cor = PRETO`, `30->cor = PRETO`, `20->cor = VERMELHO`, `k = 20`.
- `k == raiz` → `break`. `raiz->cor = PRETO` conserta o 20.

```
   20(P)
  /     \
10(P)   30(P)
   \
   15(V)
```

#### Inserindo 5 (pai preto, nada a fazer)

Desce: 20 → 10 → esquerda `nulo`. O 5 vira filho esquerdo de 10. Como o pai (10) é preto, `ajustar_insercao` nem entra no laço (só repinta a raiz).

```
        20(P)
       /     \
    10(P)    30(P)
    /   \
 5(V)  15(V)
```

#### Inserindo 25 (pai preto, nada a fazer)

Desce: 20 → direita 30 → esquerda `nulo`. O 25 vira filho esquerdo de 30, que é preto. Sem violação.

```
        20(P)
       /     \
    10(P)    30(P)
    /   \    /
 5(V)  15(V) 25(V)
```

#### Inserindo 28 (triângulo, tio preto, casos 2 + 3)

Desce: 20 → 30 → 25 → direita `nulo`. O 28 vira filho **direito** de 25 (vermelho):

```
        30(P)
        /
     25(V)
        \
        28(V)      (dois vermelhos: 25 e 28)
```

`ajustar_insercao(k = 28)`:
- Pai (25) VERMELHO, e `25 == 30->esquerda` → lado esquerdo.
- `tio = 30->direita = nulo` (PRETO) → casos 2/3.
- `k == k->pai->direita` (28 é filho direito de 25) → **triângulo (caso 2)**: `k = 25` e `rotacionar_esquerda(arvore, 25)`.
  - Dentro da rotação (`x = 25`, `y = 28`): `y->pai = x->pai = 30`; como `25 == 30->esquerda`, `30->esquerda = 28`; `28->esquerda = 25`; `25->pai = 28`.
  - Resultado: a sequência `30 → 25 → 28` virou `30 → 28 → 25` (agora é uma **linha reta**).
- Agora segue para o **caso 3** com `k = 25`:
  - `k->pai` é 28 → `28->cor = PRETO`.
  - `k->pai->pai` é 30 → `30->cor = VERMELHO`.
  - `rotacionar_direita(arvore, 30)` (`y = 30`, `x = 28`): `x->pai = y->pai = 20`; como `30 == 20->direita`, `20->direita = 28`; `28->direita = 30`; `30->pai = 28`.
- O pai de `k` (28) é preto → o `while` termina.

**Árvore depois dos 7 inserts:**

```
              20(P)
           /         \
       10(P)         28(P)
       /   \         /   \
    5(V)  15(V)   25(V)  30(V)
```

Verificação das regras: raiz preta ✔; nenhum vermelho tem filho vermelho ✔; todo caminho da raiz até `nulo` passa por **2 nós pretos** (ex.: `20 → 10 → 5 → nulo`, `20 → 28 → 30 → nulo`) ✔.

---

### 3.5 Menu — opção 4: `exibir_em_ordem` (+ `exibi_em_ordem_rec`)

O `main` entra no laço `while (escolha != 5)`, imprime o menu e lê `escolha`.

`exibir_em_ordem` chama a recursiva `exibi_em_ordem_rec(arvore, raiz)`, que faz o percurso **em-ordem** (esquerda → nó → direita), parando quando `no == nulo`. Por ser em-ordem de uma BST, os valores saem **ordenados**, cada um com sua cor. Depois imprime `\n`.

Saída:

```
Arvore em ordem: 5 (VERMELHO) 10 (PRETO) 15 (VERMELHO) 20 (PRETO) 25 (VERMELHO) 28 (PRETO) 30 (VERMELHO) 
```

### 3.6 Menu — opção 3: `buscar` (+ `buscar_rec`)

Digitando `3` e depois `15`: `buscar` chama `buscar_rec(arvore, raiz, 15)`.

`buscar_rec` para quando `no == nulo` (não achou) ou `valor == no->valor` (achou); senão desce à esquerda se `valor < no->valor`, à direita caso contrário.

Percurso: `20` (15 < 20 → esquerda) → `10` (15 > 10 → direita) → `15` ✔ achou.

No `main`, como o resultado ≠ `nulo`:

```
Valor 15 encontrado! Cor: VERMELHO
```

(Se não achasse, `buscar_rec` retornaria o `nulo`, e o `main` testa `resultado != arvore->nulo`.)

### 3.7 Menu — opção 1: inserir pelo menu

A opção 1 lê um valor e chama o mesmo `inserir` já explicado, depois imprime "Valor inserido com sucesso." (não usamos no exemplo, mas o caminho é idêntico ao da seção 3.3).

---

### 3.8 Menu — opção 2: `remover` (+ `transplantar`, `minimo`, `ajustar_remocao`)

#### Funções auxiliares

**`transplantar(arvore, u, v)`**: substitui a subárvore com raiz `u` pela subárvore com raiz `v` **na visão do pai de `u`**:
- se `u` era a raiz → `raiz = v`;
- senão, `v` assume o lugar de `u` como filho esquerdo ou direito do pai;
- `v->pai = u->pai` **sempre**, mesmo que `v` seja o `nulo`.

Esse último detalhe é intencional: ao gravar o pai no `nulo`, o `ajustar_remocao` consegue fazer `x->pai` quando `x` é o `nulo`.

**`minimo(arvore, no)`**: desce sempre à esquerda até o último nó (o menor valor da subárvore). Usado para achar o **sucessor**.

#### Lógica de `remover`

```c
int remover(ArvoreRubroNegro *arvore, int valor)
```

1. **Procurar `z`**, o nó com o valor. Se chegar no `nulo`, retorna `0` (não achou).
2. Guardar `y = z` e `cor_original_y = y->cor`. A ideia: `y` é o nó que **realmente sai do lugar**, e `x` é o nó que **ocupa a posição** dele. Se a cor original de `y` era **PRETO**, a altura negra de algum caminho diminuiu e é preciso `ajustar_remocao`. Se era **VERMELHO**, nenhuma regra quebra.
3. Três casos:

| Caso | Condição | O que faz |
|---|---|---|
| A | `z` sem filho esquerdo | `x = z->direita`; `transplantar(z, z->direita)` |
| B | `z` sem filho direito | `x = z->esquerda`; `transplantar(z, z->esquerda)` |
| C | `z` com **dois** filhos | `y = minimo(z->direita)` (**sucessor**); `cor_original_y = y->cor`; `x = y->direita`; leva `y` para o lugar de `z`, herdando a **cor de `z`** |

4. `free(z)`; se `cor_original_y == PRETO` → `ajustar_remocao(arvore, x)`; retorna `1`.

#### `ajustar_remocao` — a ideia do "preto extra"

Quando um nó preto sai, o nó `x` que ocupa seu lugar fica com um **"preto extra"** (duplo preto): é como se faltasse um preto nos caminhos que passam por `x`. O laço roda enquanto `x` não for a raiz e `x->cor == PRETO`, olhando o **irmão** de `x`. Há 4 casos (e cada um tem a versão espelhada):

Lado esquerdo (`x == x->pai->esquerda`): o irmão é `x->pai->direita`; o sobrinho "de fora" (distante) é `irmao->direita` e o "de dentro" (próximo) é `irmao->esquerda`.

| Caso | Situação | Ação | Resultado |
|---|---|---|---|
| **1** | Irmão **vermelho** | irmão → preto, pai → vermelho, rotaciona o pai, atualiza `irmao` | Vira caso 2, 3 ou 4 (irmão agora é preto) |
| **2** | Irmão preto, **os dois sobrinhos pretos** | irmão → vermelho, `x = x->pai` | O "preto extra" **sobe** (o laço continua) |
| **3** | Irmão preto, sobrinho **distante preto** (o próximo é vermelho) | próximo → preto, irmão → vermelho, rotaciona o irmão, atualiza `irmao` | Vira caso 4 |
| **4** | Irmão preto, sobrinho **distante vermelho** | irmão recebe a cor do pai, pai → preto, distante → preto, rotaciona o pai, `x = raiz` | **Termina** |

No fim, `x->cor = PRETO` absorve o "preto extra" (se `x` for vermelho, basta pintá-lo de preto).

---

#### Remover 20 (dois filhos, sucessor vermelho)

Árvore antes:

```
              20(P)
           /         \
       10(P)         28(P)
       /   \         /   \
    5(V)  15(V)   25(V)  30(V)
```

`z = 20` (é a raiz, achado de cara). Tem dois filhos → **caso C**:

1. `y = minimo(z->direita)`: começa em 28; `28->esquerda = 25` (≠ nulo) → desce; `25->esquerda = nulo` → para. **`y = 25`** (sucessor de 20).
2. `cor_original_y = 25->cor = VERMELHO`. `x = y->direita = nulo`.
3. `y->pai == z`? O pai de 25 é 28, não 20 → entra no `else`:
   - `transplantar(y, y->direita)`: o `nulo` ocupa o lugar de 25 (`28->esquerda = nulo`, `nulo->pai = 28`).
   - `y->direita = z->direita` → `25->direita = 28`; `28->pai = 25`.
4. `transplantar(z, y)`: como `z->pai == nulo`, `raiz = 25`; `25->pai = nulo`.
5. `y->esquerda = z->esquerda` → `25->esquerda = 10`; `10->pai = 25`.
6. `y->cor = z->cor` → **25 vira PRETO** (herda a cor do 20).
7. `free(z)`. Como `cor_original_y` era **VERMELHO**, **não** chama `ajustar_remocao`.

```
Valor 20 removido com sucesso.
```

```
              25(P)
           /         \
       10(P)         28(P)
       /   \         /   \
    5(V)  15(V)     ·    30(V)
```

Regras ✔ (todo caminho tem 2 pretos). O sucessor tomou a posição do 20 e, como saiu um **vermelho** de baixo, nada quebrou.

#### Remover 5 (folha vermelha)

`z = 5` (25 → 10 → 5). `z->esquerda == nulo` → **caso A**: `x = z->direita = nulo`; `transplantar(5, nulo)` → `10->esquerda = nulo`. Cor original **VERMELHO** → sem ajuste.

```
Valor 5 removido com sucesso.
```

```
              25(P)
           /         \
       10(P)         28(P)
          \             \
          15(V)         30(V)
```

#### Remover 10 (preto, com um filho vermelho)

`z = 10`. `z->esquerda == nulo` → **caso A**: `x = z->direita = 15`; `transplantar(10, 15)` → `25->esquerda = 15`, `15->pai = 25`. `cor_original_y = PRETO` → chama `ajustar_remocao(arvore, 15)`.

Dentro: a condição `x != raiz && x->cor == PRETO` é falsa (15 é **VERMELHO**), então o laço nem roda. Só executa `x->cor = PRETO`: o 15 vira preto e "absorve" o preto que saiu.

```
Valor 10 removido com sucesso.
```

```
              25(P)
           /         \
       15(P)         28(P)
                        \
                        30(V)
```

#### Remover 15 (folha preta → ajuste com rotação)

`z = 15`. `z->esquerda == nulo` → **caso A**: `x = z->direita = nulo`; `transplantar(15, nulo)` → `25->esquerda = nulo` e **`nulo->pai = 25`** (é aqui que o detalhe do `transplantar` importa). `cor_original_y = PRETO` → `ajustar_remocao(arvore, x = nulo)`.

Estado antes do ajuste (o lado esquerdo de 25 ficou com um preto a menos):

```
              25(P)
           /         \
        ·(x)         28(P)
                        \
                        30(V)
```

Execução do `ajustar_remocao`:

1. `x != raiz` e `x->cor == PRETO` (o `nulo` é preto) → entra no laço.
2. `x == x->pai->esquerda`? `x->pai = 25` e `25->esquerda == nulo` → **sim** (lado esquerdo).
3. `irmao = x->pai->direita = 28` (PRETO) → não é caso 1.
4. Os dois sobrinhos são pretos? `irmao->esquerda` = `nulo` (PRETO), mas `irmao->direita` = 30 (**VERMELHO**) → **não** é caso 2.
5. `irmao->direita->cor == PRETO`? Não (é vermelho) → pula o caso 3.
6. **Caso 4:**
   - `irmao->cor = x->pai->cor` → 28 recebe a cor de 25 (PRETO).
   - `x->pai->cor = PRETO` → 25 continua preto.
   - `irmao->direita->cor = PRETO` → **30 vira preto**.
   - `rotacionar_esquerda(arvore, 25)`: `x = 25`, `y = 28`; `25->direita = 28->esquerda = nulo`; `y->pai = nulo` → `raiz = 28`; `28->esquerda = 25`; `25->pai = 28`.
   - `x = arvore->raiz` → o laço termina.
7. `x->cor = PRETO` (a raiz, 28, já é preta).

```
Valor 15 removido com sucesso.
```

```
      28(P)
     /     \
  25(P)   30(P)
```

Regras ✔: raiz preta; caminhos `28 → 25 → nulo` e `28 → 30 → nulo` com 2 pretos cada. A rotação trouxe o 28 para a raiz e o 30 vermelho virou preto para compensar o preto que saiu à esquerda.

#### Remover 99 (não existe)

A busca por `z` desce: 28 (99 > 28 → direita) → 30 (99 > 30 → direita) → `nulo`. `z == nulo` → retorna `0`, e o `main` imprime:

```
Valor 99 nao encontrado na arvore.
```

#### Exibir de novo (opção 4)

```
Arvore em ordem: 25 (PRETO) 28 (PRETO) 30 (PRETO) 
```

---

### 3.9 Menu — opção 5: sair e `liberar_arvore` (+ `liberar_rec`)

`escolha == 5` encerra o `while`. Depois:

```c
liberar_arvore(arvore);
```

- `liberar_rec(arvore, raiz)`: recursiva em **pós-ordem** (libera esquerda, direita e depois o nó), parando em `nulo`. Os filhos precisam ser liberados antes do pai para não perder os ponteiros. No exemplo libera 25, 30 e 28.
- `free(arvore->nulo)`: o sentinela é **um único nó** compartilhado, então é liberado **uma vez só**, e fora da recursão (a recursão nunca o libera, pois para quando `no == nulo`).
- `free(arvore)`: libera a struct da árvore.

O `main` retorna `0`.

---

## 4. Transcrição da execução

```
Digite a quantidade de elementos a inserir: 7
Digite os 7 elementos separados por espaco: 10 20 30 15 5 25 28

--- MENU ---
1 - Inserir elemento
2 - Remover elemento
3 - Buscar elemento
4 - Exibir em ordem com cores
5 - Sair
Escolha uma opcao: 4
Arvore em ordem: 5 (VERMELHO) 10 (PRETO) 15 (VERMELHO) 20 (PRETO) 25 (VERMELHO) 28 (PRETO) 30 (VERMELHO) 

[menu]
Escolha uma opcao: 3
Digite o valor a buscar: 15
Valor 15 encontrado! Cor: VERMELHO

[menu]
Escolha uma opcao: 2
Digite o valor a remover: 20
Valor 20 removido com sucesso.

[menu]
Escolha uma opcao: 2
Digite o valor a remover: 5
Valor 5 removido com sucesso.

[menu]
Escolha uma opcao: 2
Digite o valor a remover: 10
Valor 10 removido com sucesso.

[menu]
Escolha uma opcao: 2
Digite o valor a remover: 15
Valor 15 removido com sucesso.

[menu]
Escolha uma opcao: 2
Digite o valor a remover: 99
Valor 99 nao encontrado na arvore.

[menu]
Escolha uma opcao: 4
Arvore em ordem: 25 (PRETO) 28 (PRETO) 30 (PRETO) 

[menu]
Escolha uma opcao: 5
```

---

## 5. Ordem das chamadas (resumo)

```
main
 ├─ criar_arvore
 ├─ inserir  (um por valor lido; também a opção 1 do menu)
 │    └─ ajustar_insercao
 │         ├─ rotacionar_esquerda
 │         └─ rotacionar_direita
 ├─ exibir_em_ordem                  (opção 4)
 │    └─ exibi_em_ordem_rec (recursiva)
 ├─ buscar                           (opção 3)
 │    └─ buscar_rec (recursiva)
 ├─ remover                          (opção 2)
 │    ├─ minimo                      (só se z tem dois filhos)
 │    ├─ transplantar
 │    └─ ajustar_remocao             (só se o nó removido/movido era preto)
 │         ├─ rotacionar_esquerda
 │         └─ rotacionar_direita
 └─ liberar_arvore                   (ao sair)
      └─ liberar_rec (recursiva)
```

---

## 6. Resumo dos casos e o que o exemplo cobriu

| Situação | Onde apareceu no exemplo |
|---|---|
| Inserção na raiz / pai é a raiz (atalhos de `inserir`) | 10, 20 |
| Inserção, tio preto, **linha reta** (caso 3) | 30 |
| Inserção, **tio vermelho** (caso 1) | 15 |
| Inserção com pai preto (sem ajuste) | 5, 25 |
| Inserção, tio preto, **triângulo** (casos 2 + 3) | 28 |
| Remoção com **dois filhos** (sucessor) | 20 |
| Remoção de folha **vermelha** (sem ajuste) | 5 |
| Remoção de preto com filho vermelho (`x` só vira preto) | 10 |
| Remoção de folha preta, **caso 4** com rotação | 15 |
| Valor inexistente | 99 |

Os casos 1, 2 e 3 do `ajustar_remocao` (irmão vermelho, sobrinhos pretos, sobrinho distante preto) não aparecem nesse exemplo, mas seguem a tabela da seção 3.8. Eles aparecem, por exemplo, ao remover folhas pretas em árvores um pouco maiores.

---

## 7. Pontos de atenção no código

Alguns detalhes úteis para conhecer ou melhorar (nenhum impede o funcionamento nos casos normais):

1. **`malloc` sem verificação.** `criar_arvore` e `inserir` não checam se `malloc` retornou `NULL`.
2. **`scanf` sem checagem.** Só a primeira leitura (`n`) é validada. Se o usuário digitar uma letra onde se espera número, o `scanf` falha sem consumir a entrada: no menu, `escolha` mantém o valor anterior e o laço pode repetir a mesma opção sem parar; na leitura de `valor`, o último valor lido pode ser inserido repetidamente.
3. **Valores duplicados são aceitos.** Em `inserir`, valores iguais vão para a direita (`<` vs. `else`). `buscar` e `remover` acham a primeira ocorrência no caminho, e `remover` tira **uma** por vez.
4. **O `nulo->pai` é usado de propósito.** Tanto `transplantar` (`v->pai = u->pai`) quanto o ramo `y->pai == z` de `remover` (`x->pai = y`) gravam o pai mesmo quando `x` é o sentinela, porque `ajustar_remocao` depende de `x->pai`. É o padrão clássico dessa implementação, mas é um valor "emprestado" que não deve ser considerado permanente.
5. **Opção inválida no menu** (por exemplo, 7) é ignorada em silêncio: o menu apenas é exibido de novo.
6. **Entrada inicial `n <= 0`** encerra o programa com código 1 sem mensagem de erro.
7. **Recursão em `buscar_rec` e nas funções de percurso** é segura: a altura é no máximo ~2·log₂(n+1), então a profundidade da pilha é pequena. `buscar_rec` poderia ser um laço simples, mas funciona bem assim.
8. **Complexidade:** busca, inserção e remoção são O(log n). A inserção faz **no máximo 2 rotações**; a remoção, **no máximo 3** (o resto são recolorações, que podem subir até a raiz).
9. **Nome `exibi_em_ordem_rec`** destoa de `exibir_em_ordem` (falta o "r"); é só estético, mas vale padronizar se a função for reaproveitada.
