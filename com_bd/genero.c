#include <stdio.h>
#include <string.h>
#include "genero.h"

/* Inicia a lista vazia. */
int genero_criar_lista(ListaGenero *lista) {
    if (lista == NULL) {
        return 0;
    }
    lista->qtd = 0;
    return 1;
}

/* Insere no fim do vetor, depois de checar os erros possiveis. */
int genero_inserir(ListaGenero *lista, Genero g) {
    if (lista == NULL) {
        return 0;
    }
    if (lista->qtd >= MAX_GENEROS) {          // lista cheia 
        return 0;
    }
    if (genero_buscar_por_id(lista, g.id_genero) != NULL) {   // id repetido 
        return 0;
    }
    if (genero_buscar_por_nome(lista, g.nome) != NULL) {      // nome repetido
        return 0;
    }

    lista->itens[lista->qtd] = g;   // copia o genero para a proxima posicao livre 
    lista->qtd++;
    return 1;
}

/* Percorre o vetor ate achar o id. */
Genero *genero_buscar_por_id(ListaGenero *lista, int id) {
    int i;
    if (lista == NULL) {
        return NULL;
    }
    for (i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].id_genero == id) {
            return &lista->itens[i];   /* endereco do elemento dentro do vetor */
        }
    }
    return NULL;   /* nao achou (ou lista vazia) */
}

/* Percorre o vetor ate achar o nome. */
Genero *genero_buscar_por_nome(ListaGenero *lista, const char *nome) {
    int i;
    if (lista == NULL || nome == NULL) {
        return NULL;
    }
    for (i = 0; i < lista->qtd; i++) {
        if (strcmp(lista->itens[i].nome, nome) == 0) {
            return &lista->itens[i];
        }
    }
    return NULL;
}

/* Mostra todos os generos. */
int genero_listar(ListaGenero *lista) {
    int i;
    if (lista == NULL || lista->qtd == 0) {
        return 0;
    }
    for (i = 0; i < lista->qtd; i++) {
        printf("[%d] %s - %s\n",
               lista->itens[i].id_genero,
               lista->itens[i].nome,
               lista->itens[i].descricao);
    }
    return 1;
}

/* Troca a descricao de um genero existente. */
int genero_atualizar_descricao(ListaGenero *lista, int id, const char *nova_desc) {
    Genero *g;
    if (lista == NULL || nova_desc == NULL) {
        return 0;
    }
    g = genero_buscar_por_id(lista, id);
    if (g == NULL) {
        return 0;   /* nao encontrado */
    }
    /* copia no maximo 254 caracteres e fecha a string com '\0' */
    strncpy(g->descricao, nova_desc, sizeof(g->descricao) - 1);
    g->descricao[sizeof(g->descricao) - 1] = '\0';
    return 1;
}

/* Remove pelo id e "puxa" os proximos elementos uma posicao para tras. */
int genero_remover(ListaGenero *lista, int id) {
    int i, j;
    if (lista == NULL || lista->qtd == 0) {
        return 0;
    }
    for (i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].id_genero == id) {
            /* desloca os elementos da direita para preencher o buraco */
            for (j = i; j < lista->qtd - 1; j++) {
                lista->itens[j] = lista->itens[j + 1];
            }
            lista->qtd--;
            return 1;
        }
    }
    return 0;   /* id nao encontrado */
}