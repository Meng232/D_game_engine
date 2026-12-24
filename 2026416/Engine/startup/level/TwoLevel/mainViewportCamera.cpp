#include "mainViewportCamera.hpp"

#include "cameraViewObserver.hpp"

void ff_run_main_viewport_camera_for_current_mode(
	DebugVirtualCamera& dbgCam,
	const gi::GameKeyState& keyboardState,
	const gi::MouseAction& mouseAction,
	gi::MouseXPosition mouseX,
	gi::MouseYPosition mouseY,
	gg::WorldAdmin& adm)
{
	(void)adm;
	dbgCam.pumpFromInput(keyboardState, mouseAction, mouseX, mouseY);
}
