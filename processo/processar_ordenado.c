//
// Created by Kaio Marcos on 01/12/2026.
//

#include "processar_ordenado.h"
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