#include "raylib.h"
#include "raymath.h"
#include "estructuras.h"
#include <stdio.h>
#include <math.h>

typedef enum
{
    DIST_CORTA = 0,
    DIST_MEDIA = 1,
    DIST_LARGA = 2
} DistanciaCombate;

typedef enum
{
    TURNO_JUGADOR,
    TURNO_ESPERA_JUGADOR,
    TURNO_ENEMIGO,
    TURNO_ESPERA_ENEMIGO
} FaseTurno;

bool hayPared(Model mapa, Vector3 pos, Vector3 dir, float radio)    // esta funcion solo sirve para colisiones con el mapa mundo
{
    Vector3 origen = { pos.x, pos.y + 0.3f, pos.z };
    Ray rayo = { origen, Vector3Normalize(dir) };
    for (int i = 0; i < mapa.meshCount; i++)
    {
        RayCollision col = GetRayCollisionMesh(rayo, mapa.meshes[i], mapa.transform);
        if (col.hit && col.distance <= radio)
            return true;
    }
    return false;
}

// esto es para conseguir las probabilidades de golpear en relacion a la distancia
int calcularProbGolpe(TipoItem arma, DistanciaCombate dist)
{
    if (arma == ITEM_ARMA_CORTA)
    {
        if (dist == DIST_CORTA) return 90;
        if (dist == DIST_MEDIA) return 50;
        return 15;
    }
    else if (arma == ITEM_ARMA_MEDIA)
    {
        if (dist == DIST_CORTA) return 55;
        if (dist == DIST_MEDIA) return 85;
        return 50;
    }
    else if (arma == ITEM_ARMA_LARGA)
    {
        if (dist == DIST_CORTA) return 25;
        if (dist == DIST_MEDIA) return 60;
        return 90;
    }
    return 50;
}

// consigue la primer arma en el inv
NodoItem*obtenerPrimeraArma(ListaItem*inv)
{
    for (NodoItem* it = inv->cabeza; it != NULL; it = it->sig)
    {
        if (it->tipo != ITEM_POCION)
            return it;
    }
    return NULL;
}

// cambia a la sig arma en la lista
NodoItem*siguienteArma(ListaItem*inv, NodoItem*actual)
{
    if (!inv || !inv->cabeza) 
        return NULL;
    NodoItem* inicio = (actual && actual->sig) ? actual->sig : inv->cabeza;
    NodoItem* iter = inicio;
    do
    {
        if (iter->tipo != ITEM_POCION)
            return iter;
        iter = (iter->sig != NULL) ? iter->sig : inv->cabeza;
    } while (iter != inicio);

    return actual;
}

// consigue la primera pocion en el inv
NodoItem*buscarPocion(ListaItem*inv)
{
    for (NodoItem*it = inv->cabeza; it != NULL; it = it->sig)
    {
        if (it->tipo == ITEM_POCION)
            return it;
    }
    return NULL;
}

// reinicia todo para una nueva partida
void reiniciarPartida(ListaItem*inv, NodoItem**armaEquipada, ListaEnemigo*enemigos, Vector3*posJugador, float*rotJugador, float*hpJugador, float hpMaxJugador)
{
    *hpJugador = hpMaxJugador;
    *posJugador = (Vector3){ 0.0f, 0.0f, 0.0f };
    *rotJugador = 0.0f;

    vaciarListaItem(inv);
    iniListaItem(inv);
    insertarItem(inv, 1, "Espada Corta", ITEM_ARMA_CORTA, 15.0f);
    insertarItem(inv, 2, "Pocion Chica", ITEM_POCION, 30.0f);
    *armaEquipada = obtenerPrimeraArma(inv);

    vaciarListaEnemigo(enemigos);
    iniListaEnemigo(enemigos);
    insertarEnemigo(enemigos, crearEnemigo(1, (Vector3){ -3.41f, 0.00f,  7.34f }, 135.0f, 100.0f, ITEM_ARMA_MEDIA, 15.0f));
    insertarEnemigo(enemigos, crearEnemigo(2, (Vector3){ -2.21f, 0.00f, 11.98f },  90.0f, 120.0f, ITEM_ARMA_CORTA, 20.0f));
    insertarEnemigo(enemigos, crearEnemigo(3, (Vector3){  3.54f, 0.00f,  2.27f },   0.0f, 150.0f, ITEM_ARMA_LARGA, 25.0f));
}

// revisa si ya murieron todos los enemigous
bool todosEnemigosMuertos(ListaEnemigo*lista)
{
    if (!lista || !lista->cabeza)
        return false;
    for (Enemigo*e = lista->cabeza; e != NULL; e = e->sig)
    {
        if (!e->muerto)
            return false;
    }
    return true;
}

