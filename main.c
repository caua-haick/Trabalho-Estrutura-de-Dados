#include <stdio.h>
#include "processo/processo.h"
#include "pessoa/pessoa.h"
#include "pet/pet.h"
#include "tipo_pet/tipo_pet.h"

/* Executa os processos de todas as filas, sempre pegando o mais antigo (menor "ordem").
 * Soma em *erros a quantidade de processos que falharam. */
void Executando_Processos_Ordenado(processo **fila_pessoa, processo **fila_tipo_pet,
                                   processo **fila_pet, processo **fila_banco,
                                   lista_pessoa **pessoas, lista_tipo_pet **tipos,
                                   lista_pet **pets, int *erros) {
    processo **proxima;

    while ((proxima = fila_mais_antiga(fila_pessoa, fila_tipo_pet, fila_pet, fila_banco)) != NULL) {
        if (proxima == fila_pessoa) {
            *erros += Realizar_Processo_Pessoa(pessoas, fila_pessoa, pets);
        } else if (proxima == fila_tipo_pet) {
            *erros += Realizar_Processo_Tipo_Pet(tipos, fila_tipo_pet, pets);
        } else if (proxima == fila_pet) {
            *erros += Realizar_Processo_Pet(pets, fila_pet, pessoas, tipos);
        } else {
            *erros += Realizar_Processo_Banco(fila_banco, pessoas, pets, tipos);
        }
    }
}

int main() {
    char *script = "script.txt";
    processo *fila_geral = NULL;
    processo *fila_pessoa = NULL;
    processo *fila_pet = NULL;
    processo *fila_tipo_pet = NULL;
    processo *fila_banco = NULL;
    lista_pessoa *pessoa = NULL;
    lista_pet *pet = NULL;
    lista_tipo_pet *tipo_pet = NULL;
    int erros = 0;

    if (!criar_banco()) {
        return 1;
    }
    if (!ler_script(script, &fila_geral)) {
        return 1;
    }
    distribuir_processos(&fila_geral, &fila_pessoa, &fila_pet, &fila_tipo_pet, &fila_banco);

    carregar_pessoa(&pessoa, ARQ_PESSOA);
    carregar_tipo_pet(&tipo_pet, ARQ_TIPO_PET);
    carregar_pet(&pet, ARQ_PET);

    Executando_Processos_Ordenado(&fila_pessoa, &fila_tipo_pet, &fila_pet, &fila_banco,
                                  &pessoa, &tipo_pet, &pet, &erros);

    salvar_pessoa(&pessoa, ARQ_PESSOA);
    salvar_tipo_pet(&tipo_pet, ARQ_TIPO_PET);
    salvar_pet(&pet, ARQ_PET);

    liberar_pessoa(&pessoa);
    liberar_tipo_pet(&tipo_pet);
    liberar_pet(&pet);

    printf("\nFim: %d processo(s) com erro.\n", erros);
    return 0;
}