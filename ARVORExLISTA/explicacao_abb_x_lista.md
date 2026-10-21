# Explicação do projeto "ABB × Lista" (`abbxlista` em C + `grafico.r` em R) — "rodando" o código passo a passo

O projeto tem **duas partes** que trabalham em sequência:

1. **`abbxlista` (C):** cria uma lista encadeada e uma árvore binária de busca (ABB) com os mesmos números aleatórios, sorteia alvos, **conta quantas comparações** cada estrutura precisa para buscar cada alvo e grava tudo num arquivo CSV.
2. **`grafico.r` (R):** lê esse CSV e desenha um gráfico PNG comparando as duas estruturas.

As funções são explicadas **na ordem em que são chamadas** durante uma execução real. Primeiro vem um exemplo **pequeno, simulado à mão** (7 números), para ver cada passo; depois uma **execução real** com os valores do programa (1000 números e 50 sorteios).

---

## 0. A ideia geral

Pergunta do experimento: *"Quanto esforço (comparações) custa buscar um valor numa lista encadeada em comparação com uma ABB?"*

| Estrutura | Como busca | Custo esperado |
|---|---|---|
| **Lista encadeada** | Percorre nó a nó, do início ao fim | O(n) |
| **ABB** | A cada nó decide ir à esquerda (menor) ou à direita (maior), descartando metade | O(altura), em torno de O(log n) quando a árvore é razoavelmente balanceada |

O programa **mede** isso na prática: para cada busca, conta as comparações e salva. O script em R transforma esses números em gráficos.

---

## 1. Constantes e estruturas

```c
#define N 1000            // quantidade de números inseridos nas estruturas
#define QTD_SORTEIOS 50   // quantidade de buscas (alvos sorteados)
```

### Lista encadeada

```c
struct No { int dado; struct No *proximo; };
typedef struct No No;
```

Cada nó guarda um número (`dado`) e aponta para o próximo (`proximo`). O último aponta para `NULL`.

### ABB

```c
typedef struct NoABB {
    int dado;
    struct NoABB* esquerda;   // valores menores
    struct NoABB* direita;    // valores maiores
} NoABB;
```

Regra da ABB: tudo na subárvore **esquerda** é **menor** que o nó; tudo na **direita** é **maior**.

---

## 2. O exemplo pequeno (simulado à mão)

Para ver cada passo sem 1000 números, imagine `N = 7` e que os 7 números sorteados, nesta ordem, foram:

```
40, 20, 60, 10, 30, 50, 20
```

(Repare no **20 repetido**: o programa real também pode sortear repetidos, pois `rand() % 10000` só tem 10000 possibilidades.)

E que depois os **5 alvos** sorteados foram:

```
30, 40, 55, 20, 10
```

---

## 3. Execução da parte em C, passo a passo

### 3.1 `main` — início

```c
srand(time(NULL));
No* lista = NULL;
NoABB* abb = NULL;
printf("GERANDO E INSERINDO %d DADOS NAS ESTRUTURAS...\n", N);
```

- `srand(time(NULL))` inicializa o gerador de números aleatórios com a hora atual. Por isso **cada execução gera números diferentes**.
- `lista` e `abb` começam em `NULL` (estruturas vazias).

### 3.2 `main` — laço de inserção

```c
for (int i = 0; i < N; i++) {
    int sorteado = rand() % 10000;       // número entre 0 e 9999
    lista = inserir_lista(lista, sorteado);
    abb = inserir_na_abb(abb, sorteado);
}
```

Cada número sorteado é inserido **nas duas estruturas**, para que a comparação seja justa.

---

### 3.3 `inserir_lista`

```c
No* inserir_lista(No *inicio, int valor) {
    No *novo = malloc(sizeof(No));
    novo->dado = valor;
    novo->proximo = inicio;
    return novo;
}
```

Insere **no início** da lista, em O(1):
1. Cria o nó novo.
2. Faz ele apontar para o antigo primeiro (`inicio`).
3. Devolve o novo nó, que passa a ser o início (por isso `lista = inserir_lista(lista, ...)`).

**Consequência:** o último número inserido fica **na frente** da lista (ordem invertida).

Simulando os 7 números:

