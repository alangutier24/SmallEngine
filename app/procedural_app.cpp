// app/procedural_app.cpp
#include "window.h"
#include "input.h"
#include "renderer.h"
#include "camera.h"
#include "shader.h"
#include "mesh.h"
#include "material.h"
#include "objloader.h"
#include "perlin.h"
#include <memory>
#include <string>
#include <vector>
#include <cstdio>
#include <utility>
#include <random>

#define WIDTH 1280
#define HEIGHT 720

#define WORLD_WIDTH 5000
#define WORLD_DEPTH 5000

#define TOTAL_TREES 52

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
    void fillPool(std::vector<const LoadedModel*>& pool, std::uniform_int_distribution<size_t> model,   std::mt19937 &rng, const int STEP, int height, int x, int y);

    Window   window;
    Input    input;
    Renderer renderer;
    Camera   camera;

    std::unique_ptr<Shader> meshShader;
    struct Tree
    {
        LoadedModel model;
        glm::mat4 transform;
    };

    struct ModelBatch
    {
        const LoadedModel* model;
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

    std::vector<glm::mat4> close_trees;
    std::vector<glm::mat4> far_trees;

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

    float lastFrameTime  = 0.0f;
    bool  resourcesReady = false;

    std::unique_ptr<Mesh> terrain;
    Material terrainMaterial;

    std::unique_ptr<LoadedModel> exterio_model;
};

ProceduralApp::ProceduralApp(int width, int height, const char* title)
    : window(width, height, title),
      input(window),
      renderer(window),
      camera(glm::vec3(0.0f, -9.25f, 5.0f))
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

    int index = 0;
    for (int i = 1; i < Total_Fall_Trees; ++i)
    {

        std::string tree_obj;
        tree_obj = "tree_00" + std::to_string(i) + ".obj"; 
        
        printf("%s\n", tree_obj.c_str());

        std::string path_to_tree = "/obj/OBJ3/arboles_3/fall/" + tree_obj;

        LoadedModel model = OBJLoader::Load(RESOURCE_DIR + path_to_tree);
        if (!model.valid) continue;

        const glm::mat4 transform = glm::translate( glm::mat4(1.0f), glm::vec3(i, -10.0f, i / 5 ));
        printf("Tree[ %i ]:  X:%i Y: %i \n", index, index, index/5 );
               
        fall_trees.push_back({std::move(model), transform});

        index += 1;
    }

    int startIndex = 9;
    for (int i = startIndex; i < Total_Dead_Trees + startIndex; ++i)
    {

        std::string tree_obj;
        if(i<10)
        {
            tree_obj = "tree_00" + std::to_string(i) + ".obj"; 
        }
        else
        {
            tree_obj = "tree_0" + std::to_string(i) + ".obj"; 
        }        
        std::string path_to_tree = "/obj/OBJ3/arboles_3/dead_trees/" + tree_obj;

        LoadedModel model = OBJLoader::Load(RESOURCE_DIR + path_to_tree);
        if (!model.valid) continue;

        const glm::mat4 transform = glm::translate( glm::mat4(1.0f), glm::vec3(i, 10.0f, i / 5 ));
        printf("Tree[ %i ]:  X:%i Y: %i \n", index, index, index/5 );
               
        dead_trees.push_back({std::move(model), transform});
    

        index += 1;
    }

    startIndex = 23;
    for (int i = startIndex; i < Total_Summer_Trees + startIndex; ++i)
    {

        std::string tree_obj;
        tree_obj = "tree_0" + std::to_string(i) + ".obj"; 
        
        std::string path_to_tree = "/obj/OBJ3/arboles_3/summer/" + tree_obj;

        LoadedModel model = OBJLoader::Load(RESOURCE_DIR + path_to_tree);
        if (!model.valid) continue;

        const glm::mat4 transform = glm::translate( glm::mat4(1.0f), glm::vec3(i, 10.0f, i / 5 ));
        printf("Tree[ %i ]:  X:%i Y: %i \n", index, index, index/5 );
               
        summer_trees.push_back({std::move(model), transform});

        index += 1;
    }


    startIndex = 35;
    for (int i = startIndex; i < Total_Winter_Trees + startIndex; ++i)
    {

        std::string tree_obj;
        tree_obj = "tree_0" + std::to_string(i) + ".obj"; 
        
        std::string path_to_tree = "/obj/OBJ3/arboles_3/winter/" + tree_obj;

        LoadedModel model = OBJLoader::Load(RESOURCE_DIR + path_to_tree);
        if (!model.valid) continue;

        const glm::mat4 transform = glm::translate( glm::mat4(1.0f), glm::vec3(i, 10.0f, i / 5 ));
        printf("Tree[ %i ]:  X:%i Y: %i \n", index, index, index/5 );
               
        winter_trees.push_back({std::move(model), transform});

        index += 1;
    }
    // Ya con todos los vectores llenos (y sin volver a agregarles nada),
    // es seguro guardar punteros a sus modelos.
    CreateMap();
    CreateTerrain();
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

