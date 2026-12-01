//
// Created by Kaio Marcos on 01/12/2026.
//

#ifndef TESTETRABALHO_PROCESSAR_ORDENADO_H
#define TESTETRABALHO_PROCESSAR_ORDENADO_H
#include "processo.h"
#include "../pessoa/pessoa.h"
#include "../pet/pet.h"
#include <stdlib.h>

void Executando_Processos_Ordenado(processo **fila_pessoa, processo **fila_tipo_pet,
                                   processo **fila_pet, processo **fila_banco,
                                   lista_pessoa **pessoas, lista_tipo_pet **tipos,
                                   lista_pet **pets, int *erros);
#endif //TESTETRABALHO_PROCESSAR_ORDENADO_H