| Inserção | Valor | Lista depois |
|---|---|---|
| 1 | 40 | `40 → NULL` |
| 2 | 20 | `20 → 40 → NULL` |
| 3 | 60 | `60 → 20 → 40 → NULL` |
| 4 | 10 | `10 → 60 → 20 → 40 → NULL` |
| 5 | 30 | `30 → 10 → 60 → 20 → 40 → NULL` |
| 6 | 50 | `50 → 30 → 10 → 60 → 20 → 40 → NULL` |
| 7 | 20 | `20 → 50 → 30 → 10 → 60 → 20 → 40 → NULL` |

A lista guarda **todos** os valores, **inclusive o 20 repetido** (7 nós).

### 3.4 `inserir_na_abb` (+ `criar_no_abb`)

```c
NoABB* inserir_na_abb(NoABB* raiz, int valor) {
    if (raiz == NULL) return criar_no_abb(valor);
    if (valor < raiz->dado)       raiz->esquerda = inserir_na_abb(raiz->esquerda, valor);
    else if (valor > raiz->dado)  raiz->direita  = inserir_na_abb(raiz->direita, valor);
    return raiz;
}
```

Recursiva:
- Chegou num lugar vazio (`NULL`) → cria o nó ali (`criar_no_abb` aloca e deixa `esquerda` e `direita` em `NULL`).
- `valor` menor → desce à esquerda; maior → desce à direita.
- **Igual** → não cai em nenhum dos dois `if`, então **não insere nada** e devolve `raiz`. Ou seja, **valores repetidos são ignorados na ABB**.
- A atribuição `raiz->esquerda = inserir_na_abb(...)` "religa" o ponteiro ao devolver, e retorna sempre `raiz` para manter a árvore conectada.

Simulando:

| Inserção | Valor | O que acontece | 
|---|---|---|
| 1 | 40 | árvore vazia → vira a **raiz** |
| 2 | 20 | `20 < 40` → esquerda vazia → novo nó à esquerda de 40 |
| 3 | 60 | `60 > 40` → direita vazia → novo nó à direita de 40 |
| 4 | 10 | `10 < 40` → vai ao 20 → `10 < 20` → esquerda vazia → novo nó |
| 5 | 30 | `30 < 40` → vai ao 20 → `30 > 20` → direita vazia → novo nó |
| 6 | 50 | `50 > 40` → vai ao 60 → `50 < 60` → esquerda vazia → novo nó |
| 7 | 20 | `20 < 40` → vai ao 20 → **igual**: nada é inserido |

ABB final (6 nós, o segundo 20 não entrou):

```
        40
      /    \
    20      60
   /  \    /
 10   30  50
```

---

### 3.5 `main` — abrindo o CSV

```c
FILE* csv = fopen("mediadecomparacoes.csv", "w");
if (csv == NULL) { printf("Erro ao criar arquivo mediadecomparacoes.csv\n"); return 1; }
fprintf(csv, "Sorteio,Alvo,Comp_Lista,Comp_ABB\n");
printf("EXECUTANDO %d SORTEIOS E CONTANDO COMPARAÇÕES \n\n", QTD_SORTEIOS);
```

- Cria (ou sobrescreve) o arquivo `mediadecomparacoes.csv` **na pasta de onde o programa foi executado**.
- Se não conseguir criar, avisa e termina com código 1.
- Escreve o **cabeçalho** do CSV: `Sorteio,Alvo,Comp_Lista,Comp_ABB`.

### 3.6 `main` — laço dos sorteios

```c
for (int i = 1; i <= QTD_SORTEIOS; i++) {
    int alvo = rand() % 10000;
    int comparacoes_lista = 0;
    int comparacoes_abb = 0;

    busca_lista(lista, alvo, &comparacoes_lista);
    buscar_ABB(abb, alvo, &comparacoes_abb);

    fprintf(csv, "%d,%d,%d,%d\n", i, alvo, comparacoes_lista, comparacoes_abb);

    if (i <= 5) { printf("Sorteio %2d | Alvo: %4d | Lista: %4d comp. | ABB: %2d comp.\n", ...); }
}
```

