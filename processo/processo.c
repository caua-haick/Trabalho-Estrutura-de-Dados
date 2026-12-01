//
// Created by Kaio Marcos on 26/11/2026.
//
#include "processo.h"
#include "../pessoa/pessoa.h"
#include "../pet/pet.h"
#include "../tipo_pet/tipo_pet.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* copia "origem" para "destino" em minusculas (os comandos novos aceitam maiusculo ou minusculo) */
static void para_minusculas(const char *origem, char *destino, int tam) {
    int i;

    for (i = 0; i < tam - 1 && origem[i] != '\0'; i++) {
        destino[i] = (char) tolower((unsigned char) origem[i]);
    }
    destino[i] = '\0';
}

/* a partir de pos so pode ter espacos, um ';' opcional e mais espacos ate o fim */
static int fim_do_comando(const char *s, int pos) {
    while (isspace((unsigned char) s[pos])) {
        pos++;
    }
    if (s[pos] == ';') {
        pos++;
    }
    while (isspace((unsigned char) s[pos])) {
        pos++;
    }
    return s[pos] == '\0';
}

void remover_comentario(char *linha) {
    int dentro_aspas = 0;
    int i;
    int tam;

    for (i = 0; linha[i] != '\0'; i++) {
        if (linha[i] == '\'') {
            dentro_aspas = !dentro_aspas;
        } else if (!dentro_aspas && linha[i] == '-' && linha[i + 1] == '-') {
            linha[i] = '\0';
            break;
        }
    }

    tam = (int) strlen(linha);
    while (tam > 0 && isspace((unsigned char) linha[tam - 1])) {
        linha[--tam] = '\0';
    }
}

