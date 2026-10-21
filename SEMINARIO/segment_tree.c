#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    SOMA = 1,
    MINIMO = 2,
    MAXIMO = 3
} TipoOperacao;

typedef struct {
    int *arvore;
    int n;
    TipoOperacao operacao;
    int valor_neutro;
} SegmentTree;

int aplicar_operacao(int a, int b, TipoOperacao operacao) {
    if (operacao == SOMA) {
        return a + b;
    } else if (operacao == MINIMO) {
        return (a < b) ? a : b;
    } else if (operacao == MAXIMO) {
        return (a > b) ? a : b;
    }
    return 0;
}

void construir(SegmentTree *st, int *dados, int no, int inicio, int fim) {
    if (inicio == fim) {
        st->arvore[no] = dados[inicio];
        return;
    }
    int meio = (inicio + fim) / 2;
    construir(st, dados, 2 * no, inicio, meio);
    construir(st, dados, 2 * no + 1, meio + 1, fim);
    st->arvore[no] = aplicar_operacao(st->arvore[2 * no], st->arvore[2 * no + 1], st->operacao);
}

void atualizar_rec(SegmentTree *st, int no, int inicio, int fim, int indice, int valor) {
    if (inicio == fim) {
        st->arvore[no] = valor;
        return;
    }
    int meio = (inicio + fim) / 2;
    if (indice <= meio) {
        atualizar_rec(st, 2 * no, inicio, meio, indice, valor);
    } else {
        atualizar_rec(st, 2 * no + 1, meio + 1, fim, indice, valor);
    }
    st->arvore[no] = aplicar_operacao(st->arvore[2 * no], st->arvore[2 * no + 1], st->operacao);
}

void atualizar(SegmentTree *st, int *dados, int indice, int valor) {
    dados[indice] = valor; // Atualiza também o array original
    atualizar_rec(st, 1, 0, st->n - 1, indice, valor);
}

int consultar_rec(SegmentTree *st, int no, int inicio, int fim, int esquerda, int direita) {
    if (direita < inicio || esquerda > fim) {
        return st->valor_neutro;
    }
    if (esquerda <= inicio && fim <= direita) {
        return st->arvore[no];
    }
    int meio = (inicio + fim) / 2;
    int resultado_esquerda = consultar_rec(st, 2 * no, inicio, meio, esquerda, direita);
    int resultado_direita = consultar_rec(st, 2 * no + 1, meio + 1, fim, esquerda, direita);
    return aplicar_operacao(resultado_esquerda, resultado_direita, st->operacao);
}

int consultar(SegmentTree *st, int esquerda, int direita) {
    return consultar_rec(st, 1, 0, st->n - 1, esquerda, direita);
}

void inicializar(SegmentTree *st, int *dados, int n, TipoOperacao operacao) {
    st->n = n;
    st->operacao = operacao;

    if (operacao == SOMA) {
        st->valor_neutro = 0;
    } else if (operacao == MINIMO) {
        st->valor_neutro = INT_MAX;
    } else if (operacao == MAXIMO) {
        st->valor_neutro = INT_MIN;
    }

    st->arvore = (int *)malloc(4 * n * sizeof(int));
    if (n > 0) {
        construir(st, dados, 1, 0, n - 1);
    }
}

void liberar(SegmentTree *st) {
    free(st->arvore);
}

int main() {
    int n;

    printf("Digite o tamanho do array: ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        printf("Tamanho invalido.\n");
        return 1;
    }

    int *dados = (int *)malloc(n * sizeof(int));
    printf("Digite os %d elementos do array separados por espaco: ", n);
    for (int i = 0; i < n; i++) {
        scanf("%d", &dados[i]);
    }
    // Limpa o buffer de entrada (descarta tudo o que sobrou na linha, incluindo excessos e o '\n')
    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    int rodando = 1;
    while (rodando) {
        int op;
        printf("\n--- ESCOLHA O TIPO DE OPERACAO ---\n");
        printf("1 - Soma\n");
        printf("2 - Minimo\n");
        printf("3 - Maximo\n");
        printf("4 - Sair do programa\n");
        printf("Opcao: ");
        scanf("%d", &op);

        if (op == 4) {
            break;
        }
        if (op < 1 || op > 3) {
            printf("Opcao invalida.\n");
            continue;
        }

        SegmentTree st;
        inicializar(&st, dados, n, (TipoOperacao)op);

        int dentro_menu = 1;
        while (dentro_menu) {
            int escolha;
            printf("\n--- MENU DE CONSULTA/ATUALIZACAO ---\n");
            printf("1 - Consultar intervalo\n");
            printf("2 - Atualizar elemento\n");        
            printf("3 - Voltar ao menu de operacoes\n");
            printf("Escolha uma opcao: ");
            scanf("%d", &escolha);

            if (escolha == 1) {
                int esq, dir;
                printf("Digite o indice inicial (0 a %d): ", n - 1);
                scanf("%d", &esq);
                printf("Digite o indice final (0 a %d): ", n - 1);
                scanf("%d", &dir);
                int resultado = consultar(&st, esq, dir);
                printf("Resultado da consulta: %d\n", resultado);

            } else if (escolha == 2) {
                int idx, val;
                printf("Digite o indice a atualizar (0 a %d): ", n - 1);
                scanf("%d", &idx);
                printf("Digite o novo valor: ");
                scanf("%d", &val);
                atualizar(&st, dados, idx, val); // Passa os 'dados' para manter atualizado
                printf("Valor atualizado com sucesso.\n");
                
            } else if (escolha == 3) {
                dentro_menu = 0; // Volta para o menu de operações corrigindo aquele problemda da reuniao
            } else {
                printf("Opcao invalida.\n");
            }
        }

        liberar(&st);
    }

    free(dados);
    printf("Programa encerrado.\n");
    return 0;
}