Para cada sorteio:
1. Sorteia um `alvo` (também entre 0 e 9999).
2. Zera os dois contadores.
3. Busca o alvo **na lista** e **na ABB**, passando o endereço (`&`) do contador para que a função **escreva** nele a quantidade de comparações.
4. Grava uma linha no CSV: `número do sorteio, alvo, comparações da lista, comparações da ABB`.
5. Só os **5 primeiros** sorteios são impressos no terminal (o resto fica só no CSV).

---

### 3.7 `busca_lista`

```c
int busca_lista(No* inicio, int dado_sorteado, int* comparacoes) {
    *comparacoes = 0;
    No* atual = inicio;
    while (atual != NULL) {
        (*comparacoes)++;
        if (atual->dado == dado_sorteado) return 1;
        atual = atual->proximo;
    }
    return 0;
}
```

Busca **sequencial**. Para cada nó visitado conta **1 comparação**. Se achar, retorna `1`; se chegar ao fim, retorna `0`. Quando o alvo **não existe**, a função sempre percorre **todos** os nós (pior caso).

Lista do exemplo: `20 → 50 → 30 → 10 → 60 → 20 → 40 → NULL`.

| Alvo | Percurso | Comparações | Achou? |
|---|---|---|---|
| **30** | 20, 50, 30 ✔ | **3** | sim |
| **40** | 20, 50, 30, 10, 60, 20, 40 ✔ | **7** | sim (é o último!) |
| **55** | 20, 50, 30, 10, 60, 20, 40 … fim | **7** | **não** |
| **20** | 20 ✔ | **1** | sim (está na frente) |
| **10** | 20, 50, 30, 10 ✔ | **4** | sim |

### 3.8 `buscar_ABB`

```c
int buscar_ABB(NoABB* raiz, int valor, int *comparacoes) {
    if (raiz == NULL) return 0;
    (*comparacoes)++;
    if (valor == raiz->dado)      return 1;
    else if (valor < raiz->dado)  return buscar_ABB(raiz->esquerda, valor, comparacoes);
    else                          return buscar_ABB(raiz->direita, valor, comparacoes);
}
```

Recursiva. Em cada nó visitado conta **1 comparação** e decide:
- Chegou em `NULL` → não existe (retorna `0`, **sem contar** comparação, pois não há nó para comparar).
- Igual → achou (retorna `1`).
- Menor → continua pela esquerda; maior → continua pela direita.

> Diferente de `busca_lista`, esta função **não zera** `*comparacoes`. Quem zera é o `main` (`int comparacoes_abb = 0;` a cada sorteio). Ao reutilizar a função em outro lugar, é preciso lembrar disso.

ABB do exemplo: `40` na raiz; `20` e `60` abaixo; `10`, `30` sob o 20; `50` sob o 60.

| Alvo | Percurso | Comparações | Achou? |
|---|---|---|---|
| **30** | 40 (30<40 → esq) → 20 (30>20 → dir) → 30 ✔ | **3** | sim |
| **40** | 40 ✔ | **1** | sim (é a raiz) |
| **55** | 40 (→ dir) → 60 (55<60 → esq) → 50 (55>50 → dir) → `NULL` | **3** | **não** |
| **20** | 40 (→ esq) → 20 ✔ | **2** | sim |
| **10** | 40 (→ esq) → 20 (→ esq) → 10 ✔ | **3** | sim |

### 3.9 Resultado do exemplo pequeno: o CSV

```
Sorteio,Alvo,Comp_Lista,Comp_ABB
1,30,3,3
2,40,7,1
3,55,7,3
4,20,1,2
5,10,4,3
```

(Esses números foram conferidos executando as funções originais com esses valores.)

Médias que o R vai calcular depois:
- **Lista:** (3 + 7 + 7 + 1 + 4) / 5 = **4,4**
- **ABB:** (3 + 1 + 3 + 2 + 3) / 5 = **2,4**

Observe que a lista **às vezes ganha**: o alvo 20 estava na frente da lista (1 comparação contra 2 da ABB). Com poucos dados a diferença é pequena. Ela só explode quando a lista cresce, como se vê na execução real.

---

### 3.10 `main` — fechando e liberando

```c
fclose(csv);
printf("... \n Dados salvos com sucesso em mediadecomparacoes.csv\n");
liberar_lista(lista);
liberar_ABB(abb);
```

`fclose` garante que tudo foi gravado no disco **antes** de o R tentar ler o arquivo. Depois as duas estruturas são liberadas.

