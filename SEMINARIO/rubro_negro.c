#include <stdio.h>
#include <stdlib.h>

typedef enum {
    VERMELHO,
    PRETO
} Cor;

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

ArvoreRubroNegro* criar_arvore() {
    ArvoreRubroNegro *arvore = (ArvoreRubroNegro *)malloc(sizeof(ArvoreRubroNegro));
    arvore->nulo = (No *)malloc(sizeof(No));
    arvore->nulo->cor = PRETO;
    arvore->nulo->esquerda = NULL;
    arvore->nulo->direita = NULL;
    arvore->nulo->pai = NULL;
    arvore->raiz = arvore->nulo;
    return arvore;
}

void rotacionar_esquerda(ArvoreRubroNegro *arvore, No *no_pivo) {
    No *filho_direito = no_pivo->direita;
    no_pivo->direita = filho_direito->esquerda;

    if (filho_direito->esquerda != arvore->nulo) {
        filho_direito->esquerda->pai = no_pivo;
    }

    filho_direito->pai = no_pivo->pai;

    if (no_pivo->pai == arvore->nulo) {
        arvore->raiz = filho_direito;
    } else if (no_pivo == no_pivo->pai->esquerda) {
        no_pivo->pai->esquerda = filho_direito;
    } else {
        no_pivo->pai->direita = filho_direito;
    }

    filho_direito->esquerda = no_pivo;
    no_pivo->pai = filho_direito;
}

void rotacionar_direita(ArvoreRubroNegro *arvore, No *no_pivo) {
    No *filho_esquerdo = no_pivo->esquerda;
    no_pivo->esquerda = filho_esquerdo->direita;

    if (filho_esquerdo->direita != arvore->nulo) {
        filho_esquerdo->direita->pai = no_pivo;
    }

    filho_esquerdo->pai = no_pivo->pai;

    if (no_pivo->pai == arvore->nulo) {
        arvore->raiz = filho_esquerdo;
    } else if (no_pivo == no_pivo->pai->direita) {
        no_pivo->pai->direita = filho_esquerdo;
    } else {
        no_pivo->pai->esquerda = filho_esquerdo;
    }

    filho_esquerdo->direita = no_pivo;
    no_pivo->pai = filho_esquerdo;
}

void ajustar_insercao(ArvoreRubroNegro *arvore, No *no_atual) {
    No *tio;
    while (no_atual->pai->cor == VERMELHO) {
        if (no_atual->pai == no_atual->pai->pai->esquerda) {
            tio = no_atual->pai->pai->direita;
            if (tio->cor == VERMELHO) {
                no_atual->pai->cor = PRETO;
                tio->cor = PRETO;
                no_atual->pai->pai->cor = VERMELHO;
                no_atual = no_atual->pai->pai;
            } else {
                if (no_atual == no_atual->pai->direita) {
                    no_atual = no_atual->pai;
                    rotacionar_esquerda(arvore, no_atual);
                }
                no_atual->pai->cor = PRETO;
                no_atual->pai->pai->cor = VERMELHO;
                rotacionar_direita(arvore, no_atual->pai->pai);
            }
        } else {
            tio = no_atual->pai->pai->esquerda;
            if (tio->cor == VERMELHO) {
                no_atual->pai->cor = PRETO;
                tio->cor = PRETO;
                no_atual->pai->pai->cor = VERMELHO;
                no_atual = no_atual->pai->pai;
            } else {
                if (no_atual == no_atual->pai->esquerda) {
                    no_atual = no_atual->pai;
                    rotacionar_direita(arvore, no_atual);
                }
                no_atual->pai->cor = PRETO;
                no_atual->pai->pai->cor = VERMELHO;
                rotacionar_esquerda(arvore, no_atual->pai->pai);
            }
        }
        if (no_atual == arvore->raiz) {
            break;
        }
    }
    arvore->raiz->cor = PRETO;
}

void inserir(ArvoreRubroNegro *arvore, int valor) {
    No *novo_no = (No *)malloc(sizeof(No));
    novo_no->valor = valor;
    novo_no->cor = VERMELHO;
    novo_no->esquerda = arvore->nulo;
    novo_no->direita = arvore->nulo;
    novo_no->pai = arvore->nulo;

    No *no_pai_destino = arvore->nulo;
    No *no_posicao_atual = arvore->raiz;

    while (no_posicao_atual != arvore->nulo) {
        no_pai_destino = no_posicao_atual;
        if (novo_no->valor < no_posicao_atual->valor) {
            no_posicao_atual = no_posicao_atual->esquerda;
        } else {
            no_posicao_atual = no_posicao_atual->direita;
        }
    }

    novo_no->pai = no_pai_destino;
    if (no_pai_destino == arvore->nulo) {
        arvore->raiz = novo_no;
    } else if (novo_no->valor < no_pai_destino->valor) {
        no_pai_destino->esquerda = novo_no;
    } else {
        no_pai_destino->direita = novo_no;
    }

    if (novo_no->pai == arvore->nulo) {
        novo_no->cor = PRETO;
        return;
    }

    if (novo_no->pai->pai == arvore->nulo) {
        return;
    }

    ajustar_insercao(arvore, novo_no);
}

