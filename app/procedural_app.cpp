// app/procedural_app.cpp
#include "ufbx.h"
#include "window.h"
#include "input.h"
#include "renderer.h"
#include "camera.h"
#include "shader.h"
#include "mesh.h"
#include "material.h"
#include "objloader.h"
#include "perlin.h"
#include "debug_window.h"
#include <glad/gl.h>
#include <memory>
#include <string>
#include <vector>
#include <cstdio>
#include <utility>
#include <random>
#include <algorithm>

#define WIDTH 1920
#define HEIGHT 1080

#define WORLD_WIDTH 7500
#define WORLD_DEPTH 7500
#define PERLIN_SIZE 50
#define OCTAVES 18
#define SIZE 2000
#define MAX_ALTURA 255
#define STEP 1
#define CHUNK_SIZE 32

// Terreno: TERRAIN_N cuadritos por lado -> (TERRAIN_N + 1)^2 vertices.
// El vertice (i, j) lee el pixel (i * PIXEL_STEP, j * PIXEL_STEP) del perlin.
// Para cubrir toda la imagen: TERRAIN_N * PIXEL_STEP == WORLD_WIDTH.
#define TERRAIN_N  500
#define PIXEL_STEP 1
#define TERRAIN_Y_OFFSET 200.0f   // cuanto se baja el terreno; el shader lo suma de vuelta

class ProceduralApp
{
public:
    ProceduralApp(int width, int height, const char* title);
    void Run();
    bool IsReady() const { return resourcesReady; }

private:
    bool LoadResources();
    void LoadTestResources();
    void CreateMap();
    void ProcessInput(float dt);
    void Update(float dt);
    void Render();
    void CreateTerrain();
    void CreateSkybox();
    void CreateClouds();
    glm::vec2 WorldCoordinates(int i, int j);
    void fillPool(std::vector<const LoadedModel*>& pool, std::uniform_int_distribution<size_t> model, std::mt19937 rng, int index);

    Window   window;
    Input    input;
    Renderer renderer;
    Camera   camera;
    DebugWindow debug_window;

    std::unique_ptr<Shader> meshShader;
    struct Tree
    {
        LoadedModel model;
        glm::mat4 transform;
    };

    // Una especie de arbol con sus 3 niveles de detalle (el MISMO arbol, menos poligonos)
    // y todas las posiciones donde se planta.
    struct ModelBatch
    {
        const LoadedModel* model;   // LOD0: detalle completo (cerca)
        const LoadedModel* lod1;    // LOD1: detalle medio
        const LoadedModel* lod2;    // LOD2: detalle bajo (lejos)
        std::vector<glm::mat4> transforms;
    };

    std::vector<ModelBatch> trees_batch;
    std::unordered_map<const LoadedModel*, int> tree_model_index;

    const int Total_Fall_Trees = 8;
    const int Total_Dead_Trees = 13;
    const int Total_Summer_Trees = 11;
    const int Total_Winter_Trees = 8;
    int total_trees = Total_Summer_Trees + Total_Dead_Trees + Total_Fall_Trees + Total_Winter_Trees; 

    std::vector<Tree> summer_trees;
    std::vector<Tree> fall_trees;
    std::vector<Tree> winter_trees;
    std::vector<Tree> dead_trees;
    std::vector<Tree> summer_trees_lod1;
    std::vector<Tree> fall_trees_lod1;
    std::vector<Tree> winter_trees_lod1;
    std::vector<Tree> dead_trees_lod1;
    std::vector<Tree> summer_trees_lod2;
    std::vector<Tree> fall_trees_lod2;
    std::vector<Tree> winter_trees_lod2;
    std::vector<Tree> dead_trees_lod2;

    std::vector<glm::mat4> close_trees;
    std::vector<glm::mat4> far_trees;
     std::vector<glm::mat4> trees_lod1;
      std::vector<glm::mat4> trees_lod2;

    std::vector<Vertex> terrain_vertex;

    struct Chunk{
        int cx, cz;
        std::unique_ptr<Mesh> mesh; 
    };

