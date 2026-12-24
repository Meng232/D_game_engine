#pragma once
#include "../../gameCore.h"
#include "../../../ff/global/constant.h"
#include "../../../ff/global/base.h"

namespace gi {

	using MouseXPosition = f64;
	using MouseYPosition = f64;

	enum class MouseButton : u8 
	{
		NullButton,
		Right,
		Left
	};

	enum class MouseState : u8 
	{
		Press,
		Release
	};

	struct MouseAction
	{
		MouseButton button = MouseButton::NullButton;
		MouseState state = MouseState::Release;
	};

	static inline gi::MouseAction MouseActionToRender(ff::MouseAction ffaction)
	{
		gi::MouseAction action;
		switch (ffaction) {
		case ff::MouseAction::LeftDown:   return { gi::MouseButton::Left,  gi::MouseState::Press };
		case ff::MouseAction::LeftUp:     return { gi::MouseButton::Left,  gi::MouseState::Release };
		case ff::MouseAction::RightDown:  return { gi::MouseButton::Right, gi::MouseState::Press };
		case ff::MouseAction::RightUp:    return { gi::MouseButton::Right, gi::MouseState::Release };
		default: return { gi::MouseButton::NullButton, gi::MouseState::Release }; // 
		}
	}

	enum class GameKey : u8
	{
		W,
		A,
		S,
		D,
		J,
		Space,
		Escape
	};

	static constexpr size_t GAME_KEY_COUNT = 108; 
	using GameKeyState = std::bitset<GAME_KEY_COUNT>;


	// ff 的 KeyBoardState 是当前帧状态：按下=1，抬起=0。每次创建新的 out（全 0），
	// 仅对当前按下的键置位，抬起键自然保持 0，故抬起信息已正确表达。
	static inline gi::GameKeyState ToGameKeyState( KeyBoardState& ffState ) 
	{
		gi::GameKeyState out;
		// ff 的 bitset 索引 -> gg 的 GameKey
		if (ffState.test(ff::WKey))     out.set(static_cast<size_t>(gi::GameKey::W));
		if (ffState.test(ff::SKey))     out.set(static_cast<size_t>(gi::GameKey::S));
		if (ffState.test(ff::AKey))     out.set(static_cast<size_t>(gi::GameKey::A));
		if (ffState.test(ff::DKey))     out.set(static_cast<size_t>(gi::GameKey::D));
		if (ffState.test(ff::JKey))     out.set(static_cast<size_t>(gi::GameKey::J));
		// 若 ff 扩展了 KeyboardAction，在此补充
		return out;
	}


}