#include <stdio.h>
#include <string.h>
#include <mysql/mysql.h>
#include "conexao.h"


#define DB_HOST "127.0.0.1"
#define DB_USER "root"
#define DB_PASSWORD ""
#define DB_NAME "streaming_2"
#define DB_PORT 3306

MYSQL *conexao;

/* Faz a conexao uma vez, quando o programa inicia. */
int conectar_banco(void) {
    conexao = mysql_init(NULL);

    if (conexao == NULL) {
        printf("Erro ao iniciar o MySQL.\n");
        return 0;
    }

    if (mysql_real_connect(conexao, DB_HOST, DB_USER, DB_PASSWORD,
                           DB_NAME, DB_PORT, NULL, 0) == NULL) {
        printf("Erro na conexao: %s\n", mysql_error(conexao));
        mysql_close(conexao);
        conexao = NULL;
        return 0;
    }

    printf("Conectado ao banco de dados!\n");
    return 1;
}

/* Fecha a conexao ao sair do programa. */
void desconectar_banco(void) {
    if (conexao != NULL) {
        mysql_close(conexao);
        conexao = NULL;
    }
}

/* Insere um conteudo. O MySQL gera o ID automaticamente. */
int inserir_conteudo(Conteudo *c) {
    char titulo[301], descricao[1001], classificacao[21], tipo[101];
    char comando[2500];

    mysql_real_escape_string(conexao, titulo, c->titulo, (unsigned long)strlen(c->titulo));
    mysql_real_escape_string(conexao, descricao, c->descricao, (unsigned long)strlen(c->descricao));
    mysql_real_escape_string(conexao, classificacao, c->classificacao_indicativa,
                             (unsigned long)strlen(c->classificacao_indicativa));
    mysql_real_escape_string(conexao, tipo, c->tipo_conteudo,
                             (unsigned long)strlen(c->tipo_conteudo));

    sprintf(comando,
        "INSERT INTO conteudo (titulo, descricao, ano_lancamento, duracao_minutos, "
        "classificacao_indicativa, tipo_conteudo, situacao) "
        "VALUES ('%s', '%s', %d, %d, '%s', '%s', 'ativo')",
        titulo, descricao, c->ano_lancamento, c->duracao_minutos, // seta '->' quando é ponteiro, e 
        classificacao, tipo);

    if (mysql_query(conexao, comando) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return 0;
    }

    printf("ID gerado pelo MySQL: %lu\n", (unsigned long)mysql_insert_id(conexao));
    return 1;
}

/* Consulta e mostra todos os conteudos cadastrados (view vw_conteudo). */
void listar_conteudos_bd(void) {
    MYSQL_RES *resultado;
    MYSQL_ROW linha;

    /* Colunas da view vw_conteudo: 0 id_conteudo, 1 titulo, 2 descricao,
       3 ano_lancamento, 4 duracao_minutos, 5 classificacao_indicativa,
       6 tipo_conteudo, 7 situacao. */
    if (mysql_query(conexao, "SELECT * FROM vw_conteudo") != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return;
    }

    resultado = mysql_store_result(conexao);
    if (resultado == NULL) {
        printf("Erro ao obter resultado.\n");
        return;
    }

    while ((linha = mysql_fetch_row(resultado)) != NULL) {
        printf("\nID: %s | %s (%s)\n", linha[0], linha[1], linha[3]);
        printf("Duracao: %s min | Classificacao: %s\n", linha[4], linha[5]);
        printf("Tipo: %s | Situacao: %s\n", linha[6], linha[7]);
    }

    if (mysql_num_rows(resultado) == 0)
        printf("Nenhum conteudo cadastrado.\n");

    mysql_free_result(resultado);
}

/* Procura um conteudo pelo ID informado (view vw_conteudo + WHERE). */
int buscar_conteudo_id_bd(int id) {
    MYSQL_RES *resultado;
    MYSQL_ROW linha;
    char comando[200];

    /* Mesma view da listagem, filtrada pelo id. */
    sprintf(comando, "SELECT * FROM vw_conteudo WHERE id_conteudo = %d", id);

    if (mysql_query(conexao, comando) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return 0;
    }

    resultado = mysql_store_result(conexao);
    if (resultado == NULL) return 0;

    linha = mysql_fetch_row(resultado);
    if (linha == NULL) {
        mysql_free_result(resultado);
        return 0;
    }

    printf("\nID: %s\nTitulo: %s\nDescricao: %s\n", linha[0], linha[1], linha[2]);
    printf("Ano: %s | Duracao: %s minutos\n", linha[3], linha[4]);
    printf("Classificacao: %s | Tipo: %s | Situacao: %s\n",
           linha[5], linha[6], linha[7]);

    mysql_free_result(resultado);
    return 1;
}

