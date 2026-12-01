#pragma once
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <string>
#include <functional>
#include "EngineModel.hpp"
namespace engine{
    struct TransformComponent{
        glm::vec3 translation{};
        glm::vec3 scale{1.f, 1.f, 1.f};
        glm::vec3 rotation{};
        glm::mat4 mat4() const;
        glm::mat3 normalMatrix() const;
    };
    class EngineGameObject{
        public:
            using id_t = unsigned int;
            static EngineGameObject* CreateGameObject(){
                static id_t currentId = 0;
                return new EngineGameObject{currentId++};
            }
            EngineGameObject(const EngineGameObject &) = delete;
            EngineGameObject &operator=(const EngineGameObject &) = delete;
            EngineGameObject(EngineGameObject&&) = default;
            EngineGameObject &operator=(EngineGameObject&&) noexcept = default;
            bool operator==(const EngineGameObject& other) const {
                if(other.name == name) return true;
                return false;
            }
            id_t getId(){return id;}
            std::shared_ptr<EngineModel> model{};
            glm::vec3 color{};
            bool visible = true;
            TransformComponent transform{};
            std::string name;
            bool twoDementional = false;
            std::string renderType;
            bool usesPhysics = false;
            float xAcceleration = 0.f;
            float yAcceleration = 0.f;
            float zAcceleration = 0.f;
            float xVelocity = 0.f;
            float yVelocity = 0.f;
            float zVelocity = 0.f;
            float weight = 1.f;
            float dragCoefficient = 1.05;
            float terminalVelocity = 100;
            float restitution = 0.2f;
            bool skybox = true;
            glm::vec3 angularVelocity{0.f};
            glm::vec3 angularAcceleration{0.f};
            glm::vec3 torque{0.f};
            glm::vec3 angularMomentum{0.f};
            glm::mat3 inverseInertiaTensor{1.f};
            std::vector<std::vector<glm::vec3>> hitBoxs;
            void CreateSquareHitbox(int x, int y, int z, int height);
            void CreateSphearHitbox(int radius);
            std::function<void(EngineGameObject colider)>* OnColistion = nullptr;
            void SetTerminalVelocity(){
                if(!model||model->primitives.empty()||dragCoefficient<=0.f||weight<=0.f)return;
                constexpr float AIR_DENSITY = 1.225f;
                constexpr float GRAVITY = 9.8f;
                glm::vec3 min=glm::vec3(std::numeric_limits<float>::max());
                glm::vec3 max=glm::vec3(std::numeric_limits<float>::lowest());
                for(const auto& primitive:model->primitives){
                    for(const auto& vertex:primitive.convexHull.vertices){
                        min=glm::min(min,vertex);
                        max=glm::max(max,vertex);
                    }
                }
                float area=(max.x-min.x)*(max.z-min.z)*0.25f;
                if(area<=0.f)return;
                terminalVelocity=std::sqrt((2.f*weight*GRAVITY)/(AIR_DENSITY*dragCoefficient*area))*2.f;
            }
            void CalculateInertiaTensor(){
                if(!model||model->primitives.empty()||weight<=0.f)return;
                glm::vec3 min(std::numeric_limits<float>::max());
                glm::vec3 max(std::numeric_limits<float>::lowest());
                for(const auto& primitive:model->primitives){
                    for(const auto& vertex:primitive.convexHull.vertices){
                        min=glm::min(min,vertex);
                        max=glm::max(max,vertex);
                    }
                }
                glm::vec3 size=(max-min)*transform.scale;
                float mass=weight;
                float ix=(mass/12.f)*(size.y*size.y+size.z*size.z);
                float iy=(mass/12.f)*(size.x*size.x+size.z*size.z);
                float iz=(mass/12.f)*(size.x*size.x+size.y*size.y);
                inverseInertiaTensor=glm::mat3(1.f);
                inverseInertiaTensor[0][0]=ix>0.f?1.f/ix:0.f;
                inverseInertiaTensor[1][1]=iy>0.f?1.f/iy:0.f;
                inverseInertiaTensor[2][2]=iz>0.f?1.f/iz:0.f;
            }
        private:
            EngineGameObject(id_t objId) : id{objId}{}
            EngineGameObject(id_t objId, bool twoD) : id{objId}, twoDementional{twoD}{}
            id_t id;
    };
}