void transplantar(ArvoreRubroNegro *arvore, No *no_antigo, No *no_novo) {
    if (no_antigo->pai == arvore->nulo) {
        arvore->raiz = no_novo;
    } else if (no_antigo == no_antigo->pai->esquerda) {
        no_antigo->pai->esquerda = no_novo;
    } else {
        no_antigo->pai->direita = no_novo;
    }
    no_novo->pai = no_antigo->pai;
}

No* minimo(ArvoreRubroNegro *arvore, No *no_subarvore) {
    while (no_subarvore->esquerda != arvore->nulo) {
        no_subarvore = no_subarvore->esquerda;
    }
    return no_subarvore;
}

void ajustar_remocao(ArvoreRubroNegro *arvore, No *no_ajuste) {
    No *irmao;
    while (no_ajuste != arvore->raiz && no_ajuste->cor == PRETO) {
        if (no_ajuste == no_ajuste->pai->esquerda) {
            irmao = no_ajuste->pai->direita;
            if (irmao->cor == VERMELHO) {
                irmao->cor = PRETO;
                no_ajuste->pai->cor = VERMELHO;
                rotacionar_esquerda(arvore, no_ajuste->pai);
                irmao = no_ajuste->pai->direita;
            }

            if (irmao->esquerda->cor == PRETO && irmao->direita->cor == PRETO) {
                irmao->cor = VERMELHO;
                no_ajuste = no_ajuste->pai;
            } else {
                if (irmao->direita->cor == PRETO) {
                    irmao->esquerda->cor = PRETO;
                    irmao->cor = VERMELHO;
                    rotacionar_direita(arvore, irmao);
                    irmao = no_ajuste->pai->direita;
                }

                irmao->cor = no_ajuste->pai->cor;
                no_ajuste->pai->cor = PRETO;
                irmao->direita->cor = PRETO;
                rotacionar_esquerda(arvore, no_ajuste->pai);
                no_ajuste = arvore->raiz;
            }
        } else {
            irmao = no_ajuste->pai->esquerda;
            if (irmao->cor == VERMELHO) {
                irmao->cor = PRETO;
                no_ajuste->pai->cor = VERMELHO;
                rotacionar_direita(arvore, no_ajuste->pai);
                irmao = no_ajuste->pai->esquerda;
            }

            if (irmao->direita->cor == PRETO && irmao->esquerda->cor == PRETO) {
                irmao->cor = VERMELHO;
                no_ajuste = no_ajuste->pai;
            } else {
                if (irmao->esquerda->cor == PRETO) {
                    irmao->direita->cor = PRETO;
                    irmao->cor = VERMELHO;
                    rotacionar_esquerda(arvore, irmao);
                    irmao = no_ajuste->pai->esquerda;
                }

                irmao->cor = no_ajuste->pai->cor;
                no_ajuste->pai->cor = PRETO;
                irmao->esquerda->cor = PRETO;
                rotacionar_direita(arvore, no_ajuste->pai);
                no_ajuste = arvore->raiz;
            }
        }
    }
    no_ajuste->cor = PRETO;
}

int remover(ArvoreRubroNegro *arvore, int valor) {
    No *no_remover = arvore->raiz;
    while (no_remover != arvore->nulo && no_remover->valor != valor) {
        if (valor < no_remover->valor) {
            no_remover = no_remover->esquerda;
        } else {
            no_remover = no_remover->direita;
        }
    }

    if (no_remover == arvore->nulo) {
        return 0;
    }

    No *no_substituto = no_remover;
    No *no_filho_substituto;
    Cor cor_original_substituto = no_substituto->cor;

    if (no_remover->esquerda == arvore->nulo) {
        no_filho_substituto = no_remover->direita;
        transplantar(arvore, no_remover, no_remover->direita);
    } else if (no_remover->direita == arvore->nulo) {
        no_filho_substituto = no_remover->esquerda;
        transplantar(arvore, no_remover, no_remover->esquerda);
    } else {
        no_substituto = minimo(arvore, no_remover->direita);
        cor_original_substituto = no_substituto->cor;
        no_filho_substituto = no_substituto->direita;
        if (no_substituto->pai == no_remover) {
            no_filho_substituto->pai = no_substituto;
        } else {
            transplantar(arvore, no_substituto, no_substituto->direita);
            no_substituto->direita = no_remover->direita;
            no_substituto->direita->pai = no_substituto;
        }
        transplantar(arvore, no_remover, no_substituto);
        no_substituto->esquerda = no_remover->esquerda;
        no_substituto->esquerda->pai = no_substituto;
        no_substituto->cor = no_remover->cor;
    }

    free(no_remover);

    if (cor_original_substituto == PRETO) {
        ajustar_remocao(arvore, no_filho_substituto);
    }

    return 1;
}

