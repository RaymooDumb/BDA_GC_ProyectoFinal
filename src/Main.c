#include "raylib.h"
#include "raymath.h"
#include "estructuras.h"
#include <stdio.h>
#include <math.h>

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
    insertarItem(&inventario, 1, "Espada Corta", ITEM_ARMA_CORTA, 15.0f);
    insertarItem(&inventario, 2, "Pocion Chica", ITEM_POCION, 30.0f);

    ColaCinematica cinematica;
    iniCola(&cinematica);

    ListaEnemigo enemigos;
    iniListaEnemigo(&enemigos);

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

    // bucle principal
    while(!WindowShouldClose())
    {
        float dt = GetFrameTime();
        EstadoJuego estadoActual = verTope(&estados);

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

                // pensaba que esto hacia algo distinto, solo sirve para dejar correr bien la animacion por ahora
                if(animsCaballero != NULL && animCab > 0)
                {
                    timerAnim += dt;
                    if(timerAnim >= 0)
                    {
                        timerAnim = 0.0f;
                        frameJugador = (frameJugador + 1) % animsCaballero[animJugador].keyframeCount;
                    }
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
            } break;

            case ESTADO_PAUSA:
            {
                if(IsKeyPressed(KEY_P))
                    popEstado(&estados);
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
        else if(estadoActual == ESTADO_JUEGO || estadoActual == ESTADO_PAUSA)
        {
            BeginMode3D(camara);
                DrawModel(mapa, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);    // dibujo mapita
                if(animsCaballero != NULL && animCab > 0)                     // dibujo jugadorsito, comprobando si las animaciones fueron bien cargadas
                    UpdateModelAnimation(caballero, animsCaballero[animJugador], frameJugador);
                DrawModelEx(caballero, posJugador, (Vector3){ 0.0f, 1.0f, 0.0f }, rotJugador, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
            EndMode3D();

            if(estadoActual == ESTADO_PAUSA)
            {
                DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.6f));
                DrawText("PAUSA - Presiona P para volver", 430, 340, 26, RAYWHITE);
            }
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