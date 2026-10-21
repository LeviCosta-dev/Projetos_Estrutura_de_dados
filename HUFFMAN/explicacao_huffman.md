# Explicação do compactador de Huffman — "rodando" o código passo a passo

Arquivos analisados: `main.c`, `huffman.h` e `huffman.c`.
As funções são explicadas **na ordem em que são chamadas** durante uma execução real, usando um exemplo pequeno do começo ao fim (compactando e depois descompactando).

---

## 0. A ideia geral

A **codificação de Huffman** comprime um arquivo dando códigos **curtos** para os bytes que aparecem **muito** e códigos **longos** para os que aparecem **pouco**. O processo tem estas etapas:

1. **Contar** quantas vezes cada byte (0 a 255) aparece no arquivo.
2. Criar uma **lista ordenada** com uma folha para cada byte que apareceu (da menor frequência para a maior).
3. **Montar a árvore**: tirar os dois nós de menor frequência, juntá-los sob um nó pai (frequência = soma) e devolver o pai para a lista ordenada. Repetir até sobrar um só nó: a **raiz**.
4. **Gerar os códigos**: andar pela árvore; ir para a esquerda grava `0`, ir para a direita grava `1`. O caminho da raiz até a folha é o código daquele byte.
5. **Escrever o arquivo compactado**: cabeçalho + árvore + bits codificados.
6. Para **descompactar**: ler o cabeçalho, reconstruir a árvore e percorrê-la bit a bit, emitindo um byte toda vez que chegar numa folha.

Como nenhum código é prefixo de outro (todos os bytes ficam em folhas), não precisa de separador entre os códigos.

---

## 1. Organização dos arquivos

| Arquivo | Papel |
|---|---|
| `huffman.h` | Declara o tipo opaco `No` e os protótipos das funções públicas. |
| `huffman.c` | Define a struct `no` de verdade e implementa todas as funções. |
| `main.c` | Lê os argumentos da linha de comando e chama as funções na ordem certa. |

O `.h` só tem `typedef struct no No;`, sem os campos. A definição completa fica no `.c`, então `main.c` só enxerga `No*` e **não consegue mexer nos campos** (encapsulamento).

Funções de apoio (`criarfolha`, `pegabyte`, `tamanhoarvore`, `escreverarvore`, `lerarvore`, `gerarcodigos`) não estão no `.h`: são usadas só dentro do `huffman.c`.

### A struct `no`

```c
struct no {
    void *item;   // folha: aponta para um unsigned char (o byte). Nó interno: NULL
    int freq;     // frequência (folha) ou soma das frequências dos filhos (nó interno)
    void *esq;    // filho esquerdo
    void *dir;    // filho direito
    void *prox;   // usado só na lista encadeada ordenada
};
```

O **mesmo nó** serve para duas estruturas ao mesmo tempo:
- **Lista encadeada** (pelo campo `prox`), usada como fila de prioridade.
- **Árvore binária** (pelos campos `esq` e `dir`).

---

## 2. Formato do arquivo compactado (`.huff`)

```
[ 3 bits: lixo ][ 13 bits: tamanho da árvore ]   <- 2 bytes de cabeçalho
[ árvore em pré-ordem, `tamanho` bytes ]
[ bits codificados, completados com zeros no final ]
```

