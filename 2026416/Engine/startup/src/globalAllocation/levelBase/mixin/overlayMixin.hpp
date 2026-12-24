#pragma once
#include "gameCore.h"
#include "../../../RenderCore/renderCore.h"
#include "../../../RenderCore/RenderMeshOverlayManager/meshOverlayManager.h"

/*
 * OverlayMixin<T>: Level 继承后获得 overlay 层操作接口
 * createOverlay() 由 registerLevel 内部通过 void_t 自动调用
 * 激活由用户手动调用 activateOverlay() / deactivateOverlay()
 */

namespace RC {

	template<typename T>
	class OverlayMixin {
	public:
		OverlayMixin() = default;
		~OverlayMixin() = default;

		void createOverlay() {
			auto mgr = RenderCore::getInstance()->getMeshOverlayManager();
			if (mgr) mOverlayLayerId = mgr->createLayer<T>();
		}

		void activateOverlay() {
			auto mgr = RenderCore::getInstance()->getMeshOverlayManager();
			if (mgr) mgr->activate(mOverlayLayerId);
		}

		void deactivateOverlay() {
			auto mgr = RenderCore::getInstance()->getMeshOverlayManager();
			if (mgr) mgr->deactivate(mOverlayLayerId);
		}

	private:
		u32 mOverlayLayerId{ 0 };
	};

}

namespace overlay {

	template<typename T, typename = void>
	struct HasCreateOverlay : std::false_type {};

	template<typename T>
	struct HasCreateOverlay<T, std::void_t<decltype(std::declval<T>().createOverlay())>> : std::true_type {};

	template<typename T>
	void AddClassToOverlayManager(std::shared_ptr<T> const& level) {
		if constexpr (HasCreateOverlay<T>::value) {
			level->createOverlay();
		}
	}



}
