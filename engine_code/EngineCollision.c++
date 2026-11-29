#include <algorithm>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <future>
#include <iterator>
#include <limits>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "EngineCollision.hpp"
#include "EnginePhysics.hpp"
namespace engine{
	std::unordered_map<EngineGameObject*, std::function<void(EngineGameObject*, EngineGameObject*)>> EngineCollision::CollisionMethods;
	namespace{
		constexpr float EPSILON = 0.000001f;
		constexpr float NORMAL_EPSILON = 0.99999f;
		constexpr float EDGE_SIGN_EPSILON = 0.00001f;
		constexpr float SLEEP_DISTANCE = 0.001f;
		constexpr float SLEEP_TIME = 0.5f;
		struct Bounds{
			glm::vec3 min, max;
		};
		struct AxisKey{
			int32_t x, y, z;
			bool operator== (const AxisKey& other)const{return x == other.x && y == other.y && z == other.z;}
		};
		struct AxisHash{
			size_t operator()(const AxisKey& a)const{
				size_t h = std::hash<int32_t>{}(a.x);
				h ^= std::hash<int32_t>{}(a.y) + 0x9e3779b9 + (h<<6) + (h>>2);
				h ^= std::hash<int32_t>{}(a.z) + 0x9e3779b9 + (h<<6) + (h>>2);
				return h;
			}
		};
		struct EdgeData{
			uint32_t a, b;
			glm::vec3 normalA, normalB;
			uint32_t count = 1;
		};
		struct WorldEdge{
			glm::vec3 direction;
			glm::vec3 normalA, normalB;
			bool hasAdjacentNormals = false;
		};
		struct WorldPrimitive{
			std::vector<glm::vec3> vertices;
			std::vector<WorldEdge> edges;
			std::vector<glm::vec3> normals;
			std::vector<std::vector<uint32_t>> adjacency;
			Bounds bounds;
		};
		struct WorldObject{
			std::vector<WorldPrimitive> primitives;
		};
		struct SleepState{
			bool sleeping = false;
			float sleepTimer = 0.f;
			glm::vec3 lastPosition{0.f};
			bool initialized = false;
		};
		struct TransformSnapshot{
			const EngineModel* model = nullptr;
			glm::vec3 translation{0.f};
			glm::vec3 rotation{0.f};
			glm::vec3 scale{1.f};
		};
		std::unordered_map<const EngineGameObject*, WorldObject> frameCache;
		std::unordered_map<const EngineGameObject*, TransformSnapshot> transformCache;
		std::unordered_map<const EngineGameObject*, SleepState> sleepStates;
		auto lastSleepUpdate = std::chrono::steady_clock::now();
		bool TransformChanged(const EngineGameObject* object, const TransformSnapshot& previous){
			return previous.model != object->model.get() ||
				previous.translation != object->transform.translation ||
				previous.rotation != object->transform.rotation ||
				previous.scale != object->transform.scale;
		}
		void WakeObject(const EngineGameObject* object){
			if(!object || !object->usesPhysics) return;
			auto& state = sleepStates[object];
			state.sleeping = false;
			state.sleepTimer = 0.f;
			state.lastPosition = object->transform.translation;
			state.initialized = true;
		}
		bool IsInactive(const EngineGameObject* object){
			if(!object || !object->usesPhysics) return true;
			auto it = sleepStates.find(object);
			return it != sleepStates.end() && it->second.sleeping;
		}
		void UpdateSleepStates(const std::vector<std::pair<EngineGameObject*, EngineGameObject*>>& pairs){
			auto now = std::chrono::steady_clock::now();
			float deltaTime = std::chrono::duration<float>(now - lastSleepUpdate).count();
			lastSleepUpdate = now;
			deltaTime = std::clamp(deltaTime, 0.f, 0.1f);
			std::unordered_set<EngineGameObject*> updated;
			for(const auto& [object, collider] : pairs){
				for(EngineGameObject* current : {object, collider}){
					if(!current || !updated.insert(current).second) continue;
					if(!current->usesPhysics){
						sleepStates.erase(current);
						continue;
					}
					auto& state = sleepStates[current];
					glm::vec3 position = current->transform.translation;
					if(!state.initialized){
						state.lastPosition = position;
						state.initialized = true;
					}
					float movement = glm::length(position - state.lastPosition);
					if(state.sleeping && movement > SLEEP_DISTANCE){
						state.sleeping = false;
						state.sleepTimer = 0.f;
					}
					if(state.sleeping){
						current->xVelocity = 0.f;
						current->yVelocity = 0.f;
						current->zVelocity = 0.f;
						state.lastPosition = position;
						continue;
					}
					if(movement <= SLEEP_DISTANCE){
						state.sleepTimer += deltaTime;
						if(state.sleepTimer >= SLEEP_TIME){
							state.sleeping = true;
							current->xVelocity = 0.f;
							current->yVelocity = 0.f;
							current->zVelocity = 0.f;
						}
					}else state.sleepTimer = 0.f;
					state.lastPosition = position;
				}
			}
		}
		uint64_t EdgeKey(uint32_t a, uint32_t b){
			if(a > b)std::swap(a, b);
			return (static_cast<uint64_t>(a) << 32) | b;
		}
		Bounds GetBounds(const std::vector<glm::vec3>& vertices){
			Bounds bounds{vertices[0], vertices[0]};
			for(size_t i = 1; i < vertices.size(); i++){
				bounds.min = glm::min(bounds.min, vertices[i]);
				bounds.max = glm::max(bounds.max, vertices[i]);
			}
			return bounds;
		}
		bool Overlaps(const Bounds& a, const Bounds& b){
			return a.min.x <= b.max.x + EPSILON && a.max.x + EPSILON >= b.min.x &&
				a.min.y <= b.max.y + EPSILON && a.max.y + EPSILON >= b.min.y &&
				a.min.z <= b.max.z + EPSILON && a.max.z + EPSILON >= b.min.z;
		}
		std::vector<glm::vec3> TransformVertices(const std::vector<glm::vec3>& vertices, const glm::mat4& matrix){
			std::vector<glm::vec3> result;
			result.reserve(vertices.size());
			for(const auto& vertex : vertices) result.emplace_back(matrix * glm::vec4(vertex, 1.f));
			return result;
		}
		std::vector<WorldEdge> GetBoundaryEdges(const ConvexHull& hull, const glm::mat4& matrix, const glm::mat3& normalMatrix){
			std::unordered_map<uint64_t, EdgeData> edges;
			edges.reserve(hull.faces.size() * 3);
			for(const auto& face : hull.faces){
				uint32_t indices[3][2] = {{face.a, face.b}, {face.b, face.c}, {face.c, face.a}};
				for(const auto& edge : indices){
					uint64_t key = EdgeKey(edge[0], edge[1]);
					auto [it, inserted] = edges.try_emplace(key, EdgeData{edge[0], edge[1], face.normal, glm::vec3(0.f), 1});
					if(!inserted){
						if(it->second.count == 1) it->second.normalB = face.normal;
						it->second.count++;
					}
				}
			}
			glm::mat3 transform(matrix);
			std::vector<WorldEdge> result;
			result.reserve(edges.size());
			for(const auto& [key, edge] : edges){
				bool hasAdjacentNormals = edge.count == 2;
				if(hasAdjacentNormals && std::abs(glm::dot(edge.normalA, edge.normalB)) >= NORMAL_EPSILON) continue;
				glm::vec3 direction = transform * (hull.vertices[edge.b] - hull.vertices[edge.a]);
				float lengthSquared = glm::dot(direction, direction);
				if(lengthSquared < EPSILON * EPSILON) continue;
				direction *= glm::inversesqrt(lengthSquared);
				glm::vec3 normalA(0.f), normalB(0.f);
				if(hasAdjacentNormals){
					normalA = normalMatrix * edge.normalA;
					normalB = normalMatrix * edge.normalB;
					float normalALength = glm::dot(normalA, normalA);
					float normalBLength = glm::dot(normalB, normalB);
					if(normalALength < EPSILON * EPSILON || normalBLength < EPSILON * EPSILON) hasAdjacentNormals = false;
					else{
						normalA *= glm::inversesqrt(normalALength);
						normalB *= glm::inversesqrt(normalBLength);
					}
				}
				result.push_back({direction, normalA, normalB, hasAdjacentNormals});
			}
			return result;
		}
		glm::vec3 GetSupportPoint(const std::vector<glm::vec3>& vertices, const glm::vec3& direction){
			float best = glm::dot(vertices.front(), direction);
			for(const auto& vertex : vertices)
				best = std::max(best, glm::dot(vertex, direction));
			constexpr float CONTACT_TOLERANCE = 0.01f;
			glm::vec3 result(0.f);
			unsigned count = 0;
			for(const auto& vertex : vertices){
				if(best - glm::dot(vertex, direction) <= CONTACT_TOLERANCE){
					result += vertex;
					count++;
				}
			}
			return count > 0 ? result / static_cast<float>(count) : vertices.front();
		}
	}
	std::vector<CollisionResult> EngineCollision::CheckCollisionsParallel(const std::vector<std::pair<EngineGameObject*, EngineGameObject*>>& pairs, unsigned maxDepth){
		if(pairs.empty()) return {};
		UpdateSleepStates(pairs);
		if(maxDepth == 0){
			unsigned threads = std::max(1u, std::thread::hardware_concurrency());
			while((1u << maxDepth) < threads && maxDepth < 20) maxDepth++;
		}
		auto checkRange=[&](auto&& self, size_t begin, size_t end, unsigned depth)->std::vector<CollisionResult>{
			std::vector<CollisionResult> results;
			if(end - begin <= 8 || depth == 0){
				for(size_t i = begin; i < end; i++){
					auto collision = CheckCollision(pairs[i].first, pairs[i].second);
					if(collision) results.push_back({pairs[i].first, pairs[i].second, *collision});
				}
				return results;
			}
			size_t middle = begin + (end - begin) / 2;
			auto future = std::async(std::launch::async, [&self, begin, middle, depth]{
				return self(self, begin, middle, depth - 1);
			});
			auto right = self(self, middle, end, depth - 1);
			auto left = future.get();
			left.insert(left.end(), std::make_move_iterator(right.begin()), std::make_move_iterator(right.end()));
			return left;
		};
		auto results = checkRange(checkRange, 0, pairs.size(), maxDepth);
		for(const auto& result : results){
			if(result.object->usesPhysics&&!IsInactive(result.collider))WakeObject(result.object);
			if(result.collider->usesPhysics&&!IsInactive(result.object))WakeObject(result.collider);
		}
		return results;
	}
	void EngineCollision::PrepareFrame(const std::vector<EngineGameObject*>& objects){
		std::unordered_set<const EngineGameObject*> activeObjects;
		activeObjects.reserve(objects.size());
		frameCache.reserve(objects.size());
		transformCache.reserve(objects.size());
		for(const auto* object:objects){
			if(!object || !object->model){
				if(object){
					frameCache.erase(object);
					transformCache.erase(object);
				}
				continue;
			}
			activeObjects.insert(object);
			auto snapshotIt = transformCache.find(object);
			if(snapshotIt != transformCache.end() && !TransformChanged(object, snapshotIt->second)) continue;
			glm::mat4 matrix = object->transform.mat4();
			glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(matrix)));
			WorldObject worldObject;
			worldObject.primitives.reserve(object->model->primitives.size());
			for(const auto& primitive : object->model->primitives){
				const auto& hull = primitive.convexHull;
				if(hull.vertices.size() < 4 || hull.faces.empty() || hull.adjacency.size() != hull.vertices.size()) continue;
				WorldPrimitive world;
				world.vertices = TransformVertices(hull.vertices, matrix);
				world.adjacency = hull.adjacency;
				world.bounds = GetBounds(world.vertices);
				world.edges = GetBoundaryEdges(hull, matrix, normalMatrix);
				world.normals.reserve(hull.faces.size());
				for(const auto& face : hull.faces){
					glm::vec3 normal = normalMatrix * face.normal;
					float lengthSquared = glm::dot(normal, normal);
					if(lengthSquared > EPSILON * EPSILON) world.normals.push_back(normal * glm::inversesqrt(lengthSquared));
				}
				worldObject.primitives.push_back(std::move(world));
			}
			frameCache.insert_or_assign(object, std::move(worldObject));
			transformCache.insert_or_assign(object, TransformSnapshot{
				object->model.get(), 
				object->transform.translation, 
				object->transform.rotation, 
				object->transform.scale
			});
		}
		for(auto it = frameCache.begin(); it != frameCache.end();){
			if(activeObjects.find(it->first) == activeObjects.end()) it = frameCache.erase(it);
			else it++;
		}
		for(auto it = transformCache.begin(); it != transformCache.end();){
			if(activeObjects.find(it->first) == activeObjects.end()) it = transformCache.erase(it);
			else it++;
		}
	}
	void EngineCollision::Project(const std::vector<glm::vec3>& vertices, const std::vector<std::vector<uint32_t>>& adjacency, const glm::vec3& axis, float& min, float& max){
		auto support = [&](const glm::vec3& direction){
			uint32_t current = 0;
			float best = glm::dot(vertices[current], direction);
			while(true){
				uint32_t next = current;
				float nextBest = best;
				for(uint32_t neighbor : adjacency[current]){
					float projection = glm::dot(vertices[neighbor], direction);
					if(projection > nextBest){
						nextBest = projection;
						next = neighbor;
					}
				}
				if(next == current)break;
				current = next;
				best = nextBest;
			}
			return best;
		};
		max = support(axis);
		min = -support(-axis);
	}
	std::optional<CollisionData> EngineCollision::CheckCollision(const EngineGameObject* object, const EngineGameObject* collider){
		if(!object || !collider || object == collider) return std::nullopt;
		if(IsInactive(object) && IsInactive(collider)) return std::nullopt;
		auto objectIt = frameCache.find(object);
		auto colliderIt = frameCache.find(collider);
		if(objectIt == frameCache.end() || colliderIt == frameCache.end()) return std::nullopt;
		glm::vec3 objectPosition = glm::vec3(object->transform.mat4()[3]);
		glm::vec3 colliderPosition = glm::vec3(collider->transform.mat4()[3]);
		if(glm::dot(objectPosition - colliderPosition, objectPosition - colliderPosition) > MAX_COLLISION_DISTANCE*MAX_COLLISION_DISTANCE) return std::nullopt;
		for(const auto& objectPrimitive : objectIt->second.primitives){
			for(const auto& colliderPrimitive : colliderIt->second.primitives){
				if(!Overlaps(objectPrimitive.bounds, colliderPrimitive.bounds)) continue;
				float minimumOverlap = std::numeric_limits<float>::max();
				glm::vec3 collisionNormal{0.f};
				std::unordered_set<AxisKey, AxisHash> seen;
				seen.reserve(objectPrimitive.normals.size() + colliderPrimitive.normals.size());
				uint32_t objectMaxIndex = 0, objectMinIndex = 0;
				uint32_t colliderMaxIndex = 0, colliderMinIndex = 0;
				auto projectCached = [&](const std::vector<glm::vec3>& vertices, const std::vector<std::vector<uint32_t>>& adjacency, const glm::vec3& axis, uint32_t& maxIndex, uint32_t& minIndex, float& min, float& max){
					auto support = [&](const glm::vec3& direction, uint32_t& current){
						float best = glm::dot(vertices[current], direction);
						while(true){
							uint32_t next = current;
							float nextBest = best;
							for(uint32_t neighbor : adjacency[current]){
								float projection = glm::dot(vertices[neighbor], direction);
								if(projection > nextBest){
									nextBest = projection;
									next = neighbor;
								}
							}
							if(next == current)break;
							current = next;
							best = nextBest;
						}
						return best;
					};
					max = support(axis, maxIndex);
					min = -support(-axis, minIndex);
				};
				auto testAxis = [&](const glm::vec3& rawAxis)->bool{
					float lengthSquared = glm::dot(rawAxis, rawAxis);
					if(lengthSquared < EPSILON * EPSILON) return true;
					glm::vec3 axis = rawAxis * glm::inversesqrt(lengthSquared);
					if(axis.x < -EPSILON || (std::abs(axis.x) < EPSILON && axis.y < -EPSILON) || (std::abs(axis.x) < EPSILON && std::abs(axis.y) < EPSILON && axis.z < 0.f)) axis = -axis;
					AxisKey key{
						static_cast<int32_t>(std::round(axis.x * 10000.f)), 
						static_cast<int32_t>(std::round(axis.y * 10000.f)), 
						static_cast<int32_t>(std::round(axis.z * 10000.f))
					};
					if(!seen.insert(key).second) return true;
					float objectMin, objectMax, colliderMin, colliderMax;
					projectCached(objectPrimitive.vertices, objectPrimitive.adjacency, axis, objectMaxIndex, objectMinIndex, objectMin, objectMax);
					projectCached(colliderPrimitive.vertices, colliderPrimitive.adjacency, axis, colliderMaxIndex, colliderMinIndex, colliderMin, colliderMax);
					float overlap = std::min(objectMax, colliderMax) - std::max(objectMin, colliderMin);
					if(overlap < -EPSILON) return false;
					if(overlap < minimumOverlap){
						minimumOverlap = overlap;
						collisionNormal = glm::dot(axis, objectPosition - colliderPosition) < 0.f ? -axis : axis;
					}
					return true;
				};
				bool separated = false;
				for(const auto& normal : objectPrimitive.normals)
					if(!testAxis(normal)){
						separated = true;
						break;
					}
				if(separated) continue;
				for(const auto& normal : colliderPrimitive.normals)
					if(!testAxis(normal)){
						separated = true;
						break;
					}
				if(separated) continue;
				for(const auto& objectEdge : objectPrimitive.edges){
					for(const auto& colliderEdge : colliderPrimitive.edges){
						glm::vec3 rawAxis = glm::cross(objectEdge.direction, colliderEdge.direction);
						float axisLengthSquared = glm::dot(rawAxis, rawAxis);
						if(axisLengthSquared < EPSILON * EPSILON) continue;
						if(objectEdge.hasAdjacentNormals && colliderEdge.hasAdjacentNormals){
							float signEpsilon = EDGE_SIGN_EPSILON * std::sqrt(axisLengthSquared);
							float a1 = glm::dot(objectEdge.normalA, rawAxis);
							float a2 = glm::dot(objectEdge.normalB, rawAxis);
							float b1 = glm::dot(colliderEdge.normalA, rawAxis);
							float b2 = glm::dot(colliderEdge.normalB, rawAxis);
							bool aPositive = a1 >= -signEpsilon && a2 >= -signEpsilon;
							bool aNegative = a1 <= signEpsilon && a2 <= signEpsilon;
							bool bPositive = b1 >= -signEpsilon && b2 >= -signEpsilon;
							bool bNegative = b1 <= signEpsilon && b2 <= signEpsilon;
							if(!((aPositive&&bNegative) || (aNegative && bPositive))) continue;
						}
						if(!testAxis(rawAxis)){
							separated = true;
							break;
						}
					}
					if(separated) break;
				}
				if(separated || minimumOverlap == std::numeric_limits<float>::max()) continue;
				glm::vec3 objectContact = GetSupportPoint(objectPrimitive.vertices, -collisionNormal);
				glm::vec3 colliderContact = GetSupportPoint(colliderPrimitive.vertices, collisionNormal);
				return CollisionData{
					(objectContact + colliderContact) * 0.5f, 
					collisionNormal, 
					minimumOverlap
				};
			}
		}
		return std::nullopt;
	}
	void EngineCollision::DealWithCollision(EngineGameObject* object, EngineGameObject* collider, const CollisionData& collision){
		if(!object || !collider) return;
		auto it = CollisionMethods.find(object);
		if(it != CollisionMethods.end() && it->second) it->second(object, collider);
		if(object->usesPhysics || collider->usesPhysics)
			EnginePhysics::DealWithPhysicsCollision(object, collider, collision.normal, collision.location, collision.penetration);
	}
	void EngineCollision::SetCollisionMethod(EngineGameObject* object, std::function<void(EngineGameObject*, EngineGameObject*)> function){
		if(!object) return;
		CollisionMethods.insert_or_assign(object, std::move(function));
	}
	glm::vec3 EngineCollision::GetCollisionNormal(EngineGameObject* object, EngineGameObject* collider){
		if(!object || !collider) return glm::vec3(0.f);
		glm::vec3 direction = object->transform.translation-collider->transform.translation;
		float lengthSquared = glm::dot(direction, direction);
		if(lengthSquared < 0.000001f) return glm::vec3(0.f);
		return direction / std::sqrt(lengthSquared);
	}
}
