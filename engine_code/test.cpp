#include <iostream>
#include "EngineDevice.hpp"
#include "EngineGameObject.hpp"
#include "EngineMain.hpp"
#include "EngineCamera.hpp"
#include "EngineInputController.hpp"
#include "EngineGameObject.hpp"
namespace engine{
    EngineGameObject* beach;
    EngineGameObject* water;
    Sceen sceen("sceen");
    Sceen triangleSceen("triangleSceen");
    Sceen cubeSceen("cubeSceen");
    Sceen collisionSlide("collisionSlide");
    Sceen slide1("slide1");
    Sceen slide2("slide2");
    Sceen slide3("slide3");
    Sceen slide4("slide4");
    Sceen slide5("slide5");
    Sceen slide6("slide6");
    EngineCamera* twoDCamera;
    EngineCamera* camera;
    EngineCamera* frontCamera;
    EngineGameObject* triangle;
    EngineGameObject* cube;
    EngineGameObject* faller;
    int sceenDisplayed = -1;
    void start(){
        beach = sceen.CreateObject("mesh", "../assets/scenes/Beach.glb", "beach", 
            glm::vec3{10.0f, 7.0f, 14.0f}, glm::vec3{0.1f, 0.5f, 0.1f}, glm::vec3{0.f,-1.5f,3.14159f});
        water = sceen.CreateObject("tess", "../assets/scenes/Water.glb", "water", 
            glm::vec3{15.0f, 7.6f, 100.f}, glm::vec3{100.5f, 0.5f, 150.5f}, glm::vec3{0.f,-1.5f,3.14159f});
        
        // water->weight = 0.4;
        // water->SetTerminalVelocity();
        // water->restitution = 0.5;
        //EngineMain::LoadGameObjects(sceen1);
        camera = EngineCamera::CreateCamera(0, glm::vec3(-20.f, -20.f, 2.f), 
        glm::vec3{10.f, 0.f, 10.f}, glm::vec3{-0.2f, 0.5f, 0.f}, 20, 8, 30);
        EngineCamera::SetMainCamera(camera);
        camera->far = 1000;
        camera->near = 0.1;
        frontCamera = EngineCamera::CreateCamera(false,
            {0.f,0.f,-5.f},
            {0.f,0.f,0.f},
            {0.f,0.f,0.f},
            20.f,0.1f,1000.f);
        triangle=EngineGameObject::CreateGameObject();
        EngineModel::Builder builder{};
        builder.vertices={
            {{0.f,-0.5f,0.f},{1.f,0.f,0.f},{0.f,0.f,1.f},{0.5f,0.f}},
            {{0.5f,0.5f,0.f},{0.f,1.f,0.f},{0.f,0.f,1.f},{1.f,1.f}},
            {{-0.5f,0.5f,0.f},{0.f,0.f,1.f},{0.f,0.f,1.f},{0.f,1.f}}
        };
        builder.indices={0,1,2};
        EngineModel::Primitive primitive{};
        primitive.vertexCount=3;
        primitive.indexCount=3;
        primitive.convexHull.Generate({{0.f,-0.5f,0.f},{0.5f,0.5f,0.f},{-0.5f,0.5f,0.f}});
        primitive.batchBounds.push_back({glm::vec4(0.f,0.f,0.f,0.71f)});
        builder.primitives.push_back(std::move(primitive));
        triangle->model=std::make_shared<EngineModel>(*triangleSceen.engineDevice,builder);
        triangle->name="Color Triangle";
        triangle->twoDementional=true;
        triangle->renderType="twoD";
        triangle->transform.translation={0.f,0.f,4.f};
        triangle->skybox = false;
        triangleSceen.AddObject(triangle);
        twoDCamera=EngineCamera::CreateCamera(true,{0.f,0.f,-2.f},{0.f,0.f,0.f},{0.f,0.f,0.f},0.f,0.1f,100.f);
        twoDCamera->setOrthographicProjection(-2,2,-2,2,0.01f,100.f);
        cube=EngineGameObject::CreateGameObject();
        builder.vertices={
            // Front: red (+Z)
            {{-0.5f,-0.5f,0.5f},{1.f,0.f,0.f},{0.f,0.f,1.f},{0.f,0.f}},
            {{0.5f,-0.5f,0.5f},{1.f,0.f,0.f},{0.f,0.f,1.f},{1.f,0.f}},
            {{0.5f,0.5f,0.5f},{1.f,0.f,0.f},{0.f,0.f,1.f},{1.f,1.f}},
            {{-0.5f,0.5f,0.5f},{1.f,0.f,0.f},{0.f,0.f,1.f},{0.f,1.f}},
            // Back: green (-Z)
            {{0.5f,-0.5f,-0.5f},{0.f,1.f,0.f},{0.f,0.f,-1.f},{0.f,0.f}},
            {{-0.5f,-0.5f,-0.5f},{0.f,1.f,0.f},{0.f,0.f,-1.f},{1.f,0.f}},
            {{-0.5f,0.5f,-0.5f},{0.f,1.f,0.f},{0.f,0.f,-1.f},{1.f,1.f}},
            {{0.5f,0.5f,-0.5f},{0.f,1.f,0.f},{0.f,0.f,-1.f},{0.f,1.f}},
            // Right: blue (+X)
            {{0.5f,-0.5f,0.5f},{0.f,0.f,1.f},{1.f,0.f,0.f},{0.f,0.f}},
            {{0.5f,-0.5f,-0.5f},{0.f,0.f,1.f},{1.f,0.f,0.f},{1.f,0.f}},
            {{0.5f,0.5f,-0.5f},{0.f,0.f,1.f},{1.f,0.f,0.f},{1.f,1.f}},
            {{0.5f,0.5f,0.5f},{0.f,0.f,1.f},{1.f,0.f,0.f},{0.f,1.f}},
            // Left: yellow (-X)
            {{-0.5f,-0.5f,-0.5f},{1.f,1.f,0.f},{-1.f,0.f,0.f},{0.f,0.f}},
            {{-0.5f,-0.5f,0.5f},{1.f,1.f,0.f},{-1.f,0.f,0.f},{1.f,0.f}},
            {{-0.5f,0.5f,0.5f},{1.f,1.f,0.f},{-1.f,0.f,0.f},{1.f,1.f}},
            {{-0.5f,0.5f,-0.5f},{1.f,1.f,0.f},{-1.f,0.f,0.f},{0.f,1.f}},
            // Top: purple (+Y)
            {{-0.5f,0.5f,0.5f},{0.5f,0.f,0.5f},{0.f,1.f,0.f},{0.f,0.f}},
            {{0.5f,0.5f,0.5f},{0.5f,0.f,0.5f},{0.f,1.f,0.f},{1.f,0.f}},
            {{0.5f,0.5f,-0.5f},{0.5f,0.f,0.5f},{0.f,1.f,0.f},{1.f,1.f}},
            {{-0.5f,0.5f,-0.5f},{0.5f,0.f,0.5f},{0.f,1.f,0.f},{0.f,1.f}},
            // Bottom: brown (-Y)
            {{-0.5f,-0.5f,-0.5f},{0.45f,0.22f,0.08f},{0.f,-1.f,0.f},{0.f,0.f}},
            {{0.5f,-0.5f,-0.5f},{0.45f,0.22f,0.08f},{0.f,-1.f,0.f},{1.f,0.f}},
            {{0.5f,-0.5f,0.5f},{0.45f,0.22f,0.08f},{0.f,-1.f,0.f},{1.f,1.f}},
            {{-0.5f,-0.5f,0.5f},{0.45f,0.22f,0.08f},{0.f,-1.f,0.f},{0.f,1.f}}
        };
        builder.indices={
            // Front
            0,1,2,0,2,3,
            // Back
            4,5,6,4,6,7,
            // Right
            8,9,10,8,10,11,
            // Left
            12,13,14,12,14,15,
            // Top (+Y): corrected winding
            16,19,18,16,18,17,
            // Bottom (-Y)
            20,21,22,20,22,23
        };
        primitive.vertexCount=24;
        primitive.indexCount=36;
        primitive.convexHull.Generate({
            {-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},
            {0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
            {-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},
            {0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}
        });
        primitive.batchBounds.push_back({glm::vec4(0.f,0.f,0.f,0.87f)});
        builder.primitives.push_back(std::move(primitive));
        cube->model=std::make_shared<EngineModel>(*cubeSceen.engineDevice,builder);
        cube->name="Colored Cube";
        cube->renderType="mesh";
        cube->transform.translation={3.35f,1.f,6.f};
        cube->skybox = false;
        cubeSceen.AddObject(cube);

        faller = collisionSlide.CreateObject("mesh", "../assets/scenes/Forest.glb", "Forest", 
            glm::vec3{8.5f, 0.0f, 22.0f}, glm::vec3{0.5f, 0.5f, 0.5f}, glm::vec3{0.f,-1.5f,3.14159f});
        faller->skybox = false;
        EngineGameObject* collider = collisionSlide.CreateObject("mesh", "../assets/scenes/Forest.glb", "collider", 
            glm::vec3{9.0f, 6.f, 16.f}, glm::vec3{0.5f, 0.5f, 0.5f}, glm::vec3{0.f,-1.5f,3.14159f});;
        EngineGameObject* imageOne = slide1.CreateObject("twoD","../assets/scenes/image1.png","slide1",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageOne->twoDementional = true;
        imageOne->skybox = false;
        EngineGameObject* imageTwo = slide2.CreateObject("twoD","../assets/scenes/image2.png","slide2",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageTwo->twoDementional = true;
        imageTwo->skybox = false;
        EngineGameObject* imageThree = slide3.CreateObject("twoD","../assets/scenes/image3.png","imageThree",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageThree->twoDementional = true;
        imageThree->skybox = false;
        EngineGameObject* imageFour = slide4.CreateObject("twoD","../assets/scenes/image4.png","imageFour",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageFour->twoDementional = true;
        imageFour->skybox = false;
        EngineGameObject* imageFive = slide5.CreateObject("twoD","../assets/scenes/image5.png","imageFive",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageFive->twoDementional = true;
        imageFive->skybox = false;
        EngineGameObject* imageSix = slide6.CreateObject("twoD","../assets/scenes/image6.png","imageSix",
	camera->viewerObject->transform.translation + glm::vec3{0.f,0.f,4.8f},
	glm::vec3{-3.f,3.f,1.f},
	glm::vec3{0.f,0.f,3.14159f});
        imageSix->twoDementional = true;
        imageSix->skybox = false;
    }
    void update(){
        std::cout<<InputController::GetEvent()<<std::endl;
    }
    void onePressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide1);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void twoPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide2);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void threePressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide3);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void fourPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide4);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void fivePressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide5);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void sixPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(slide6);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void qPressed(){
        EngineMain::UnloadGameObjects();
        sceenDisplayed = -1;
        EngineMain::fpsLimited = false;
    }
    void wPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(triangleSceen);
        EngineCamera::mainCamera = frontCamera;
        sceenDisplayed = 1;
        EngineMain::fpsLimited = true;
    }
    void ePressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(cubeSceen);
        EngineCamera::mainCamera = camera;
        sceenDisplayed = 2;
        EngineMain::fpsLimited = true;
    }
    void rPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(sceen);
        EngineCamera::mainCamera = camera;
        sceenDisplayed = 3;
        EngineMain::fpsLimited = false;
    }
    void tPressed(){
        EngineMain::UnloadGameObjects();
        EngineMain::LoadGameObjects(collisionSlide);
        sceenDisplayed = 4;
        EngineMain::fpsLimited = false;
    }
    void gPressed(){faller->usesPhysics = true;}
    // void sPressed(){std::cout<<"s pressed"<<std::endl;}
    void spinTriangle(){
        if(sceenDisplayed == 1) triangle->transform.rotation.x+=0.01f;
        if(sceenDisplayed == 1) triangle->transform.rotation.z+=0.01f;
    }
    void spinCube(){
        if(sceenDisplayed == 2) cube->transform.rotation.y+=0.01f;
        if(sceenDisplayed == 2) cube->transform.rotation.z+=0.01f;
    }
    void EngineMain::SetInitialMethods(){
        MakeMethodOnStart(start);
        fpsLimited = false;
        fpsMax = 60;
        SetLightLevel(1);
        //SetLightLevel(6.5f);
        MakeMethodOnUpdate(spinTriangle);
        MakeMethodOnUpdate(spinCube);
        InputController::SetDownInput(GLFW_KEY_G, gPressed);
        InputController::SetDownInput(GLFW_KEY_Q, qPressed);
        InputController::SetDownInput(GLFW_KEY_W, wPressed);
        InputController::SetDownInput(GLFW_KEY_E, ePressed);
        InputController::SetDownInput(GLFW_KEY_R, rPressed);
        InputController::SetDownInput(GLFW_KEY_T, tPressed);

        InputController::SetDownInput(GLFW_KEY_1, onePressed);
        InputController::SetDownInput(GLFW_KEY_2, twoPressed);
        InputController::SetDownInput(GLFW_KEY_3, threePressed);
        InputController::SetDownInput(GLFW_KEY_4, fourPressed);
        InputController::SetDownInput(GLFW_KEY_5, fivePressed);
        InputController::SetDownInput(GLFW_KEY_6, sixPressed);
        // InputController::SetDownInput(GLFW_KEY_S, sPressed);
    }
}