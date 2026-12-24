#pragma once
#include "globalAllocation.h"

void initGlobalAllocation(gg::Commands& cmd, gg::WorldAdmin& adm) {
	// 启动时无操作，由 updateGlobalAllocation 按状态驱动
	(void)cmd;
	(void)adm;
}

void updateGlobalAllocation(gg::Commands& cmd, gg::WorldAdmin& adm) {
	auto levMgr = LevelManager::getInstance();
	auto& levels = levMgr->getLevels();

	// 父关卡 init（如 TwoLevel）会把子关卡设为 WaitActive。若子关卡在 mLevels 里排在父之前，
	// 单遍循环会先跳过子关卡，当帧不会再处理。多遍只消化 WaitActive→Active，直到本帧没有新的待激活项。
	const auto max_wait_passes = levels.size() + 8u;
	for (unsigned pass = 0;; ++pass) {
		if (pass > max_wait_passes)
			break;
		bool progressed = false;
		for (auto& info : levels) {
			LevelSys::State& state = *info->mStatePtr;
			if (state == LevelSys::State::WaitActive) {
				info->mLevel->init(cmd, adm);
				state = LevelSys::State::Active;
				progressed = true;
			}
		}
		if (!progressed)
			break;
	}

	// init 里写的 spawnEntity / addComponent 仍在 cmd 缓冲中，此时 querier 尚不可见。
	// 子关卡 update 若依赖本帧 init 已提交的组件，须先 Execute 再 Query。
	cmd.Execute();

	for (auto& info : levels) {
		LevelSys::State& state = *info->mStatePtr;

		switch (state) {
		case LevelSys::State::Null:
			break;
		case LevelSys::State::WaitActive:
			break;
		case LevelSys::State::Active:
			info->mLevel->update(cmd, adm);
			break;
		case LevelSys::State::Stop:
			break;
		case LevelSys::State::Destroy:
			info->mLevel->destroy(cmd, adm);
			state = LevelSys::State::Null;
			break;
		}
	}
}
