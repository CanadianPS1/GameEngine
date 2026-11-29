#include <algorithm>
#include <cmath>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include "EnginePhysics.hpp"
#include "EngineGameObject.hpp"
namespace engine{
	float EnginePhysics::AIR_DENSITY = 1.225f;
	float EnginePhysics::GRAVITY = 9.8f;
	namespace{
		glm::vec3 GetVelocity(const EngineGameObject* object){return {object->xVelocity, object->yVelocity, object->zVelocity};}
		void SetVelocity(EngineGameObject* object, const glm::vec3& velocity){
			object->xVelocity = velocity.x;
			object->yVelocity = velocity.y;
			object->zVelocity = velocity.z;
		}
		glm::mat3 GetWorldInverseInertia(const EngineGameObject* object){
			glm::mat3 rotation = glm::mat3(object->transform.mat4());
			for(int i = 0; i < 3; i++){
				float length = glm::length(rotation[i]);
				if(length > 0.000001f) rotation[i] /= length;
			}
			return rotation * object->inverseInertiaTensor * glm::transpose(rotation);
		}
	}
	void EnginePhysics::DictateGravity(std::vector<EngineGameObject*>& scene){
		for(EngineGameObject* object:scene){
			if(!object || !object->usesPhysics) continue;
			object->yAcceleration = GRAVITY;
		}
	}
	void EnginePhysics::DictateVelocity(std::vector<EngineGameObject*>& scene, float deltaTime){
		if(deltaTime <= 0.f) return;
		for(EngineGameObject* object:scene){
			if(!object || !object->usesPhysics) continue;
			glm::vec3 velocity = GetVelocity(object);
			glm::vec3 acceleration{object->xAcceleration, object->yAcceleration, object->zAcceleration};
			velocity += acceleration * 0.5f * deltaTime;
			if(object->terminalVelocity > 0.f){
				float maxVelocity = object->terminalVelocity * 0.5f;
				velocity = glm::clamp(velocity, glm::vec3(-maxVelocity), glm::vec3(maxVelocity));
			}
			SetVelocity(object, velocity);
		}
	}
	void EnginePhysics::ApplyVelocity(std::vector<EngineGameObject*>& scene, float deltaTime){
		if(deltaTime <= 0.f) return;
		for(EngineGameObject* object : scene){
			if(!object || !object->usesPhysics) continue;
			object->transform.translation += GetVelocity(object) * deltaTime;
		}
	}
	void EnginePhysics::DictateAngularVelocity(std::vector<EngineGameObject*>& scene, float deltaTime){
		if(deltaTime <= 0.f) return;
		for(EngineGameObject* object : scene){
			if(!object || !object->usesPhysics) continue;
			glm::mat3 inverseInertia = GetWorldInverseInertia(object);
			object->angularAcceleration = inverseInertia * object->torque;
			object->angularVelocity += object->angularAcceleration * deltaTime;
			object->torque = glm::vec3(0.f);
		}
	}
	void EnginePhysics::ApplyAngularVelocity(std::vector<EngineGameObject*>& scene, float deltaTime){
		if(deltaTime <= 0.f) return;
		for(EngineGameObject* object : scene){
			if(!object || !object->usesPhysics) continue;
			float angularSpeed = glm::length(object->angularVelocity);
			if(angularSpeed < 0.000001f) continue;
			glm::quat rotation = glm::quat(object->transform.rotation);
			glm::quat angularStep = glm::angleAxis(angularSpeed * deltaTime, object->angularVelocity / angularSpeed);
			rotation = glm::normalize(angularStep * rotation);
			object->transform.rotation = glm::eulerAngles(rotation);
			object->angularVelocity *= std::exp(-0.15f * deltaTime);
		}
	}
	void EnginePhysics::DealWithPhysicsCollision(EngineGameObject* object, EngineGameObject* collider, glm::vec3 collisionNormal, glm::vec3 collisionLocation, float penetration){
		if(!object || !collider || (!object->usesPhysics && !collider->usesPhysics)) return;
		float normalLengthSquared = glm::dot(collisionNormal, collisionNormal);
		if(normalLengthSquared < 0.000001f) return;
		collisionNormal /= std::sqrt(normalLengthSquared);
		float inverseObjectMass = object->usesPhysics && object->weight > 0.f ? 1.f / object->weight : 0.f;
		float inverseColliderMass = collider->usesPhysics && collider->weight > 0.f ? 1.f / collider->weight : 0.f;
		float inverseMassSum = inverseObjectMass + inverseColliderMass;
		if(inverseMassSum <= 0.f) return;
		glm::vec3 objectOffset = collisionLocation-object->transform.translation;
		glm::vec3 colliderOffset = collisionLocation-collider->transform.translation;
		glm::mat3 objectInverseInertia = object->usesPhysics ? GetWorldInverseInertia(object) : glm::mat3(0.f);
		glm::mat3 colliderInverseInertia = collider->usesPhysics ? GetWorldInverseInertia(collider) : glm::mat3(0.f);
		glm::vec3 objectVelocity = GetVelocity(object) + glm::cross(object->angularVelocity, objectOffset);
		glm::vec3 colliderVelocity = GetVelocity(collider) + glm::cross(collider->angularVelocity, colliderOffset);
		glm::vec3 relativeVelocity = objectVelocity - colliderVelocity;
		float velocityAlongNormal = glm::dot(relativeVelocity, collisionNormal);
		constexpr float POSITIONAL_SLOP = 0.01f;
		constexpr float POSITIONAL_CORRECTION = 0.8f;
		float correctionDepth = std::max(penetration - POSITIONAL_SLOP, 0.f);
		if(correctionDepth > 0.f){
			glm::vec3 correction = collisionNormal * (correctionDepth * POSITIONAL_CORRECTION / inverseMassSum);
			if(inverseObjectMass > 0.f)object->transform.translation += correction * inverseObjectMass;
			if(inverseColliderMass > 0.f)collider->transform.translation -= correction * inverseColliderMass;
		}
		if(velocityAlongNormal >= 0.f) return;
		float restitution = std::clamp(std::min(object->restitution, collider->restitution), 0.f, 1.f);
		if(std::abs(velocityAlongNormal) < 1.f) restitution = 0.f;
		glm::vec3 objectAngularTerm = glm::cross(objectInverseInertia * glm::cross(objectOffset, collisionNormal), objectOffset);
		glm::vec3 colliderAngularTerm = glm::cross(colliderInverseInertia * glm::cross(colliderOffset, collisionNormal), colliderOffset);
		float denominator = inverseMassSum + glm::dot(collisionNormal, objectAngularTerm+colliderAngularTerm);
		if(denominator <= 0.000001f) return;
		float impulseMagnitude =- (1.f + restitution) * velocityAlongNormal / denominator;
		glm::vec3 impulse = impulseMagnitude * collisionNormal;
		if(inverseObjectMass > 0.f){
			SetVelocity(object, GetVelocity(object) + impulse * inverseObjectMass);
			object->angularVelocity += objectInverseInertia * glm::cross(objectOffset, impulse);
		}
		if(inverseColliderMass > 0.f){
			SetVelocity(collider, GetVelocity(collider) - impulse * inverseColliderMass);
			collider->angularVelocity -= colliderInverseInertia * glm::cross(colliderOffset, impulse);
		}
	}
}