    struct Coord{
        int x, z;
        bool operator==(const Coord& other) const
        {
            return x == other.x && z == other.z;
        }
    };

    struct CoordHash
    {
        std::size_t operator()(const Coord& c) const
        {
            std::uint64_t key = (std::uint64_t)(std::uint32_t)c.x << 32
                    | (std::uint64_t)(std::uint32_t)c.z;
            return std::hash<std::uint64_t>{}(key);
        }
    };
    std::unordered_map<Coord, Chunk, CoordHash> world; 

    PerlinNoise* perlin;

    struct MapTree
    {
        const LoadedModel* model;
        glm::mat4 transform;
    };
    std::vector<MapTree> map_trees;

    void DrawModel(const LoadedModel& model, const glm::mat4& transform);
    void DrawBatch(Camera camera);
    void DrawList(const LoadedModel& model, std::vector<glm::mat4>& transforms);
    void DrawTerrain();
    void DrawSkybox();
    void DrawClouds();
    void CreateChunk(int cx, int cy);

    float lastFrameTime  = 0.0f;
    bool  resourcesReady = false;

    std::unique_ptr<Mesh> terrain;
    Material terrainMaterial;
    std::unique_ptr<Shader> terrainShader;

    std::unique_ptr<LoadedModel> exterio_model;

    std::unique_ptr<Shader> skyShader;
    std::unique_ptr<Mesh>   skyCube;
    glm::vec3 sunDir = glm::normalize(glm::vec3(0.4f, 0.35f, -0.8f));

    struct Cloud
    {
        glm::vec3 position;
        glm::vec3 scale;
        float     yaw;   // radianes, para que no se vean todas iguales
    };
    std::unique_ptr<Shader> cloudShader;
    std::unique_ptr<Mesh>   cloudCube;
    std::vector<Cloud>      clouds;
    glm::vec3 wind = glm::vec3(2.0f, 0.0f, 0.5f);   // unidades/segundo
};

// Cubo de 36 vertices con caras en sentido antihorario vistas DESDE ADENTRO.
// Con glCullFace(GL_BACK) solo se rasterizan las caras de "atras" de la caja,
// asi cada pixel se procesa una sola vez, este la camara dentro o fuera.
static std::vector<Vertex> MakeInsideCube(float half)
{
    const glm::vec3 c[8] = {
        {-1,-1,-1}, { 1,-1,-1}, { 1, 1,-1}, {-1, 1,-1},
        {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1},
    };
    const int faces[6][4] = {
        {0,1,2,3}, // -Z
        {5,4,7,6}, // +Z
        {4,0,3,7}, // -X
        {1,5,6,2}, // +X
        {3,2,6,7}, // +Y
        {4,5,1,0}, // -Y
    };

    std::vector<Vertex> verts;
    for (const auto& f : faces)
    {
        const int tri[6] = { f[0], f[1], f[2], f[0], f[2], f[3] };
        for (int i : tri)
            verts.push_back({ c[i] * half, glm::vec3(0.0f), glm::vec2(0.0f) });
    }
    return verts;
}

ProceduralApp::ProceduralApp(int width, int height, const char* title)
    : window(width, height, title),
      input(window),
      renderer(window),
      camera(glm::vec3(0.0f, 0.0f, 0.0f)),
      debug_window(window)
{
    renderer.Init();
    renderer.SetClearColor(0.05f, 0.06f, 0.09f);

    input.SetCursorLocked(true);

    resourcesReady = LoadResources();
}

