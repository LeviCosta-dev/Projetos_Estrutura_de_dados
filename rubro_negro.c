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

void rotacionar_esquerda(ArvoreRubroNegro *arvore, No *x) {
    No *y = x->direita;
    x->direita = y->esquerda;

    if (y->esquerda != arvore->nulo) {
        y->esquerda->pai = x;
    }

    y->pai = x->pai;

    if (x->pai == arvore->nulo) {
        arvore->raiz = y;
    } else if (x == x->pai->esquerda) {
        x->pai->esquerda = y;
    } else {
        x->pai->direita = y;
    }

    y->esquerda = x;
    x->pai = y;
}

void rotacionar_direita(ArvoreRubroNegro *arvore, No *y) {
    No *x = y->esquerda;
    y->esquerda = x->direita;

    if (x->direita != arvore->nulo) {
        x->direita->pai = y;
    }

    x->pai = y->pai;

    if (y->pai == arvore->nulo) {
        arvore->raiz = x;
    } else if (y == y->pai->direita) {
        y->pai->direita = x;
    } else {
        y->pai->esquerda = x;
    }

    x->direita = y;
    y->pai = x;
}

void ajustar_insercao(ArvoreRubroNegro *arvore, No *k) {
    No *tio;
    while (k->pai->cor == VERMELHO) {
        if (k->pai == k->pai->pai->esquerda) {
            tio = k->pai->pai->direita;
            if (tio->cor == VERMELHO) {
                k->pai->cor = PRETO;
                tio->cor = PRETO;
                k->pai->pai->cor = VERMELHO;
                k = k->pai->pai;
            } else {
                if (k == k->pai->direita) {
                    k = k->pai;
                    rotacionar_esquerda(arvore, k);
                }
                k->pai->cor = PRETO;
                k->pai->pai->cor = VERMELHO;
                rotacionar_direita(arvore, k->pai->pai);
            }
        } else {
            tio = k->pai->pai->esquerda;
            if (tio->cor == VERMELHO) {
                k->pai->cor = PRETO;
                tio->cor = PRETO;
                k->pai->pai->cor = VERMELHO;
                k = k->pai->pai;
            } else {
                if (k == k->pai->esquerda) {
                    k = k->pai;
                    rotacionar_direita(arvore, k);
                }
                k->pai->cor = PRETO;
                k->pai->pai->cor = VERMELHO;
                rotacionar_esquerda(arvore, k->pai->pai);
            }
        }
        if (k == arvore->raiz) {
            break;
        }
    }
    arvore->raiz->cor = PRETO;
}

void inserir(ArvoreRubroNegro *arvore, int valor) {
    No *no = (No *)malloc(sizeof(No));
    no->valor = valor;
    no->cor = VERMELHO;
    no->esquerda = arvore->nulo;
    no->direita = arvore->nulo;
    no->pai = arvore->nulo;

    No *y = arvore->nulo;
    No *x = arvore->raiz;

    while (x != arvore->nulo) {
        y = x;
        if (no->valor < x->valor) {
            x = x->esquerda;
        } else {
            x = x->direita;
        }
    }

    no->pai = y;
    if (y == arvore->nulo) {
        arvore->raiz = no;
    } else if (no->valor < y->valor) {
        y->esquerda = no;
    } else {
        y->direita = no;
    }

    if (no->pai == arvore->nulo) {
        no->cor = PRETO;
        return;
    }

    if (no->pai->pai == arvore->nulo) {
        return;
    }

    ajustar_insercao(arvore, no);
}

void transplantar(ArvoreRubroNegro *arvore, No *u, No *v) {
    if (u->pai == arvore->nulo) {
        arvore->raiz = v;
    } else if (u == u->pai->esquerda) {
        u->pai->esquerda = v;
    } else {
        u->pai->direita = v;
    }
    v->pai = u->pai;
}

No* minimo(ArvoreRubroNegro *arvore, No *no) {
    while (no->esquerda != arvore->nulo) {
        no = no->esquerda;
    }
    return no;
}

