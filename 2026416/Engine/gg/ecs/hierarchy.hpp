#pragma once
#include "../gameBase.h"
#include "entity.h"
#include "entityAdmin.h"
namespace gg { class Commands; }
#include "commands.hpp"

//节点组件
struct Node final {
	std::optional<gg::EntityID> parent;
	std::vector<gg::EntityID> children;
};

/*
* 目的很简单一个hierarchyChanger控制一个实体的组件变换
* 两个功能一个是将实体移动到内部的目标实体的子实体内
* 一个是删除自己的子实体
*/
/*
*
*依旧保留问题, 这里节点为了顺序,所以Node中的子节点是vector,
*但是不需要频繁的改顺序,可以使用稀疏集来代替vector,这样删除就是O1,能替换掉find
*
*/
namespace gg {
	class HierarchyChanger final {
	public:
	    friend class Commands;
		HierarchyChanger(EntityID _entity , WorldAdmin& _worldAdmin) : targetEntity(_entity) , mWorldAdmin(_worldAdmin){}

		~HierarchyChanger(){}

		HierarchyChanger* remove(EntityID entity , std::optional<size_t> idx = std::nullopt){
            mPackagies.push_back(Package(Package::Type::Remove,entity,idx));
			return this;
		}

		HierarchyChanger* shift(EntityID entity , std::optional<size_t> idx = std::nullopt){
            mPackagies.push_back(Package(Package::Type::Shift,entity,idx));
			return this;
		}
	private:

		struct Package {
			enum class Type {
				Shift,
				Remove,
			};
             
			Type type;
			EntityID entity;
			std::optional<size_t> idx;

			Package(Type _type , EntityID _entity , std::optional<size_t> _idx):type(_type),entity(_entity),idx(_idx){}
		};

		HierarchyChanger* doRemove(EntityID _entity , std::optional<size_t> index = std::nullopt){
            //把这个实体从这内部目标实体的节点中删除

			if(!mWorldAdmin.entIsHaveComTs.has(targetEntity)) return this;

			Querier querier(mWorldAdmin);
			if(!querier.isHasComponent<Node>(targetEntity)) return this;

			if (querier.isHasComponent<Node>(_entity)) {
				auto* childNode = querier.getComponent<Node>(_entity);
				childNode->parent = std::nullopt; // 清空父引用
			}

            if(index.has_value()){
               auto* node = querier.getComponent<Node>(targetEntity); //拿到自己的节点
               auto& children = node->children;
			   if(index.value() >= children.size()){
				assertm("成绩doRemove中删除的索引不对",false);
				return this;
			   }
			   children.erase(children.begin() + index.value());

			}else{
              auto* node = querier.getComponent<Node>(targetEntity); //拿到自己的节点
               auto& children = node->children;

			   if( auto fin = std::find(children.begin(),children.end(),_entity);
			       fin != children.end()){
				children.erase(fin);
			   }
			}

        return this;
        }

		HierarchyChanger* doShift(EntityID _entity , std::optional<size_t> index = std::nullopt){
			std::cout << "进入doShift" << std::endl;
            if (_entity == targetEntity) {
               // 禁止自引用
                return this;
            }
			std::cout << "进入doShift 1" << std::endl;
			if(!mWorldAdmin.entIsHaveComTs.has(targetEntity)) return this;
			Querier querier(mWorldAdmin);
			if(!querier.isHasComponent<Node>(targetEntity)) return this;
            
			if (!querier.isHasComponent<Node>(_entity)) { std::cout << "没有" << std::endl; return this; };
			//删除之前的父节点,构建新的父节点.如果它没有节点组件我就给他加一个咋样呢?不行,组件是延迟创键的,立即创键还没写
			std::cout << "进入doShift 2 " << std::endl;
            auto _entityNode = querier.getComponent<Node>(_entity);
			std::cout << "进入doShift 3" << std::endl;
			auto& parent = _entityNode->parent;
			if(parent.has_value()){
			    auto parVal = parent.value();
			    if(querier.isHasComponent<Node>(parVal) ){
				    auto parNode = querier.getComponent<Node>(parVal);
				    auto & parChi = parNode->children;
				    if(auto parChiIndex = std::find(parChi.begin(),parChi.end(),_entity);
					   parChiIndex != parChi.end()){
				       parChi.erase(parChiIndex);
				    }else{
						//真tm跑到这里了
						std::cout << "实体层级树有点问题 , 具体问题在 doShift的时候触发" << std::endl;
					}
			    }
		    }

			parent = targetEntity;//改变父节点
			auto targetNode = querier.getComponent<Node>(targetEntity);
			if(index.has_value()){
				auto& chiVec = targetNode -> children;
				auto si = index.value();
				if(si >= chiVec.size()){
					chiVec.push_back(_entity);
				}else{
				chiVec.insert(chiVec.begin() + index.value(),_entity);
			    }
			}else{
				auto& chiVec = targetNode -> children;
				chiVec.push_back(_entity);
			}
			return this;
		}
		
		HierarchyChanger* Execute(){
            if(!mWorldAdmin.entIsHaveComTs.has(targetEntity)){ 
				assertm("target entity hasing delete",false);
				return this;
			};


			for(auto& pack : mPackagies){
				
				if(pack.type == Package::Type::Remove){
					doRemove(pack.entity,pack.idx);
				}else{
					doShift(pack.entity,pack.idx);
				}

			}
			return this;
		}


		WorldAdmin& mWorldAdmin;
		EntityID targetEntity;

		std::vector<Package> mPackagies;
  
	};
}