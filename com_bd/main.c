#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#include "genero.h"
#include "conteudo.h"
#include "conexao.h"

/*
 * lê uma linha inteira. Se a entrada exceder o vetor, descarta o restante
 * da linha para que ele nao seja interpretado como uma nova resposta.
 * retorna 1 em caso de leitura e 0 em EOF/erro.
 */
int ler_linha(const char *prompt, char *destino, size_t capacidade) {
    size_t tamanho;
    int c;

    if (destino == NULL || capacidade == 0) {
        return 0;
    }

    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }

    if (fgets(destino, (int)capacidade, stdin) == NULL) {
        destino[0] = '\0';
        return 0;
    }

    tamanho = strlen(destino);
    if (tamanho > 0 && destino[tamanho - 1] == '\n') {
        destino[tamanho - 1] = '\0';
    } else {
        /* A linha pode ter sido maior que o buffer. */
        while ((c = getchar()) != '\n' && c != EOF) {
            /* descarta o restante */
        }
    }

    return 1;
}

int ler_inteiro(const char *prompt, int *valor) {
    char linha[128];
    char *fim;
    long numero;

    for (;;) {
        if (!ler_linha(prompt, linha, sizeof(linha))) {
            return 0;
        }

        errno = 0;
        numero = strtol(linha, &fim, 10);

        while (*fim == ' ' || *fim == '\t' || *fim == '\r') {
            fim++;
        }

        if (linha[0] != '\0' && *fim == '\0' && fim != linha &&
            errno != ERANGE && numero >= INT_MIN && numero <= INT_MAX) {
            *valor = (int)numero;
            return 1;
        }

        printf("Entrada invalida. Digite um numero inteiro.\n");
    }
}

void pausar(void) {
    char linha[8];
    (void)ler_linha("Pressione ENTER para continuar...", linha, sizeof(linha));
}

/* Conta quantos conteudos usam o genero, impedindo a remocao de um genero em uso. */
int contar_conteudos_do_genero(ListaConteudo *lc, int id_genero) {
    int i, j;
    int total = 0;

    for (i = 0; i < lc->qtd; i++) {
        for (j = 0; j < lc->itens[i].qtd_generos; j++) {
            if (lc->itens[i].generos[j] == id_genero) {
                total++;
                break;
            }
        }
    }
    return total;
}

/* Retorna o maior ID atual mais um, sem depender da quantidade de itens. */
int gerar_proximo_id_genero(ListaGenero *lg) {
    int i;
    int maior = 0;

    for (i = 0; i < lg->qtd; i++) {
        if (lg->itens[i].id_genero > maior) {
            maior = lg->itens[i].id_genero;
        }
    }

    if (maior == INT_MAX) {
        return 0;
    }
    return maior + 1;
}

/* Mostra um conteudo completo, trocando os IDs dos generos pelos nomes. */
void mostrar_conteudo_detalhado(Conteudo *c, ListaGenero *lg) {
    int i;
    Genero *g;

    printf("\n--- Conteudo %d ---\n", c->id_conteudo);
    printf("Titulo: %s (%d)\n", c->titulo, c->ano_lancamento);
    printf("Tipo: %s | Duracao: %d min | Classificacao: %s\n",
           c->tipo_conteudo, c->duracao_minutos, c->classificacao_indicativa);
    printf("Situacao: %s\n", c->situacao == ATIVO ? "ativo" : "inativo");
    printf("Descricao: %s\n", c->descricao);

    printf("Generos: ");
    if (c->qtd_generos == 0) {
        printf("(nenhum)");
    }
    for (i = 0; i < c->qtd_generos; i++) {
        g = genero_buscar_por_id(lg, c->generos[i]);
        if (g != NULL) {
            printf("%s%s", i == 0 ? "" : ", ", g->nome);
        }
    }
    printf("\n");
    pausar();
}

/* ---------- Acoes do menu: generos ---------- */

void cadastrar_genero(ListaGenero *lg) {
    Genero g;

    g.id_genero = gerar_proximo_id_genero(lg);
    if (g.id_genero <= 0) {
        printf("Erro: nao foi possivel gerar um novo ID.\n");
        return;
    }

    if (!ler_linha("Nome: ", g.nome, sizeof(g.nome))) return;
    if (!ler_linha("Descricao: ", g.descricao, sizeof(g.descricao))) return;

    if (g.nome[0] == '\0') {
        printf("Erro: o nome do genero nao pode ficar vazio.\n");
        return;
    }

    if (genero_inserir(lg, g)) {
        printf("Genero cadastrado com ID %d!\n", g.id_genero);
    } else {
        printf("Erro: lista cheia, ID repetido ou nome repetido.\n");
    }
}

