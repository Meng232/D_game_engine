#pragma once
#include "gameCore.h"
#include <chrono>

/*
 * TimerManager: singleton, tick each frame in main loop (gameTest.cpp)
 * TimerMixin: level inherits to get currentTime, lastFrameTime, globalTime
 * Later: move tick to ToolCore when added
 */

class TimerManager {
public:
	static TimerManager* getInstance() {
		if (instance == nullptr) {
			instance = new TimerManager();
		}
		return instance;
	}

	void tick() {
		using namespace std::chrono;
		auto now = high_resolution_clock::now();
		if (mFirstTick) {
			mStart = now;
			mFirstTick = false;
			mCurrentTime = 0.0;
			mLastFrameTime = 0.0;
			mGlobalTime = 0.0;
			return;
		}
		f64 nowSec = duration<f64>(now - mStart).count();
		mLastFrameTime = nowSec - mCurrentTime;
		mCurrentTime = nowSec;
		mGlobalTime = mCurrentTime;
	}

	f64 getCurrentTime() const { return mCurrentTime; }
	f64 getLastFrameTime() const { return mLastFrameTime; }
	f64 getGlobalTime() const { return mGlobalTime; }

private:
	TimerManager() = default;
	~TimerManager() = default;

	inline static TimerManager* instance{ nullptr };
	bool mFirstTick{ true };
	std::chrono::high_resolution_clock::time_point mStart;
	f64 mCurrentTime{ 0.0 };
	f64 mLastFrameTime{ 0.0 };
	f64 mGlobalTime{ 0.0 };
};

class TimerMixin {
public:
	TimerMixin() = default;
	~TimerMixin() = default;

	f64 getCurrentTime() const {
		return TimerManager::getInstance()->getCurrentTime();
	}
	f64 getLastFrameTime() const {
		return TimerManager::getInstance()->getLastFrameTime();
	}
	f64 getGlobalTime() const {
		return TimerManager::getInstance()->getGlobalTime();
	}
};
