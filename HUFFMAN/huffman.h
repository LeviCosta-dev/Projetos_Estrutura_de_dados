#ifndef HUFFMAN_H //evitar q o arquivo seja incluido mais de uma vez
#define HUFFMAN_H 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct no No; // definição da estrutura do nó da arvore, lista encadeada

No* criarno(void* item, int freq, void* esq, void* dir); //aloca um nó generico (folha ou pai)
void liberaarvore(No* raiz);  //percore a arvore em pos ordem e libera cada no alocado na ram

void contafrequencia(char *nome_arquivo, unsigned int freq_vetor[]); //le o arquivo a cada byte e enche o vetor com asfrequencias de 0 a 255
No* inserirordenado(No* cabeca, No* novo); //insere um no na lista mantendo a ordem crescente de frequencia
No* criarlista (unsigned int freq_vetor[]); //percorre o vetor de freq e cria a lista encadeada inicial de nós
void imprimirlista(No* cabeca); //funç aux, exibe no terminal os nós contidos na lista

No* montararvore(No* cabeca); //desenfileira os dois menores nós, cria um nó pai e insere dnv na lista até sobrar só a raiz
void criartabela(No* raiz, char tabela[256][256]); //percorre a arvore preenchendo a matriz com zeros e 1s de cada byte
void imprimirtabela(char tabela[256][256]); //mostra no terminal o codigo de huffman gerado p kda caractere

//le o arquivo original, escreve o cabeçalho e grava os bits codificados no arq final
void compactar(char *nome_arquivo, char *nome_saida, unsigned int freq_vetor[], char tabela[256][256], No* raiz);
//le o cabeçalho do arquivo .huff, reconstroi a arvore e traduz os bits de volta pro arq original
void descompactar(char *nome_arquivo, char *nome_saida);

#endif // finaliza