void listar_generos(ListaGenero *lg) {
    printf("\n--- Generos ---\n");
    if (!genero_listar(lg)) {
        printf("Nenhum genero cadastrado.\n");
    }
    pausar();
}

void buscar_genero_por_nome(ListaGenero *lg) {
    char nome[sizeof(((Genero *)0)->nome)];
    Genero *g;

    if (!ler_linha("Nome do genero: ", nome, sizeof(nome))) return;

    g = genero_buscar_por_nome(lg, nome);
    if (g == NULL) {
        printf("Genero nao encontrado.\n");
    } else {
        printf("[%d] %s - %s\n", g->id_genero, g->nome, g->descricao);
    }
    pausar();
}

void atualizar_descricao_genero(ListaGenero *lg) {
    int id;
    char desc[sizeof(((Genero *)0)->descricao)];

    if (!ler_inteiro("ID do genero: ", &id)) return;
    if (id <= 0) {
        printf("Erro: o ID deve ser positivo.\n");
        return;
    }
    if (!ler_linha("Nova descricao: ", desc, sizeof(desc))) return;

    if (genero_atualizar_descricao(lg, id, desc)) {
        printf("Descricao atualizada!\n");
    } else {
        printf("Erro: genero nao encontrado.\n");
    }
}

void remover_genero(ListaGenero *lg, ListaConteudo *lc) {
    int id;
    int em_uso;

    if (!ler_inteiro("ID do genero a remover: ", &id)) return;
    if (id <= 0) {
        printf("Erro: o ID deve ser positivo.\n");
        return;
    }

    if (genero_buscar_por_id(lg, id) == NULL) {
        printf("Erro: genero nao encontrado.\n");
        return;
    }

    em_uso = contar_conteudos_do_genero(lc, id);
    if (em_uso > 0) {
        printf("Nao e possivel remover: %d conteudo(s) usam este genero.\n", em_uso);
        return;
    }

    if (genero_remover(lg, id)) {
        printf("Genero removido!\n");
    } else {
        printf("Erro ao remover.\n");
    }
}

/* ---------- Acoes do menu: conteudos ---------- */

void cadastrar_conteudo(ListaConteudo *lc) {
    Conteudo c;
    (void)lc;

    if (!ler_linha("Titulo: ", c.titulo, sizeof(c.titulo))) return;
    if (!ler_linha("Descricao: ", c.descricao, sizeof(c.descricao))) return;
    if (!ler_inteiro("Ano de lancamento: ", &c.ano_lancamento)) return;
    if (!ler_inteiro("Duracao (minutos): ", &c.duracao_minutos)) return;
    if (!ler_linha("Classificacao indicativa: ", c.classificacao_indicativa,
                   sizeof(c.classificacao_indicativa))) return;
    if (!ler_linha("Tipo (filme/serie): ", c.tipo_conteudo, sizeof(c.tipo_conteudo))) return;

    if (c.titulo[0] == '\0' || c.descricao[0] == '\0' ||
        c.classificacao_indicativa[0] == '\0' || c.tipo_conteudo[0] == '\0' ||
        c.ano_lancamento <= 0 || c.duracao_minutos <= 0) {
        printf("Dados invalidos. Confira os campos e numeros informados.\n");
        return;
    }

    if (inserir_conteudo(&c))
        printf("Conteudo cadastrado no MySQL!\n");
    else
        printf("Erro ao cadastrar conteudo.\n");
}

void listar_conteudos(ListaConteudo *lc) {
    (void)lc;
    printf("\n--- Catalogo no MySQL ---\n");
    listar_conteudos_bd();
    pausar();
}

void buscar_conteudo_por_id(ListaConteudo *lc, ListaGenero *lg) {
    int id;
    (void)lc;
    (void)lg;

    if (!ler_inteiro("ID do conteudo: ", &id)) return;
    if (id <= 0) return;

    if (!buscar_conteudo_id_bd(id))
        printf("Conteudo nao encontrado.\n");
    pausar();
}

void atualizar_conteudo(void) {
    Conteudo c;

    if (!ler_inteiro("ID do conteudo: ", &c.id_conteudo)) return;
    if (!ler_linha("Novo titulo: ", c.titulo, sizeof(c.titulo))) return;
    if (!ler_linha("Nova descricao: ", c.descricao, sizeof(c.descricao))) return;
    if (!ler_inteiro("Novo ano: ", &c.ano_lancamento)) return;
    if (!ler_inteiro("Nova duracao em minutos: ", &c.duracao_minutos)) return;
    if (!ler_linha("Nova classificacao: ", c.classificacao_indicativa,
                   sizeof(c.classificacao_indicativa))) return;
    if (!ler_linha("Novo tipo: ", c.tipo_conteudo, sizeof(c.tipo_conteudo))) return;

    if (c.id_conteudo > 0 && c.ano_lancamento > 0 && c.duracao_minutos > 0 &&
        atualizar_conteudo_bd(&c))
        printf("Conteudo atualizado!\n");
    else
        printf("Nao foi possivel atualizar. Verifique os dados e o ID.\n");
}

