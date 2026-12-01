//
// Created by Kaio Marcos on 26/11/2026.
//
#include "processo.h"
#include "../pessoa/pessoa.h"
#include "../pet/pet.h"
#include "../tipo_pet/tipo_pet.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CRIAR_PASTA(caminho) _mkdir(caminho)
#else
#include <sys/stat.h>
#define CRIAR_PASTA(caminho) mkdir(caminho, 0777)
#endif

void inserir_processo(processo **inicio, char *nome, char *descricao, int ordem) {
    processo *novo = (processo *) malloc(sizeof(processo));
    if (!novo) {
        printf("Erro em alocar memoria.\n");
        return;
    }

    strncpy(novo->nome, nome, TAM_NOME - 1);
    novo->nome[TAM_NOME - 1] = '\0';
    strncpy(novo->descricao, descricao, TAM_DESC - 1);
    novo->descricao[TAM_DESC - 1] = '\0';
    novo->ordem = ordem;
    novo->prox = NULL;

    if (!*inicio) {
        *inicio = novo;
    } else {
        processo *aux = *inicio;
        while (aux->prox != NULL) {
            aux = aux->prox;
        }
        aux->prox = novo;
    }
}

void deixar_minusculo(char *linha) {
    int dentro_aspas = 0;

    for (int i = 0; linha[i] != '\0'; i++) {
        if (linha[i] == '\'') {
            dentro_aspas = !dentro_aspas;
        } else if (!dentro_aspas) {
            linha[i] = tolower((unsigned char) linha[i]);
        }
    }
}

int criar_banco(void) {
    if (CRIAR_PASTA(NOME_BANCO) == 0 || errno == EEXIST) {
        return 1;
    }
    printf("Erro: nao foi possivel criar a pasta do banco %s\n", NOME_BANCO);
    return 0;
}

int identificar_comando(const char *linha, char *operacao, char *tabela) {
    if (sscanf(linha, "insert into %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "inserir");
    } else if (sscanf(linha, "select * from %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "mostrar");
    } else if (sscanf(linha, "update %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "atualizar");
    } else if (sscanf(linha, "delete from %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "remover");
    } else if (sscanf(linha, "truncate table %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "truncar");
    } else if (sscanf(linha, "drop database %19[a-z_]", tabela) == 1) {
        /* aqui "tabela" guarda o nome do banco */
        strcpy(operacao, "drop_database");
    } else {
        return 0;
    }
    return 1;
}

int ler_script(char *caminho, processo **fila) {
    FILE *arq = fopen(caminho, "r");
    char linha[TAM_LINHA];
    char nome_processo[TAM_NOME];
    char tabela[TAM_NOME];
    char *inicio;
    int numero_linha = 0;

    if (!arq) {
        printf("Erro: nao foi possivel abrir arquivo! %s\n", caminho);
        return 0;
    }

    while (fgets(linha, TAM_LINHA, arq) != NULL) {
        numero_linha++;
        linha[strcspn(linha, "\r\n")] = '\0';

        inicio = linha;
        while (*inicio == ' ' || *inicio == '\t') {
            inicio++;
        }

        if (inicio[0] == '\0' || strncmp(inicio, "--", 2) == 0) {
            continue;
        }

        deixar_minusculo(inicio);

        if (identificar_comando(inicio, nome_processo, tabela)) {
            inserir_processo(fila, nome_processo, inicio, numero_linha);
        } else {
            printf("Aviso: comando nao reconhecido na linha %d\n", numero_linha);
        }
    }

    fclose(arq);
    return 1;
}

processo *proximo_processo(processo **fila) {
    processo *removido = *fila;

    if (removido == NULL) {
        return NULL;
    }

    *fila = removido->prox;
    removido->prox = NULL;
    return removido;
}

void enfileirar_no(processo **inicio, processo *no) {
    no->prox = NULL;

    if (*inicio == NULL) {
        *inicio = no;
    } else {
        processo *aux = *inicio;
        while (aux->prox != NULL) {
            aux = aux->prox;
        }
        aux->prox = no;
    }
}

void distribuir_processos(processo **geral, processo **fila_pessoa,
                          processo **fila_pet, processo **fila_tipo_pet,
                          processo **fila_banco) {
    processo *aux;
    char tabela[TAM_NOME];
    char operacao[TAM_NOME];

    while ((aux = proximo_processo(geral)) != NULL) {
        if (identificar_comando(aux->descricao, operacao, tabela) == 0) {
            printf("Aviso: tabela nao identificada, processo descartado: %s\n", aux->descricao);
            free(aux);
        } else if (strcmp(operacao, "drop_database") == 0) {
            enfileirar_no(fila_banco, aux);
        } else if (strcmp(tabela, "pessoa") == 0) {
            enfileirar_no(fila_pessoa, aux);
        } else if (strcmp(tabela, "pet") == 0) {
            enfileirar_no(fila_pet, aux);
        } else if (strcmp(tabela, "tipo_pet") == 0) {
            enfileirar_no(fila_tipo_pet, aux);
        } else {
            printf("Aviso: tabela %s desconhecida, processo descartado: %s\n", tabela, aux->descricao);
            free(aux);
        }
    }
}

int interpretar_select(const char *descricao, consulta *c) {
    int fim;

    c->tem_filtro = 0;
    c->tem_ordem = 0;

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_] %19[a-z_] = %d order by %19[a-z_];%n",
           c->campo_filtro, &c->valor_filtro, c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_] %19[a-z_] = %d;%n",
           c->campo_filtro, &c->valor_filtro, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_] order by %19[a-z_];%n",
           c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_];%n", &fim);
    if (fim > 0) {
        return 1;
    }

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_] where %19[a-z_] = %d order by %19[a-z_];%n",
           c->campo_filtro, &c->valor_filtro, c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "select * from %*[a-z_] where %19[a-z_] = %d;%n",
           c->campo_filtro, &c->valor_filtro, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        return 1;
    }

    return 0;
}

