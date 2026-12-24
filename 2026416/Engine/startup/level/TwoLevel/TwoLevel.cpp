#include "TwoLevel.hpp"

#include "gameCore.h"
#include "../AnimationLevel/AnimationLevel.hpp"
#include "../EntityCreateLevel/EntityCreateLevel.hpp"
#include "../EntityControlLevel/EntityControlLevel.hpp"
#include "../GameCameraLevel/GameCameraLevel.hpp"
#include "../TestMapLoadLevel/TestMapLoadLevel.hpp"
#include "../PhysicsLevel/PhysicsLevel.h"
#include "../ExchangeStoryLevel/ExchangeStoryLevel.hpp"
#include "../GradeLevel/GradeLevel.hpp"
#include "../WaterLevel/WaterLevel.hpp"

void TwoLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	// Virtual FBO must match aggregate/composite size: design buffer when fixed canvas, else window drawable
	u32 W = 1920;
	u32 H = 1080;

	// 角色默认朝 +Z；调试相机放在世界 −Z 侧、略抬高，lookAt 原点 → 视线沿 +Z（主视口 RT 4x MSAA，blit 时 resolve）
	mDebugCam.init(&vv, FF_MAIN_VIEWPORT_CAMERA_NAME, "game", static_cast<int>(W), static_cast<int>(H),
		gm::vec3{ 0.0f, 5.0f, -14.0f }, gm::vec3{ 0.0f, 0.5f, 0.0f }, false, 4u);

	TestMapLoadLevel::LevelState = LevelSys::State::WaitActive;
	EntityCreateLevel::LevelState = LevelSys::State::WaitActive;
	EntityControlLevel::LevelState = LevelSys::State::WaitActive;
	PhysicsLevel::LevelState = LevelSys::State::WaitActive;
	GameCameraLevel::LevelState = LevelSys::State::WaitActive;
	AnimationLevel::LevelState = LevelSys::State::WaitActive;
	ExchangeStoryLevel::LevelState = LevelSys::State::WaitActive;
	GradeLevel::LevelState = LevelSys::State::WaitActive;
	WaterLevel::LevelState = LevelSys::State::WaitActive;
}

void TwoLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
#if !FF_USE_GAME_CAMERA
	ff_run_main_viewport_camera_for_current_mode(
		mDebugCam,
		mKeyboardState,
		mMouseAction,
		mMouseXPosition,
		mMouseYPosition,
		adm);
#else
	(void)mDebugCam;
	(void)mKeyboardState;
	(void)mMouseAction;
	(void)mMouseXPosition;
	(void)mMouseYPosition;
	(void)adm;
#endif
	(void)cmd;
}
