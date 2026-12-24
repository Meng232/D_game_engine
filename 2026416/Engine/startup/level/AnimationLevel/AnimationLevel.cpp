#include "AnimationLevel.hpp"

#include "gameCore.h"
#include "../../src/RenderCore/renderCore.h"
#include "../TwoLevel/TwoLevel.hpp"

#include <iostream>

void AnimationLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;

	const bool jNow = mKeyboardState.test(static_cast<size_t>(gi::GameKey::J));
	if (jNow && !mPrevJ && adm.querier) {
		RC::SceneManager::Ptr sm;
		if (RC::RenderCore* rc = RC::RenderCore::getInstance())
			sm = rc->getSceneManager();

		gg::EntityID* slots[2] = {
			TwoLevel::entityPtr("heroOne"),
			TwoLevel::entityPtr("heroTwo"),
		};
		for (int i = 0; i < 2; ++i) {
			gg::EntityID* pe = slots[i];
			if (!pe || !*pe) continue;
			const gg::EntityID e = *pe;
			if (!adm.querier->isHasComponent<RC::AnimationState>(e)) continue;
			auto* ast = adm.querier->getComponent<RC::AnimationState>(e);
			const u32 prev = ast->mClipIndex;
			u32 mod = (e == TwoLevel::entity("heroTwo")) ? mHeroTwoClipCount : mClipCount;
			if (e == TwoLevel::entity("heroTwo") && sm) {
				const u32 ac = sm->getFirstModelAnimationClipCount(e);
				if (ac > 0u)
					mod = ac;
			}
			const u32 next = (prev + 1u) % mod;
			ast->setClipIndex(next);
			if (e == TwoLevel::entity("heroTwo"))
				ast->setCrossfadeDuration(0.3f);
			else
				ast->setCrossfadeDuration(0.2f);
#if !FF_USE_GAME_CAMERA
			const char* heroName = (i == 0) ? "heroOne" : "heroTwo";
			std::cout << "[AnimationLevel] J " << heroName << " clip " << prev << " -> " << next << std::endl;
#endif
		}
	}
	mPrevJ = jNow;
}

void ff_pin_animation_level_tu() {
}

REGISTER_LEVEL(AnimationLevel);