glm::mat4 transform_test(1.0f);
bool ProceduralApp::LoadResources()
{
    meshShader   = std::make_unique<Shader>(RESOURCE_DIR "/shaders/mtl.vert",
                                            RESOURCE_DIR "/shaders/mtl.frag");

    if (!meshShader->IsValid())
    {
        std::fprintf(stderr, "SmallEngine: shaders invalidos\n");
        return false;
    }

    terrainShader   = std::make_unique<Shader>(RESOURCE_DIR "/shaders/mtl_terrain.vert",
                                        RESOURCE_DIR "/shaders/mtl_terrain.frag");

    if (!terrainShader->IsValid())
    {
        std::fprintf(stderr, "SmallEngine: shaders invalidos\n");
        return false;
    }

    skyShader = std::make_unique<Shader>(RESOURCE_DIR "/shaders/skybox.vert",
                                         RESOURCE_DIR "/shaders/skybox.frag");
    if (!skyShader->IsValid())
    {
        std::fprintf(stderr, "SmallEngine: skybox shader invalido\n");
        return false;
    }
    CreateSkybox();

    cloudShader = std::make_unique<Shader>(RESOURCE_DIR "/shaders/smoke.vert",
                                           RESOURCE_DIR "/shaders/clouds.frag");
    if (!cloudShader->IsValid())
    {
        std::fprintf(stderr, "SmallEngine: cloud shader invalido\n");
        return false;
    }
    CreateClouds();

    // Ruta de un arbol: tree_%03d -> 1 -> "tree_001", 23 -> "tree_023" (rellena con ceros, sin ifs).
    // suffix es "" para el modelo completo, "_LOD1" o "_LOD2" para los de menos detalle.
    auto TreePath = [](const char* folder, int i, const char* suffix)
    {
        char name[64];
        std::snprintf(name, sizeof(name), "tree_%03d%s.obj", i, suffix);
        return std::string(RESOURCE_DIR "/obj/OBJ3/arboles_3/") + folder + "/" + name;
    };

    // Carga los 3 niveles de detalle de un arbol. Si falta CUALQUIERA de los 3, no se guarda ninguno:
    // asi lod0[k], lod1[k] y lod2[k] siempre son el mismo arbol (los tres vectores van alineados).
    auto LoadTreeLODs = [&](const char* folder, int i,
                            std::vector<Tree>& lod0, std::vector<Tree>& lod1, std::vector<Tree>& lod2)
    {
        LoadedModel model      = OBJLoader::Load(TreePath(folder, i, ""));
        LoadedModel model_lod1 = OBJLoader::Load(TreePath(folder, i, "_LOD1"));
        LoadedModel model_lod2 = OBJLoader::Load(TreePath(folder, i, "_LOD2"));

        if (!model.valid || !model_lod1.valid || !model_lod2.valid)
        {
            std::fprintf(stderr, "Arbol %s/tree_%03d: falta algun LOD, se omite\n", folder, i);
            return;
        }

        const glm::mat4 transform(1.0f);
        lod0.push_back({std::move(model),      transform});
        lod1.push_back({std::move(model_lod1), transform});
        lod2.push_back({std::move(model_lod2), transform});
    };

    // fall: tree_001 .. tree_008
    for (int i = 1; i <= Total_Fall_Trees; ++i)
        LoadTreeLODs("fall", i, fall_trees, fall_trees_lod1, fall_trees_lod2);

    // dead_trees: empiezan en tree_009
    for (int i = 9; i < 9 + Total_Dead_Trees; ++i)
        LoadTreeLODs("dead_trees", i, dead_trees, dead_trees_lod1, dead_trees_lod2);

    // summer: empiezan en tree_023
    for (int i = 23; i < 23 + Total_Summer_Trees; ++i)
        LoadTreeLODs("summer", i, summer_trees, summer_trees_lod1, summer_trees_lod2);

    // winter: empiezan en tree_035
    for (int i = 35; i < 35 + Total_Winter_Trees; ++i)
        LoadTreeLODs("winter", i, winter_trees, winter_trees_lod1, winter_trees_lod2);

    // Ya con todos los vectores llenos (y sin volver a agregarles nada),
    // es seguro guardar punteros a sus modelos.
    perlin = new PerlinNoise(SIZE/TERRAIN_N * 50, OCTAVES);
    //perlin->GuardarPGM("/Users/alangutierrezramirez/Desktop/My Games/SmallEngine/perlin3.pgm", WIDTH, HEIGHT);

    CreateTerrain();
    CreateMap();
    LoadTestResources();
    transform_test = glm::translate(transform_test, glm::vec3(10.0f, -9.0f, -10.0f));

    return true;
}

