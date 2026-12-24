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
		W, A, S, D, J,
		Space, Escape, Enter, Tab, Shift, Ctrl,
		Up, Down, Left, Right,
		Kp1, Kp2, Kp3, Kp4, Kp5, Kp6, Kp7, Kp8, Kp9, Kp0,
		Num1, Num2, Num3,
		F1, F2,
		Count
	};

	static constexpr size_t GAME_KEY_COUNT = 108;
	using GameKeyState = std::bitset<GAME_KEY_COUNT>;

	// ff 的 KeyBoardState 是当前帧状态：按下=1，抬起=0。仅对当前按下的键置位。
	static inline gi::GameKeyState ToGameKeyState(KeyBoardState& ffState)
	{
		gi::GameKeyState out;
		if (ffState.test(ff::WKey))      out.set(static_cast<size_t>(gi::GameKey::W));
		if (ffState.test(ff::AKey))      out.set(static_cast<size_t>(gi::GameKey::A));
		if (ffState.test(ff::SKey))      out.set(static_cast<size_t>(gi::GameKey::S));
		if (ffState.test(ff::DKey))      out.set(static_cast<size_t>(gi::GameKey::D));
		if (ffState.test(ff::JKey))      out.set(static_cast<size_t>(gi::GameKey::J));
		if (ffState.test(ff::SpaceKey))   out.set(static_cast<size_t>(gi::GameKey::Space));
		if (ffState.test(ff::EscapeKey)) out.set(static_cast<size_t>(gi::GameKey::Escape));
		if (ffState.test(ff::EnterKey))  out.set(static_cast<size_t>(gi::GameKey::Enter));
		if (ffState.test(ff::TabKey))    out.set(static_cast<size_t>(gi::GameKey::Tab));
		if (ffState.test(ff::ShiftKey))  out.set(static_cast<size_t>(gi::GameKey::Shift));
		if (ffState.test(ff::CtrlKey))   out.set(static_cast<size_t>(gi::GameKey::Ctrl));
		if (ffState.test(ff::UpKey))     out.set(static_cast<size_t>(gi::GameKey::Up));
		if (ffState.test(ff::DownKey))   out.set(static_cast<size_t>(gi::GameKey::Down));
		if (ffState.test(ff::LeftKey))   out.set(static_cast<size_t>(gi::GameKey::Left));
		if (ffState.test(ff::RightKey))  out.set(static_cast<size_t>(gi::GameKey::Right));
		if (ffState.test(ff::Kp1Key))    out.set(static_cast<size_t>(gi::GameKey::Kp1));
		if (ffState.test(ff::Kp2Key))    out.set(static_cast<size_t>(gi::GameKey::Kp2));
		if (ffState.test(ff::Kp3Key))    out.set(static_cast<size_t>(gi::GameKey::Kp3));
		if (ffState.test(ff::Kp4Key))    out.set(static_cast<size_t>(gi::GameKey::Kp4));
		if (ffState.test(ff::Kp5Key))    out.set(static_cast<size_t>(gi::GameKey::Kp5));
		if (ffState.test(ff::Kp6Key))    out.set(static_cast<size_t>(gi::GameKey::Kp6));
		if (ffState.test(ff::Kp7Key))    out.set(static_cast<size_t>(gi::GameKey::Kp7));
		if (ffState.test(ff::Kp8Key))    out.set(static_cast<size_t>(gi::GameKey::Kp8));
		if (ffState.test(ff::Kp9Key))    out.set(static_cast<size_t>(gi::GameKey::Kp9));
		if (ffState.test(ff::Kp0Key))    out.set(static_cast<size_t>(gi::GameKey::Kp0));
		if (ffState.test(ff::Num1Key))   out.set(static_cast<size_t>(gi::GameKey::Num1));
		if (ffState.test(ff::Num2Key))   out.set(static_cast<size_t>(gi::GameKey::Num2));
		if (ffState.test(ff::Num3Key))   out.set(static_cast<size_t>(gi::GameKey::Num3));
		if (ffState.test(ff::F1Key))     out.set(static_cast<size_t>(gi::GameKey::F1));
		if (ffState.test(ff::F2Key))     out.set(static_cast<size_t>(gi::GameKey::F2));
		return out;
	}


}