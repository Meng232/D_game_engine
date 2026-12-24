#include "entityAdmin.h"
#include "commands.hpp"
#include "hierarchy.hpp"
#include "querier.hpp"
#include "events.hpp"
#include "resource.hpp"

namespace gg {

    WorldAdmin::WorldAdmin(){
        //恶心死我了直接new吧
        querier = new Querier(*this);
        command = new Commands(*this);

        events = Events::getInstance();

        recource = new Resources(*this);
    }

	WorldAdmin::~WorldAdmin() {
        mComponentMap.clear();
        mSingleComponents.clear();
        entIsHaveComTs.clear();
        mHasNodeEntityCacheVec.clear();
        mUpdateSystems.clear();
        mHierarchyUpdateSustems.clear();
        mStartUpSystems.clear();

        auto singles = mSingleComponents.getDense();
        for (auto& single : *singles) {
            single.deleteFunc(single.mSingleComponent);
        }


        delete querier;
        delete command;
        delete events;
        delete recource;
    }

    void WorldAdmin::startUpdata() {
        //跟新初始系统

        mCacheEntities.clear();
        mCacheRemoveEntities.clear();
        mFrameCacheComMap.clear();

        for (auto system : mStartUpSystems) {
            Commands cmd(*this);
            system(cmd,*this);
            
            cmd.Execute(); //延迟创键

            mCmdList.emplace_back(std::move(cmd));
        }
        this->command->Execute();
    }

    void WorldAdmin::update() { //每一帧更新

        for (auto system : mUpdateSystems) {
            Commands command(*this);
            system(command, *this);
            mCmdList.emplace_back(std::move(command));
        }

        if (!mHierarchyUpdateSustems.empty()) {
            mHasNodeEntityCacheVec = getHasNodeEntities(); //直接用自己的
            for (auto system : mHierarchyUpdateSustems) {
                //调用一个特殊递归函数
                for (auto entity : mHasNodeEntityCacheVec) {
                    doHierarchySystem(mCmdList, std::nullopt, entity, system);
                }

            }
        }

        events->Execute();

        //Events::getInstance()->Execute(); //外界单例事件处理

        /*
        *  2026年3月12更新,在这里收集全部变更的实体
        */

        mCacheEntities.clear();
        mCacheRemoveEntities.clear();
        mFrameCacheComMap.clear();

        for (auto& cmd : mCmdList) {
            auto cacheCEnt = cmd.getCmdEntities();

            mCacheEntities.insert(mCacheEntities.end(), cacheCEnt.begin(), cacheCEnt.end());

            std::vector<ComponentID> coms;
            for (auto ent : cacheCEnt) {
                coms = cmd.getCmdComponent(ent);
                for (auto com : coms) {
                    mFrameCacheComMap[com].insert(ent);
                }
            }
            

            auto cacheREnt = cmd.getCmdRemoveEntities();
            mCacheRemoveEntities.insert(mCacheRemoveEntities.end(), cacheREnt.begin(), cacheREnt.end());

            cmd.Execute();
            cmd.clearChangeEntData();
        }

        auto cacheCEnt = this->command->getCmdEntities();
        mCacheEntities.insert(mCacheEntities.end(), cacheCEnt.begin(), cacheCEnt.end());
        std::vector<ComponentID> coms;
        for (const auto& ent : cacheCEnt) {
            coms = this->command->getCmdComponent(ent);
                for (auto com : coms) {
                    mFrameCacheComMap[com].insert(ent);
                }
        }
        auto cacheREnt = this->command->getCmdRemoveEntities();
        mCacheRemoveEntities.insert(mCacheRemoveEntities.end(), cacheREnt.begin(), cacheREnt.end());

        this->command->Execute();
        this->command->clearChangeEntData();

        mCmdList.clear();
    }


    std::vector<EntityID> WorldAdmin::getHasNodeEntities() {
        if (isUpdateNodeEntityCache) {
            mHasNodeEntityCacheVec.clear();
            auto nodeEntities = querier->Query<With<Node>>(); //把有node的实体都拿出来

            for (auto ent : nodeEntities) {
                std::cout << "测试层级实体开始 in getHasNodeEntities" << std::endl;
                std::cout << ent << std::endl;
                std::cout << "测试层级实体结束" << std::endl;
            };

            for (auto nodeEntity : nodeEntities) {
                Node* nowNode = querier->getComponent<Node>(nodeEntity);
                auto parent = nowNode->parent;

                if (parent.has_value()) {
                    mHasNodeEntityCacheVec.push_back(nodeEntity);
                }
            }
            isUpdateNodeEntityCache = false;
        }
        return mHasNodeEntityCacheVec;
    }


    void WorldAdmin::doHierarchySystem(
        std::vector<Commands>& cmdList,
        std::optional<EntityID> parent,
        EntityID entity,
        HierarchyUpdateSystem system
    ) {

        assertm("no have Node in doHierachySystem", querier->isHasComponent<Node>(entity));

        Commands cmd(*this);
        system(cmd, *this, parent, entity); //处理
        cmdList.emplace_back(std::move(cmd));

        auto& chi = querier->getComponent<Node>(entity)->children;

        for (auto& c : chi) {
            doHierarchySystem(cmdList, entity, c, system);
        }

    }
}