void remover_conteudo(void) {
    int id;
    if (!ler_inteiro("ID do conteudo: ", &id)) return;

    if (id > 0 && excluir_conteudo_bd(id))
        printf("Conteudo removido!\n");
    else
        printf("Nao foi possivel remover. O ID pode nao existir ou estar relacionado.\n");
}

void vincular_genero(ListaConteudo *lc, ListaGenero *lg) {
    int id_c, id_g;

    if (!ler_inteiro("ID do conteudo: ", &id_c)) return;
    if (!ler_inteiro("ID do genero: ", &id_g)) return;
    if (id_c <= 0 || id_g <= 0) {
        printf("Erro: os IDs devem ser positivos.\n");
        return;
    }

    if (conteudo_buscar_por_id(lc, id_c) == NULL) {
        printf("Erro: conteudo nao encontrado.\n");
        return;
    }
    if (genero_buscar_por_id(lg, id_g) == NULL) {
        printf("Erro: genero nao encontrado.\n");
        return;
    }

    if (conteudo_adicionar_genero(lc, id_c, id_g)) {
        printf("Genero vinculado ao conteudo!\n");
    } else {
        printf("Erro: o conteudo ja tem esse genero ou atingiu o limite de %d.\n",
               MAX_GENEROS_POR_CONTEUDO);
    }
}

void listar_por_genero(ListaConteudo *lc, ListaGenero *lg) {
    int id_g;
    Genero *g;

    if (!ler_inteiro("ID do genero: ", &id_g)) return;
    if (id_g <= 0) {
        printf("Erro: o ID deve ser positivo.\n");
        return;
    }

    g = genero_buscar_por_id(lg, id_g);
    if (g == NULL) {
        printf("Erro: genero nao encontrado.\n");
        return;
    }

    printf("\n--- Conteudos do genero %s ---\n", g->nome);
    if (conteudo_listar_por_genero(lc, id_g) == 0) {
        printf("Nenhum conteudo com este genero.\n");
    }
    pausar();
}

void inativar_conteudo(ListaConteudo *lc) {
    int id;

    if (!ler_inteiro("ID do conteudo: ", &id)) return;
    if (id <= 0) {
        printf("Erro: o ID deve ser positivo.\n");
        return;
    }

    if (conteudo_inativar(lc, id)) {
        printf("Conteudo inativado!\n");
    } else {
        printf("Erro: conteudo nao encontrado.\n");
    }
}

void reativar_conteudo(ListaConteudo *lc) {
    int id;

    if (!ler_inteiro("ID do conteudo: ", &id)) return;
    if (id <= 0) {
        printf("Erro: o ID deve ser positivo.\n");
        return;
    }

    if (conteudo_reativar(lc, id)) {
        printf("Conteudo reativado!\n");
    } else {
        printf("Erro: conteudo nao encontrado.\n");
    }
}