#### `liberar_lista`

```c
while (inicio != NULL) {
    No* temporario = inicio;
    inicio = inicio->proximo;
    free(temporario);
}
```

Guarda o nó atual em `temporario`, **avança** o ponteiro e só então libera (senão se perderia o caminho para o resto da lista).

#### `liberar_ABB`

Recursiva em **pós-ordem**: libera a subárvore esquerda, a direita e, por último, o próprio nó (os filhos precisam ser liberados antes do pai).

---

### 3.11 `main` — chamando o R e abrindo a imagem

```c
system("cd /d \"C:\\Users\\...\\output\" && \"C:\\Program Files\\R\\R-4.6.1\\bin\\Rscript.exe\" grafico.R");
system("cmd /c start \"\" \"C:\\Users\\...\\output\\grafico_comparacao.png\"");
return 0;
```

- A **1ª chamada** troca para a pasta `output` (`cd /d`, comando do Windows) e executa o `grafico.R` com o `Rscript.exe`. É isso que gera o PNG.
- A **2ª chamada** (`cmd /c start ...`) **abre a imagem** no visualizador padrão do Windows.

`system()` executa um comando de terminal; aqui, comandos do **Windows** (`cd /d`, `cmd /c start`, `.exe`) com **caminhos fixos** da máquina do autor.

---

## 4. Execução da parte em R, passo a passo (`grafico.r`)

### 4.1 Pasta de trabalho e leitura do CSV

```r
setwd("C:/Users/olive/OneDrive/Desktop/Estrutura de Dados/projeto/arvorexlista/output")
dados <- read.csv("mediadecomparacoes.csv")
```

- `setwd(...)` define a pasta onde o R vai ler e gravar. O comentário diz que é **exatamente onde o C salva o CSV**, então o executável em C precisa ser rodado a partir dessa pasta `output`.
- `read.csv` lê o arquivo para um **data frame** `dados`, com uma coluna para cada campo do cabeçalho: `dados$Sorteio`, `dados$Alvo`, `dados$Comp_Lista`, `dados$Comp_ABB`.

No exemplo pequeno, `dados` seria:

| Sorteio | Alvo | Comp_Lista | Comp_ABB |
|---|---|---|---|
| 1 | 30 | 3 | 3 |
| 2 | 40 | 7 | 1 |
| 3 | 55 | 7 | 3 |
| 4 | 20 | 1 | 2 |
| 5 | 10 | 4 | 3 |

### 4.2 Abrindo o arquivo de imagem

```r
png("grafico_comparacao.png", width = 900, height = 450)
par(mfrow = c(1, 2))
```

- `png(...)` abre um "dispositivo gráfico": tudo que for desenhado a partir daqui vai para o arquivo PNG de 900×450 pixels, e não para a tela.
- `par(mfrow = c(1, 2))` divide a imagem em **1 linha × 2 colunas**: os dois gráficos ficam lado a lado.

### 4.3 Gráfico 1: comparações por consulta (linhas)

```r
plot(dados$Sorteio, dados$Comp_Lista, type = "b", col = "firebrick", pch = 19, lwd = 2,
     ylim = c(0, max(dados$Comp_Lista) * 1.1),
     xlab = "Número do Sorteio", ylab = "Número de Comparações",
     main = "Comparações por Consulta")
lines(dados$Sorteio, dados$Comp_ABB, type = "b", col = "steelblue", pch = 17, lwd = 2)
grid()
legend("topright", legend = c("Lista Encadeada", "ABB"),
       col = c("firebrick", "steelblue"), pch = c(19, 17), lwd = 2, bty = "n")
```

- `plot(x, y, ...)` desenha a **série da lista**: x = número do sorteio, y = comparações. `type = "b"` desenha **pontos e linhas**; `pch = 19` são círculos cheios; `lwd = 2` é a espessura; `col = "firebrick"` é vermelho-tijolo.
- `ylim = c(0, max(Comp_Lista) * 1.1)` fixa o eixo Y de 0 até 10% acima do maior valor da lista. Isso é importante porque o `plot` **define a escala com a primeira série** (a da lista, que tem os valores maiores), e a ABB, bem menor, é desenhada na mesma escala.
- `lines(...)` **acrescenta** a série da ABB por cima do mesmo gráfico (`steelblue`, triângulos `pch = 17`).
- `grid()` desenha a grade; `legend("topright", ...)` coloca a legenda no canto superior direito, sem moldura (`bty = "n"`).

