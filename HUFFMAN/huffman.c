#include "huffman.h"

struct no {
    void *item;
    int freq;
    void *esq;
    void *dir;
    void *prox;
}  ;
No* criarno(void* item, int freq, void* esq, void* dir){    No *novo = (No*) malloc (sizeof(No));
    if (novo == NULL) {
        printf("erro de alocacao\n");
        exit(1);
    }
    novo-> item = item;
    novo-> freq = freq;
    novo-> esq = esq;
    novo-> dir = dir;
    novo-> prox = NULL;
    return novo;
}
No* criarfolha(unsigned char byte, int freq) {
    unsigned char *item = (unsigned char*) malloc (sizeof(unsigned char));
    *item = byte;
    return criarno(item, freq, NULL, NULL);
}
unsigned char pegabyte(No* no) {
    unsigned char *item = no-> item;
    return *item;
}
void liberaarvore(No* raiz) {
    if (raiz == NULL)
        return;
    liberaarvore((No*) raiz-> esq);
    liberaarvore((No*) raiz-> dir);
        free(raiz-> item);
    free(raiz);
}
void contafrequencia (char *nome_arquivo, unsigned int freq_vetor[]){
    for (int i = 0; i < 256; i++)  {
        freq_vetor[i] = 0;
    }
    FILE *arq = fopen(nome_arquivo, "rb");
    if (arq == NULL) {
        printf("erro ao abrir o arquivo\n");
        return;
    }
    int byte;
    while ((byte = fgetc(arq)) != EOF) {
        freq_vetor[(unsigned char)byte]++;
}
    fclose(arq);
    }
No* inserirordenado (No* cabeca, No* novo){
    if (cabeca == NULL || novo-> freq <= cabeca-> freq){
        novo->prox = cabeca;
        return novo;
    }
    No* atual = cabeca;
    
    No* prox_no = (No*) atual-> prox;
        while (prox_no != NULL && prox_no->freq < novo-> freq) {
        atual = atual->prox;
        prox_no = (No*) atual-> prox;
    }
    novo-> prox = atual-> prox;
    atual-> prox = novo;
    return cabeca;
}
No* criarlista(unsigned int freq_vetor[]) {
    No* cabeca = NULL;
    for (int i = 0; i < 256; i++) {
        if (freq_vetor[i] > 0) {
            No* novo = criarfolha(i, freq_vetor[i]);
            cabeca = inserirordenado(cabeca, novo);
        }
    }
    return cabeca;
}
void imprimirlista(No* cabeca) {
    No* atual = cabeca;
    while (atual != NULL) {
        printf("byte: %d freq: %d\n", pegabyte(atual), atual->freq);
        atual = atual->prox;
    }}
No* montararvore(No* cabeca) {
    while (cabeca != NULL && cabeca->prox != NULL) {
        No* esq = cabeca;
        No* dir = esq-> prox;
        cabeca = dir-> prox;
        esq-> prox = NULL;
        dir-> prox = NULL;

        No* novo = criarno(NULL, esq-> freq + dir-> freq, esq, dir);
        cabeca = inserirordenado(cabeca, novo);
    }
    return cabeca;
}
void gerarcodigos(No* raiz, char caminho[], int nivel, char tabela[256][256]) {
    if (raiz==NULL) {
        return;
    }
    No* esq = raiz-> esq;
    No* dir = raiz-> dir;
    if (esq == NULL && dir == NULL) {
        caminho[nivel] = '\0';
        strcpy(tabela[pegabyte(raiz)], caminho);
        return;
    }
    caminho[nivel] = '0';
    gerarcodigos(esq, caminho, nivel + 1, tabela);
    caminho[nivel] = '1';
    gerarcodigos(dir, caminho, nivel + 1, tabela);
}

void criartabela(No* raiz, char tabela[256][256]) {
    char caminho[256];
    for (int i = 0; i < 256; i++) {
        tabela[i][0] = '\0';
    }
    if (raiz==NULL) {
        return;
    }
    if (raiz-> esq== NULL && raiz-> dir==NULL) {
        strcpy(tabela[pegabyte(raiz)], "0");
        return; }
    gerarcodigos(raiz, caminho, 0, tabela);
}