int identificar_comando(const char *linha, char *operacao, char *tabela) {
    char baixa[TAM_LINHA];

    para_minusculas(linha, baixa, TAM_LINHA);

    if (sscanf(linha, "INSERT INTO %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "inserir");
    } else if (sscanf(linha, "SELECT * FROM %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "mostrar");
    } else if (sscanf(linha, "UPDATE %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "atualizar");
    } else if (sscanf(linha, "DELETE FROM %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "remover");
    } else if (sscanf(baixa, "truncate table %19[a-z_]", tabela) == 1) {
        strcpy(operacao, "truncar");
    } else if (sscanf(baixa, "drop database %19[a-z_]", tabela) == 1) {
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
    int numero_linha = 0;

    if (!arq) {
        printf("Erro: nao foi possivel abrir arquivo! %s\n", caminho);
        return 0;
    }

    while (fgets(linha, TAM_LINHA, arq) != NULL) {
        numero_linha++;
        linha[strcspn(linha, "\r\n")] = '\0';
        remover_comentario(linha);

        if (linha[0] == '\0') {
            continue;
        }

        if (identificar_comando(linha, nome_processo, tabela)) {
            inserir_processo(fila, nome_processo, linha, numero_linha);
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
        } else if (strcmp(operacao, "truncar") == 0 || strcmp(operacao, "drop_database") == 0) {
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
    sscanf(descricao, "SELECT * FROM %*[a-z_] %19[a-z_] = %d ORDER BY %19[a-z_];%n",
           c->campo_filtro, &c->valor_filtro, c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "SELECT * FROM %*[a-z_] %19[a-z_] = %d;%n",
           c->campo_filtro, &c->valor_filtro, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "SELECT * FROM %*[a-z_] ORDER BY %19[a-z_];%n",
           c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "SELECT * FROM %*[a-z_];%n", &fim);
    if (fim > 0) {
        return 1;
    }

    fim = 0;
    sscanf(descricao, "SELECT * FROM %*[a-z_] WHERE %19[a-z_] = %d ORDER BY %19[a-z_];%n",
           c->campo_filtro, &c->valor_filtro, c->campo_ordem, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
        c->tem_ordem = 1;
        return 1;
    }

    fim = 0;
    sscanf(descricao, "SELECT * FROM %*[a-z_] WHERE %19[a-z_] = %d;%n",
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

    sscanf(descricao, "DELETE FROM %*[a-z_] WHERE %19[a-z_] = %d;%n",
           c->campo_filtro, &c->valor_filtro, &fim);
    if (fim > 0) {
        c->tem_filtro = 1;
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
    char baixa[TAM_LINHA];
    int fim = 0;

    para_minusculas(descricao, baixa, TAM_LINHA);
    tabela[0] = '\0';

    sscanf(baixa, "truncate table %19[a-z_] %n", tabela, &fim);
    if (fim == 0) {
        return 0;
    }
    return fim_do_comando(baixa, fim);
}

int interpretar_drop_database(const char *descricao, char *banco) {
    char baixa[TAM_LINHA];
    int fim = 0;

    para_minusculas(descricao, baixa, TAM_LINHA);
    banco[0] = '\0';

    sscanf(baixa, "drop database %19[a-z_] %n", banco, &fim);
    if (fim == 0) {
        return 0;
    }
    return fim_do_comando(baixa, fim);
}

/* apaga o conteudo do arquivo binario (fica com 0 bytes) */
static int esvaziar_arquivo_binario(const char *arquivo) {
    FILE *arq = fopen(arquivo, "wb");

    if (!arq) {
        printf("Erro: nao foi possivel apagar o conteudo de %s\n", arquivo);
        return 0;
    }
    fclose(arq);
    return 1;
}

int apagar_dados(const char *tabela, lista_pessoa **pessoas,
                 lista_pet **pets, lista_tipo_pet **tipos) {
    int ok = 1;

    /* pet primeiro, pois ele referencia pessoa e tipo_pet */
    if (tabela == NULL || strcmp(tabela, "pet") == 0) {
        liberar_pet(pets);
        ok = esvaziar_arquivo_binario(ARQ_PET) && ok;
    }
    if (tabela == NULL || strcmp(tabela, "pessoa") == 0) {
        liberar_pessoa(pessoas);
        ok = esvaziar_arquivo_binario(ARQ_PESSOA) && ok;
    }
    if (tabela == NULL || strcmp(tabela, "tipo_pet") == 0) {
        liberar_tipo_pet(tipos);
        ok = esvaziar_arquivo_binario(ARQ_TIPO_PET) && ok;
    }
    return ok;
}

static int tabela_do_banco(const char *tabela) {
    return strcmp(tabela, "pessoa") == 0 ||
           strcmp(tabela, "pet") == 0 ||
           strcmp(tabela, "tipo_pet") == 0;
}

int Realizar_Processo_Banco(processo **fila_banco, lista_pessoa **pessoas,
                            lista_pet **pets, lista_tipo_pet **tipos) {
    processo *atual = proximo_processo(fila_banco);
    char nome[TAM_NOME];
    int ok = 0;

    if (atual == NULL) {
        return 0;
    }

    if (strcmp(atual->nome, "truncar") == 0) {
        if (!interpretar_truncate(atual->descricao, nome)) {
            printf("[banco] Sintaxe invalida: %s\n", atual->descricao);
        } else if (!tabela_do_banco(nome)) {
            printf("[banco] Tabela %s nao existe no banco %s.\n", nome, NOME_BANCO);
        } else if ((strcmp(nome, "pessoa") == 0 || strcmp(nome, "tipo_pet") == 0) && *pets != NULL) {
            printf("[banco] Tabela %s e usada por pets cadastrados, truncate recusado.\n", nome);
        } else if (apagar_dados(nome, pessoas, pets, tipos)) {
            printf("[banco] Tabela %s esvaziada.\n", nome);
            ok = 1;
        }
    } else if (strcmp(atual->nome, "drop_database") == 0) {
        if (!interpretar_drop_database(atual->descricao, nome)) {
            printf("[banco] Sintaxe invalida: %s\n", atual->descricao);
        } else if (strcmp(nome, NOME_BANCO) != 0) {
            printf("[banco] Banco %s nao existe.\n", nome);
        } else if (apagar_dados(NULL, pessoas, pets, tipos)) {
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