No exemplo pequeno: o eixo Y vai de 0 a `7 × 1,1 = 7,7`.

### 4.4 Gráfico 2: média geral (barras)

```r
media_lista <- mean(dados$Comp_Lista)
media_abb   <- mean(dados$Comp_ABB)
medias <- c(media_lista, media_abb)

bp <- barplot(medias, names.arg = c("Lista", "ABB"), col = c("firebrick", "steelblue"),
              ylab = "Média de Comparações", main = "Média de Esforço de Busca",
              ylim = c(0, max(medias) * 1.2))
text(x = bp, y = medias / 2, labels = round(medias, 1), col = "white", font = 2, cex = 1.2)
```

- `mean(...)` calcula a média de cada coluna. No exemplo: `media_lista = 4,4` e `media_abb = 2,4`.
- `c(...)` junta as duas médias num vetor: `medias = c(4.4, 2.4)`.
- `barplot` desenha **uma barra por valor**. Ele **devolve as posições horizontais** do centro das barras, guardadas em `bp`.
- `ylim = c(0, max(medias) * 1.2)` deixa 20% de folga no topo (no exemplo, até 5,28).
- `text(x = bp, y = medias / 2, labels = round(medias, 1), ...)` escreve o valor **no meio de cada barra** (`y = medias / 2`), em branco, negrito (`font = 2`), com 1 casa decimal. Aqui aparecem os rótulos "4.4" e "2.4".

### 4.5 Fechando o arquivo

```r
dev.off()
```

Fecha o dispositivo gráfico e **grava o PNG em disco**. Sem essa linha, a imagem pode ficar vazia ou incompleta.

---

## 5. Execução real (N = 1000, 50 sorteios)

Agora com os valores do programa. **Os números mudam a cada execução** (o `srand(time(NULL))` usa a hora). Os números abaixo vêm de **uma execução de exemplo** que fiz com semente fixa num ambiente Linux, só para ilustrar a ordem de grandeza; no seu computador os valores exatos serão outros.

Saída no terminal:

```
GERANDO E INSERINDO 1000 DADOS NAS ESTRUTURAS...
EXECUTANDO 50 SORTEIOS E CONTANDO COMPARAÇÕES 

Sorteio  1 | Alvo: 6824 | Lista: 1000 comp. | ABB: 18 comp.
Sorteio  2 | Alvo: 2480 | Lista: 1000 comp. | ABB: 15 comp.
Sorteio  3 | Alvo: 1607 | Lista: 1000 comp. | ABB: 17 comp.
Sorteio  4 | Alvo: 6758 | Lista: 1000 comp. | ABB: 14 comp.
Sorteio  5 | Alvo: 9853 | Lista: 1000 comp. | ABB:  7 comp.
... 
 Dados salvos com sucesso em mediadecomparacoes.csv
```

Primeiras linhas do CSV:

```
Sorteio,Alvo,Comp_Lista,Comp_ABB
1,6824,1000,18
2,2480,1000,15
3,1607,1000,17
4,6758,1000,14
5,9853,1000,7
6,7135,1000,14
7,4403,1000,14
```

Resumo dessa execução (cálculos sobre as 50 linhas do CSV):

| | Lista | ABB |
|---|---|---|
| **Média de comparações** | **989,0** | **13,0** |
| Maior valor | 1000 | 19 |

Nessa execução a ABB ficou com 947 nós distintos (de 1000 números sorteados) e altura 20.

O que o gráfico vai mostrar:
- **Gráfico 1:** a linha vermelha (lista) fica praticamente **colada em 1000**, e a linha azul (ABB) fica **rente ao zero**, na faixa de ~7 a ~19. O eixo Y vai até `1000 × 1,1 = 1100`.
- **Gráfico 2:** duas barras, uma altíssima (≈ 989) e outra quase invisível (≈ 13), com os rótulos no meio de cada uma.

### Por que a lista quase sempre dá exatamente 1000?

