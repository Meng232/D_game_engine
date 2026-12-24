#pragma once
#include "../../../gameCore.h"
#include "../core.h"
#include <optional>

namespace RC {
	class InputManager : public Core {
		/*
		*/
	public:

		InputManager() = default;
		~InputManager() = default;

		using Ptr = std::shared_ptr<InputManager>;

		static Ptr create() {
			return std::make_shared<InputManager>();
		}

		void GameMouseMoveCallback(f64 x, f64 y);

		void GameMouseActionCallback(gi::MouseAction action);

		void GameKeyboardActionCallback(gi::GameKeyState keyAction);

	public:
		using MouseActionCallback = std::function<void(gi::MouseAction)>;
		using MouseMoveCallback = std::function<void(gi::MouseXPosition, gi::MouseYPosition)>;
		using KeyBoardCallback = std::function<void(gi::GameKeyState)>;
		using MouseActionCallbackSet = sparse_set<MouseActionCallback>;
		using MouseMoveCallbackSet = sparse_set<MouseMoveCallback>;
		using KeyBoardCallbackSet = sparse_set<KeyBoardCallback>;

		void init();

		void update();

		void addMouseActionCallback(u32 id , MouseActionCallback back);

		void addMouseMoveCallback(u32 id ,MouseMoveCallback back);

		void addKeyBoardCallback(u32 id ,KeyBoardCallback back);

		void removeCallback(u32 id);

		u32 registerPickEntity(gg::EntityID entity);
		void unregisterPickEntity(gg::EntityID entity);

		void processPickRequest();

		std::optional<gg::EntityID> getPickedEntity() const { return mPickedEntity; }

	private:

		MouseActionCallbackSet mMouseActionCallbackList;
		MouseMoveCallbackSet  mMouseMoveCallbackList;
		KeyBoardCallbackSet  mKeyBoardCallbackList;

		Core::MousePickInfo::Ptr mMousePickInfo{ nullptr };
		std::unordered_map<gg::EntityID, u32> mEntityToPickId;
		std::unordered_map<u32, gg::EntityID> mPickIdToEntity;
		u32 mNextPickId{ 1 };
		bool mPickRequested{ false };
		f64 mPickRequestX{ 0 };
		f64 mPickRequestY{ 0 };
		std::optional<gg::EntityID> mPickedEntity;
		f64 mLastMouseX{ 0 };
		f64 mLastMouseY{ 0 };
	};
}