void ProceduralApp::LoadTestResources()
{
    std::string path =  "/obj/Exterior/exteriors.obj";
    exterio_model = std::make_unique<LoadedModel>(OBJLoader::Load(RESOURCE_DIR + path));
    if(!exterio_model->valid)
        printf("Not valid model");
}

void ProceduralApp::fillPool(std::vector<const LoadedModel*>& pool, std::uniform_int_distribution<size_t> model, std::mt19937 rng, int index)
{
    const glm::vec3 pos = terrain_vertex.at(index).position;
    const glm::mat4 transform = glm::translate(glm::mat4(1.0f), pos);
    
    const LoadedModel* chosen = pool[model(rng)]; 
    int tree_index = tree_model_index[chosen];

    trees_batch.at(tree_index).transforms.push_back(transform);
}

void ProceduralApp::CreateMap()
{

    int index = 0;
    std::mt19937 rng(1234);

    // Registra una especie: por cada arbol k mete su LOD0 en el pool (para elegirlo al azar)
    // y crea su batch con los 3 LODs. lod0[k], lod1[k] y lod2[k] son el mismo arbol
    // (LoadTreeLODs garantiza que los tres vectores van alineados), asi que NO se eligen
    // LODs al azar por separado: el LOD depende de la distancia, no del azar.
    auto RegisterSpecies = [&](const std::vector<Tree>& lod0,
                               const std::vector<Tree>& lod1,
                               const std::vector<Tree>& lod2,
                               std::vector<const LoadedModel*>& pool)
    {
        for (size_t k = 0; k < lod0.size(); ++k)
        {
            const LoadedModel* model = &lod0[k].model;
            pool.push_back(model);
            tree_model_index[model] = index;
            index++;
            trees_batch.push_back({model, &lod1[k].model, &lod2[k].model, {}});
        }
    };

    std::vector<const LoadedModel*> summer_pool;
    std::vector<const LoadedModel*> fall_pool;
    std::vector<const LoadedModel*> winter_pool;
    std::vector<const LoadedModel*> dead_pool;
    RegisterSpecies(summer_trees, summer_trees_lod1, summer_trees_lod2, summer_pool);
    RegisterSpecies(fall_trees,   fall_trees_lod1,   fall_trees_lod2,   fall_pool);
    RegisterSpecies(winter_trees, winter_trees_lod1, winter_trees_lod2, winter_pool);
    RegisterSpecies(dead_trees,   dead_trees_lod1,   dead_trees_lod2,   dead_pool);

    std::uniform_int_distribution<size_t> pickSummerModel(0, summer_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickFallModel(0, fall_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickWinterModel(0, winter_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickDeadModel(0, dead_pool.size() - 1);

    for (int y = 0; y < TERRAIN_N; y += STEP)
    {
        for (int x = 0; x < TERRAIN_N; x += STEP)
        {
            glm::vec2 coords = WorldCoordinates(y, x);
            float perlin_height = perlin->Height(coords.y, coords.x);

            perlin_height = ((perlin_height + 1 ) * 0.5f) *  MAX_ALTURA;
            // Indice de VERTICE: para saber DONDE va. Deshace lo que hace CreateTerrain:
            // vertice (i, j) -> pixel (i * PIXEL_STEP, j * PIXEL_STEP), asi que pixel (x, y) -> vertice (x / PIXEL_STEP, y / PIXEL_STEP).
            const int i = std::min(x / PIXEL_STEP, TERRAIN_N);
            const int j = std::min(y / PIXEL_STEP, TERRAIN_N);
            if(i >= TERRAIN_N)
                continue;
            if(j >= TERRAIN_N)
                continue;
            const int vertexIndex = i * (TERRAIN_N + 1) + j;

            if (perlin_height < 125)
            {
                if(summer_pool.empty())continue;

                fillPool(summer_pool, pickSummerModel, rng, vertexIndex);
            }
            if (perlin_height > 128 && perlin_height < 172)
            {
                if(fall_pool.empty())continue;
                fillPool(fall_pool, pickFallModel, rng, vertexIndex);
            }
           if (perlin_height > 175 && perlin_height < 215)
            {
                if(winter_pool.empty())continue;;
                fillPool(winter_pool, pickWinterModel, rng, vertexIndex);
            }
            if (perlin_height > 220)
            {
                if(dead_pool.empty())continue;;
                fillPool(dead_pool, pickDeadModel, rng, vertexIndex);
            }
        }
    }

}

glm::vec2 ProceduralApp::WorldCoordinates(int i, int j)
{
    float x = ((float)i / TERRAIN_N - 0.5f) * SIZE;
    float z = ((float)j / TERRAIN_N - 0.5f) * SIZE;
    return glm::vec2(x, z);
}

void ProceduralApp::CreateTerrain()
{
    // --- Parametros del terreno ---
    const float size      = SIZE; // lado del terreno en unidades del mundo
    const int   N         = TERRAIN_N;   // cuadritos por lado (definido arriba, lo comparte CreateMap)
    const float alturaMax = MAX_ALTURA;  // altura de un pixel blanco (255)
    const int   pixelStep = PIXEL_STEP;  // pixeles de perlin que avanzamos por vertice

    const float s = size / N;       // distancia entre vertices (float, no division entera)

    // Posicion del vertice (i, j) dentro del vector.
    auto idx = [N](int i, int j) { return i * (N + 1) + j; };

    terrain_vertex.reserve((N + 1) * (N + 1));

    // --- Pasada 1: posiciones, alturas y texcoords ---
    for (int i = 0; i <= N; i++)
    {
        for (int j = 0; j <= N; j++)
        {
            float x = ((float)i / N - 0.5f) * size;
            float z = ((float)j / N - 0.5f) * size;

            // El vertice (i, j) lee el pixel (px, pz) de la imagen. Primero el indice, luego la lectura.
            int px = std::min(i * pixelStep, WORLD_WIDTH - 1);
            int pz = std::min(j * pixelStep, WORLD_DEPTH - 1);

            glm::vec2 coords = WorldCoordinates(i, j);
            float valor = perlin->Height(x,z);
            float y = ((valor + 1 ) * 0.5f) *  MAX_ALTURA;

            terrain_vertex.push_back({{x, y - TERRAIN_Y_OFFSET, z}, {0, 1, 0}, {(float)i / N, (float)j / N}});
        }
    }

    // --- Pasada 2: normales con los 4 vecinos en cruz ---
    for (int i = 0; i <= N; i++)
    {
        for (int j = 0; j <= N; j++)
        {
            // En los bordes usamos el propio vertice como vecino.
            int iL = std::max(i - 1, 0);
            int iR = std::min(i + 1, N);
            int jD = std::max(j - 1, 0);
            int jU = std::min(j + 1, N);

            float hL = terrain_vertex[idx(iL, j)].position.y;
            float hR = terrain_vertex[idx(iR, j)].position.y;
            float hD = terrain_vertex[idx(i, jD)].position.y;
            float hU = terrain_vertex[idx(i, jU)].position.y;

            terrain_vertex[idx(i, j)].normal = glm::normalize(glm::vec3(hL - hR, 2.0f * s, hD - hU));
        }
    }

    // --- Indices: 2 triangulos por cuadrito ---
    std::vector<unsigned int> indices;
    indices.reserve(N * N * 6);
    for (int i = 0; i < N; i++)          // ojo: < N, no <= N
    {
        for (int j = 0; j < N; j++)
        {
            unsigned int a = idx(i, j);      // arriba-izquierda
            unsigned int b = a + 1;          // arriba-derecha    (j + 1)
            unsigned int c = a + (N + 1);    // abajo-izquierda   (i + 1, una fila mas)
            unsigned int d = c + 1;          // abajo-derecha

            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(c);

            indices.push_back(b);
            indices.push_back(d);
            indices.push_back(c);
        }
    }

    terrain = std::make_unique<Mesh>(terrain_vertex, indices);
    terrainMaterial.diffuse = glm::vec3(0.25f, 0.4f, 0.15f);
}

void ProceduralApp::CreateChunk(int cx, int cy)
{
    //for(int i = 0; i; )
}

void ProceduralApp::CreateSkybox()
{
    // Solo importa la posicion: en el shader se usa como direccion de la vista.
    skyCube = std::make_unique<Mesh>(MakeInsideCube(1.0f));
}

void ProceduralApp::CreateClouds()
{
    // Cubo unitario [-0.5, 0.5]: el mismo espacio local que espera clouds.frag.
    cloudCube = std::make_unique<Mesh>(MakeInsideCube(0.5f));

    std::mt19937 rng(777);
    std::uniform_real_distribution<float> px(-50.0f, 450.0f);
    std::uniform_real_distribution<float> py(40.0f, 60.0f);
    std::uniform_real_distribution<float> sxz(45.0f, 80.0f);
    std::uniform_real_distribution<float> sy(18.0f, 28.0f);
    std::uniform_real_distribution<float> yaw(0.0f, 6.2831853f);

    const int CLOUD_COUNT = 14;
    for (int i = 0; i < CLOUD_COUNT; ++i)
    {
        const float w = sxz(rng);
        clouds.push_back({ { px(rng), py(rng), px(rng) },
                           { w, sy(rng), w * 0.7f },
                           yaw(rng) });
    }
}

void ProceduralApp::DrawSkybox()
{
    // Se dibuja AL FINAL: el shader pone z = w (profundidad 1.0), asi que solo
    // pasa el depth test donde no se dibujo nada (con LEQUAL).
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    skyShader->Bind();
    // Quitar la traslacion de la vista: el cielo "sigue" a la camara.
    skyShader->SetMat4("view", glm::mat4(glm::mat3(renderer.GetView())));
    skyShader->SetMat4("projection", renderer.GetProjection());
    skyShader->SetVec3("uSunDir",   sunDir);
    skyShader->SetVec3("uZenith",   glm::vec3(0.18f, 0.36f, 0.70f));
    skyShader->SetVec3("uHorizon",  glm::vec3(0.72f, 0.82f, 0.92f));
    skyShader->SetVec3("uGround",   glm::vec3(0.20f, 0.22f, 0.20f));
    skyShader->SetVec3("uSunColor", glm::vec3(1.0f, 0.92f, 0.75f));

    skyCube->Draw();

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void ProceduralApp::DrawClouds()
{
    if (clouds.empty()) return;

    const glm::vec3 camPos = camera.GetPosition();

    // Transparentes: de atras hacia adelante para que el blending salga bien.
    std::vector<const Cloud*> order;
    for (const Cloud& c : clouds) order.push_back(&c);
    std::sort(order.begin(), order.end(), [&](const Cloud* a, const Cloud* b) {
        const glm::vec3 da = a->position - camPos;
        const glm::vec3 db = b->position - camPos;
        return glm::dot(da, da) > glm::dot(db, db);
    });

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);   // alpha premultiplicado
    glDepthMask(GL_FALSE);                         // prueban profundidad, no la escriben

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_3D, renderer.GetDensityTexture());

    cloudShader->Bind();
    cloudShader->SetInt ("uDensity",    0);
    cloudShader->SetMat4("view",        renderer.GetView());
    cloudShader->SetMat4("projection",  renderer.GetProjection());
    cloudShader->SetVec3("uLightColor", glm::vec3(14.0f, 13.0f, 11.5f));
    cloudShader->SetVec3("uAmbient",    glm::vec3(0.45f, 0.52f, 0.62f));

    for (const Cloud* c : order)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), c->position);
        model = glm::rotate(model, c->yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, c->scale);

        const glm::mat4 invModel = glm::inverse(model);
        // Camara y sol al espacio local del cubo (w=1 punto, w=0 direccion).
        const glm::vec3 localCam = glm::vec3(invModel * glm::vec4(camPos, 1.0f));
        const glm::vec3 localSun = glm::normalize(glm::vec3(invModel * glm::vec4(sunDir, 0.0f)));

        cloudShader->SetMat4("model",      model);
        cloudShader->SetVec3("vrayOrigin", localCam);
        cloudShader->SetVec3("uLightDir",  localSun);
        cloudCube->Draw();
    }

    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
}