- **lixo**: quantos bits de preenchimento existem no último byte (0 a 7). Como os bits são gravados de 8 em 8, o último byte quase nunca fica cheio.
- **tamanho**: quantos bytes a árvore ocupa depois de serializada (cabe em 13 bits, até 8191).
- **árvore**: gravada em pré-ordem. Nó interno = `*`; folha = o próprio byte. Se o byte da folha for `*` ou `\`, vem um `\` na frente (*escape*), para não confundir com marcador.

---

## 3. O exemplo usado na simulação

Crie o arquivo de entrada **sem quebra de linha no final**:

```bash
printf "abracadabra" > entrada.txt
```

> Se usar `echo "abracadabra"`, o `\n` (byte 10) entra na contagem como mais um símbolo e os números mudam.

Compilar e rodar:

```bash
gcc main.c huffman.c -o huffman
./huffman entrada.txt saida.huff        # compacta
./huffman saida.huff recuperado.txt d   # descompacta
```

Códigos ASCII que vão aparecer: `a`=97, `b`=98, `c`=99, `d`=100, `r`=114.

---

## 4. Compactando: execução passo a passo

### 4.1 `main` — checagem dos argumentos

```c
if (argc < 3) { printf("Formato: ..."); return 1; }
if (argc > 3 && strcmp(argv[3], "d") == 0) { descompactar(argv[1], argv[2]); return 0; }
```

Na compactação rodamos `./huffman entrada.txt saida.huff`, então `argc == 3`:
- não é `< 3`, então não imprime o erro;
- não é `> 3`, então não descompacta;
- segue direto para a compactação.

Depois cria `unsigned int freq_vetor[256] = {0};`, que começa todo zerado.

### 4.2 `contafrequencia`

```c
void contafrequencia(char *nome_arquivo, unsigned int freq_vetor[])
```

1. Zera o vetor de novo (garantia).
2. Abre o arquivo em modo binário (`"rb"`). Se falhar, imprime erro e retorna.
3. Lê byte a byte com `fgetc` até `EOF`, fazendo `freq_vetor[(unsigned char)byte]++`.

O cast para `unsigned char` evita índice negativo em bytes ≥ 128.

Lendo `a b r a c a d a b r a`:

| Índice | 97 (`a`) | 98 (`b`) | 99 (`c`) | 100 (`d`) | 114 (`r`) | demais |
|---|---|---|---|---|---|---|
| `freq_vetor` | **5** | **2** | **1** | **1** | **2** | 0 |

Soma = 11 bytes ✔.

### 4.3 `criarlista` (+ `criarfolha`, `criarno`, `inserirordenado`)

```c
No* criarlista(unsigned int freq_vetor[])
```

Percorre `i = 0..255`. Para cada `i` com `freq_vetor[i] > 0`, cria uma folha e insere na lista ordenada. Ou seja, a ordem de inserção é pela **ordem do byte**: `a`(97), `b`(98), `c`(99), `d`(100), `r`(114).

#### `criarfolha(byte, freq)`

Aloca **1 `unsigned char`** com `malloc`, guarda o byte nele e chama `criarno(item, freq, NULL, NULL)`.

#### `criarno(item, freq, esq, dir)`

`malloc` de um `No`. Se der `NULL`, imprime erro e faz `exit(1)`. Preenche os campos e deixa `prox = NULL`. É genérica: serve para folha (com `item`) e para nó interno (`item = NULL`).

#### `inserirordenado(cabeca, novo)`

Mantém a lista em ordem **crescente** de frequência:

1. Se a lista está vazia **ou** `novo->freq <= cabeca->freq` → o novo vira a cabeça.
2. Senão, anda enquanto `prox_no->freq < novo->freq` e insere depois do último nó com frequência **estritamente menor**.

Consequência do `<=` / `<`: num **empate, o nó novo entra ANTES** dos que já tinham a mesma frequência.

Construindo a lista (notação `byte:freq`):

| Passo | Insere | O que acontece | Lista depois |
|---|---|---|---|
| 1 | `a:5` | lista vazia → vira cabeça | `a:5` |
| 2 | `b:2` | `2 <= 5` → vira cabeça | `b:2 → a:5` |
| 3 | `c:1` | `1 <= 2` → vira cabeça | `c:1 → b:2 → a:5` |
| 4 | `d:1` | `1 <= 1` → vira cabeça (empate: entra antes) | `d:1 → c:1 → b:2 → a:5` |
| 5 | `r:2` | `2 <= 1`? não. Anda: `c:1` tem `1 < 2` → avança; `b:2` tem `2 < 2`? não → para depois de `c` | `d:1 → c:1 → r:2 → b:2 → a:5` |

### 4.4 `imprimirlista` (+ `pegabyte`)

Percorre a lista seguindo `prox` e imprime. `pegabyte(no)` converte `item` (`void*`) para `unsigned char*` e devolve o valor.

Saída no terminal:

```
lista ordenada por frequencia para o arquivo: entrada.txt
byte: 100 freq: 1
byte: 99 freq: 1
byte: 114 freq: 2
byte: 98 freq: 2
byte: 97 freq: 5
```

### 4.5 `montararvore`

```c
No* montararvore(No* cabeca)
```

Enquanto a lista tiver **pelo menos 2 nós**:

1. `esq` = primeiro nó, `dir` = segundo nó; `cabeca` passa a apontar para o terceiro.
2. Zera o `prox` dos dois (eles saem da lista).
3. Cria o pai com `criarno(NULL, esq->freq + dir->freq, esq, dir)`.
4. Insere o pai de volta com `inserirordenado`.

Simulação (os nós internos são chamados N1, N2, N3, N4):

| Iteração | `esq` | `dir` | Novo nó | Lista depois |
|---|---|---|---|---|
| 1 | `d:1` | `c:1` | **N1** = 1+1 = 2 | `N1:2 → r:2 → b:2 → a:5` *(empate: N1 entra antes de `r`)* |
| 2 | `N1:2` | `r:2` | **N2** = 2+2 = 4 | `b:2 → N2:4 → a:5` |
| 3 | `b:2` | `N2:4` | **N3** = 2+4 = 6 | `a:5 → N3:6` |
| 4 | `a:5` | `N3:6` | **N4** = 5+6 = 11 | `N4:11` |

Depois da iteração 4 sobra um único nó (`cabeca->prox == NULL`), o laço termina e a função devolve a **raiz N4** (frequência 11 = total de bytes ✔).

Árvore resultante:

```
                  N4 (11)
                 /       \
           a (5)          N3 (6)
                         /      \
                    b (2)        N2 (4)
                                /      \
                           N1 (2)      r (2)
                          /     \
                     d (1)      c (1)
