#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "conteudo.h"

/* Aloca o vetor inicial e deixa o catalogo vazio. */
int conteudo_criar_lista(ListaConteudo *lista, int capacidade_inicial) {
    if (lista == NULL || capacidade_inicial <= 0) {
        return 0;
    }
    lista->itens = (Conteudo *) malloc(capacidade_inicial * sizeof(Conteudo));
    if (lista->itens == NULL) {      /* falha de alocacao */
        lista->qtd = 0;
        lista->capacidade = 0;
        return 0;
    }
    lista->qtd = 0;
    lista->capacidade = capacidade_inicial;
    return 1;
}

/* Libera a memoria e deixa a lista num estado seguro. */
void conteudo_liberar_lista(ListaConteudo *lista) {
    if (lista == NULL) {
        return;
    }
    free(lista->itens);
    lista->itens = NULL;
    lista->qtd = 0;
    lista->capacidade = 0;
}

/* Cadastra no fim; se o vetor estiver cheio, dobra a capacidade. */
int conteudo_cadastrar(ListaConteudo *lista, Conteudo c) {
    Conteudo *novo;
    if (lista == NULL || lista->itens == NULL) {
        return 0;
    }
    if (conteudo_buscar_por_id(lista, c.id_conteudo) != NULL) {   /* id repetido */
        return 0;
    }

    /* vetor cheio: pede o dobro de espaco */
    if (lista->qtd == lista->capacidade) {
        novo = (Conteudo *) realloc(lista->itens, lista->capacidade * 2 * sizeof(Conteudo));
        if (novo == NULL) {
            return 0;   /* o vetor antigo continua valido em lista->itens */
        }
        lista->itens = novo;
        lista->capacidade = lista->capacidade * 2;
    }

    c.situacao = ATIVO;   /* todo conteudo novo comeca ativo */
    c.qtd_generos = 0;             /* generos sao vinculados depois, com adicionar_genero */
    lista->itens[lista->qtd] = c;
    lista->qtd++;
    return 1;
}

/* Busca sequencial pelo id. */
Conteudo *conteudo_buscar_por_id(ListaConteudo *lista, int id) {
    int i;
    if (lista == NULL || lista->itens == NULL) {
        return NULL;
    }
    for (i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].id_conteudo == id) {
            return &lista->itens[i];
        }
    }
    return NULL;
}

/* Busca sequencial pelo titulo exato. */
Conteudo *conteudo_buscar_por_titulo(ListaConteudo *lista, const char *titulo) {
    int i;
    if (lista == NULL || lista->itens == NULL || titulo == NULL) {
        return NULL;
    }
    for (i = 0; i < lista->qtd; i++) {
        if (strcmp(lista->itens[i].titulo, titulo) == 0) {
            return &lista->itens[i];
        }
    }
    return NULL;
}

/* Mostra todos os conteudos. */
int conteudo_listar(ListaConteudo *lista) {
    int i;
    if (lista == NULL || lista->itens == NULL || lista->qtd == 0) {
        return 0;
    }
    for (i = 0; i < lista->qtd; i++) {
        printf("[%d] %s (%d) - %s - %d min - classif. %s - %s\n",
               lista->itens[i].id_conteudo,
               lista->itens[i].titulo,
               lista->itens[i].ano_lancamento,
               lista->itens[i].tipo_conteudo,
               lista->itens[i].duracao_minutos,
               lista->itens[i].classificacao_indicativa,
               lista->itens[i].situacao == ATIVO ? "ativo" : "inativo");
    }
    return 1;
}

/* Muda a situacao para 'I'. Nada e apagado, para preservar o historico. */
int conteudo_inativar(ListaConteudo *lista, int id) {
    Conteudo *c = conteudo_buscar_por_id(lista, id);
    if (c == NULL) {
        return 0;
    }
    c->situacao = INATIVO;
    return 1;
}

/* Muda a situacao para 'A'. */
int conteudo_reativar(ListaConteudo *lista, int id) {
    Conteudo *c = conteudo_buscar_por_id(lista, id);
    if (c == NULL) {
        return 0;
    }
    c->situacao = ATIVO;
    return 1;
}

/* Guarda o id do genero no vetor "generos" do conteudo. */
int conteudo_adicionar_genero(ListaConteudo *lista, int id_conteudo, int id_genero) {
    int i;
    Conteudo *c = conteudo_buscar_por_id(lista, id_conteudo);
    if (c == NULL) {
        return 0;   /* conteudo nao existe */
    }
    if (c->qtd_generos >= MAX_GENEROS_POR_CONTEUDO) {
        return 0;   /* ja tem o maximo de generos */
    }
    for (i = 0; i < c->qtd_generos; i++) {
        if (c->generos[i] == id_genero) {
            return 0;   /* genero ja associado */
        }
    }
    c->generos[c->qtd_generos] = id_genero;
    c->qtd_generos++;
    return 1;
}

/* Percorre o catalogo e mostra quem tem o genero. Retorna quantos achou. */
int conteudo_listar_por_genero(ListaConteudo *lista, int id_genero) {
    int encontrados = 0;
    if (lista == NULL || lista->itens == NULL) {
        return 0;
    }
    for (int i = 0; i < lista->qtd; i++) {
        for (int j = 0; j < lista->itens[i].qtd_generos; j++) {
            if (lista->itens[i].generos[j] == id_genero) {
                printf("[%d] %s (%d)\n",
                       lista->itens[i].id_conteudo,
                       lista->itens[i].titulo,
                       lista->itens[i].ano_lancamento);
                encontrados++;
                break;   /* ja achou neste conteudo, passa para o proximo */
            }
        }
    }
    return encontrados;
}