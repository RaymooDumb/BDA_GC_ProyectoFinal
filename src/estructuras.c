#include "estructuras.h"
#include <string.h>

// FUNCIONES DE PILA

void iniPila(PilaEstados* pil)
{
    pil->tope = NULL;
}

NodoEstados* crearEstado(EstadoJuego estado)
{
    NodoEstados* nuevo = (NodoEstados*)malloc(sizeof(NodoEstados));
    if(!nuevo)
        return NULL;
    nuevo->estado = estado;
    nuevo->sig = NULL;
    return nuevo;
}

void pushEstado(PilaEstados* pil, EstadoJuego estado)
{
    NodoEstados* nuevo = crearEstado(estado);
    if(!nuevo)
        return;
    nuevo->sig = pil->tope;
    pil->tope = nuevo;
}

EstadoJuego popEstado(PilaEstados* pil)
{
    if(pil->tope == NULL) 
        return ESTADO_MENU;         // regresa al menu al quedarse sin pila
    NodoEstados* temp = pil->tope;
    EstadoJuego est = temp->estado;
    pil->tope = temp->sig;
    free(temp);
    return est;
}

EstadoJuego verTope(PilaEstados* pil)
{
    if(pil->tope == NULL)
        return ESTADO_MENU;
    return pil->tope->estado;
}

void vaciarPila(PilaEstados* pil)
{
    while(pil->tope != NULL)
    {
        popEstado(pil);
    }
}

// FUNCIONES DE LISTAS INVENTARIO

void iniListaItem(ListaItem* lis)
{
    lis->cabeza = NULL;
    lis->cantidad = 0;
}

NodoItem* crearItem(int id, const char* nombre, TipoItem tipo, float valorEfecto)
{
    NodoItem* nuevo = (NodoItem*)malloc(sizeof(NodoItem));
    if(!nuevo)
        return NULL;
    nuevo->id = id;
    strncpy(nuevo->nombre, nombre, 63);
    nuevo->nombre[63] = '\0';
    nuevo->tipo = tipo;
    nuevo->valorEfecto = valorEfecto;
    nuevo->sig = NULL;
    return nuevo;
}

void insertarItem(ListaItem* lis, int id, const char* nombre, TipoItem tipo, float valorEfecto)
{
    NodoItem* nuevo = crearItem(id, nombre, tipo, valorEfecto);
    if(!nuevo)
        return;
    nuevo->sig = lis->cabeza;
    lis->cabeza = nuevo;
    lis->cantidad++;
}

NodoItem* buscarItem(ListaItem* lis, int id)
{
    NodoItem* actual = lis->cabeza;
    while(actual != NULL)
    {
        if(actual->id == id)
            return actual;
        actual = actual->sig;
    }
    return NULL;
}

bool eliminarItem(ListaItem* lis, int id)
{
    if(lis->cabeza == NULL)
        return false;

    NodoItem* actual = lis->cabeza;
    NodoItem* anterior = NULL;

    while(actual != NULL && actual->id != id)
    {
        anterior = actual;
        actual = actual->sig;
    }

    if(actual == NULL)
        return false;

    if(anterior == NULL)
        lis->cabeza = actual->sig;
    else
        anterior->sig = actual->sig;

    free(actual);
    lis->cantidad--;
    return true;
}

void vaciarListaItem(ListaItem* lis)
{
    NodoItem* actual = lis->cabeza;
    NodoItem* temp = NULL;

    while(actual != NULL)
    {
        temp = actual;
        actual = actual->sig;
        free(temp);
    }
    lis->cabeza = NULL;
    lis->cantidad = 0;
}

// FUNCIONES DE COLA (SUBTITULOS / CINEMATICA)

void iniCola(ColaCinematica* col)
{
    col->frente = NULL;
    col->final = NULL;
}

NodoCinematica* crearNodoCinematica(const char* subtitulo, float duracion, Vector3 camPos, Vector3 camTarget)
{
    NodoCinematica* nuevo = (NodoCinematica*)malloc(sizeof(NodoCinematica));
    if(!nuevo)
        return NULL;
    strncpy(nuevo->subtitulo, subtitulo, 255);
    nuevo->subtitulo[255] = '\0';
    nuevo->duracion = duracion;
    nuevo->camPos = camPos;
    nuevo->camTarget = camTarget;
    nuevo->sig = NULL;
    return nuevo;
}