// valores del boss osea yo
void inicializarBoss(Boss*jefe, Vector3 arenaCentro)
{
    jefe->pos = (Vector3){ arenaCentro.x, arenaCentro.y, arenaCentro.z - 1.6f };
    jefe->rotY = 0.0f;
    jefe->vidaMaxima = 100.0f;
    jefe->vidaActual = 100.0f;
    jefe->tipoArma = ITEM_ARMA_MEDIA;
    jefe->danio = 15.0f;    // 15 x 3 acciones = 45 max por turno, balanceado para 100 HP
    jefe->muerto = false;
    jefe->animActual = 0;
    jefe->frameActual = 0;
}

// carga los dialogos de la cinematica final
void prepararCinematicaBoss(ColaCinematica*cola)
{
    vaciarCola(cola);
    iniCola(cola);
    encolarCinematica(cola, "Cuando el ultimo de los pecadores presentes cae alguien llega al lugar...", 5.0f);
    encolarCinematica(cola, "PECADOR: ...", 2.5f);
    encolarCinematica(cola, "PECADOR: ...asi que tu eres el ultimo?", 2.5f);
    encolarCinematica(cola, "PECADOR: Quieto!", 2.5f);
    encolarCinematica(cola, "PECADOR: Eso...", 2.5f);
    encolarCinematica(cola, "PECADOR: Eres como yo, no es asi?", 2.5f);
    encolarCinematica(cola, "PECADOR: Solo que despues de haber matado aun tiemblas...", 2.5f);
    encolarCinematica(cola, "PECADOR: Relajate un poco, quieres?", 2.5f);
    encolarCinematica(cola, "PECADOR: Apreciaria que te quedaras sentadito mientras termino con esto, claro...", 2.5f);
    encolarCinematica(cola, "PECADOR: Pero seria mucho mas divertido verte pelear por tu vida!", 2.5f);
    encolarCinematica(cola, "PECADOR: JAJAJAJAJAJAJAJAJAJAJAJAJAJAJAJAJAJA!", 2.5f);
}

