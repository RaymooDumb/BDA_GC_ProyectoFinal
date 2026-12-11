#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>

//
// pila de estados de juego
//

typedef enum 
{
    ESTADO_MENU,
    ESTADO_CINEMATICA,
    ESTADO_JUEGO,
    ESTADO_PAUSA,
    ESTADO_VICTORIA,
    ESTADO_DERROTA
} EstadoJuego;

typedef struct NodoEstados 
{
    EstadoJuego estado;
    struct NodoEstados*sig;
} NodoEstados;

typedef struct PilaEstados
{
    NodoEstados*tope;
} PilaEstados;

//
// lista de inventario, para pociones y armas
//

typedef enum 
{
    ITEM_POCION,
    ITEM_ARMA_CORTA,
    ITEM_ARMA_MEDIA,
    ITEM_ARMA_LARGA
} TipoItem;

typedef struct NodoItem
{
    int id;
    char nombre[64];
    TipoItem tipo;
    float valorEfecto;          // dependiendo del tipo dice cuanto cura o danio hace el arma
    //float probGolpe;            // la probabilidad de golpe, alterada por tipo de arma en relacion al estado actual de la pelea   // lo voy a hardcodear XDDDD
    struct NodoItem*sig;
} NodoItem;

typedef struct ListaItem
{
    NodoItem* cabeza;
    int cantidad;
} ListaItem;

//
// cola de subtitulos
//

typedef struct NodoCinematica
{
    char subtitulo[256];
    float duracion;
    Vector3 camPos;             // donde esta
    Vector3 camTarget;          // a donde ve
    struct NodoCinematica*sig;
} NodoCinematica;

typedef struct ColaCinematica
{
    NodoCinematica*frente;
    NodoCinematica*final;
} ColaCinematica;

//
// estructura de los enemigos
//

typedef struct Enemigo 
{
    int enemigoID;
    Model modeloCuerpo;             // modelo 3D .glb
    ModelAnimation*animaciones;
    int animActual;
    int frameActual;
    Vector3 pos;
    float rotY;
    float vidaActual;
    float vidaMaxima;
    TipoItem tipoArma;              // reutilizo esto para calcular sus probabilidades, NO PONERLES TIPO ITEM XD
    float danio;                    // cuanto danio hace
    struct enemigo*sig;
} Enemigo;

typedef struct ListaEnemigo
{
    ListaEnemigo*cabeza;
    int enemigosVivos;
} ListaEnemigo;

//
// estructura del boss
//

typedef struct Boss
{
    Model modeloBoss;               // modelo 3D .glb
    ModelAnimation*animaciones;
    Texture2D expresiones[4];       // no se si se necesite esto considerando
    int animActual;
    int frameActual;
    Vector3 pos;
    float rotY;
    float vidaActual;
    float vidaMaxima;
    TipoItem tipoArma;              // reutilizo esto para calcular sus probabilidades, NO PONERLES TIPO ITEM XD
    float danio;                    // cuanto danio hace
} Boss;

// protopila
void iniPila(PilaEstados*pil);
NodoEstados*crearEstado(EstadoJuego estado);
void pushEstado(PilaEstados*pil, EstadoJuego estado);
EstadoJuego popEstado(PilaEstados*pil);
EstadoJuego verTope(PilaEstados*pil);
void vaciarPila(PilaEstados*pil);

// protoinv
void iniListaItem(ListaItem*lis);
NodoItem*crearItem(int id, const char*nombre, TipoItem tipo, float valorEfecto);
void insertarItem(ListaItem*lis, int id, const char*nombre, TipoItem tipo, float valorEfecto);
NodoItem*buscarItem(ListaItem*lis, int id);
bool eliminarItem(ListaItem*lis, int id);
void vaciarListaItem(ListaItem*lis);

// protocine
void iniCola(ColaCinematica*col);
NodoCinematica*crearNodoCinematica(const char*subtitulo, float duracion, Vector3 camPos, Vector3 camTarget);
void encolarCinematica(ColaCinematica*col, const char*subtitulo, float duracion, Vector3 camPos, Vector3 camTarget);
bool desencolarCinematica(ColaCinematica*col, NodoCinematica*destino);
void vaciarCola(ColaCinematica*col);

// protoenem
void iniListaEnemigo(ListaEnemigo*lis);
Enemigo*crearEnemigo(int id, Model modelo, ModelAnimation*anims, Vector3 pos, float rotY, float vidaMax, TipoItem arma, float danio);
void insertarEnemigo(ListaEnemigo*lis, Enemigo*nuevo);
Enemigo*buscarEnemigo(ListaEnemigo*lis, int id);
bool eliminarEnemigo(ListaEnemigo*lis, int id);
void vaciarListaEnemigo(ListaEnemigo*lis);

#endif