/* Atualiza os campos do conteudo que possui o ID informado. */
int atualizar_conteudo_bd(Conteudo *c) {
    char titulo[301], descricao[1001], classificacao[21], tipo[101];
    char comando[2500];

    mysql_real_escape_string(conexao, titulo, c->titulo, (unsigned long)strlen(c->titulo));
    mysql_real_escape_string(conexao, descricao, c->descricao, (unsigned long)strlen(c->descricao));
    mysql_real_escape_string(conexao, classificacao, c->classificacao_indicativa,
                             (unsigned long)strlen(c->classificacao_indicativa));
    mysql_real_escape_string(conexao, tipo, c->tipo_conteudo,
                             (unsigned long)strlen(c->tipo_conteudo));

    sprintf(comando,
        "UPDATE conteudo SET titulo='%s', descricao='%s', ano_lancamento=%d, "
        "duracao_minutos=%d, classificacao_indicativa='%s', tipo_conteudo='%s' "
        "WHERE id_conteudo=%d",
        titulo, descricao, c->ano_lancamento, c->duracao_minutos,
        classificacao, tipo, c->id_conteudo);

    if (mysql_query(conexao, comando) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return 0;
    }

    return mysql_affected_rows(conexao) > 0;
}

/* Apaga o conteudo pelo ID. Pode falhar se houver registros relacionados. */
int excluir_conteudo_bd(int id) {
    char comando[150];

    /* Primeiro remove os vinculos com generos. */
    sprintf(comando, "DELETE FROM conteudo_genero WHERE id_conteudo = %d", id);
    if (mysql_query(conexao, comando) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return 0;
    }

    /* Depois remove o proprio conteudo. */
    sprintf(comando, "DELETE FROM conteudo WHERE id_conteudo = %d", id);
    if (mysql_query(conexao, comando) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return 0;
    }

    return mysql_affected_rows(conexao) > 0;
}

/* Consulta 1: mostra cada conteudo e os generos associados a ele
   (view vw_conteudos_generos). */
void consulta_conteudos_generos(void) {
    MYSQL_RES *resultado;
    MYSQL_ROW linha;
    const char *sql = "SELECT * FROM vw_conteudos_generos";

    if (mysql_query(conexao, sql) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return;
    }
    resultado = mysql_store_result(conexao);
    if (resultado == NULL) return;

    printf("\n--- Conteudos e generos ---\n");
    while ((linha = mysql_fetch_row(resultado)) != NULL)
        printf("%s - %s | Generos: %s\n", linha[0], linha[1],
               linha[2] == NULL ? "Nenhum" : linha[2]);

    mysql_free_result(resultado);
}

/* Consulta 2: conta quantos conteudos existem em cada genero
   (view vw_quantidade_por_genero). */
void consulta_quantidade_por_genero(void) {
    MYSQL_RES *resultado;
    MYSQL_ROW linha;
    const char *sql = "SELECT * FROM vw_quantidade_por_genero";

    if (mysql_query(conexao, sql) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return;
    }
    resultado = mysql_store_result(conexao);
    if (resultado == NULL) return;

    printf("\n--- Quantidade de conteudos por genero ---\n");
    while ((linha = mysql_fetch_row(resultado)) != NULL)
        printf("%s: %s conteudo(s)\n", linha[0], linha[1]);

    mysql_free_result(resultado);
}

/* Consulta 3: mostra conteudos associados a pelo menos dois generos
   (view vw_conteudos_varios_generos). */
void consulta_conteudos_varios_generos(void) {
    MYSQL_RES *resultado;
    MYSQL_ROW linha;
    const char *sql = "SELECT * FROM vw_conteudos_varios_generos";

    if (mysql_query(conexao, sql) != 0) {
        printf("Erro: %s\n", mysql_error(conexao));
        return;
    }
    resultado = mysql_store_result(conexao);
    if (resultado == NULL) return;

    printf("\n--- Conteudos com dois ou mais generos ---\n");
    while ((linha = mysql_fetch_row(resultado)) != NULL)
        printf("%s - %s | %s genero(s)\n", linha[0], linha[1], linha[2]);

    mysql_free_result(resultado);
}