void ProceduralApp::fillPool(std::vector<const LoadedModel*>& pool, std::uniform_int_distribution<size_t> model,   std::mt19937 &rng, const int STEP, int height, int x, int y)
{
   // revisa 1 de cada 16 píxeles (si no, salen miles de árboles)
    const float SPACING = 2.0f;  // distancia en el mundo entre celdas

    const int cellX = x / STEP;
    const int cellZ = y / STEP;
    const glm::vec3 pos(cellX * SPACING, -10.0f + (height / 255.0f) * 15.0f, cellZ * SPACING);
    const glm::mat4 transform = glm::translate(glm::mat4(1.0f), pos);
    
    const LoadedModel* chosen = pool[model(rng)]; 
    int tree_index = tree_model_index[chosen];

    trees_batch.at(tree_index).transforms.push_back(transform);
}

void ProceduralApp::CreateMap()
{

    int index = 0;
    std::vector<const LoadedModel*> summer_pool;
    std::mt19937 rng(1234);
    for (const Tree& t : summer_trees) 
    {
        summer_pool.push_back(&t.model);
        tree_model_index[&t.model] = index;
        index++;
        trees_batch.push_back({&t.model, {}});
    }
    std::vector<const LoadedModel*> fall_pool;
    for (const Tree& t : fall_trees)
    {
        fall_pool.push_back(&t.model);
        tree_model_index[&t.model] = index;
        index++;
        trees_batch.push_back({&t.model, {}});
    } 
    std::vector<const LoadedModel*> winter_pool;
    for (const Tree& t : winter_trees)
    {
        winter_pool.push_back(&t.model);
        tree_model_index[&t.model] = index;
        index++;
        trees_batch.push_back({&t.model, {}});
    } 
    std::vector<const LoadedModel*> dead_pool;
    for (const Tree& t : dead_trees)
    {
        dead_pool.push_back(&t.model);
        tree_model_index[&t.model] = index;
        index++;
        trees_batch.push_back({&t.model, {}});
    } 
    // for (const Tree& t : winter_trees) pool.push_back(&t.model);

    printf("Size of Summer: %i\n", summer_pool.size());
    printf("Size of Fall: %i\n", fall_pool.size());
    printf("Size of Winter: %i\n", winter_pool.size());
    printf("Size of Dead: %i\n", dead_pool.size());


    PerlinNoise perlin(WORLD_WIDTH, WORLD_DEPTH);
    perlin.GuardarPGM("/Users/alangutierrezramirez/Desktop/My Games/SmallEngine/perlin2.pgm", WIDTH, HEIGHT);

    // Semilla fija: el mapa sale igual cada vez. Cámbiala para otro mapa.

    std::uniform_int_distribution<size_t> pickSummerModel(0, summer_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickFallModel(0, fall_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickWinterModel(0, winter_pool.size() - 1);
    std::uniform_int_distribution<size_t> pickDeadModel(0, dead_pool.size() - 1);

    const int STEP = 16; 

    for (int y = 0; y < WORLD_WIDTH; y += STEP)
    {
        for (int x = 0; x < WORLD_DEPTH; x += STEP)
        {
            const int index = (y * WORLD_WIDTH + x) * 4;
            const unsigned char pixel = static_cast<unsigned char>(perlin.pixels[index]);
            const unsigned char height = 0; //static_cast<unsigned char>(perlin.pixels[index + 1]);
            if (pixel < 50)
            {
                if(summer_pool.empty())continue;
    
                fillPool(summer_pool, pickSummerModel, rng, STEP, height * 2, x, y);
            }
            if (pixel > 50 && pixel < 100)
            {
                if(fall_pool.empty())continue;
                fillPool(fall_pool, pickFallModel, rng, STEP, height * 2, x, y);
            }
           if (pixel > 100 && pixel < 150)
            {
                if(winter_pool.empty())continue;;
                fillPool(winter_pool, pickWinterModel, rng, STEP, height * 2, x, y);
            }
            if (pixel > 150)
            {
                if(dead_pool.empty())continue;;
                fillPool(dead_pool, pickDeadModel, rng, STEP, height *  2, x, y);
            }
        }
    }

}

void ProceduralApp::CreateTerrain()
{
    std::vector<Vertex> terrain_vertex;
    
    terrain_vertex.push_back({{-1.0f, 0.0f, 1.0f}, {0, 1, 0}, {-1.0f, 1.0f}});
    terrain_vertex.push_back({{1.0f, 0.0f, 1.0f}, {0, 1, 0}, {1.0f, 1.0f}});
    terrain_vertex.push_back({{-1.0f, 0.0f, -1.0f}, {0, 1, 0}, {-1.0f, -1.0f}});
    terrain_vertex.push_back({{-1.0f, 0.0f, -1.0f}, {0, 1, 0}, {-1.0f, -1.0f}});
    terrain_vertex.push_back({{1.0f, 0.0f, 1.0f}, {0, 1, 0}, {1.0f, 1.0f}});
    terrain_vertex.push_back({{1.0f, 0.0f, -1.0f}, {0, 1, 0}, {1.0f, -1.0f}});

    terrain = std::make_unique<Mesh>(terrain_vertex);
    terrainMaterial.diffuse = glm::vec3(0.25f, 0.4f, 0.15f);
}

void ProceduralApp::DrawTerrain()
{
    terrainMaterial.Apply(*meshShader);
    glm::mat4 transform = glm::translate( glm::mat4(1.0f), glm::vec3(200.0f, -10.0f, 200.0f ));
    transform = glm::scale(transform, glm::vec3(200.0f, 1.0f, 200.0f));
    renderer.Draw(*terrain, *meshShader, transform);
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
const int LOD_DIST = 60;
float fovRad = glm::radians(75.0f)/2;
float halfH  = glm::atan(glm::tan(fovRad) * aspect);
float limite = halfH;
float cosLim = cos(limite);
void ProceduralApp::DrawBatch(Camera camera)
{
    visibleTrees = 0;
    for(const ModelBatch& batch : trees_batch)
    {
        close_trees.clear();
        far_trees.clear();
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
    
                if (glm::dot(toTree, toTree) > LOD_DIST * LOD_DIST)
                {
                    far_trees.push_back(transform);
                }
                else
                {
                    close_trees.push_back(transform);
                }
            }

            DrawList(*batch.model, close_trees);
            DrawList(dead_trees.at(0).model, far_trees);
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
            glm::vec3 treePos = glm::vec3(transform[3]);
            glm::vec3 toTree = treePos - camera.GetPosition();
            glm::vec3 toTreeDir = glm::normalize(toTree);
            float d = glm::dot(toTreeDir, camera.GetFront());
            
            if(d < cosLim)
                continue;
            const float maxDist = camera.farPlane;
            if (glm::dot(toTree, toTree) > maxDist * maxDist)
                continue;
            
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
    //if (input.IsKeyDown(GLFW_KEY_E)) dir.y += 1.0f;
    //if (input.IsKeyDown(GLFW_KEY_Q)) dir.y -= 1.0f;

    if (glm::length(dir) > 0.0f)
        camera.Move(glm::normalize(dir), deltaTime);
}

void ProceduralApp::Update(float deltaTime)
{
    (void)deltaTime;
}

void ProceduralApp::Render()
{
    
    renderer.BeginFrame(camera);

    meshShader->Bind();
    
    glm::mat4 view = renderer.GetView();
    glm::mat4 projection = renderer.GetProjection();

    meshShader->SetMat4("view", view);
    meshShader->SetMat4("projection", projection);

    //const Material defaultMaterial
    DrawTerrain();
    DrawBatch(camera);
    DrawModel(*exterio_model, transform_test);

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