void ajustar_remocao(ArvoreRubroNegro *arvore, No *x) {
    No *irmao;
    while (x != arvore->raiz && x->cor == PRETO) {
        if (x == x->pai->esquerda) {
            irmao = x->pai->direita;
            if (irmao->cor == VERMELHO) {
                irmao->cor = PRETO;
                x->pai->cor = VERMELHO;
                rotacionar_esquerda(arvore, x->pai);
                irmao = x->pai->direita;
            }

            if (irmao->esquerda->cor == PRETO && irmao->direita->cor == PRETO) {
                irmao->cor = VERMELHO;
                x = x->pai;
            } else {
                if (irmao->direita->cor == PRETO) {
                    irmao->esquerda->cor = PRETO;
                    irmao->cor = VERMELHO;
                    rotacionar_direita(arvore, irmao);
                    irmao = x->pai->direita;
                }

                irmao->cor = x->pai->cor;
                x->pai->cor = PRETO;
                irmao->direita->cor = PRETO;
                rotacionar_esquerda(arvore, x->pai);
                x = arvore->raiz;
            }
        } else {
            irmao = x->pai->esquerda;
            if (irmao->cor == VERMELHO) {
                irmao->cor = PRETO;
                x->pai->cor = VERMELHO;
                rotacionar_direita(arvore, x->pai);
                irmao = x->pai->esquerda;
            }

            if (irmao->direita->cor == PRETO && irmao->esquerda->cor == PRETO) {
                irmao->cor = VERMELHO;
                x = x->pai;
            } else {
                if (irmao->esquerda->cor == PRETO) {
                    irmao->direita->cor = PRETO;
                    irmao->cor = VERMELHO;
                    rotacionar_esquerda(arvore, irmao);
                    irmao = x->pai->esquerda;
                }

                irmao->cor = x->pai->cor;
                x->pai->cor = PRETO;
                irmao->esquerda->cor = PRETO;
                rotacionar_direita(arvore, x->pai);
                x = arvore->raiz;
            }
        }
    }
    x->cor = PRETO;
}

int remover(ArvoreRubroNegro *arvore, int valor) {
    No *z = arvore->raiz;
    while (z != arvore->nulo && z->valor != valor) {
        if (valor < z->valor) {
            z = z->esquerda;
        } else {
            z = z->direita;
        }
    }

    if (z == arvore->nulo) {
        return 0;
    }

    No *y = z;
    No *x;
    Cor cor_original_y = y->cor;

    if (z->esquerda == arvore->nulo) {
        x = z->direita;
        transplantar(arvore, z, z->direita);
    } else if (z->direita == arvore->nulo) {
        x = z->esquerda;
        transplantar(arvore, z, z->esquerda);
    } else {
        y = minimo(arvore, z->direita);
        cor_original_y = y->cor;
        x = y->direita;
        if (y->pai == z) {
            x->pai = y;
        } else {
            transplantar(arvore, y, y->direita);
            y->direita = z->direita;
            y->direita->pai = y;
        }
        transplantar(arvore, z, y);
        y->esquerda = z->esquerda;
        y->esquerda->pai = y;
        y->cor = z->cor;
    }

    free(z);

    if (cor_original_y == PRETO) {
        ajustar_remocao(arvore, x);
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
        printf("%d (%s) ", no->valor, no->cor == VERMELHO ? "VERMELHO" : "PRETO");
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

int main() {
    int n, valor;
    ArvoreRubroNegro *arvore = criar_arvore();

    printf("Digite a quantidade de elementos a inserir: ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        liberar_arvore(arvore);
        return 1;
    }

    printf("Digite os %d elementos separados por espaco: ", n);
    for (int i = 0; i < n; i++) {
        scanf("%d", &valor);
        inserir(arvore, valor);
    }

    int escolha = 0;
    while (escolha != 5) {
        printf("\n--- MENU ---\n");
        printf("1 - Inserir elemento\n");
        printf("2 - Remover elemento\n");
        printf("3 - Buscar elemento\n");
        printf("4 - Exibir em ordem com cores\n");
        printf("5 - Sair\n");
        printf("Escolha uma opcao: ");
        scanf("%d", &escolha);

        if (escolha == 1) {
            printf("Digite o valor a inserir: ");
            scanf("%d", &valor);
            inserir(arvore, valor);
            printf("Valor inserido com sucesso.\n");
        } else if (escolha == 2) {
            printf("Digite o valor a remover: ");
            scanf("%d", &valor);
            if (remover(arvore, valor)) {
                printf("Valor %d removido com sucesso.\n", valor);
            } else {
                printf("Valor %d nao encontrado na arvore.\n", valor);
            }
        } else if (escolha == 3) {
            printf("Digite o valor a buscar: ");
            scanf("%d", &valor);
            No *resultado = buscar(arvore, valor);
            if (resultado != arvore->nulo) {
                printf("Valor %d encontrado! Cor: %s\n", resultado->valor, resultado->cor == VERMELHO ? "VERMELHO" : "PRETO");
            } else {
                printf("Valor %d nao encontrado na arvore.\n", valor);
            }
        } else if (escolha == 4) {
            printf("Arvore em ordem: ");
            exibir_em_ordem(arvore);
        }
    }

    liberar_arvore(arvore);
    return 0;
}