#include <memoria.h>

t_memoria_interna* crear_memoria(uint32_t tam_memoria, uint32_t tam_pagina){
    t_memoria_interna* memoria = malloc(sizeof(t_memoria_interna)); //Reserva para la estructura
    memoria->tam_memoria = tam_memoria;
    memoria->tam_pagina = tam_pagina;
    memoria->cant_marcos = tam_memoria / tam_pagina;
    memoria->memoria = malloc(tam_memoria); //Reserva pra la memoria

    memoria->marcos_ocupados = calloc(memoria->cant_marcos,sizeof(bool));
    memoria->tabla_paginas = list_create();
    memoria->puntero_clock = 0; // inicia en el marco 0

    return memoria;
}
void destruir_memoria(t_memoria_interna* memoria){
    free(memoria->memoria);
    free(memoria->marcos_ocupados);
    list_destroy_and_destroy_elements(memoria->tabla_paginas,free);
    free(memoria);
}
void cargar_pagina(t_memoria_interna* memoria, char* file, char* tag, int nro_pagina){
    int marco = buscar_marco_libre(memoria);
    if (marco == -1){
        marco = buscar_marco_lru(memoria);
    }
    t_tabla_paginas* tabla = traer_tabla(memoria, file, tag);
    t_pagina* pagina = iniciar_pagina(memoria, file, tag, marco, nro_pagina);
    list_add(tabla->paginas,pagina);
    // escribo datos para prueba
    char buffer[64];
    sprintf(buffer, "CONTENIDO_PAG_%d", nro_pagina);
    void* destino = memoria->memoria + (marco * memoria->tam_pagina);
    memcpy(destino, buffer, strlen(buffer)+1);
    printf(">>> Cargada File:%s Tag:%s Pag:%d en el marco: %d\n", file, tag, nro_pagina, marco);

}
int buscar_marco_libre(t_memoria_interna* memoria){
    int marco = -1;
    for (int i = 0; i < memoria->cant_marcos; i++){
        if (!memoria->marcos_ocupados[i]){
            marco = i;
            memoria->marcos_ocupados[i] = true;
            break;
        }        
    } 
    return marco;   
}
int buscar_marco_lru(t_memoria_interna* memoria){
    //t_tabla_paginas* tabla_victima = NULL;
    t_pagina* p_victima = NULL;
    for (int i = 0; i < list_size(memoria->tabla_paginas); i++){
        t_tabla_paginas* tabla = list_get(memoria->tabla_paginas,i);
        for (int j = 0; j < list_size(tabla->paginas); j++){
            t_pagina* pagina = list_get(tabla->paginas,j);
            if (pagina->presente && (p_victima == NULL || pagina->tiempo < p_victima->tiempo)){
                p_victima = pagina;
                //tabla_victima = tabla;
            }            
        }        
    }        
    int marco = p_victima->marco;
    if (p_victima->modificado){
        //Hacer el flush al storage
    }
    p_victima->presente = false;
    return marco;
}
int buscar_marco_clok_m(t_memoria_interna* memoria){
    int n = memoria->cant_marcos;
    int marco_respaldo = -1;

    //Recorro dos vueltas de reloj
    for (int i = 0; i < 2*n; i++){
        int vuelta = i/n; // va a dar 0 siempre la primer vuelta y 1 la segunda
        int marco_actual = memoria->puntero_clock;

        t_pagina* pagina_a_modificar = NULL;
        //busco la pagina apuntada por el clock
        for (int i = 0; i < list_size(memoria->tabla_paginas); i++){
            t_tabla_paginas* tabla = list_get(memoria->tabla_paginas, i);
            for (int j = 0; j < list_size(tabla->paginas); j++){
                t_pagina* pagina = list_get(tabla->paginas, j);
                if (pagina->presente && pagina->marco == marco_actual){
                    pagina_a_modificar = pagina;
                    break;
                }            
            }        
        }

        if (pagina_a_modificar != NULL){
            if (vuelta == 0){
                //Si no tiene el bit de uso ni el bit de modificado es la página indicada.
                if (!pagina_a_modificar->uso && !pagina_a_modificar->modificado){
                    memoria->puntero_clock = (marco_actual+1) % n;
                    return marco_actual;
                }
                //Si no tiene el bit de uso
                if (!pagina_a_modificar->uso && pagina_a_modificar->modificado && pagina_a_modificar_m1 == NULL){
                    marco_respaldo = marco_actual; //posible marco victuma si no encuentra a nadie en esta vbuelta                    
                }   
            }
            else{
                if (pagina_a_modificar->uso){
                    pagina_a_modificar->uso = false;
                } else {
                    memoria->puntero_clock = (marco_actual+1) % n;
                    return marco_actual;
                }
            }
        }
        //avanzo el clock
        memoria->puntero_clock = (memoria->puntero_clock+1) % n;          
    }
    if (marco_respaldo != -1){
        printf(">>> Flush antes de reemplazar (Pag %d, Marco %d\n", pagina_a_modificar_m1->numero_pagina, pagina_a_modificar_m1->marco);
        //avanzo el clock
        memoria->puntero_clock = (marco_respaldo+1) % n;        
        return marco_respaldo;
    }    
    return -1;
}
void mostrar_estado_pagina(t_memoria_interna* memoria){
    printf("Estado de páginas:\n");
    for (int i = 0; i < list_size(memoria->tabla_paginas); i++){
        t_tabla_paginas* tabla = list_get(memoria->tabla_paginas, i);
        for (int j = 0; j < list_size(tabla->paginas); j++){
            t_pagina* pagina = list_get(tabla->paginas, j);
            if (pagina->presente){
                printf("Marco %d -> Pagina: %d (U=%d, M=%d)\n",
                pagina->marco, pagina->numero_pagina,
                pagina->uso, pagina->modificado);
            }            
        }        
    }    
}
t_pagina* iniciar_pagina(t_memoria_interna* memoria, char* file, char* tag, int marco, int nro_pagina){
    t_pagina* pagina = malloc(sizeof(t_pagina));
    pagina->numero_pagina = nro_pagina;
    pagina->marco = marco;
    pagina->presente = true;
    pagina->modificado = false;
    pagina->uso = true;
    pagina->tiempo = (unsigned long)time(NULL);
    return pagina;
}
t_tabla_paginas* traer_tabla(t_memoria_interna* memoria, char* file, char* tag){
    //Primero se fija si existe la tabla
    for (int i = 0; i < list_size(memoria->tabla_paginas); i++)
    {
        t_tabla_paginas* tabla = list_get(memoria->tabla_paginas,i);
        if (string_equals_ignore_case(tabla->file,file) && string_equals_ignore_case(tabla->tag,tag)){
            return tabla;
        }        
    }
    //Si no existe la crea
    t_tabla_paginas* nueva = malloc(sizeof(t_tabla_paginas));
    nueva->file = strdup(file);
    nueva->tag = strdup(tag);
    nueva->paginas = list_create();
    list_add(memoria->tabla_paginas,nueva);

    return nueva;
}
t_pagina* leer_memoria(t_memoria_interna* memoria, char* file, char* tag, uint32_t nro_pagina){
    t_tabla_paginas* tabla = traer_tabla(memoria, file, tag);

    for (int i = 0; i < list_size(tabla->paginas); i++)
    {
        t_pagina* pagina = list_get(tabla->paginas,i);
        if (pagina->numero_pagina == nro_pagina && pagina->presente){
            pagina->tiempo = (unsigned long)time(NULL);
            return pagina;
        }        
    }  
    //Acá habría que manejar un page fault
    return NULL;  
}
void escribir_memoria(t_memoria_interna* memoria, char* file, char* tag, uint32_t nro_pagina, void* dato, uint32_t size){
    t_pagina* pagina = leer_memoria(memoria, file, tag, nro_pagina);

    if (pagina == NULL){
        //page fault, hay que traerla del storage
        return;
    }
    void* destino = memoria->memoria + (pagina->marco * memoria->tam_pagina);
    memcpy(destino, dato, size);

    pagina->modificado = true;
    pagina->tiempo = (unsigned long)time(NULL);    
}