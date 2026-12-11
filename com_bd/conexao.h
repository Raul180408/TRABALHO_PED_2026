#ifndef CONEXAO_H
#define CONEXAO_H

#include "conteudo.h"

/* Abre e fecha a conexao com o MySQL. */
int conectar_banco(void);
void desconectar_banco(void);

/* Operacoes CRUD da tabela conteudo. */
int inserir_conteudo(Conteudo *c);
void listar_conteudos_bd(void);
int buscar_conteudo_id_bd(int id);
int atualizar_conteudo_bd(Conteudo *c);
int excluir_conteudo_bd(int id);

/* Tres consultas usando JOIN. */
void consulta_conteudos_generos(void);
void consulta_quantidade_por_genero(void);
void consulta_conteudos_varios_generos(void);

#endif