void encolarCinematica(ColaCinematica* col, const char* subtitulo, float duracion, Vector3 camPos, Vector3 camTarget)
{
    NodoCinematica* nuevo = crearNodoCinematica(subtitulo, duracion, camPos, camTarget);
    if(!nuevo)
        return;

    if(col->final == NULL)
    {
        col->frente = nuevo;
        col->final = nuevo;
    }
    else
    {
        col->final->sig = nuevo;
        col->final = nuevo;
    }
}

bool desencolarCinematica(ColaCinematica* col, NodoCinematica* destino)
{
    if(col->frente == NULL)
        return false;

    NodoCinematica* temp = col->frente;
    
    if(destino != NULL)
    {
        *destino = *temp;
        destino->sig = NULL;
    }

    col->frente = temp->sig;
    if(col->frente == NULL)
        col->final = NULL;

    free(temp);
    return true;
}

void vaciarCola(ColaCinematica* col)
{
    while(col->frente != NULL)
    {
        desencolarCinematica(col, NULL);
    }
}

// FUNCIONES DE LISTA ENEMIGOS

void iniListaEnemigo(ListaEnemigo* lis)
{
    lis->cabeza = NULL;
    lis->enemigosVivos = 0;
}

Enemigo* crearEnemigo(int id, Vector3 pos, float rotY, float vidaMax, TipoItem arma, float danio)
{
    Enemigo* nuevo = (Enemigo*)malloc(sizeof(Enemigo));
    if(!nuevo)
        return NULL;

    nuevo->enemigoID = id;
    nuevo->animActual = 0;
    nuevo->frameActual = 0;
    nuevo->pos = pos;
    nuevo->rotY = rotY;
    nuevo->vidaActual = vidaMax;
    nuevo->vidaMaxima = vidaMax;
    nuevo->tipoArma = arma;
    nuevo->danio = danio;
    nuevo->muerto = false;
    nuevo->sig = NULL;

    return nuevo;
}

void insertarEnemigo(ListaEnemigo* lis, Enemigo* nuevo)
{
    if(!nuevo)
        return;

    nuevo->sig = lis->cabeza;
    lis->cabeza = nuevo;
    if(!nuevo->muerto)
        lis->enemigosVivos++;
}

Enemigo* buscarEnemigo(ListaEnemigo* lis, int id)
{
    Enemigo* actual = lis->cabeza;
    while(actual != NULL)
    {
        if(actual->enemigoID == id)
            return actual;
        actual = actual->sig;
    }
    return NULL;
}

void marcarEnemigoMuerto(ListaEnemigo* lis, Enemigo* enemigo)
{
    if(!enemigo || enemigo->muerto)
        return;
    enemigo->vidaActual = 0.0f;
    enemigo->muerto = true;
    enemigo->animActual = 1;
    enemigo->frameActual = 0;
    if(lis && lis->enemigosVivos > 0)
        lis->enemigosVivos--;
}

bool eliminarEnemigo(ListaEnemigo* lis, int id)
{
    if(lis->cabeza == NULL)
        return false;

    Enemigo* actual = lis->cabeza;
    Enemigo* anterior = NULL;
    while(actual != NULL && actual->enemigoID != id)
    {
        anterior = actual;
        actual = actual->sig;
    }
    if(actual == NULL)
        return false;
    if(anterior == NULL)
        lis->cabeza = actual->sig;
    else
        anterior->sig = actual->sig;
    if(!actual->muerto && lis->enemigosVivos > 0)
        lis->enemigosVivos--;
    free(actual);
    return true;
}

void vaciarListaEnemigo(ListaEnemigo* lis)
{
    Enemigo* actual = lis->cabeza;
    Enemigo* temp = NULL;
    while(actual != NULL)
    {
        temp = actual;
        actual = actual->sig;
        free(temp);
    }
    lis->cabeza = NULL;
    lis->enemigosVivos = 0;
}