```

### 4.6 `criartabela` (+ `gerarcodigos`)

```c
char tabela[256][256];   // em main.c
criartabela(raiz, tabela);
```

`tabela[b]` vai guardar o código de `b` como **string** de `'0'` e `'1'`.

`criartabela`:
1. Coloca `'\0'` na primeira posição das 256 linhas (todas "vazias").
2. Se a raiz for `NULL` (arquivo vazio) → retorna.
3. Se a raiz for **folha** (arquivo com um único tipo de byte) → o código é `"0"` (caso especial, visto na seção 7).
4. Senão chama `gerarcodigos(raiz, caminho, 0, tabela)`.

`gerarcodigos` é recursiva (pré-ordem), com `caminho[]` como buffer e `nivel` como profundidade:
- Chegou numa **folha** → `caminho[nivel] = '\0'` e `strcpy(tabela[byte], caminho)`.
- Senão: `caminho[nivel] = '0'` e desce para a esquerda; `caminho[nivel] = '1'` e desce para a direita. O buffer é **reaproveitado** (o `nivel` controla até onde a string vale).

Percurso:

| Chamada | `nivel` | `caminho` | Ação |
|---|---|---|---|
| N4 | 0 | | `caminho[0]='0'`, desce em `a` |
| `a` (folha) | 1 | `0` | `tabela['a'] = "0"` |
| N4 | 0 | | `caminho[0]='1'`, desce em N3 |
| N3 | 1 | `1` | `caminho[1]='0'`, desce em `b` |
| `b` (folha) | 2 | `10` | `tabela['b'] = "10"` |
| N3 | 1 | | `caminho[1]='1'`, desce em N2 |
| N2 | 2 | `11` | `caminho[2]='0'`, desce em N1 |
| N1 | 3 | `110` | `caminho[3]='0'`, desce em `d` |
| `d` (folha) | 4 | `1100` | `tabela['d'] = "1100"` |
| N1 | 3 | | `caminho[3]='1'`, desce em `c` |
| `c` (folha) | 4 | `1101` | `tabela['c'] = "1101"` |
| N2 | 2 | | `caminho[2]='1'`, desce em `r` |
| `r` (folha) | 3 | `111` | `tabela['r'] = "111"` |

Tabela final:

| Byte | Código | Tamanho |
|---|---|---|
| `a` | `0` | 1 bit |
| `b` | `10` | 2 bits |
| `r` | `111` | 3 bits |
| `d` | `1100` | 4 bits |
| `c` | `1101` | 4 bits |

O byte mais frequente (`a`, 5 vezes) ficou com o menor código ✔.

### 4.7 `compactar` (+ `tamanhoarvore`, `escreverarvore`)

```c
compactar(argv[1], argv[2], freq_vetor, tabela, raiz);
```

Abre o arquivo de entrada (`"rb"`) e o de saída (`"wb"`), tratando erro nos dois (se o de saída falhar, fecha o de entrada antes de sair).

#### Passo A: calcular o lixo

```c
long long total = 0;
for (int i = 0; i < 256; i++)
    total = total + freq_vetor[i] * strlen(tabela[i]);