int main(void)
{
    InitWindow(1280, 720, "La Noche de la Penitencia");
    SetTargetFPS(60);

    // inicio estrucs
    PilaEstados estados;
    iniPila(&estados);
    pushEstado(&estados, ESTADO_MENU);  // se empieza en el menu

    ListaItem inventario;
    iniListaItem(&inventario);
    insertarItem(&inventario, 1, "Espada Corta", ITEM_ARMA_CORTA, 100.0f);
    insertarItem(&inventario, 2, "Pocion Chica", ITEM_POCION, 30.0f);

    ColaCinematica cinematica;
    iniCola(&cinematica);

    ListaEnemigo enemigos;
    iniListaEnemigo(&enemigos);

    insertarEnemigo(&enemigos, crearEnemigo(1, (Vector3){ -3.41f, 0.00f,  7.34f }, 135.0f, 100.0f, ITEM_ARMA_MEDIA, 15.0f));    // esto es relativamente nuevo y al fin voy a poder ver enemigos yipiii
    insertarEnemigo(&enemigos, crearEnemigo(2, (Vector3){ -2.21f, 0.00f, 11.98f }, 90.0f, 120.0f, ITEM_ARMA_CORTA, 20.0f));
    insertarEnemigo(&enemigos, crearEnemigo(3, (Vector3){  3.54f, 0.00f,  2.27f }, 0.0f, 150.0f, ITEM_ARMA_LARGA, 25.0f));

    // cargar recursos (los que hay hasta ahora)
    int animCab = 0;
    int animBoss = 0;
    Model caballero = LoadModel("../assets/models/caballero.glb");
    ModelAnimation*animsCaballero = LoadModelAnimations("../assets/models/caballero.glb", &animCab);
    Model boss = LoadModel("../assets/models/boss.glb");
    ModelAnimation*animsBoss = LoadModelAnimations("../assets/models/boss.glb", &animBoss);
    Model mapa = LoadModel("../assets/models/mapa.glb");

    // los minions
    const char *vsCode =
        "#version 330\n"
        "in vec3 vertexPosition;\n"
        "in vec2 vertexTexCoord;\n"
        "in vec3 vertexNormal;\n"
        "in vec4 vertexColor;\n"
        "uniform mat4 mvp;\n"
        "uniform mat4 matModel;\n"
        "out vec2 fragTexCoord;\n"
        "out vec4 fragColor;\n"
        "out vec3 fragNormal;\n"
        "void main() {\n"
        "    fragTexCoord = vertexTexCoord;\n"
        "    fragColor = vertexColor;\n"
        "    fragNormal = normalize(mat3(matModel) * vertexNormal);\n"
        "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
        "}\n";

    const char *fsCode =
        "#version 330\n"
        "in vec2 fragTexCoord;\n"
        "in vec4 fragColor;\n"
        "in vec3 fragNormal;\n"
        "uniform sampler2D texture0;\n"
        "uniform vec4 colDiffuse;\n"
        "uniform vec3 lightDir;\n"
        "uniform vec4 lightColor;\n"
        "uniform vec4 ambientColor;\n"
        "out vec4 finalColor;\n"
        "void main() {\n"
        "    vec4 texel = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
        "    vec3 normal = normalize(fragNormal);\n"
        "    float diff = max(dot(normal, normalize(-lightDir)), 0.0);\n"
        "    vec3 luzTotal = ambientColor.rgb + (diff * lightColor.rgb);\n"
        "    finalColor = vec4(texel.rgb * luzTotal, texel.a);\n"
        "}\n";

    Shader shaderLuz = LoadShaderFromMemory(vsCode, fsCode);

    float luzAmbiente[4]  = { 0.35f, 0.38f, 0.48f, 1.5f };
    float dirPrincipal[3] = { -0.4f, -1.0f, -0.3f };
    float luzPrincipal[4] = { 1.80f, 1.75f, 1.65f, 2.0f };

    SetShaderValue(shaderLuz, GetShaderLocation(shaderLuz, "ambientColor"), luzAmbiente, SHADER_UNIFORM_VEC4);
    SetShaderValue(shaderLuz, GetShaderLocation(shaderLuz, "lightDir"), dirPrincipal, SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, GetShaderLocation(shaderLuz, "lightColor"), luzPrincipal, SHADER_UNIFORM_VEC4);

    // para aplicarle el shader a todos los modelos
    for (int i = 0; i < caballero.materialCount; i++)
        caballero.materials[i].shader = shaderLuz;
    for (int i = 0; i < boss.materialCount; i++)
        boss.materials[i].shader = shaderLuz;
    for (int i = 0; i < mapa.materialCount; i++)
        mapa.materials[i].shader = shaderLuz;

    // datos jugador
    Vector3 posJugador = {0.0f, 0.0f, 0.0f};
    float rotJugador = 0.0f;
    float velJugador = 2.0f;
    int animJugador = 0;
    int frameJugador = 0;
    float timerAnim = 0.0f;

    float hpJugador = 100.0f;
    float hpMaxJugador = 100.0f;
    NodoItem* armaEquipada = obtenerPrimeraArma(&inventario);

    // camara en vista top down
    Vector3 offsetCamara = {0.0f, 6.0f, 5.0f};
    Camera3D camara = {0};
    camara.position = (Vector3){posJugador.x + offsetCamara.x, posJugador.y + offsetCamara.y, posJugador.z + offsetCamara.z};
    camara.target = posJugador;
    camara.up = (Vector3){0.0f, 1.0f, 0.0f};
    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    // para tener control sobre las cinematicas
    NodoCinematica escenaActual;
    bool tieneEscenaActiva = false;

    // cosillas finales para inicializar peleas con enemigos
    Enemigo* enemigoEnCombate = NULL;
    float rangoDeteccion = 1.5f;
    Vector3 posOriginalEnemigo = { 0.0f, 0.0f, 0.0f };
    float rotOriginalEnemigo = 0.0f;

    // aqui va lo referente a la zona de combate
    Vector3 arenaCentro = { 0.0f, 0.0f, 5.0f };             // la pos del centro de la arena
    DistanciaCombate distCombate = DIST_MEDIA;
    const float separaciones[3] = { 1.6f, 3.2f, 5.0f };     // separacion entre camara y oponente
    float alturaOjos = 1.45f;
    float alturaPechoEnemigo = 1.25f;

    // control de turnos y acciones
    FaseTurno faseCombate = TURNO_JUGADOR;
    const int maxAccionesTurno = 2;
    const int maxAccionesBoss = 3;
    int accionesRestantes = maxAccionesTurno;
    float timerTurno = 0.0f;
    char logCombate[128] = "Otro pecador se avalanza hacia ti!";
    int siguienteIdItem = 3;        // para tener el que sigue en el inv
    char mensajeLoot[128] = "";
    float timerLoot = 0.0f;

    // boss
    Boss jefe;
    inicializarBoss(&jefe, arenaCentro);
    bool peleandoConBoss = false;
    int frameBoss = 0;
    float timerAnimBoss = 0.0f;

    // fundido en negro buh
    float alphaFade = 0.0f;

    // bucle principal
    while(!WindowShouldClose())
    {
        float dt = GetFrameTime();
        EstadoJuego estadoActual = verTope(&estados);
        
        // aclarar pantalla si hay un fundido activo
        if (alphaFade > 0.0f)
        {
            alphaFade -= 2.5f * dt;
            if (alphaFade < 0.0f)
                alphaFade = 0.0f;
        }

        // reloj de animacao para protagonico
        if(animsCaballero != NULL && animCab > 0)
        {
            timerAnim += dt;
            if(timerAnim >= 0)
            {
                timerAnim = 0.0f;
                frameJugador = (frameJugador + 1) % animsCaballero[animJugador].keyframeCount;
            }
        }
        // reloj de animacao para el bose
        if (animsBoss != NULL && animBoss > 0)
        {
            timerAnimBoss += dt;
            if (timerAnimBoss >= 0.016f)
            {
                timerAnimBoss = 0.0f;
                frameBoss = (frameBoss + 1) % animsBoss[jefe.animActual].keyframeCount;
            }
        }

        switch(estadoActual)
        {
            case ESTADO_MENU:
            {
                if(IsKeyPressed(KEY_ENTER))
                {
                    pushEstado(&estados, ESTADO_JUEGO);
                }
            } break;

            case ESTADO_JUEGO:
            {
                if (timerLoot > 0.0f)
                    timerLoot -= dt;

                // it moves
                Vector3 dir = { 0.0f, 0.0f, 0.0f };

                if(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
                    dir.z -= 1.0f;
                if(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
                    dir.z += 1.0f;
                if(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
                    dir.x -= 1.0f;
                if(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
                    dir.x += 1.0f;
                bool seMueve = (dir.x != 0.0f || dir.z != 0.0f);

                if(seMueve)
                {
                    // normalizar vector para que en diagonal no vaya mas rapido
                    float longitud = sqrtf(dir.x * dir.x + dir.z * dir.z);
                    dir.x /= longitud;
                    dir.z /= longitud;

                    float radioColision = 0.45f;    // que tan gordo esta el prota

                    // intenta mover en equis
                    if (dir.x != 0.0f)
                    {
                        Vector3 dirX = { (dir.x > 0.0f) ? 1.0f : -1.0f, 0.0f, 0.0f };
                        if (!hayPared(mapa, posJugador, dirX, radioColision))
                            posJugador.x += dir.x * velJugador * dt;
                    }
                    // y ahora en seta
                    if (dir.z != 0.0f)
                    {
                        Vector3 dirZ = { 0.0f, 0.0f, (dir.z > 0.0f) ? 1.0f : -1.0f };
                        if (!hayPared(mapa, posJugador, dirZ, radioColision))
                            posJugador.z += dir.z * velJugador * dt;
                    }
                    // para que vea a donde va y no se caiga
                    rotJugador = atan2f(dir.x, dir.z) * RAD2DEG;

                    animJugador = 3;    // caminar
                }
                else
                {
                    animJugador = 2;    // idle
                }

                // camara sigue al chavo
                camara.target = posJugador;
                camara.position = (Vector3){
                    posJugador.x + offsetCamara.x,
                    posJugador.y + offsetCamara.y,
                    posJugador.z + offsetCamara.z
                };

                // pausar con P
                if(IsKeyPressed(KEY_P))
                    pushEstado(&estados, ESTADO_PAUSA);

                // revisa si quieres tener un duelo a muerte con cuchillos
                for (Enemigo* e = enemigos.cabeza; e != NULL; e = e->sig)
                {
                    if (e->muerto) continue;
                    if (Vector3Distance(posJugador, e->pos) <= rangoDeteccion)
                    {
                        enemigoEnCombate = e;
                        posOriginalEnemigo = e->pos;
                        rotOriginalEnemigo = e->rotY;

                        distCombate = DIST_MEDIA;
                        faseCombate = TURNO_JUGADOR;
                        accionesRestantes = maxAccionesTurno;
                        snprintf(logCombate, sizeof(logCombate), "Otro pecador te amenaza! Tienes %d acciones.", accionesRestantes);

                        alphaFade = 1.0f;
                        pushEstado(&estados, ESTADO_COMBATE);
                        break;
                    }
                }
            } break;

            case ESTADO_PAUSA:
            {
                if(IsKeyPressed(KEY_P))
                    popEstado(&estados);
            } break;

            case ESTADO_COMBATE:
            {
                if (enemigoEnCombate != NULL || peleandoConBoss)
                {
                    float mitad = separaciones[distCombate] * 0.5f;
                    Vector3 posOponente = { arenaCentro.x, arenaCentro.y, arenaCentro.z - mitad };
                    if (peleandoConBoss)
                    {
                        jefe.pos = posOponente;
                        jefe.rotY = 0.0f;
                    }
                    else
                    {
                        enemigoEnCombate->pos = posOponente;
                        enemigoEnCombate->rotY = 0.0f;
                    }
                    camara.position = (Vector3){ arenaCentro.x, arenaCentro.y + alturaOjos, arenaCentro.z + mitad };
                    camara.target   = (Vector3){ posOponente.x, posOponente.y + alturaPechoEnemigo, posOponente.z };

                    switch (faseCombate)
                    {
                        case TURNO_JUGADOR:
                        {
                            // [1] Atacar
                            if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1))
                            {
                                TipoItem tipoArma = armaEquipada ? armaEquipada->tipo : ITEM_ARMA_CORTA;
                                float danioArma = armaEquipada ? armaEquipada->valorEfecto : 15.0f;
                                int prob = calcularProbGolpe(tipoArma, distCombate);
                                int tirada = GetRandomValue(1, 100);

                                if (tirada <= prob)
                                {
                                    if (peleandoConBoss)
                                    {
                                        jefe.vidaActual -= danioArma;
                                        if (jefe.vidaActual < 0.0f) jefe.vidaActual = 0.0f;
                                        snprintf(logCombate, sizeof(logCombate), "Golpe certero al Boss con %s! (-%.0f HP)",
                                                armaEquipada ? armaEquipada->nombre : "Punios", danioArma);
                                    }
                                    else
                                    {
                                        enemigoEnCombate->vidaActual -= danioArma;
                                        if (enemigoEnCombate->vidaActual < 0.0f) enemigoEnCombate->vidaActual = 0.0f;
                                        snprintf(logCombate, sizeof(logCombate), "Golpe certero con %s! (-%.0f HP al enemigo)",
                                                armaEquipada ? armaEquipada->nombre : "Punios", danioArma);
                                    }
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "Fallaste el ataque! (%d%% prob.)", prob);
                                }

                                accionesRestantes--;
                                timerTurno = 0.9f;
                                faseCombate = TURNO_ESPERA_JUGADOR;
                            }
                            // [2] Acercarse
                            else if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2))
                            {
                                if (distCombate > DIST_CORTA)
                                {
                                    distCombate = (DistanciaCombate)(distCombate - 1);
                                    accionesRestantes--;
                                    snprintf(logCombate, sizeof(logCombate), "Avanzas hacia el pecador.");
                                    timerTurno = 0.7f;
                                    faseCombate = TURNO_ESPERA_JUGADOR;
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "Ya estas en distancia corta!");
                                }
                            }
                            // [3] Alejarse
                            else if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3))
                            {
                                if (distCombate < DIST_LARGA)
                                {
                                    distCombate = (DistanciaCombate)(distCombate + 1);
                                    accionesRestantes--;
                                    snprintf(logCombate, sizeof(logCombate), "Retrocedes de tu oponente...");
                                    timerTurno = 0.7f;
                                    faseCombate = TURNO_ESPERA_JUGADOR;
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "Ya estas en distancia larga!");
                                }
                            }
                            // [4] Usar pocion
                            else if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4))
                            {
                                NodoItem* pocion = buscarPocion(&inventario);
                                if (pocion != NULL)
                                {
                                    hpJugador += pocion->valorEfecto;
                                    if (hpJugador > hpMaxJugador) hpJugador = hpMaxJugador;
                                    snprintf(logCombate, sizeof(logCombate), "Bebes %s y recuperas %.0f HP.", pocion->nombre, pocion->valorEfecto);
                                    eliminarItem(&inventario, pocion->id);
                                    accionesRestantes--;
                                    timerTurno = 0.9f;
                                    faseCombate = TURNO_ESPERA_JUGADOR;
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "No encuentras ninguna pocion en tu alforja, no tienes salvacion.");
                                }
                            }
                            // [Q] Cambiar arma equipada
                            else if (IsKeyPressed(KEY_Q))
                            {
                                NodoItem* nuevaArma = siguienteArma(&inventario, armaEquipada);
                                if (nuevaArma != NULL && nuevaArma != armaEquipada)
                                {
                                    armaEquipada = nuevaArma;
                                    accionesRestantes--;
                                    snprintf(logCombate, sizeof(logCombate), "Equipas: %s (Danio: %.0f)", armaEquipada->nombre, armaEquipada->valorEfecto);
                                    timerTurno = 0.7f;
                                    faseCombate = TURNO_ESPERA_JUGADOR;
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "No tienes otra arma disponible!");
                                }
                            }
                        } break;

                        case TURNO_ESPERA_JUGADOR:
                        {
                            timerTurno -= dt;
                            if (timerTurno <= 0.0f)
                            {
                                // le toma el pulso al oponente o al bos, miedo
                                if (!peleandoConBoss && enemigoEnCombate->vidaActual <= 0.0f)
                                {
                                    for (int i = 0; i < 3; i++)
                                    {
                                        insertarItem(&inventario, siguienteIdItem++, "Pocion Chica", ITEM_POCION, 30.0f);
                                    }
                                    snprintf(mensajeLoot, sizeof(mensajeLoot), "Pecador purgado. Obtuviste 3 Pociones Chicas!");
                                    timerLoot = 3.5f;

                                    enemigoEnCombate->pos = posOriginalEnemigo;
                                    enemigoEnCombate->rotY = rotOriginalEnemigo;
                                    marcarEnemigoMuerto(&enemigos, enemigoEnCombate);
                                    enemigoEnCombate = NULL;
                                    alphaFade = 1.0f;

                                    if (todosEnemigosMuertos(&enemigos))
                                    {
                                        inicializarBoss(&jefe, arenaCentro);
                                        jefe.pos = (Vector3){ 0.0f, 0.0f, 0.0f };
                                        jefe.animActual = 1;
                                        frameBoss = 0;

                                        prepararCinematicaBoss(&cinematica);
                                        tieneEscenaActiva = desencolarCinematica(&cinematica, &escenaActual);

                                        distCombate = DIST_MEDIA;
                                        popEstado(&estados);
                                        pushEstado(&estados, ESTADO_CINEMATICA);
                                    }
                                    else
                                    {
                                        popEstado(&estados);
                                    }
                                }
                                else if (peleandoConBoss && jefe.vidaActual <= 0.0f)
                                {
                                    jefe.muerto = true;
                                    peleandoConBoss = false;
                                    alphaFade = 1.0f;
                                    popEstado(&estados);
                                    pushEstado(&estados, ESTADO_VICTORIA);
                                }
                                // si aun quedan acciones sigue el turno del jugador
                                else if (accionesRestantes > 0)
                                {
                                    faseCombate = TURNO_JUGADOR;
                                }
                                // y si no le pasa la pelota (3 acciones si es el boss, 2 si es enemigo normal)
                                else
                                {
                                    accionesRestantes = peleandoConBoss ? maxAccionesBoss : maxAccionesTurno;
                                    faseCombate = TURNO_ENEMIGO;
                                }
                            }
                        } break;

                        case TURNO_ENEMIGO:
                        {
                            TipoItem armaOponente = peleandoConBoss ? jefe.tipoArma : enemigoEnCombate->tipoArma;
                            float danioOponente = peleandoConBoss ? jefe.danio : enemigoEnCombate->danio;
                            int probEnemigo = calcularProbGolpe(armaOponente, distCombate);

                            // el boss prioriza volver a media distancia
                            if (peleandoConBoss && distCombate != DIST_MEDIA)
                            {
                                distCombate = DIST_MEDIA;
                                snprintf(logCombate, sizeof(logCombate), "El Boss se reposiciona a media distancia.");
                            }
                            else if (!peleandoConBoss && probEnemigo < 50)  // si no IA VOID generico para los enemigos
                            {
                                if (armaOponente == ITEM_ARMA_CORTA && distCombate > DIST_CORTA)
                                {
                                    distCombate = (DistanciaCombate)(distCombate - 1);
                                    snprintf(logCombate, sizeof(logCombate), "El pecador se abalanza hacia ti.");
                                }
                                else if (armaOponente == ITEM_ARMA_LARGA && distCombate < DIST_LARGA)
                                {
                                    distCombate = (DistanciaCombate)(distCombate + 1);
                                    snprintf(logCombate, sizeof(logCombate), "El pecador huye de ti.");
                                }
                                else if (armaOponente == ITEM_ARMA_MEDIA && distCombate != DIST_MEDIA)
                                {
                                    distCombate = DIST_MEDIA;
                                    snprintf(logCombate, sizeof(logCombate), "El pecador se mueve a una posicion mas favorable.");
                                }
                            }
                            else
                            {
                                int tirada = GetRandomValue(1, 100);
                                if (tirada <= probEnemigo)
                                {
                                    hpJugador -= danioOponente;
                                    if (hpJugador < 0.0f) hpJugador = 0.0f;
                                    snprintf(logCombate, sizeof(logCombate), "%s te golpea! (-%.0f HP)",
                                             peleandoConBoss ? "El Boss" : "El pecador", danioOponente);
                                }
                                else
                                {
                                    snprintf(logCombate, sizeof(logCombate), "%s fallo su ataque!",
                                             peleandoConBoss ? "El Boss" : "El pecador");
                                }
                            }

                            accionesRestantes--;
                            timerTurno = 1.1f;
                            faseCombate = TURNO_ESPERA_ENEMIGO;
                        } break;

                        case TURNO_ESPERA_ENEMIGO:
                        {
                            timerTurno -= dt;
                            if (timerTurno <= 0.0f)
                            {
                                // le revisa el pulso al jugador
                                if (hpJugador <= 0.0f)
                                {
                                    pushEstado(&estados, ESTADO_DERROTA);
                                }
                                else if (accionesRestantes > 0)
                                {
                                    faseCombate = TURNO_ENEMIGO;
                                }
                                else
                                {
                                    accionesRestantes = maxAccionesTurno;
                                    faseCombate = TURNO_JUGADOR;
                                }
                            }
                        } break;
                    }
                }
            } break;
            
            case ESTADO_CINEMATICA:
            {
                float mitad = separaciones[DIST_MEDIA] * 0.5f;

                jefe.pos = (Vector3){ 0.0f, 0.0f, 0.0f };
                jefe.rotY = 0.0f;

                camara.position = (Vector3){ arenaCentro.x, arenaCentro.y + alturaOjos, arenaCentro.z + mitad };
                camara.target   = (Vector3){ arenaCentro.x, arenaCentro.y + alturaPechoEnemigo, arenaCentro.z - mitad };
                if (tieneEscenaActiva)
                    escenaActual.duracion -= dt;
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || (tieneEscenaActiva && escenaActual.duracion <= 0.0f))
                {
                    tieneEscenaActiva = desencolarCinematica(&cinematica, &escenaActual);
                    if (!tieneEscenaActiva)
                    {
                        peleandoConBoss = true;
                        if (animBoss > 1)
                            jefe.animActual = 0;    // espero este sea el de ataque
                        frameBoss = 0;

                        distCombate = DIST_MEDIA;
                        faseCombate = TURNO_JUGADOR;
                        accionesRestantes = maxAccionesTurno;
                        snprintf(logCombate, sizeof(logCombate), "El ultimo pecador yace frente a ti... Tienes %d acciones.", accionesRestantes);

                        alphaFade = 1.0f;
                        popEstado(&estados);
                        pushEstado(&estados, ESTADO_COMBATE);
                    }
                }
            } break;

            case ESTADO_DERROTA:
            {
                if (IsKeyPressed(KEY_ENTER))
                {
                    peleandoConBoss = false;
                    enemigoEnCombate = NULL;
                    inicializarBoss(&jefe, arenaCentro);
                    siguienteIdItem = 3;
                    timerLoot = 0.0f;
                    animJugador = 2;
                    reiniciarPartida(&inventario, &armaEquipada, &enemigos, &posJugador, &rotJugador, &hpJugador, hpMaxJugador);
                    vaciarPila(&estados);
                    pushEstado(&estados, ESTADO_MENU);
                }
            } break;

            case ESTADO_VICTORIA:
            {
                if (IsKeyPressed(KEY_ENTER))
                {
                    peleandoConBoss = false;
                    enemigoEnCombate = NULL;
                    inicializarBoss(&jefe, arenaCentro);
                    siguienteIdItem = 3;
                    timerLoot = 0.0f;
                    animJugador = 2;
                    reiniciarPartida(&inventario, &armaEquipada, &enemigos, &posJugador, &rotJugador, &hpJugador, hpMaxJugador);
                    vaciarPila(&estados);
                    pushEstado(&estados, ESTADO_MENU);
                }
            } break;

            default:
                break;
        }

        // aqui se dibuja todoooooooooo
        
        BeginDrawing();
        ClearBackground((Color){ 0, 0, 0, 255 });

        if(estadoActual == ESTADO_MENU)
        {
            DrawText("LA NOCHE DE LA PENITENCIA", 350, 250, 40, RAYWHITE);
            DrawText("Presiona ENTER para comenzar", 450, 340, 24, LIGHTGRAY);
            DrawText("Controles: WASD / Flechas para moverte | P para pausar", 360, 620, 20, GRAY);
        }
        else if(estadoActual == ESTADO_JUEGO || estadoActual == ESTADO_PAUSA || estadoActual == ESTADO_COMBATE || estadoActual == ESTADO_CINEMATICA)
        {
            BeginMode3D(camara);
                DrawModel(mapa, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);

                // jugador
                if (estadoActual != ESTADO_COMBATE && estadoActual != ESTADO_CINEMATICA)
                {
                    if(animsCaballero != NULL && animCab > 0)
                        UpdateModelAnimation(caballero, animsCaballero[animJugador], frameJugador);
                    DrawModelEx(caballero, posJugador, (Vector3){ 0.0f, 1.0f, 0.0f }, rotJugador, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
                }

                // boss
                if (estadoActual == ESTADO_CINEMATICA || (estadoActual == ESTADO_COMBATE && peleandoConBoss))
                {
                    if (animsBoss != NULL && animBoss > 0)
                    {
                        jefe.frameActual = frameBoss % animsBoss[jefe.animActual].keyframeCount;
                        UpdateModelAnimation(boss, animsBoss[jefe.animActual], jefe.frameActual);
                    }
                    DrawModelEx(boss, jefe.pos, (Vector3){ 0.0f, 1.0f, 0.0f }, jefe.rotY, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
                }

                // los malos
                for (Enemigo* e = enemigos.cabeza; e != NULL; e = e->sig)
                {
                    if (estadoActual == ESTADO_CINEMATICA)
                        continue;
                    if (estadoActual == ESTADO_COMBATE && (peleandoConBoss || e != enemigoEnCombate))
                        continue;

                    if (animsCaballero != NULL && animCab > 0)
                    {
                        if (e->muerto)
                        {
                            e->animActual = 1;  // muelto
                            e->frameActual = 0;
                        }
                        else if (estadoActual == ESTADO_COMBATE && e == enemigoEnCombate)
                        {
                            e->animActual = 0;  // ven que te voy a dar uno
                            e->frameActual = frameJugador % animsCaballero[e->animActual].keyframeCount;
                        }
                        else
                        {
                            e->animActual = 2;  // idle
                            e->frameActual = (frameJugador + e->enemigoID * 7) % animsCaballero[e->animActual].keyframeCount;
                        }
                        UpdateModelAnimation(caballero, animsCaballero[e->animActual], e->frameActual);
                    }
                    DrawModelEx(caballero, e->pos, (Vector3){ 0.0f, 1.0f, 0.0f }, e->rotY, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
                }
            EndMode3D();

            if (estadoActual == ESTADO_PAUSA)
            {
                DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.6f));
                DrawText("PAUSA - Presiona P para volver", 430, 340, 26, RAYWHITE);
            }
            else if (estadoActual == ESTADO_JUEGO && timerLoot > 0.0f)
            {
                DrawRectangle(340, 30, 600, 50, Fade(BLACK, 0.75f));
                DrawText(mensajeLoot, 375, 45, 22, GOLD);
            }
            else if (estadoActual == ESTADO_CINEMATICA)
            {
                DrawRectangle(0, 520, 1280, 200, Fade(BLACK, 0.85f));
                if (tieneEscenaActiva)
                {
                    DrawText(escenaActual.subtitulo, 60, 560, 26, RAYWHITE);
                }
                DrawText("[ESPACIO] Siguiente dialogo   |   [ENTER] Saltar cinematica", 620, 665, 20, GOLD);
            }
            else if (estadoActual == ESTADO_COMBATE && (enemigoEnCombate != NULL || peleandoConBoss))
            {
                const char* textoDist = (distCombate == DIST_CORTA) ? "CORTA" :
                                        (distCombate == DIST_MEDIA) ? "MEDIA" : "LARGA";
                TipoItem tipoArma = armaEquipada ? armaEquipada->tipo : ITEM_ARMA_CORTA;
                int probActual = calcularProbGolpe(tipoArma, distCombate);

                DrawRectangle(0, 0, 1280, 75, Fade(BLACK, 0.75f));
                if (peleandoConBoss)
                {
                    DrawText(TextFormat("BOSS   |   HP: %.0f / %.0f   |   DISTANCIA: %s",
                            jefe.vidaActual, jefe.vidaMaxima, textoDist), 40, 24, 24, PURPLE);
                }
                else
                {
                    DrawText(TextFormat("ENEMIGO #%d   |   HP: %.0f / %.0f   |   DISTANCIA: %s",
                            enemigoEnCombate->enemigoID, enemigoEnCombate->vidaActual, enemigoEnCombate->vidaMaxima, textoDist),
                            40, 24, 24, RED);
                }

                DrawRectangle(0, 500, 1280, 220, Fade(BLACK, 0.85f));
                DrawText(logCombate, 40, 518, 24, GOLD);

                if (faseCombate == TURNO_JUGADOR || faseCombate == TURNO_ESPERA_JUGADOR)
                {
                    DrawText(TextFormat("TU HP: %.0f / %.0f   |   ARMA: %s (%d%%)   |   ACCIONES: %d / %d",
                            hpJugador, hpMaxJugador,
                            armaEquipada ? armaEquipada->nombre : "Ninguna",
                            probActual, accionesRestantes, maxAccionesTurno),
                            40, 560, 22, RAYWHITE);
                }
                else
                {
                    int maxOponente = peleandoConBoss ? maxAccionesBoss : maxAccionesTurno;
                    DrawText(TextFormat("TU HP: %.0f / %.0f   |   TURNO DE %s (ACCIONES: %d / %d)",
                            hpJugador, hpMaxJugador,
                            peleandoConBoss ? "EL BOSS" : "EL PECADOR",
                            accionesRestantes, maxOponente),
                            40, 560, 22, ORANGE);
                }

                if (faseCombate == TURNO_JUGADOR)
                {
                    DrawText("[1] Atacar   |   [2] Acercarse   |   [3] Alejarse   |   [4] Pocion   |   [Q] Cambiar Arma", 40, 615, 21, GREEN);
                }
                else
                {
                    DrawText("Ejecutando turno...", 40, 615, 21, GRAY);
                }
            }
        }
        else if (estadoActual == ESTADO_DERROTA)
        {
            DrawText("HAS CAIDO EN PENITENCIA", 360, 260, 42, RED);
            DrawText("Tu alma no soporto el castigo...", 430, 325, 24, RAYWHITE);
            DrawText("Presiona ENTER para volver al menu", 430, 390, 22, LIGHTGRAY);
        }
        else if (estadoActual == ESTADO_VICTORIA)
        {
            DrawText("PERDON CONSEGUIDO", 380, 260, 42, GOLD);
            DrawText("Has salido victorioso de la noche de la penitencia...", 330, 325, 24, RAYWHITE);
            DrawText("Presiona ENTER para volver al menu", 430, 390, 22, LIGHTGRAY);
        }
        if (alphaFade > 0.0f)
        {
            DrawRectangle(0, 0, 1280, 720, Fade(BLACK, alphaFade));
        }
        EndDrawing();
    }

    // libero memoria, modelos y cierro todo porque soy bueno
    vaciarPila(&estados);
    vaciarListaItem(&inventario);
    vaciarCola(&cinematica);
    vaciarListaEnemigo(&enemigos);
    UnloadModelAnimations(animsCaballero, animCab);
    UnloadModelAnimations(animsBoss, animBoss);
    UnloadModel(caballero);
    UnloadModel(mapa);
    UnloadModel(boss);
    UnloadShader(shaderLuz);
    CloseWindow();
    return 0;
}