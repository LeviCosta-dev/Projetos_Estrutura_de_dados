#include <stdio.h>
#include <string.h>
#include "huffman.h"

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Formato: %s <nome_do_arquivo> <arquivo_saida>\n", argv[0]); //se entrar com menos que 3 args, o programa avisa como colocar e retorna 1
        return 1;
    }
    
    if (argc > 3 && strcmp(argv[3], "d") == 0) {//numero de argumentos maior que 3 [0] [1] [2] e [3] e com o 4o = d, descompacta
        descompactar(argv[1], argv[2]);
        return 0;
    }
    
    // se for igual a 3, não passa por nenhum dos if, daí pula direto pra compactação
    unsigned int freq_vetor[256] = {0}; // inicializa com zero p evitar lixo de memoria
    contafrequencia(argv[1], freq_vetor); //conta quantas vezes cada byte do arquivo aparece e guarda no freq_vetor

    No* lista = criarlista(freq_vetor); //uma folha para cada byte que apareceu
    printf("lista ordenada por frequencia para o arquivo: %s\n", argv[1]); // mostra nesse print a lista pro arquivo solicitado
    imprimirlista(lista); // Imprime

    No* raiz = montararvore(lista); //junta os dois menores até sobrar só a raiz
    char tabela[256][256]; // cria um array 256 x 256
    criartabela(raiz, tabela); 
    
    compactar(argv[1], argv[2], freq_vetor, tabela, raiz);
    imprimirtabela(tabela); // testa imprimindo a tabela
    liberaarvore(raiz); // limpa a memoria p n gerar lixo na ram

    return 0;
}