int lixo = (8 - total % 8) % 8;
```

`total` = número de bits que o arquivo codificado terá. Cada byte contribui com `frequência × tamanho do código`:

| Byte | freq × bits | Bits |
|---|---|---|
| `a` | 5 × 1 | 5 |
| `b` | 2 × 2 | 4 |
| `c` | 1 × 4 | 4 |
| `d` | 1 × 4 | 4 |
| `r` | 2 × 3 | 6 |
| **Total** | | **23** |

`23 % 8 = 7`, `8 - 7 = 1`, `1 % 8 = 1` → **`lixo = 1`** (23 bits precisam de 3 bytes = 24 bits, sobra 1 bit de preenchimento). O `% 8` externo garante `lixo = 0` quando o total já é múltiplo de 8.

#### Passo B: `tamanhoarvore`

Conta quantos bytes a árvore ocupará serializada, de forma recursiva:
- Raiz `NULL` → 0.
- Folha → 1, ou **2** se o byte for `*` ou `\` (por causa do escape).
- Nó interno → `1 + tamanho(esq) + tamanho(dir)`.

Para o nosso exemplo: N1 = 1+1+1 = 3 → N2 = 1+3+1 = 5 → N3 = 1+1+5 = 7 → N4 = 1+1+7 = **9**. (5 folhas + 4 nós internos = 9 ✔.)

#### Passo C: escrever o cabeçalho

```c
fputc(lixo << 5 | tamanho >> 8, saida);
fputc(tamanho, saida);
```

Precedência em C: `<<` e `>>` vêm antes do `|`, então a expressão é `(lixo << 5) | (tamanho >> 8)`.

- 1º byte: `(1 << 5) | (9 >> 8)` = `32 | 0` = `0x20` = `00100000` → 3 bits de lixo (`001`) + 5 bits mais altos do tamanho (`00000`).
- 2º byte: `fputc(9)` grava só os 8 bits baixos → `0x09`.

#### Passo D: `escreverarvore` (pré-ordem)

- Folha: se for `*` ou `\`, grava `\` antes; depois grava o byte.
- Nó interno: grava `*`, e depois escreve a subárvore esquerda e a direita.

Para a nossa árvore: N4 → `*`, `a`; N3 → `*`, `b`; N2 → `*`; N1 → `*`, `d`, `c`; `r`.

```
* a * b * * d c r      (9 bytes ✔ = tamanho)
```

#### Passo E: gravar os bits codificados

Lê o arquivo de entrada **de novo**, do começo. Para cada byte, pega o código na `tabela` e processa **bit a bit**:

```c
atual = atual << 1;            // abre espaço no acumulador
if (codigo[i] == '1') atual = atual | 1;
bits++;
if (bits == 8) { fputc(atual, saida); atual = 0; bits = 0; }
```

`atual` é um acumulador de 8 bits. Quando junta 8 bits, grava um byte e zera.

Sequência para `a b r a c a d a b r a`:

```
a    b     r      a   c       a   d       a   b     r      a
0 | 10 | 111 | 0 | 1101 | 0 | 1100 | 0 | 10 | 111 | 0
```

Concatenando os 23 bits: `01011101101011000101110`

Separando de 8 em 8:

| Bits | Byte | Hex |
|---|---|---|
| `01011101` | 93 | `0x5D` |
| `10101100` | 172 | `0xAC` |
| `0101110` (só 7 bits) | | |

Depois do laço sobraram `bits = 7`, então:

```c
if (bits > 0) {
    atual = atual << (8 - bits);   // 8 - 7 = 1: empurra os 7 bits para a esquerda
    fputc(atual, saida);
}
```

`0101110` vira `01011100` = `0x5C`, ou seja, **1 bit de preenchimento (zero)** à direita — exatamente o `lixo = 1` do cabeçalho.

Por fim fecha os dois arquivos.

#### Conteúdo final de `saida.huff` (14 bytes)

| Parte | Bytes (hex) | Observação |
|---|---|---|
| Cabeçalho | `20 09` | lixo = 1, tamanho = 9 |
| Árvore | `2A 61 2A 62 2A 2A 64 63 72` | `* a * b * * d c r` |
| Dados | `5D AC 5C` | 23 bits + 1 de preenchimento |

O original tinha 11 bytes e o compactado tem 14. Para arquivos tão pequenos, o cabeçalho e a árvore pesam mais do que a economia dos bits. O Huffman compensa em arquivos maiores, onde o custo fixo da árvore se dilui.

### 4.8 `imprimirtabela`

Percorre `i = 0..255` e imprime só as linhas cujo primeiro caractere não é `'\0'`:

```
byte: 97 codigo: 0
byte: 98 codigo: 10
byte: 99 codigo: 1101
byte: 100 codigo: 1100
byte: 114 codigo: 111
```

(É a ordem **do byte**, não da frequência.) No `main` ela é chamada **depois** de `compactar`, como teste.

### 4.9 `liberaarvore`

Recursiva em **pós-ordem**: libera a esquerda, a direita, depois `item` e o próprio nó. Filhos têm que ser liberados antes do pai, senão se perde o ponteiro. Em nós internos, `item` é `NULL` e `free(NULL)` é permitido e não faz nada. Em folhas, libera o `unsigned char` que o `criarfolha` alocou.

---

## 5. Descompactando: execução passo a passo

Comando: `./huffman saida.huff recuperado.txt d`

### 5.1 `main`

`argc == 4` e `strcmp(argv[3], "d") == 0` → chama `descompactar(argv[1], argv[2])` e retorna `0`. Nenhuma frequência é contada: tudo que é preciso está dentro do arquivo `.huff`.

### 5.2 `descompactar` — abertura e cabeçalho

Abre o `.huff` (`"rb"`) e cria a saída (`"wb"`), com tratamento de erro. Lê os dois primeiros bytes:

```c
int lixo    = primeiro >> 5;                          // 0x20 >> 5 = 1
int tamanho = ((primeiro & 31) << 8) | segundo;       // ((0x20 & 31) << 8) | 9 = 9
```

- `primeiro >> 5` pega os **3 bits de cima** (lixo).
- `primeiro & 31` (`00011111`) pega os **5 bits de baixo** e `<< 8` os coloca como parte alta; `| segundo` completa os 13 bits.

Se algum dos dois for `EOF`, o arquivo é inválido: imprime aviso, fecha e retorna.

### 5.3 `lerarvore` — reconstruindo a árvore

Só é chamada se `tamanho > 0`. Lê em **pré-ordem**, o inverso do `escreverarvore`:

- Leu `*` → nó interno: lê recursivamente o filho esquerdo, depois o direito, e cria `criarno(NULL, 0, esq, dir)`.
- Leu `\` → lê o próximo byte (era um `*` ou `\` de verdade) e cria folha com ele.
- Qualquer outro → cria folha com o byte (`criarfolha(byte, 0)`).

As frequências ficam `0`, já que na descompactação só a **forma** da árvore importa.

Lendo `* a * b * * d c r`:

```
lê '*'  -> nó interno: esquerda = ?
  lê 'a'  -> folha a                        (esquerda de N4 pronta)
  lê '*'  -> nó interno (N3): esquerda = ?
    lê 'b'  -> folha b
    lê '*'  -> nó interno (N2): esquerda = ?
      lê '*'  -> nó interno (N1): esquerda = ?
        lê 'd'  -> folha d
        lê 'c'  -> folha c                  (N1 completo)
      lê 'r'  -> folha r                    (N2 completo)
                                            (N3 completo, N4 completo)
