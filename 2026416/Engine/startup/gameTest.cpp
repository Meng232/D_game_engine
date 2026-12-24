#include "gameCore.h"
#include "src/RenderCore/renderCore.h"
#include "src/manager.hpp"
#include "level/TwoLevel/TwoLevel.hpp"
#include "level/EntityCreateLevel/EntityCreateLevel.hpp"
#include "level/EntityControlLevel/EntityControlLevel.hpp"
#include "level/PhysicsLevel/PhysicsLevel.h"
#include "level/GameCameraLevel/GameCameraLevel.hpp"
#include "level/UILevel/UILevel.hpp"
#include "level/AnimationLevel/AnimationLevel.hpp"
#include "level/TestMapLoadLevel/TestMapLoadLevel.hpp"
#include "level/ExchangeStoryLevel/ExchangeStoryLevel.hpp"
#include "level/WaterLevel/WaterLevel.hpp"
#include "level/GradeLevel/GradeLevel.hpp"

int main() {
	gg::WorldAdmin* worldAdmin = new gg::WorldAdmin();
	gg::Register rgs(*worldAdmin);
	Manager manager(*worldAdmin, rgs);

	//分辨率 1920×1080，窗口resize 时
	//初始化渲染核心
	RC::RenderCore::getInstance()->init(1920, 1080, 1920, 1080);

	// RC::ff_set_direct_fullscreen_overlay("assets/oneUi/textures/start2.png", 0.9f);
	manager.registerModules(); //初始化引擎的系统逻辑

	ff_pin_physics_level_tu(); //游戏脚本空占位要不然cmake构建的时候会舍弃obj
	ff_pin_entity_control_level_tu();
	EntityControlMust();
	ff_pin_animation_level_tu();
	ff_pin_test_map_load_level_tu();
	ff_pin_exchange_story_level_tu();
	ff_pin_water_level_tu();
	ff_pin_grade_level_tu();

	worldAdmin->startUpdata(); //ecs核心初始化

	while (1) {

		TimerManager::getInstance()->tick();
		worldAdmin->update();
		RC::RenderCore::getInstance()->update();
		
		/*if (EVENT_READ(IsRenderSuccess, isRender)) {
			if (isRender.isRenderSuccess == false)
				break;
		}*/
	}

	delete worldAdmin;
	return 0;
}
