#include "mousePickSystem.h"
#include "../../RenderCore/renderCore.h"
#include "../../RenderCore/core.h"

namespace RC {

	void basicProcessMousePick(gg::Commands& cmd, gg::WorldAdmin& adm) {
		auto inputManager = RenderCore::getInstance()->getInputManager();
		if (!inputManager) return;

		gg::Querier* querier = adm.querier;

		// 1. register: entities with RenderObject+MousePick in mGroupPool
		for (const auto& entity : querier->Query<With<RC::RenderObject, MousePick>>(cmd.getChangeEntites<RC::RenderObject>())) {
			auto it = RC::Core::mGroupPool.find(entity);
			if (it != RC::Core::mGroupPool.end() && it->second.group)
				inputManager->registerPickEntity(entity);
		}

		// 2. unregister: getRemoveEntites includes component removal and entity destroy (prev frame)
		for (const auto& entity : cmd.getRemoveEntites())
			inputManager->unregisterPickEntity(entity);
	}

} // namespace RC
