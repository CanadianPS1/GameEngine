
#include "EngineCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <future>
#include <iterator>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace engine{
	std::unordered_map<EngineGameObject*, std::function<void(EngineGameObject*, EngineGameObject*)>> EngineCollision::CollisionMethods;
	namespace{
		constexpr float EPSILON=0.000001f;
		constexpr float NORMAL_EPSILON=0.99999f;
		struct Bounds{
			glm::vec3 min, max;
		};
		struct AxisKey{
			int32_t x, y, z;
			bool operator==(const AxisKey& other)const{return x==other.x&&y==other.y&&z==other.z;}
		};
		struct AxisHash{
			size_t operator()(const AxisKey& a)const{
				size_t h=std::hash<int32_t>{}(a.x);
				h^=std::hash<int32_t>{}(a.y)+0x9e3779b9+(h<<6)+(h>>2);
				h^=std::hash<int32_t>{}(a.z)+0x9e3779b9+(h<<6)+(h>>2);
				return h;
			}
		};
		struct EdgeData{
			uint32_t a, b;
			glm::vec3 normal;
			uint32_t count=1;
			bool boundary=false;
		};
		struct WorldPrimitive{
			std::vector<glm::vec3> vertices;
			std::vector<glm::vec3> edges;
			std::vector<glm::vec3> normals;
			std::vector<std::vector<uint32_t>> adjacency;
			Bounds bounds;
		};
		struct WorldObject{
			std::vector<WorldPrimitive> primitives;
		};
		std::unordered_map<const EngineGameObject*, WorldObject> frameCache;
		uint64_t EdgeKey(uint32_t a, uint32_t b){
			if(a>b)std::swap(a, b);
			return (static_cast<uint64_t>(a)<<32)|b;
		}
		bool AddAxis(std::vector<glm::vec3>& axes, std::unordered_set<AxisKey, AxisHash>& seen, const glm::vec3& axis){
			float length=glm::length(axis);
			if(length<EPSILON)return false;
			glm::vec3 n=axis/length;
			if(n.x<-EPSILON||(std::abs(n.x)<EPSILON&&n.y<-EPSILON)||(std::abs(n.x)<EPSILON&&std::abs(n.y)<EPSILON&&n.z<0.f))n=-n;
			AxisKey key{
				static_cast<int32_t>(std::round(n.x*10000.f)), 
				static_cast<int32_t>(std::round(n.y*10000.f)), 
				static_cast<int32_t>(std::round(n.z*10000.f))
			};
			if(!seen.insert(key).second)return false;
			axes.push_back(n);
			return true;
		}
		Bounds GetBounds(const std::vector<glm::vec3>& vertices){
			Bounds bounds{vertices[0], vertices[0]};
			for(size_t i=1;i<vertices.size();i++){
				bounds.min=glm::min(bounds.min, vertices[i]);
				bounds.max=glm::max(bounds.max, vertices[i]);
			}
			return bounds;
		}
		bool Overlaps(const Bounds& a, const Bounds& b){
			return a.min.x<=b.max.x+EPSILON&&a.max.x+EPSILON>=b.min.x&&
				a.min.y<=b.max.y+EPSILON&&a.max.y+EPSILON>=b.min.y&&
				a.min.z<=b.max.z+EPSILON&&a.max.z+EPSILON>=b.min.z;
		}
		std::vector<glm::vec3> TransformVertices(const std::vector<glm::vec3>& vertices, const glm::mat4& matrix){
			std::vector<glm::vec3> result;
			result.reserve(vertices.size());
			for(const auto& vertex:vertices)result.emplace_back(matrix*glm::vec4(vertex, 1.f));
			return result;
		}
		std::vector<glm::vec3> GetBoundaryEdges(const ConvexHull& hull, const glm::mat4& matrix){
			std::unordered_map<uint64_t, EdgeData> edges;
			edges.reserve(hull.faces.size()*3);
			for(const auto& face:hull.faces){
				uint32_t indices[3][2]={{face.a, face.b}, {face.b, face.c}, {face.c, face.a}};
				for(const auto& edge:indices){
					uint64_t key=EdgeKey(edge[0], edge[1]);
					auto [it, inserted]=edges.try_emplace(key, EdgeData{edge[0], edge[1], face.normal, 1, false});
					if(!inserted){
						it->second.count++;
						if(std::abs(glm::dot(it->second.normal, face.normal))<NORMAL_EPSILON)it->second.boundary=true;
					}
				}
			}
			glm::mat3 transform(matrix);
			std::vector<glm::vec3> result;
			result.reserve(edges.size());
			for(const auto& [key, edge]:edges){
				if(edge.count==1||edge.boundary){
					glm::vec3 direction=transform*(hull.vertices[edge.b]-hull.vertices[edge.a]);
					if(glm::length(direction)>EPSILON)result.push_back(direction);
				}
			}
			return result;
		}
	}
	std::vector<std::pair<EngineGameObject*, EngineGameObject*>> EngineCollision::CheckCollisionsParallel(const std::vector<std::pair<EngineGameObject*, EngineGameObject*>>& pairs, unsigned maxDepth){
		if(pairs.empty())return {};
		if(maxDepth==0){
			unsigned threads=std::max(1u, std::thread::hardware_concurrency());
			while((1u<<maxDepth)<threads&&maxDepth<20)maxDepth++;
		}
		auto checkRange=[&](auto&& self, size_t begin, size_t end, unsigned depth)->std::vector<std::pair<EngineGameObject*, EngineGameObject*>>{
			std::vector<std::pair<EngineGameObject*, EngineGameObject*>> results;
			if(end-begin<=8||depth==0){
				for(size_t i=begin;i<end;i++)
					if(CheckCollision(pairs[i].first, pairs[i].second))results.push_back(pairs[i]);
				return results;
			}
			size_t middle=begin+(end-begin)/2;
			auto future=std::async(std::launch::async, [&self, begin, middle, depth]{
				return self(self, begin, middle, depth-1);
			});
			auto right=self(self, middle, end, depth-1);
			auto left=future.get();
			left.insert(left.end(), std::make_move_iterator(right.begin()), std::make_move_iterator(right.end()));
			return left;
		};
		return checkRange(checkRange, 0, pairs.size(), maxDepth);
	}
	void EngineCollision::PrepareFrame(const std::vector<EngineGameObject*>& objects){
		frameCache.clear();
		frameCache.reserve(objects.size());
		for(const auto* object:objects){
			if(!object||!object->model)continue;
			glm::mat4 matrix=object->transform.mat4();
			glm::mat3 normalMatrix=glm::transpose(glm::inverse(glm::mat3(matrix)));
			WorldObject worldObject;
			worldObject.primitives.reserve(object->model->primitives.size());
			for(const auto& primitive:object->model->primitives){
				const auto& hull=primitive.convexHull;
				if(hull.vertices.size()<4||hull.faces.empty()||hull.adjacency.size()!=hull.vertices.size())continue;
				WorldPrimitive world;
				world.vertices=TransformVertices(hull.vertices, matrix);
				world.adjacency=hull.adjacency;
				world.bounds=GetBounds(world.vertices);
				world.edges=GetBoundaryEdges(hull, matrix);
				world.normals.reserve(hull.faces.size());
				for(const auto& face:hull.faces)world.normals.push_back(normalMatrix*face.normal);
				worldObject.primitives.push_back(std::move(world));
			}
			frameCache.emplace(object, std::move(worldObject));
		}
	}
	void EngineCollision::Project(const std::vector<glm::vec3>& vertices, const std::vector<std::vector<uint32_t>>& adjacency, const glm::vec3& axis, float& min, float& max){
		auto support=[&](const glm::vec3& direction){
			uint32_t current=0;
			float best=glm::dot(vertices[current], direction);
			while(true){
				uint32_t next=current;
				float nextBest=best;
				for(uint32_t neighbor:adjacency[current]){
					float projection=glm::dot(vertices[neighbor], direction);
					if(projection>nextBest){
						nextBest=projection;
						next=neighbor;
					}
				}
				if(next==current)break;
				current=next;
				best=nextBest;
			}
			return best;
		};
		max=support(axis);
		min=-support(-axis);
	}
	bool EngineCollision::CheckCollision(const EngineGameObject* object, const EngineGameObject* collider){
		if(!object||!collider||object==collider)return false;
		auto objectIt=frameCache.find(object);
		auto colliderIt=frameCache.find(collider);
		if(objectIt==frameCache.end()||colliderIt==frameCache.end())return false;
		glm::vec3 objectPosition=glm::vec3(object->transform.mat4()[3]);
		glm::vec3 colliderPosition=glm::vec3(collider->transform.mat4()[3]);
		if(glm::dot(objectPosition-colliderPosition, objectPosition-colliderPosition)>MAX_COLLISION_DISTANCE*MAX_COLLISION_DISTANCE)return false;
		for(const auto& objectPrimitive:objectIt->second.primitives){
			for(const auto& colliderPrimitive:colliderIt->second.primitives){
				if(!Overlaps(objectPrimitive.bounds, colliderPrimitive.bounds))continue;
				std::vector<glm::vec3> axes;
				std::unordered_set<AxisKey, AxisHash> seen;
				axes.reserve(objectPrimitive.normals.size()+colliderPrimitive.normals.size()+objectPrimitive.edges.size()*colliderPrimitive.edges.size());
				seen.reserve(axes.capacity());
				for(const auto& normal:objectPrimitive.normals)::engine::AddAxis(axes, seen, normal);
				for(const auto& normal:colliderPrimitive.normals)::engine::AddAxis(axes, seen, normal);
				for(const auto& objectEdge:objectPrimitive.edges)
					for(const auto& colliderEdge:colliderPrimitive.edges)
						::engine::AddAxis(axes, seen, glm::cross(objectEdge, colliderEdge));
				bool separated=false;
				for(const auto& axis:axes){
					float objectMin, objectMax, colliderMin, colliderMax;
					Project(objectPrimitive.vertices, objectPrimitive.adjacency, axis, objectMin, objectMax);
					Project(colliderPrimitive.vertices, colliderPrimitive.adjacency, axis, colliderMin, colliderMax);
					if(objectMax<colliderMin-EPSILON||colliderMax<objectMin-EPSILON){
						separated=true;
						break;
					}
				}
				if(!separated)return true;
			}
		}
		return false;
	}
	void EngineCollision::DealWithCollision(EngineGameObject* object, EngineGameObject* collider){
		if(!object) return;
		auto it=CollisionMethods.find(object);
		if(it==CollisionMethods.end()||!it->second) return;
		it->second(object, collider);
	}
	void EngineCollision::SetCollisionMethod(EngineGameObject* object, std::function<void(EngineGameObject*, EngineGameObject*)> function){
		if(!object) return;
		CollisionMethods.insert_or_assign(object, std::move(function));
	}
}