```

A árvore reconstruída é **idêntica** à original. `raiz` aponta para N4.

### 5.4 Decodificando os bits

```c
No* atual = raiz;
int byte = fgetc(arq);
while (raiz != NULL && byte != EOF) {
    proximo = fgetc(arq);
    int limite = 0;
    if (proximo == EOF) limite = lixo;
    for (int i = 7; i >= limite; i--) { ... }
    byte = proximo;
}
```

Lê com **um byte de antecedência** (`proximo`) justamente para saber se o byte atual é o **último**. Se for, `limite = lixo` faz o laço de bits parar antes dos bits de preenchimento (`i` vai de 7 até `lixo`, e não até 0).

Dentro do laço, para cada bit (do mais significativo para o menos):
- `bit == 0` → `atual = atual->esq`; `bit == 1` → `atual = atual->dir`.
- Se `atual` virou **folha** → grava o byte dela na saída e volta `atual = raiz`.

(O `if (raiz->esq == NULL && raiz->dir == NULL)` do começo do laço trata o caso de a árvore ser uma única folha, ver seção 7.)

Simulação com os 3 bytes de dados (`5D AC 5C`):

**Byte `0x5D` = `01011101`** (próximo = `0xAC`, `limite = 0`, lê os 8 bits)

| Bit | Movimento | Resultado |
|---|---|---|
| 0 | N4 → esq | folha `a` → **escreve `a`**, volta à raiz |
| 1 | N4 → dir | em N3 |
| 0 | N3 → esq | folha `b` → **escreve `b`**, volta à raiz |
| 1 | N4 → dir | em N3 |
| 1 | N3 → dir | em N2 |
| 1 | N2 → dir | folha `r` → **escreve `r`**, volta à raiz |
| 0 | N4 → esq | folha `a` → **escreve `a`**, volta à raiz |
| 1 | N4 → dir | em N3 *(ficou no meio de um código, continua no próximo byte)* |

**Byte `0xAC` = `10101100`** (próximo = `0x5C`, `limite = 0`)

| Bit | Movimento | Resultado |
|---|---|---|
| 1 | N3 → dir | em N2 |
| 0 | N2 → esq | em N1 |
| 1 | N1 → dir | folha `c` → **escreve `c`** |
| 0 | raiz → esq | folha `a` → **escreve `a`** |
| 1 | raiz → dir | em N3 |
| 1 | N3 → dir | em N2 |
| 0 | N2 → esq | em N1 |
| 0 | N1 → esq | folha `d` → **escreve `d`** |

Repare que o código de `c` (`1101`) atravessou a fronteira entre os dois bytes. Como `atual` **não é reiniciado entre bytes**, isso funciona.

**Byte `0x5C` = `01011100`** (próximo = `EOF` → `limite = lixo = 1`, então `i` vai de 7 até 1: só **7 bits**)

| Bit | Movimento | Resultado |
|---|---|---|
| 0 | raiz → esq | **escreve `a`** |
| 1 | raiz → dir | em N3 |
| 0 | N3 → esq | **escreve `b`** |
| 1 | raiz → dir | em N3 |
| 1 | N3 → dir | em N2 |
| 1 | N2 → dir | **escreve `r`** |
| 0 | raiz → esq | **escreve `a`** |
| *(1 bit)* | descartado | era o preenchimento |

Texto escrito: `a b r a c a d a b r a` → **`abracadabra`** ✔, idêntico ao original.

Em seguida `byte = proximo = EOF`, o `while` termina, e a função faz `liberaarvore(raiz)` e fecha os dois arquivos.

---

## 6. Ordem das chamadas (resumo)

**Compactar**

```
main
 ├─ contafrequencia
 ├─ criarlista
 │    ├─ criarfolha
 │    │    └─ criarno
 │    └─ inserirordenado
 ├─ imprimirlista
 │    └─ pegabyte
 ├─ montararvore
 │    ├─ criarno
 │    └─ inserirordenado
 ├─ criartabela
 │    └─ gerarcodigos (recursiva)
 │         └─ pegabyte
 ├─ compactar
 │    ├─ tamanhoarvore (recursiva)
 │    └─ escreverarvore (recursiva)
 ├─ imprimirtabela
 └─ liberaarvore (recursiva)