int interpretar_delete(const char *descricao, consulta *c) {
    int fim = 0;

    c->tem_filtro = 0;
    c->tem_ordem = 0;
    c->campo_filtro[0] = '\0';
    c->valor_filtro = 0;

    sscanf(descricao, "delete from %*[a-z_] where %19[a-z_] = %d;%n",
           c->campo_filtro, &c->valor_filtro, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "delete from %*[a-z_] ;%n", &fim);
    if (fim > 0) {
        return 1;
    }
    return 0;
}

int campo_valido(const char *campo, const char *validos[], int qtd) {
    int i;

    for (i = 0; i < qtd; i++) {
        if (strcmp(campo, validos[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int comparar_inteiros(int a, int b) {
    if (a < b) {
        return -1;
    }
    if (a > b) {
        return 1;
    }
    return 0;
}

processo **fila_mais_antiga(processo **a, processo **b, processo **c, processo **d) {
    processo **menor = NULL;

    if (*a != NULL) {
        menor = a;
    }
    if (*b != NULL && (menor == NULL || (*b)->ordem < (*menor)->ordem)) {
        menor = b;
    }
    if (*c != NULL && (menor == NULL || (*c)->ordem < (*menor)->ordem)) {
        menor = c;
    }
    if (*d != NULL && (menor == NULL || (*d)->ordem < (*menor)->ordem)) {
        menor = d;
    }
    return menor;
}

int interpretar_truncate(const char *descricao, char *tabela) {
    int fim = 0;

    tabela[0] = '\0';

    sscanf(descricao, "truncate table %19[a-z_] ;%n", tabela, &fim);
    return fim > 0;
}

int interpretar_drop_database(char *descricao, char *banco) {
    int fim = 0;

    banco[0] = '\0';
    deixar_minusculo(descricao);
    sscanf(descricao, "drop database %19[a-z_] ;%n", banco, &fim);
    return fim > 0;
}


int esvaziar_arquivo_binario(const char *arquivo) {
    FILE *arq = fopen(arquivo, "wb");

    if (!arq) {
        printf("Erro: nao foi possivel apagar o conteudo de %s\n", arquivo);
        return 0;
    }
    fclose(arq);
    return 1;
}

int apagar_banco(lista_pessoa **pessoas, lista_pet **pets, lista_tipo_pet **tipos) {
    int ok = 1;

    liberar_pet(pets);
    ok = esvaziar_arquivo_binario(ARQ_PET) && ok;
    liberar_pessoa(pessoas);
    ok = esvaziar_arquivo_binario(ARQ_PESSOA) && ok;
    liberar_tipo_pet(tipos);
    ok = esvaziar_arquivo_binario(ARQ_TIPO_PET) && ok;
    return ok;
}

int Realizar_Processo_Banco(processo **fila_banco, lista_pessoa **pessoas,
                            lista_pet **pets, lista_tipo_pet **tipos) {
    processo *atual = proximo_processo(fila_banco);
    char nome[TAM_NOME];
    int ok = 0;

    if (atual == NULL) {
        return 0;
    }

    if (strcmp(atual->nome, "drop_database") == 0) {
        if (interpretar_drop_database(atual->descricao, nome)) {
            printf("[banco] Sintaxe invalida: %s\n", atual->descricao);
        } else if (strcmp(nome, NOME_BANCO) != 0) {
            printf("[banco] Banco %s nao existe.\n", nome);
        } else if (apagar_banco(pessoas, pets, tipos)) {
            printf("[banco] Banco %s apagado (pessoa, pet e tipo_pet esvaziadas).\n", NOME_BANCO);
            ok = 1;
        }
    } else {
        printf("[banco] Processo desconhecido: %s\n", atual->nome);
    }

    free(atual);
    if (!ok) {
        return 1;
    }
    return 0;
}