void ProceduralApp::DrawTerrain()
{
    // UN solo draw call: la altura de cada vertice ya va en aPos.y,
    // el shader la pasa al fragment shader (vHeight) y ahi se elige el color.
    terrainShader->Bind();   // Bind ANTES de mandar uniforms: glUniform escribe en el programa activo
    terrainShader->SetFloat("uHeightOffset", TERRAIN_Y_OFFSET);
    terrainShader->SetVec3("uSunDir",   sunDir);
    terrainShader->SetVec3("uSunColor", glm::vec3(0.25f, 0.25f, 0.25f));
    terrainMaterial.Apply(*terrainShader);
    renderer.Draw(*terrain, *terrainShader, glm::mat4(1.0f));
}

void ProceduralApp::DrawModel(const LoadedModel& model, const glm::mat4& transform)
{
    
    const Material defaultMaterial;
    const Mesh& mesh = *model.mesh;
    const auto& materials = model.materials;
    const auto& submeshes = mesh.GetSubmeshes();
    for (size_t submeshIndex = 0; submeshIndex < submeshes.size(); ++submeshIndex)
    {
        const int materialIndex = submeshes[submeshIndex].materialIndex;
        const bool hasMaterial = materialIndex >= 0 &&
        static_cast<size_t>(materialIndex) < materials.size();
        const Material& material = hasMaterial ? materials[materialIndex] : defaultMaterial;
        material.Apply(*meshShader);
        renderer.DrawSubmeshFast(mesh, *meshShader, transform, submeshIndex);
    }
    
}

