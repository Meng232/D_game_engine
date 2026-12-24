#pragma once
#include "levelBase/levelBase.hpp"
#include <vector>

class LevelManager {
public:
	LevelManager() = default;
	~LevelManager() = default;

	struct LevelInfo {
		template<typename T, typename = void>
		struct StateTools : std::false_type {};

		template<typename T>
		struct StateTools<T, std::void_t<decltype(T::LevelState)>> : std::true_type {};

		LevelSys::State* mStatePtr{ nullptr };
		std::shared_ptr<LevelBase> mLevel;

		template<typename T>
		LevelInfo(std::shared_ptr<T> level) : mLevel(level), mStatePtr(&T::LevelState) {
			static_assert(std::is_base_of_v<LevelBase, T>, "level must derive from LevelBase");
			static_assert(StateTools<T>::value, "level must have static LevelState member");
			static_assert(std::is_same_v<decltype(T::LevelState), LevelSys::State>, "LevelState type must be LevelSys::State");
		}

		LevelInfo() = default;
	};

	static LevelManager* getInstance() {
		static LevelManager instance;
		return &instance;
	}

	template<typename T>
	void registerLevel(std::shared_ptr<T> level) {
		auto info = std::make_shared<LevelInfo>(level);
		u32 index = static_cast<u32>(mLevels.size());
		mLevels.push_back(info);
		nowLevelTool::AddClassToInputManager(index, level);
		overlay::AddClassToOverlayManager(level);
	}

	const std::vector<std::shared_ptr<LevelInfo>>& getLevels() const {
		return mLevels;
	}

private:
	std::vector<std::shared_ptr<LevelInfo>> mLevels;
};

template<typename T>
class RegisterLevel {
public:
	RegisterLevel() {
		if (!std::is_base_of_v<LevelBase, T>) {
			assert(((void)"error T must be derived from LevelBase, in RegisterLevel", false));
			return;
		}
		auto level = std::make_shared<T>();
		LevelManager::getInstance()->registerLevel(level);
	}
};

#define REGISTER_LEVEL(T) inline RegisterLevel<T> reg##T;
