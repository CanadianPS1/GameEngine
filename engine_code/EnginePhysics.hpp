#pragma once
#include <vector>
#include "EngineGameObject.hpp"
namespace engine{
	class EnginePhysics{
		public:
			static float AIR_DENSITY;
			static float AIR_TEMP;
			static float SPEED_OF_SOUND;
			static float GRAVITY;
			static void DictateGravity(std::vector<EngineGameObject*>& scene);
			static void DetectCollision(std::vector<EngineGameObject*>& scene);
			static void ApplyVelocity(std::vector<EngineGameObject*>& scene, float deltaTime);
			static void DictateVelocity(std::vector<EngineGameObject*>& scene, float deltaTime);
			static void DictateAngularVelocity(std::vector<EngineGameObject*>& scene, float deltaTime);
			static void ApplyAngularVelocity(std::vector<EngineGameObject*>& scene, float deltaTime);
			static void DealWithPhysicsCollision(EngineGameObject* object, EngineGameObject* collider, glm::vec3 collisionNormal, glm::vec3 collisionLocation, float penetration);
	};
}
