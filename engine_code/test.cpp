#include <iostream>
#include "EngineGameObject.hpp"
#include "EngineMain.hpp"
#include "EngineCamera.hpp"
#include "EngineInputController.hpp"
namespace engine{
    EngineGameObject* board;
    EngineGameObject* ball;
    void start(){
        Sceen sceen1("sceen1");
        board = sceen1.CreateObject("mesh", "../assets/scenes/Beach.glb", "board", 
            glm::vec3{10.0f, 7.0f, 14.0f}, glm::vec3{0.1f, 0.5f, 0.1f}, glm::vec3{0.f,-1.5f,3.14159f});
        ball = sceen1.CreateObject("mesh", "../assets/scenes/Water.glb", "ball", 
            glm::vec3{15.0f, 7.6f, 40.f}, glm::vec3{20.5f, 0.5f, 10.5f}, glm::vec3{0.f,-1.5f,3.14159f});
        // ball->weight = 0.4;
        // ball->SetTerminalVelocity();
        // ball->restitution = 0.5;
        board->CreateSquareHitbox(0, 5, 5, 2);
        EngineMain::LoadGameObjects(sceen1);
        EngineCamera* camera = EngineCamera::CreateCamera(0, glm::vec3(-20.f, -20.f, 2.f), 
        glm::vec3{10.f, 0.f, 10.f}, glm::vec3{-0.2f, 0.5f, 0.f}, 20, 8, 30);
        EngineCamera::SetMainCamera(camera);
        camera->far = 40;
        camera->near = 0.1;
    }
    void update(){
        std::cout<<InputController::GetEvent()<<std::endl;
    }
    void gPressed(){ball->usesPhysics = true;}
    // void sPressed(){std::cout<<"s pressed"<<std::endl;}
    void EngineMain::SetInitialMethods(){
        MakeMethodOnStart(start);
        fpsLimited = false;
        fpsMax = 150;
        //SetLightLevel(1);
        //SetLightLevel(6.5f);
        // MakeMethodOnUpdate(update);
        InputController::SetDownInput(GLFW_KEY_G, gPressed);
        // InputController::SetDownInput(GLFW_KEY_S, sPressed);
    }
}