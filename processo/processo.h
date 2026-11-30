//
<<<<<<< HEAD
// Created by Kaio Marcos on 26/11/2026.
//

#ifndef TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H
#define TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H

#define TAM_NOME 20
#define TAM_DESC 512
#define TAM_LINHA 600
#define TAM_VALOR 100
=======
// Created by caua2 on 26/11/2026.
//

#ifndef TRABALHO_AJALMAR_PROCESSO_H
#define TRABALHO_AJALMAR_PROCESSO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


#define TAM_NOME 20
#define TAM_DESC 256
#define TAM_LINHA 300
>>>>>>> main

typedef struct processo {
    char nome[TAM_NOME];
    char descricao[TAM_DESC];
<<<<<<< HEAD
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


processo *proximo_processo(processo **fila);

void enfileirar_no(processo **inicio, processo *no);

void distribuir_processos(processo **geral, processo **fila_pessoa,
                          processo **fila_pet, processo **fila_tipo_pet);

int interpretar_select(const char *descricao, consulta *c);

int interpretar_delete(const char *descricao, consulta *c);

int campo_valido(const char *campo, const char *validos[], int qtd);

int comparar_inteiros(int a, int b);

processo **fila_mais_antiga(processo **a, processo **b, processo **c);

#endif //TRABALHO_ESTRUTURA_DE_DADOS_PROCESSO_H
=======
    struct processo *prox;
} processo;

void enfileirar_processo(processo **inicio, const char *nome, const char *descricao);
int identificar_processo(const char *linha, char *nome_processo);
int ler_script(const char *caminho, processo **fila);

processo *proximo_processo(processo **fila);
void enfileirar_no(processo **inicio, processo *no);
int identificar_tabela(const processo *p, char *tabela);
void distribuir_processos(processo **geral, processo **fila_pessoa,
                          processo **fila_pet, processo **fila_tipo_pet);

#endif //TRABALHO_AJALMAR_PROCESSO_H
>>>>>>> main
