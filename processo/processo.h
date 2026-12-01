//
// Created by Kaio Marcos on 26/11/2026.
//

#ifndef TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H
#define TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H

#define TAM_NOME 20
#define TAM_DESC 512
#define TAM_LINHA 600
#define TAM_VALOR 100

/* nome do banco de dados que agrupa as tres tabelas (pessoa, pet, tipo_pet) */
#define NOME_BANCO "cadastro"

/* declaracoes antecipadas: os tipos completos estao em pessoa.h, pet.h e tipo_pet.h */
struct lista_pessoa;
struct lista_pet;
struct lista_tipo_pet;

typedef struct processo {
    char nome[TAM_NOME];
    char descricao[TAM_DESC];
    int ordem;
    struct processo *prox;
} processo;

typedef struct consulta {
    int tem_filtro;
    char campo_filtro[TAM_NOME];
    int valor_filtro;
    int tem_ordem;
    char campo_ordem[TAM_NOME];
} consulta;

typedef struct atualizacao {
    int codigo;
    char campo[TAM_NOME];
    int valor_int;
    char valor_texto[TAM_VALOR];
} atualizacao;

void inserir_processo(processo **inicio, char *nome, char *descricao, int ordem);

int identificar_comando(const char *linha, char *operacao, char *tabela);

int ler_script(char *caminho, processo **fila);

/* corta a linha no primeiro "--" fora de aspas (comentario estilo SQL) e remove espacos do fim */
void remover_comentario(char *linha);


processo *proximo_processo(processo **fila);

void enfileirar_no(processo **inicio, processo *no);

void distribuir_processos(processo **geral, processo **fila_pessoa,
                          processo **fila_pet, processo **fila_tipo_pet,
                          processo **fila_banco);

int interpretar_select(const char *descricao, consulta *c);

int interpretar_delete(const char *descricao, consulta *c);

int campo_valido(const char *campo, const char *validos[], int qtd);

int comparar_inteiros(int a, int b);

processo **fila_mais_antiga(processo **a, processo **b, processo **c, processo **d);

/* TRUNCATE TABLE <tabela>; -> devolve 1 e preenche "tabela" se a sintaxe estiver correta */
int interpretar_truncate(const char *descricao, char *tabela);

/* DROP DATABASE <banco>; -> devolve 1 e preenche "banco" se a sintaxe estiver correta */
int interpretar_drop_database(const char *descricao, char *banco);

/* Apaga os dados (memoria + arquivo binario).
 * tabela = "pessoa", "pet" ou "tipo_pet" -> apaga so essa tabela (truncate)
 * tabela = NULL                          -> apaga as tres tabelas (drop database) */
int apagar_dados(const char *tabela, struct lista_pessoa **pessoas,
                 struct lista_pet **pets, struct lista_tipo_pet **tipos);

int Realizar_Processo_Banco(processo **fila_banco, struct lista_pessoa **pessoas,
                            struct lista_pet **pets, struct lista_tipo_pet **tipos);

#endif //TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H