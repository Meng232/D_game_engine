#pragma once
#include "gameCore.h"
#include "../../../RenderCore/renderCore.h"

/*
 * InputMixin: level inherits to get mouse/keyboard input and getPickedEntity
 * Requires BindingInputSystem_DontUse(id) to be called (via IsNeedInput)
 */

class InputMixin {
public:
	InputMixin() = default;
	~InputMixin() = default;

	void onMouseMoveCallback(gi::MouseXPosition x, gi::MouseYPosition y) {
		mMouseXPosition = x;
		mMouseYPosition = y;
	}

	void onMouseActionCallback(gi::MouseAction action) {
		mMouseAction = action;
	}

	void onKeyboardCallback(gi::GameKeyState state) {
		mKeyboardState = state;
	}

public:
	std::optional<gg::EntityID> getPickedEntity() const {
		auto im = RC::RenderCore::getInstance()->getInputManager();
		return im ? im->getPickedEntity() : std::nullopt;
	}

	/// 仅来自鼠标移动回调的坐标（悬停、划过）；与按下瞬间的点击坐标无关
	gi::MouseXPosition getMouseMoveX() const noexcept { return mMouseXPosition; }
	gi::MouseYPosition getMouseMoveY() const noexcept { return mMouseYPosition; }
	/// 最近一次鼠标左键按下时的屏幕坐标（点选结果与该点一致）
	gi::MouseXPosition getLastClickScreenX() const {
		auto im = RC::RenderCore::getInstance()->getInputManager();
		return im ? im->getLastClickScreenX() : gi::MouseXPosition{ 0 };
	}
	gi::MouseYPosition getLastClickScreenY() const {
		auto im = RC::RenderCore::getInstance()->getInputManager();
		return im ? im->getLastClickScreenY() : gi::MouseYPosition{ 0 };
	}

	void BindingInputSystem_DontUse(u32 id) {
		auto inputManager = RC::RenderCore::getInstance()->getInputManager();
		if (!inputManager) return;

		auto MouseCallback = std::bind(&InputMixin::onMouseMoveCallback, this, std::placeholders::_1, std::placeholders::_2);
		inputManager->addMouseMoveCallback(id, MouseCallback);

		auto MouseActionCallback = std::bind(&InputMixin::onMouseActionCallback, this, std::placeholders::_1);
		inputManager->addMouseActionCallback(id, MouseActionCallback);

		auto KeyCallback = std::bind(&InputMixin::onKeyboardCallback, this, std::placeholders::_1);
		inputManager->addKeyBoardCallback(id, KeyCallback);
	}

	gi::MouseAction mMouseAction;
	gi::MouseXPosition mMouseXPosition;
	gi::MouseYPosition mMouseYPosition;
	gi::GameKeyState mKeyboardState;
};
