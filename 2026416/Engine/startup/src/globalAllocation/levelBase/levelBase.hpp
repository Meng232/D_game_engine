#pragma once
#include "gameCore.h"
#include "mixin/timerMixin.hpp"
#include "mixin/inputMixin.hpp"
#include "mixin/overlayMixin.hpp"
#include "mixin/virtualViewMixin.hpp"

namespace nowLevelTool {
	template<typename T, typename = void>
	struct IsNeedInput : std::false_type {};

	template<typename T>
	struct IsNeedInput<T, std::void_t<decltype(std::declval<T>().BindingInputSystem_DontUse(std::declval<u32>()))>> : std::true_type {};

	template<typename T>
	void AddClassToInputManager(u32 id, std::shared_ptr<T> level) {
		if constexpr (IsNeedInput<T>::value) {
			level->BindingInputSystem_DontUse(id);
		}
	}
}

namespace LevelSys {
	enum class State
	{
		Null,
		WaitActive,
		Active,
		Stop,
		Destroy
	};

	constexpr bool isLevelState(State s) {
		return s == State::Active;
	}
}
class LevelBase {
public:
	LevelBase() = default;
	virtual ~LevelBase() = default;

	virtual void init(gg::Commands& cmd, gg::WorldAdmin& adm) = 0;
	virtual void update(gg::Commands& cmd, gg::WorldAdmin& adm) = 0;
	virtual void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) = 0;

	virtual void activateOverlayIfSupported() {}

	void addCacheEntity(gg::EntityID entity) {
		mCacheInfo.mCacheEntities.push_back(entity);
	}

	std::vector<gg::EntityID>* getCacheEntities() {
		return &mCacheInfo.mCacheEntities;
	}

	void clearCacheEntities() {
		mCacheInfo.mCacheEntities.clear();
	}

private:
	struct CacheInformation {
		std::vector<gg::EntityID> mCacheEntities;
	};
	CacheInformation mCacheInfo;
};

using BasicInputSystem = InputMixin;