int visibleTrees = 0;
float aspect = (float)WIDTH/ (float)HEIGHT;
const int LOD2_DIST = 175;
const int LOD1_DIST = 75;
float fovRad = glm::radians(35.0f)/2;
float halfH  = glm::atan(glm::tan(fovRad) * aspect);
float limite = halfH;
float cosLim = cos(limite);
void ProceduralApp::DrawBatch(Camera camera)
{
    visibleTrees = 0;
    for(const ModelBatch& batch : trees_batch)
    {
        close_trees.clear();
        trees_lod1.clear();
        trees_lod2.clear();
        /*
        const Material defaultMaterial;
        const Mesh& mesh = *batch.model->mesh;
        const auto& materials = batch.model->materials;
        const auto& submeshes = mesh.GetSubmeshes();
        
        for(size_t submeshIndex = 0; submeshIndex < submeshes.size(); ++submeshIndex)
        {
            const int materialIndex = submeshes[submeshIndex].materialIndex;
            const bool hasMaterial = materialIndex >= 0 &&
            static_cast<size_t>(materialIndex) < materials.size();
            const Material& material = hasMaterial ? materials[materialIndex] : defaultMaterial;
            material.Apply(*meshShader);
        */

            for(glm::mat4 transform : batch.transforms)
            {
                glm::vec3 treePos = glm::vec3(transform[3]);
                glm::vec3 toTree = treePos - camera.GetPosition();
                glm::vec3 toTreeDir = glm::normalize(toTree);
                float d = glm::dot(toTreeDir, camera.GetFront());
                
                if(d < cosLim)
                    continue;
                const float maxDist = camera.farPlane;
                if (glm::dot(toTree, toTree) > maxDist * maxDist)
                    continue;
    
                if (glm::dot(toTree, toTree) > LOD2_DIST * LOD2_DIST)
                {
                    trees_lod2.push_back(transform);
                }
                else if (glm::dot(toTree, toTree) > LOD1_DIST * LOD1_DIST)
                {
                    trees_lod1.push_back(transform);
                }
                else
                {
                    close_trees.push_back(transform);
                }
            }

            DrawList(*batch.model, close_trees);
            DrawList(*batch.lod1, trees_lod1);
            DrawList(*batch.lod2, trees_lod2);
            /*
            for(const glm::mat4& transform : batch.transforms)
            {
                
                if(submeshIndex == 0)
                visibleTrees++;
                
                
                
                renderer.DrawSubmeshFast(mesh, *meshShader, transform, submeshIndex);
            }
            */
    }
}

