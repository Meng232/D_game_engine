#include "../../component/sceneSystem.h"
#include "../../RenderCore/renderCore.h"
#include <unordered_set>

namespace RC {

	void basicRegisterAnimation(gg::Commands& cmd, gg::WorldAdmin& adm) {
		auto sm = RenderCore::getInstance()->getSceneManager();
		auto q = adm.querier;
		auto allWithAnim = q->Query<With<AnimationState, RenderObject>>();
		auto activeIds = sm->getActiveAnimationEntityIds();
		std::unordered_set<u32> activeSet(activeIds.begin(), activeIds.end());
		for (gg::EntityID ent : allWithAnim) {
			if (!sm->hasAnimations(ent)) continue;
			if (activeSet.count(ent)) continue;
			if (!q->isHasComponent<AnimationState>(ent)) continue;
			auto* ast = q->getComponent<AnimationState>(ent);
			sm->registerActiveAnimation(ent, ast->mClipIndex, ast->mClipName, ast->mCrossfadeDuration);
		}

		auto removed = cmd.getRemoveEntites();
		if (!removed.empty()) {
			std::vector<u32> ids(removed.begin(), removed.end());
			sm->unregisterActiveAnimations(ids);
		}

		for (u32 ent : sm->getActiveAnimationEntityIds()) {
			if (!q->isHasComponent<AnimationState>(ent)) {
				sm->unregisterActiveAnimations({ ent });
				continue;
			}
			auto* ast = q->getComponent<AnimationState>(ent);
			sm->syncAnimationData(ent, ast->mTime, ast->mClipIndex, ast->mClipName, ast->mCrossfadeDuration);
		}
	}
}
