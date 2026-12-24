#pragma once
#include "gameCore.h"
#include "RenderCore/renderCore.h"
#include "globalAllocation/globalAlocationSystem.hpp"
#include "BasicSystem/sceneSystem/sceneSystem.cpp"
#include "BasicSystem/animationSystem/animationSystem.cpp"
#include "BasicSystem/transformSystem/transformSystem.cpp"
#include "BasicSystem/mousePickSystem/mousePickSystem.cpp"


class Manager {
public:
    Manager(gg::WorldAdmin& adm, gg::Register& rgs) : worldAdmin(adm), reg(rgs) {}

    void initRenderModule() { 
        reg.registerSystem(RC::basicProcessScene); //全自动创建3D物体（含 overlay）
        reg.registerSystem(RC::basicRegisterAnimation); //动画注册与同步
        reg.registerSystem(RC::basicProcessMousePick); //鼠标拾取自动增删
        reg.registerSystem(RC::basicCreateDirectionalLight); //全自动创建平行光

        reg.registerSystem(RC::updateRenderPosition);
        reg.registerSystem(RC::updateRenderRotate);
        reg.registerSystem(RC::updateRenderScale);
   /*     reg.build();*/
    }

    void initLevelModule(){
        reg.regStart(initGlobalAllocation);
    }

    void updateLevelModule() {
        // 较大 compare 保证最后跑：主角 Speed 在本帧已积分后再调动画倍速，且晚于 basicRegisterAnimation
        reg.registerSystem(updateGlobalAllocation, 1000u);
    }

    void initModelProcess() {
        initLevelModule();
        initRenderModule();
    }

    void updateModelProcess() {
        updateLevelModule();
    }

    void registerModules() {
        initModelProcess();

        updateModelProcess();

        reg.build();
    }
private:
    gg::WorldAdmin& worldAdmin; // ??????????????????
    gg::Register& reg;          // ???????????????
};