void ProceduralApp::DrawList(const LoadedModel& model, std::vector<glm::mat4>& transforms)
{

    
    const Material defaultMaterial;
    const Mesh& mesh = *model.mesh;
    const auto& materials = model.materials;
    const auto& submeshes = mesh.GetSubmeshes();
        
    for(size_t submeshIndex = 0; submeshIndex < submeshes.size(); ++submeshIndex)
    {
        const int materialIndex = submeshes[submeshIndex].materialIndex;
        const bool hasMaterial = materialIndex >= 0 &&
        static_cast<size_t>(materialIndex) < materials.size();
        const Material& material = hasMaterial ? materials[materialIndex] : defaultMaterial;
        material.Apply(*meshShader);

        for(glm::mat4 transform : transforms)
        {
            renderer.DrawSubmeshFast(mesh, *meshShader, transform, submeshIndex);
        }
    }
}
    
void ProceduralApp::Run()
{
    if (!resourcesReady) return;

    lastFrameTime = (float)glfwGetTime();

    float accum = 0;
    int frames = 0;
    while (!window.ShouldClose())
    {
        float now       = (float)glfwGetTime();
        float deltaTime = now - lastFrameTime;
        lastFrameTime   = now;

        frames += 1;

        accum += deltaTime;

        if(accum >= 1.0f)
        {
            int fps = frames / accum;
            printf("FPS: %i\n", fps);
            printf("ms: %f\n", (accum / frames) * 1000);
            accum = 0;
            frames = 0;
        }


        window.PollEvents();
        input.Update();

        ProcessInput(deltaTime);
        Update(deltaTime);
        Render();
    }
}