void imprimirtabela(char tabela[256] [256]) {
    for (int i = 0; i < 256; i++) {
        if (tabela[i][0] != '\0') {
            printf("byte: %d codigo: %s\n", i, tabela[i]);
    }
    }
    }
    int tamanhoarvore(No* raiz) {
    if (raiz == NULL) {
        return 0;
    }
    if (raiz-> esq == NULL && raiz-> dir == NULL) {
        if (pegabyte(raiz) == '*' || pegabyte(raiz) == '\\') {
            return 2;
        }
        return 1;
    }
    return 1 + tamanhoarvore(raiz-> esq) + tamanhoarvore(raiz-> dir);
}

void escreverarvore(No* raiz, FILE *saida) {
    if (raiz == NULL) {
        return;
    }
    if (raiz-> esq == NULL && raiz-> dir == NULL) {
        if (pegabyte(raiz) == '*' || pegabyte(raiz) == '\\') {
            fputc('\\', saida);
        }
        fputc(pegabyte(raiz), saida);
    } else {
        fputc('*', saida);
        escreverarvore(raiz-> esq, saida);
        escreverarvore(raiz-> dir, saida);
    }
}

No* lerarvore(FILE *arq) {
    int byte = fgetc(arq);
    if (byte == '*') {
        No* esq = lerarvore(arq);
        No* dir = lerarvore(arq);
        return criarno(NULL, 0, esq, dir);
    }
    if (byte == '\\') {
        byte = fgetc(arq);
    }
    return criarfolha(byte, 0);
}
void compactar(char *nome_arquivo, char *nome_saida, unsigned int freq_vetor[], char tabela[256][256], No* raiz) {
    FILE *arq = fopen(nome_arquivo, "rb");
    if (arq== NULL) {
        printf("erro ao abrir o arquivo\n");
        return;
    }
    FILE *saida = fopen(nome_saida, "wb");
    if (saida==NULL) {
        printf("erro ao criar o arquivo\n");
        fclose(arq);
        return;
    }
        long long total = 0;
    for (int i = 0; i < 256; i++) {
        total = total + freq_vetor[i] * strlen(tabela[i]);
    }
    int lixo = (8 - total % 8) % 8;
    int tamanho = tamanhoarvore(raiz);
    fputc(lixo << 5 | tamanho >> 8, saida);
    fputc(tamanho, saida);
    escreverarvore(raiz, saida);

    unsigned char atual = 0;
    int bits = 0;
    int byte;
    while ((byte = fgetc(arq)) != EOF) {
        char *codigo = tabela[byte];
        for (int i = 0; codigo[i] != '\0'; i++) {
            atual = atual << 1;
            if (codigo[i] == '1') {
                atual = atual | 1;
        }
            bits++;
            if (bits == 8) {
                fputc(atual, saida);
                atual = 0;
                bits = 0;
            }
    }
    }
    if (bits >0) {
        atual = atual << (8 - bits);
        fputc (atual, saida);
    }
    fclose(arq);
    fclose(saida);
}
void descompactar(char *nome_arquivo, char *nome_saida) {
    FILE *arq = fopen (nome_arquivo, "rb");
    if (arq == NULL) {
        printf(" erro ao abrir o arquivo\n");
        return;
    }
    FILE *saida = fopen (nome_saida, "wb");
    if (saida == NULL) {
        printf(" erro ao criar o arquivo \n");
        fclose (arq);
        return;
    }

    int primeiro = fgetc(arq);
    int segundo = fgetc(arq);
    if (primeiro == EOF || segundo == EOF) {
        printf(" arquivo invalido\n ");
        fclose(arq);
        fclose(saida);
        return;
    }
    int lixo = primeiro >> 5;
    int tamanho = ((primeiro & 31) << 8) | segundo;

    No* raiz = NULL;
    if (tamanho > 0) {
        raiz = lerarvore(arq);
    }
    No* atual = raiz;
    int byte = fgetc(arq);
    int proximo;
    while (raiz != NULL && byte != EOF) {
        proximo = fgetc(arq);
        int limite = 0;
        if (proximo == EOF) {
            limite = lixo;
        }
        for (int i = 7; i >= limite; i--) {
            int bit = (byte >> i) & 1;
            if (raiz-> esq==NULL && raiz-> dir==NULL) {
                fputc(pegabyte(raiz), saida);
            } else {
                if (bit == 0) {
                    atual = atual-> esq;
                } else {
                    atual = atual-> dir;
                }
                if (atual-> esq== NULL && atual-> dir == NULL) {
                    fputc(pegabyte(atual), saida);
                    atual = raiz;
        }
        }
        }
        byte = proximo;
    }
    liberaarvore(raiz);
    fclose(arq);
    fclose(saida);
}