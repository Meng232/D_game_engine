#pragma once

#include "../../src/globalAllocation/globalAllocation.h"

struct DebugVirtualCamera;

/// 仅测试相机：每帧 pump DebugVirtualCamera（游戏模式勿调用，跟拍见 GameCameraLevel）
void ff_run_main_viewport_camera_for_current_mode(
	DebugVirtualCamera& dbgCam,
	const gi::GameKeyState& keyboardState,
	const gi::MouseAction& mouseAction,
	gi::MouseXPosition mouseX,
	gi::MouseYPosition mouseY,
	gg::WorldAdmin& adm);