void ProceduralApp::ProcessInput(float deltaTime)
{
    if (input.WasKeyPressed(GLFW_KEY_ESCAPE))
        input.SetCursorLocked(!input.IsCursorLocked());

    if (input.IsCursorLocked())
    {
        glm::vec2 delta = input.GetMouseDelta();
        camera.Rotate(delta.x, delta.y);
    }

    glm::vec3 dir(0.0f);
    if (input.IsKeyDown(GLFW_KEY_W)) dir.z += 1.0f;
    if (input.IsKeyDown(GLFW_KEY_S)) dir.z -= 1.0f;
    if (input.IsKeyDown(GLFW_KEY_D)) dir.x += 1.0f;
    if (input.IsKeyDown(GLFW_KEY_A)) dir.x -= 1.0f;
    if (input.IsKeyDown(GLFW_KEY_E)) dir.y += 1.0f;
    if (input.IsKeyDown(GLFW_KEY_Q)) dir.y -= 1.0f;

    if (glm::length(dir) > 0.0f)
        camera.Move(glm::normalize(dir), deltaTime);
}

void ProceduralApp::Update(float deltaTime)
{
    // Las nubes avanzan con el viento; al salir del area, vuelven por el otro lado.
    for (Cloud& c : clouds)
    {
        c.position += wind * deltaTime;
        if (c.position.x > 500.0f) c.position.x -= 600.0f;
        if (c.position.z > 500.0f) c.position.z -= 600.0f;
    }
}

void ProceduralApp::Render()
{
    
    renderer.BeginFrame(camera);
    debug_window.BeginFrame();
    // Terreno primero: renderer.Draw deja bindeado terrainShader...
    DrawTerrain();

    // ...asi que hay que volver a bindear meshShader, porque DrawSubmeshFast NO hace Bind.
    meshShader->Bind();
    
    glm::mat4 view = renderer.GetView();
    glm::mat4 projection = renderer.GetProjection();

    meshShader->SetMat4("view", view);
    meshShader->SetMat4("projection", projection);
    meshShader->SetVec3("uSunDir", sunDir);
    meshShader->SetVec3("uSunColor", glm::vec3(0.25f, 0.25f, 0.25f));

    DrawBatch(camera);

    DrawSkybox();
    DrawClouds();   // despues del cielo: son transparentes y se mezclan encima

    debug_window.EndFrame();
    renderer.EndFrame();
}

int main()
{
    ProceduralApp app(WIDTH, HEIGHT, "ProceduralApp");

    if (!app.IsReady())
        return -1;

    app.Run();
    return 0;
}