```

**Descompactar**

```
main
 └─ descompactar
      ├─ lerarvore (recursiva)
      │    ├─ criarno
      │    └─ criarfolha
      │         └─ criarno
      ├─ pegabyte
      └─ liberaarvore (recursiva)
```

---

## 7. Caso especial: arquivo com um único tipo de byte

Exemplo: `printf "aaa" > um.txt`.

1. `contafrequencia`: `freq['a'] = 3`.
2. `criarlista`: lista com um só nó, `a:3`.
3. `montararvore`: o laço `while (cabeca->prox != NULL)` **nem entra**, e a raiz é a própria folha `a`.
4. `criartabela`: raiz é folha → `tabela['a'] = "0"` (sem esse tratamento, `gerarcodigos` geraria um código vazio, que não codifica nada).
5. `compactar`: `total = 3 × 1 = 3` → `lixo = (8 - 3) % 8 = 5`; `tamanho = 1`.
   - Cabeçalho: `(5 << 5) | 0` = `0xA0` e `0x01`.
   - Árvore: `61` (`a`).
   - Dados: `000` → `00000000` após o deslocamento = `0x00`.
   - Arquivo: `A0 01 61 00`.
6. `descompactar`: `lixo = 5`, `tamanho = 1`, a árvore é uma folha. No byte de dados (último, `limite = 5`), `i` vai de 7 até 5 → 3 iterações. Como `raiz` é folha, cada iteração escreve `a` → **`aaa`** ✔. É para isso que serve o `if (raiz->esq == NULL && raiz->dir == NULL)` dentro do laço.

---

## 8. Pontos de atenção no código

Detalhes úteis para conhecer ou melhorar (nenhum impede o funcionamento nos casos comuns):

1. **Desempate muda os códigos.** O `<=` em `inserirordenado` faz o nó novo entrar *antes* dos de mesma frequência. Outro desempate gera uma árvore diferente, com códigos diferentes, mas igualmente ótima (mesmo tamanho total). Se alguma avaliação ou o Huxley esperar uma saída específica, o critério de desempate precisa bater com o esperado.
2. **`criarfolha` não checa `malloc`.** `criarno` checa e dá `exit(1)`, mas o `malloc` do `unsigned char` em `criarfolha` não é verificado antes de `*item = byte`.
3. **Erro de abertura na contagem não interrompe o `main`.** Se `contafrequencia` não conseguir abrir o arquivo, o programa continua com o vetor zerado; depois `compactar` também falha ao abrir e avisa de novo. Funciona, mas o aviso aparece duas vezes e o `main` retorna `0`.
4. **Arquivo lido duas vezes** (contagem e compactação). É inevitável com Huffman de duas passagens, mas por isso a entrada precisa ser um arquivo (não serve `stdin` em pipe).
5. **Limites de tamanho:** o campo `tamanho` tem 13 bits (máx. 8191). No pior caso (256 símbolos) a árvore tem 511 nós e até 2 bytes extras por folha escapada, então cabe com folga. E o `caminho[256]` basta, pois a profundidade máxima com 256 folhas é 255.
6. **Escape de `*` e `\`.** `tamanhoarvore` e `escreverarvore` precisam concordar (2 bytes para essas folhas), e `lerarvore` desfaz o escape. Vale testar um arquivo contendo `*` e `\` para exercitar esse caminho.
7. **Arquivo vazio:** gera só o cabeçalho `00 00` (lixo 0, tamanho 0); `descompactar` não lê árvore (`tamanho == 0`) e produz um arquivo vazio.
8. **Quebra de linha final:** muitos editores adicionam `\n` ao salvar; ele conta como um símbolo (byte 10) e muda a árvore e os números.
9. **`imprimirtabela` e `imprimirlista`** são de depuração: se o programa for avaliado por saída padrão, esses `printf` podem precisar ser removidos.
10. **`descompactar` confia no arquivo.** Não valida se a árvore lida é consistente nem se `atual` pode virar `NULL` em arquivo corrompido (um nó interno sempre tem os dois filhos numa árvore válida, mas um arquivo adulterado pode quebrar essa premissa).