No* buscar_rec(ArvoreRubroNegro *arvore, No *no, int valor) {
    if (no == arvore->nulo || valor == no->valor) {
        return no;
    }
    if (valor < no->valor) {
        return buscar_rec(arvore, no->esquerda, valor);
    }
    return buscar_rec(arvore, no->direita, valor);
}

No* buscar(ArvoreRubroNegro *arvore, int valor) {
    return buscar_rec(arvore, arvore->raiz, valor);
}

void exibi_em_ordem_rec(ArvoreRubroNegro *arvore, No *no) {
    if (no != arvore->nulo) {
        exibi_em_ordem_rec(arvore, no->esquerda);
        printf("[%d](%c) ", no->valor, no->cor == VERMELHO ? 'V' : 'P');
        exibi_em_ordem_rec(arvore, no->direita);
    }
}

void exibir_em_ordem(ArvoreRubroNegro *arvore) {
    exibi_em_ordem_rec(arvore, arvore->raiz);
    printf("\n");
}

void liberar_rec(ArvoreRubroNegro *arvore, No *no) {
    if (no != arvore->nulo) {
        liberar_rec(arvore, no->esquerda);
        liberar_rec(arvore, no->direita);
        free(no);
    }
}

void liberar_arvore(ArvoreRubroNegro *arvore) {
    liberar_rec(arvore, arvore->raiz);
    free(arvore->nulo);
    free(arvore);
}

int confirmar_continuacao() {
    int opcao;
    printf("\nDeseja voltar ao menu principal?\n");
    printf("1 - Sim (Voltar ao Menu)\n");
    printf("2 - Nao (Sair do Programa)\n");
    printf("Escolha uma opcao: ");
    scanf("%d", &opcao);
    return (opcao == 1);
}

int main() {
    int quantidade_elementos, valor;
    ArvoreRubroNegro *arvore = criar_arvore();

    printf("Digite a quantidade de elementos a inserir: ");
    if (scanf("%d", &quantidade_elementos) != 1 || quantidade_elementos <= 0) {
        liberar_arvore(arvore);
        return 1;
    }

    printf("Digite os %d elementos separados por espaco: ", quantidade_elementos);
    for (int i = 0; i < quantidade_elementos; i++) {
        scanf("%d", &valor);
        inserir(arvore, valor);
    }

    int escolha = 0;
    while (escolha != 5) {
        printf("\n--- MENU ---\n");
        printf("1 - Inserir elemento\n");
        printf("2 - Remover elemento\n");
        printf("3 - Buscar elemento\n");
        printf("4 - Exibir em ordem\n");
        printf("5 - Sair\n");
        printf("Escolha uma opcao: ");
        scanf("%d", &escolha);

        if (escolha == 1) {
            printf("Digite o valor a inserir: ");
            scanf("%d", &valor);
            inserir(arvore, valor);
            printf("Valor inserido com sucesso.\n");
            if (!confirmar_continuacao()) {
                break;
            }
        } else if (escolha == 2) {
            printf("Digite o valor a remover: ");
            scanf("%d", &valor);
            if (remover(arvore, valor)) {
                printf("Valor %d removido com sucesso.\n", valor);
            } else {
                printf("Valor %d nao encontrado na arvore.\n", valor);
            }
            if (!confirmar_continuacao()) {
                break;
            }
        } else if (escolha == 3) {
            printf("Digite o valor a buscar: ");
            scanf("%d", &valor);
            No *resultado_busca = buscar(arvore, valor);
            if (resultado_busca != arvore->nulo) {
                printf("Valor %d encontrado! Cor: [%d](%c)\n", resultado_busca->valor, resultado_busca->valor, resultado_busca->cor == VERMELHO ? 'V' : 'P');
            } else {
                printf("Valor %d nao encontrado na arvore.\n", valor);
            }
            if (!confirmar_continuacao()) {
                break;
            }
        } else if (escolha == 4) {
            printf("Arvore em ordem: ");
            exibir_em_ordem(arvore);
            if (!confirmar_continuacao()) {
                break;
            }
        } else if (escolha == 5) {
            printf("Encerrando o programa...\n");
        } else {
            printf("Opcao invalida.\n");
        }
    }

    liberar_arvore(arvore);
    return 0;
}
