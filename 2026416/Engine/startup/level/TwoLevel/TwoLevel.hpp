#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/RenderCore/core.h"
#include "../../src/globalAllocation/levelBase/mixin/virtualViewMixin.hpp"
#include "../../src/globalAllocation/levelBase/mixin/inputMixin.hpp"
#include "cameraViewObserver.hpp"
#include "mainViewportCamera.hpp"

/**
 * 名 → 存 EntityID 的槽（指针）。子 Level spawn 后自己 TwoLevel::registerEntity(名字, id)；
 * 子系统删实体时请对该槽解引用写 0：if (auto* p = TwoLevel::entityPtr("x")) *p = 0;
 */
class TwoLevel : public LevelBase, public BasicInputSystem, public RC::VirtualViewMixin {
public:
	inline static std::unordered_map<std::string, std::unique_ptr<gg::EntityID>> mEntitySlots{};

	/// 登记或覆盖该名字对应的 id（槽内是一份可长期取的 EntityID*）
	static void registerEntity(std::string name, gg::EntityID id);
	static void clearEntityRegistry() { mEntitySlots.clear(); }

	/// 找不到返回 nullptr；否则指向槽内 EntityID，子系统可 *p = 0 通知删除
	static gg::EntityID* entityPtr(const std::string& name) {
		const auto it = mEntitySlots.find(name);
		return it != mEntitySlots.end() ? it->second.get() : nullptr;
	}

	static gg::EntityID entity(const std::string& name) {
		gg::EntityID* p = entityPtr(name);
		return p ? *p : gg::EntityID{};
	}

	inline static LevelSys::State LevelState = LevelSys::State::Null;

	TwoLevel() = default;
	~TwoLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}

private:
	DebugVirtualCamera mDebugCam;
};

REGISTER_LEVEL(TwoLevel);

inline void TwoLevel::registerEntity(std::string name, gg::EntityID id) {
	auto it = mEntitySlots.find(name);
	if (it == mEntitySlots.end())
		mEntitySlots.emplace(std::move(name), std::make_unique<gg::EntityID>(id));
	else
		*it->second = id;
}
