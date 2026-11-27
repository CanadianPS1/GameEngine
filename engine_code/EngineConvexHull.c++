
#include "EngineConvexHull.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <utility>
namespace engine{
	namespace{
		struct Cell{
			int64_t x,y,z;
			bool operator==(const Cell& other)const{return x==other.x&&y==other.y&&z==other.z;}
		};
		struct CellHash{
			size_t operator()(const Cell& c)const{
				size_t h=std::hash<int64_t>{}(c.x);
				h^=std::hash<int64_t>{}(c.y)+0x9e3779b9+(h<<6)+(h>>2);
				h^=std::hash<int64_t>{}(c.z)+0x9e3779b9+(h<<6)+(h>>2);
				return h;
			}
		};
		struct Face{
			uint32_t a,b,c;
			glm::vec3 normal;
			float distance;
			std::vector<uint32_t> outside;
		};
		struct Edge{
			uint32_t a,b;
			uint32_t count=1;
		};
		uint64_t EdgeKey(uint32_t a,uint32_t b){
			if(a>b)std::swap(a,b);
			return (static_cast<uint64_t>(a)<<32)|b;
		}
		Face MakeFace(uint32_t a,uint32_t b,uint32_t c,const std::vector<glm::vec3>& points,const glm::vec3& inside,float epsilon){
			Face face{};
			glm::vec3 normal=glm::cross(points[b]-points[a],points[c]-points[a]);
			float length=glm::length(normal);
			if(length<epsilon*epsilon)return face;
			normal/=length;
			if(glm::dot(normal,inside-points[a])>0.f){
				std::swap(b,c);
				normal=-normal;
			}
			face.a=a;
			face.b=b;
			face.c=c;
			face.normal=normal;
			face.distance=glm::dot(normal,points[a]);
			return face;
		}
		float Distance(const Face& face,const glm::vec3& point){
			return glm::dot(face.normal,point)-face.distance;
		}
		std::vector<glm::vec3> RemoveDuplicates(const std::vector<glm::vec3>& input,float epsilon){
			std::vector<glm::vec3> points;
			points.reserve(input.size());
			std::unordered_map<Cell,std::vector<uint32_t>,CellHash> cells;
			cells.reserve(input.size());
			float epsilonSquared=epsilon*epsilon;
			for(const glm::vec3& point:input){
				if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))continue;
				Cell cell{
					static_cast<int64_t>(std::floor(point.x/epsilon)),
					static_cast<int64_t>(std::floor(point.y/epsilon)),
					static_cast<int64_t>(std::floor(point.z/epsilon))
				};
				bool duplicate=false;
				for(int x=-1;x<=1&&!duplicate;x++)
					for(int y=-1;y<=1&&!duplicate;y++)
						for(int z=-1;z<=1&&!duplicate;z++){
							auto it=cells.find({cell.x+x,cell.y+y,cell.z+z});
							if(it==cells.end())continue;
							for(uint32_t index:it->second)
								if(glm::dot(points[index]-point,points[index]-point)<=epsilonSquared){
									duplicate=true;
									break;
								}
						}
				if(duplicate)continue;
				uint32_t index=static_cast<uint32_t>(points.size());
				points.push_back(point);
				cells[cell].push_back(index);
			}
			return points;
		}
	}
	void ConvexHull::Generate(const std::vector<glm::vec3>& input){
		vertices.clear();
		faces.clear();
        adjacency.clear();
		if(input.size()<4)return;
		glm::vec3 minimum(std::numeric_limits<float>::max());
		glm::vec3 maximum(std::numeric_limits<float>::lowest());
		for(const auto& point:input){
			if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))continue;
			minimum=glm::min(minimum,point);
			maximum=glm::max(maximum,point);
		}
		float scale=glm::length(maximum-minimum);
		if(!std::isfinite(scale)||scale<1e-10f)return;
		float epsilon=std::max(scale*1e-6f,1e-8f);
		std::vector<glm::vec3> points=RemoveDuplicates(input,epsilon);
		if(points.size()<4)return;
		uint32_t p0=0,p1=0;
		for(uint32_t i=1;i<points.size();i++){
			if(points[i].x<points[p0].x)p0=i;
			if(points[i].x>points[p1].x)p1=i;
		}
		glm::vec3 line=points[p1]-points[p0];
		float lineLength=glm::length(line);
		if(lineLength<epsilon)return;
		uint32_t p2=p0;
		float maxDistance=0.f;
		for(uint32_t i=0;i<points.size();i++){
			float distance=glm::length(glm::cross(points[i]-points[p0],line))/lineLength;
			if(distance>maxDistance){maxDistance=distance;p2=i;}
		}
		if(maxDistance<epsilon)return;
		glm::vec3 planeNormal=glm::normalize(glm::cross(points[p1]-points[p0],points[p2]-points[p0]));
		uint32_t p3=p0;
		maxDistance=0.f;
		for(uint32_t i=0;i<points.size();i++){
			float distance=std::abs(glm::dot(planeNormal,points[i]-points[p0]));
			if(distance>maxDistance){maxDistance=distance;p3=i;}
		}
		if(maxDistance<epsilon)return;
		glm::vec3 inside=(points[p0]+points[p1]+points[p2]+points[p3])*0.25f;
		std::vector<Face> hull;
		hull.reserve(points.size()*2);
		hull.push_back(MakeFace(p0,p1,p2,points,inside,epsilon));
		hull.push_back(MakeFace(p0,p3,p1,points,inside,epsilon));
		hull.push_back(MakeFace(p1,p3,p2,points,inside,epsilon));
		hull.push_back(MakeFace(p2,p3,p0,points,inside,epsilon));
		for(const auto& face:hull)if(glm::length(face.normal)<0.5f)return;
		std::array<uint32_t,4> initial{p0,p1,p2,p3};
		std::vector<uint8_t> isInitial(points.size(),0);
		for(uint32_t index:initial)isInitial[index]=1;
		for(uint32_t i=0;i<points.size();i++){
			if(isInitial[i])continue;
			float bestDistance=epsilon;
			int bestFace=-1;
			for(uint32_t j=0;j<hull.size();j++){
				float distance=Distance(hull[j],points[i]);
				if(distance>bestDistance){bestDistance=distance;bestFace=static_cast<int>(j);}
			}
			if(bestFace>=0)hull[bestFace].outside.push_back(i);
		}
		std::vector<uint32_t> visible;
		std::vector<uint8_t> isVisible;
		std::vector<uint32_t> reassigned;
		std::vector<uint32_t> stamp(points.size(),0);
		uint32_t currentStamp=0;
		while(true){
			int selectedFace=-1;
			uint32_t eye=0;
			float farthest=epsilon;
			for(uint32_t i=0;i<hull.size();i++)
				for(uint32_t point:hull[i].outside){
					float distance=Distance(hull[i],points[point]);
					if(distance>farthest){farthest=distance;selectedFace=static_cast<int>(i);eye=point;}
				}
			if(selectedFace<0)break;
			visible.clear();
			for(uint32_t i=0;i<hull.size();i++)
				if(Distance(hull[i],points[eye])>epsilon)visible.push_back(i);
			if(visible.empty())break;
			std::unordered_map<uint64_t,Edge> edges;
			edges.reserve(visible.size()*3);
			for(uint32_t index:visible){
				const Face& face=hull[index];
				std::array<std::pair<uint32_t,uint32_t>,3> faceEdges{{
					{face.a,face.b},{face.b,face.c},{face.c,face.a}
				}};
				for(auto [a,b]:faceEdges){
					auto [it,inserted]=edges.try_emplace(EdgeKey(a,b),Edge{a,b,1});
					if(!inserted)it->second.count++;
				}
			}
			reassigned.clear();
			if(++currentStamp==0){
				std::fill(stamp.begin(),stamp.end(),0);
				currentStamp=1;
			}
			for(uint32_t index:visible)
				for(uint32_t point:hull[index].outside){
					if(point==eye||stamp[point]==currentStamp)continue;
					stamp[point]=currentStamp;
					reassigned.push_back(point);
				}
			isVisible.assign(hull.size(),0);
			for(uint32_t index:visible)isVisible[index]=1;
			std::vector<Face> remaining;
			remaining.reserve(hull.size()+edges.size());
			for(uint32_t i=0;i<hull.size();i++)
				if(!isVisible[i])remaining.push_back(std::move(hull[i]));
			std::vector<uint32_t> newFaces;
			newFaces.reserve(edges.size());
			for(const auto& [key,edge]:edges){
				if(edge.count!=1)continue;
				Face face=MakeFace(edge.b,edge.a,eye,points,inside,epsilon);
				if(glm::length(face.normal)<0.5f)continue;
				newFaces.push_back(static_cast<uint32_t>(remaining.size()));
				remaining.push_back(std::move(face));
			}
			if(newFaces.empty())break;
			for(uint32_t point:reassigned){
				float bestDistance=epsilon;
				int bestFace=-1;
				for(uint32_t index:newFaces){
					float distance=Distance(remaining[index],points[point]);
					if(distance>bestDistance){bestDistance=distance;bestFace=static_cast<int>(index);}
				}
				if(bestFace>=0)remaining[bestFace].outside.push_back(point);
			}
			hull=std::move(remaining);
		}
        adjacency.resize(vertices.size());
        for(const auto& face:faces){
            auto addEdge=[&](uint32_t a,uint32_t b){
                adjacency[a].push_back(b);
                adjacency[b].push_back(a);
            };
            addEdge(face.a,face.b);
            addEdge(face.b,face.c);
            addEdge(face.c,face.a);
        }
        for(auto& neighbors:adjacency){
            std::sort(neighbors.begin(),neighbors.end());
            neighbors.erase(std::unique(neighbors.begin(),neighbors.end()),neighbors.end());
        }
		std::vector<uint32_t> remap(points.size(),UINT32_MAX);
		for(const auto& face:hull)
			for(uint32_t index:{face.a,face.b,face.c})
				if(remap[index]==UINT32_MAX){
					remap[index]=static_cast<uint32_t>(vertices.size());
					vertices.push_back(points[index]);
				}
		faces.reserve(hull.size());
		for(const auto& face:hull)faces.push_back({remap[face.a],remap[face.b],remap[face.c],face.normal});
	}
}
