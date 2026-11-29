#pragma once
#include "EngineGameObject.hpp"
#include <unordered_map>
#include <functional>
#include <utility>
#include <vector>
#include <optional>
namespace engine{
	struct CollisionData{
		glm::vec3 location;
		glm::vec3 normal;
		float penetration;
	};
	struct CollisionResult{
		EngineGameObject* object;
		EngineGameObject* collider;
		CollisionData collision;
	};
	class EngineCollision{
		static void Project(const std::vector<glm::vec3>& vertices,const std::vector<std::vector<uint32_t>>& adjacency,const glm::vec3& axis,float& min,float& max);
		static bool AddAxis(std::vector<glm::vec3>& axes,const glm::vec3& axis);
		public:
			static constexpr float MAX_COLLISION_DISTANCE=100.f;
			static std::unordered_map<EngineGameObject*, std::function<void(EngineGameObject*, EngineGameObject*)>> CollisionMethods;
			static std::vector<CollisionResult> CheckCollisionsParallel(const std::vector<std::pair<EngineGameObject*,EngineGameObject*>>& pairs,unsigned maxDepth=0);
			static std::optional<CollisionData> CheckCollision(const EngineGameObject* object,const EngineGameObject* collider);
			static void DealWithCollision(EngineGameObject* object,EngineGameObject* collider,const CollisionData& collision);
			static void SetCollisionMethod(EngineGameObject* object, std::function<void(EngineGameObject*, EngineGameObject*)> function);
			static void PrepareFrame(const std::vector<EngineGameObject*>& objects);
			static glm::vec3 GetCollisionNormal(EngineGameObject* object, EngineGameObject* collider);
		};
}