O alvo é sorteado entre 10000 valores possíveis e a estrutura só tem ~1000 números. Então a **maioria dos alvos nem existe** nas estruturas (nessa execução, só 2 dos 50 alvos foram achados antes do fim da lista). Quando o valor não existe, a lista percorre **todos os 1000 nós** e conta 1000. A ABB, nesses casos, desce até um `NULL`, o que custa só alguns comparações (a profundidade de um caminho da árvore, em torno de 13 em média).

---

## 6. Ordem das chamadas (resumo)

```
abbxlista (C)
main
 ├─ srand(time(NULL))
 ├─ inserir_lista               (N vezes)
 ├─ inserir_na_abb (recursiva)  (N vezes)
 │    └─ criar_no_abb
 ├─ fopen / fprintf             (cabeçalho do CSV)
 ├─ para cada um dos 50 sorteios:
 │    ├─ busca_lista
 │    ├─ buscar_ABB (recursiva)
 │    └─ fprintf                (linha do CSV)
 ├─ fclose
 ├─ liberar_lista
 ├─ liberar_ABB (recursiva)
 ├─ system(... Rscript grafico.R)        ──►  grafico.r (R)
 │                                            ├─ setwd
 │                                            ├─ read.csv
 │                                            ├─ png
 │                                            ├─ par(mfrow)
 │                                            ├─ plot / lines / grid / legend   (gráfico 1)
 │                                            ├─ mean / barplot / text          (gráfico 2)
 │                                            └─ dev.off
 └─ system(cmd /c start ... .png)        (abre o PNG)
```

---

## 7. Pontos de atenção

Alguns detalhes úteis para conhecer ou melhorar (nenhum impede o funcionamento na máquina em que o projeto foi montado):

1. **Caminhos fixos e específicos do Windows.** Os dois `system(...)` (e o `setwd` do R) têm o caminho completo da pasta do projeto e do `Rscript.exe` da versão instalada (`R-4.6.1`). Em outro computador, outro usuário, outra versão do R ou outro sistema (Linux/macOS), o programa em C continua gerando o CSV, mas as chamadas ao R falham. Uma alternativa é usar caminhos relativos, ou rodar o R separadamente.
2. **Local do CSV.** O C grava o CSV na **pasta de execução atual**, e o R lê da pasta `output`. Os dois só combinam se o executável for rodado **de dentro de `output`**.
3. **Nome do script:** o C chama `grafico.R` (R maiúsculo) e o arquivo se chama `grafico.r`. No Windows tanto faz, mas em Linux/macOS a diferença de maiúsculas/minúsculas quebraria.
4. **`malloc` sem verificação** em `inserir_lista` e `criar_no_abb` (não testam se retornou `NULL`).
5. **ABB não balanceada.** Inserir números aleatórios costuma dar uma árvore razoável (altura ~20 para ~950 nós), mas se os dados chegassem **ordenados**, a ABB viraria uma lista e perderia a vantagem (O(n)). Árvores balanceadas (AVL, rubro-negra) resolvem isso.
6. **Duplicatas:** a lista guarda todos os repetidos, a ABB ignora. Por isso as duas estruturas não têm exatamente o mesmo número de nós (1000 na lista, ~950 na ABB). A comparação continua válida, só vale saber disso.
7. **Contagem diferente entre as buscas:** em `buscar_ABB` chegar ao `NULL` não conta comparação, e em `busca_lista` também não (o `while` termina antes de contar). As duas contam apenas nós realmente comparados, então a medida é equivalente.
8. **`buscar_ABB` não zera o contador** (quem zera é o `main`); `busca_lista` zera sozinha. Vale padronizar.
9. **Poucas amostras:** com 50 sorteios, a média tem alguma variação de uma execução para outra. Dá para aumentar `QTD_SORTEIOS`, ou usar `rand()` mais cuidadosamente (em alguns sistemas, `rand()` tem alcance pequeno, como 0 a 32767 no Windows, o que afeta a distribuição de `rand() % 10000`).
10. **Mistura de dados achados e não achados.** O gráfico não distingue alvo existente de alvo inexistente. Como quase todos são inexistentes, a lista aparece sempre no pior caso. Para estudar o caso médio de uma busca **bem-sucedida**, seria preciso sortear os alvos **dentro** dos valores já inseridos.