/* Carrega dados prontos para demonstrar o sistema. */
void carregar_exemplo(ListaGenero *lg, ListaConteudo *lc) {
    Genero g;
    Conteudo c;

    g.id_genero = 1;
    (void)snprintf(g.nome, sizeof(g.nome), "%s", "Acao");
    (void)snprintf(g.descricao, sizeof(g.descricao), "%s", "Perseguicoes, lutas e adrenalina");
    (void)genero_inserir(lg, g);

    g.id_genero = 2;
    (void)snprintf(g.nome, sizeof(g.nome), "%s", "Comedia");
    (void)snprintf(g.descricao, sizeof(g.descricao), "%s", "Historias feitas para rir");
    (void)genero_inserir(lg, g);

    g.id_genero = 3;
    (void)snprintf(g.nome, sizeof(g.nome), "%s", "Drama");
    (void)snprintf(g.descricao, sizeof(g.descricao), "%s", "Conflitos emocionais e humanos");
    (void)genero_inserir(lg, g);

    c.id_conteudo = 1;
    (void)snprintf(c.titulo, sizeof(c.titulo), "%s", "Velozes em Acao");
    (void)snprintf(c.descricao, sizeof(c.descricao), "%s", "Uma equipe tenta impedir um roubo");
    c.ano_lancamento = 2019;
    c.duracao_minutos = 120;
    (void)snprintf(c.classificacao_indicativa, sizeof(c.classificacao_indicativa), "%s", "14");
    (void)snprintf(c.tipo_conteudo, sizeof(c.tipo_conteudo), "%s", "filme");
    (void)conteudo_cadastrar(lc, c);

    c.id_conteudo = 2;
    (void)snprintf(c.titulo, sizeof(c.titulo), "%s", "Casa da Risada");
    (void)snprintf(c.descricao, sizeof(c.descricao), "%s", "Amigos dividem um apartamento");
    c.ano_lancamento = 2021;
    c.duracao_minutos = 30;
    (void)snprintf(c.classificacao_indicativa, sizeof(c.classificacao_indicativa), "%s", "L");
    (void)snprintf(c.tipo_conteudo, sizeof(c.tipo_conteudo), "%s", "serie");
    (void)conteudo_cadastrar(lc, c);

    c.id_conteudo = 3;
    (void)snprintf(c.titulo, sizeof(c.titulo), "%s", "Dias Dificeis");
    (void)snprintf(c.descricao, sizeof(c.descricao), "%s", "Uma familia enfrenta uma perda");
    c.ano_lancamento = 2018;
    c.duracao_minutos = 105;
    (void)snprintf(c.classificacao_indicativa, sizeof(c.classificacao_indicativa), "%s", "16");
    (void)snprintf(c.tipo_conteudo, sizeof(c.tipo_conteudo), "%s", "filme");
    (void)conteudo_cadastrar(lc, c);

    (void)conteudo_adicionar_genero(lc, 1, 1);
    (void)conteudo_adicionar_genero(lc, 1, 3);
    (void)conteudo_adicionar_genero(lc, 2, 2);
    (void)conteudo_adicionar_genero(lc, 3, 3);

    printf("Dados de exemplo carregados (IDs que ja existiam foram ignorados).\n");
}

void mostrar_menu(void) {
    printf("\n========== CATALOGO DE STREAMING ==========\n");
    printf(" GENEROS\n");
    printf("  1 - Cadastrar genero\n");
    printf("  2 - Listar generos\n");
    printf("  3 - Buscar genero por nome\n");
    printf("  4 - Atualizar descricao de genero\n");
    printf("  5 - Remover genero\n");
    printf(" CONTEUDOS (MYSQL)\n");
    printf("  6 - Cadastrar conteudo (INSERT)\n");
    printf("  7 - Listar catalogo (SELECT)\n");
    printf("  8 - Buscar conteudo por ID (SELECT)\n");
    printf("  9 - Atualizar conteudo (UPDATE)\n");
    printf(" 10 - Remover conteudo (DELETE)\n");
    printf(" 3 CONSULTAS COM JOIN\n");
    printf(" 11 - Conteudos e seus generos\n");
    printf(" 12 - Quantidade de conteudos por genero\n");
    printf(" 13 - Conteudos com dois ou mais generos\n");
    printf("  0 - Sair\\n");
}

int main(void) {
    ListaGenero generos;
    ListaConteudo catalogo;
    int opcao;

    genero_criar_lista(&generos);

    if (!conectar_banco()) {
        printf("Falha na conexao com o MySQL. Confira conexao.c.\n");
        return 1;
    }

    /* Capacidade inicial pequena de proposito para demonstrar o realloc. */
    if (!conteudo_criar_lista(&catalogo, 2)) {
        printf("Erro: falha ao alocar memoria.\n");
        return 1;
    }

    for (;;) {
        mostrar_menu();
        if (!ler_inteiro("Escolha: ", &opcao)) {
            printf("\nEntrada encerrada. Finalizando.\n");
            break;
        }

        switch (opcao) {
            case 1:  cadastrar_genero(&generos); break;
            case 2:  listar_generos(&generos); break;
            case 3:  buscar_genero_por_nome(&generos); break;
            case 4:  atualizar_descricao_genero(&generos); break;
            case 5:  remover_genero(&generos, &catalogo); break;
            case 6:  cadastrar_conteudo(&catalogo); break;
            case 7:  listar_conteudos(&catalogo); break;
            case 8:  buscar_conteudo_por_id(&catalogo, &generos); break;
            case 9:  atualizar_conteudo(); break;
            case 10: remover_conteudo(); break;
            case 11: consulta_conteudos_generos(); pausar(); break;
            case 12: consulta_quantidade_por_genero(); pausar(); break;
            case 13: consulta_conteudos_varios_generos(); pausar(); break;
            case 0:
                printf("Encerrando...\n");
                conteudo_liberar_lista(&catalogo);
                desconectar_banco();
                return 0;
            default:
                printf("Opcao invalida. Escolha um numero entre 0 e 13.\n");
                break;
        }
    }

    conteudo_liberar_lista(&catalogo);
    desconectar_banco();
    return 0;
}