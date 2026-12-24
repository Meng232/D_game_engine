#pragma once
#include "gameCore.h"
#include "../core.h"
#include <deque>

namespace RC {

	namespace detail {
		inline u32 overlayLayerAllocateId() {
			static u32 s_next = 0u;
			return s_next++;
		}
	}

	/// 每个 T 仅分配一次 id；createLayer<T>() 与 RenderObject(T*) 必须共用同一 id，否则 getLayer 失败、2D overlay 平面不会创建。
	template<typename T>
	struct OverlayLayerIdGen
	{
		static u32 Get() {
			(void)sizeof(T);
			static const u32 s_layerId = detail::overlayLayerAllocateId();
			return s_layerId;
		}
	};

	using OverlayLayer = Core::VirtualSceneInfo; 

	class MeshOverlayManager : private Core {
	public:
		using Ptr = std::shared_ptr<MeshOverlayManager>;
		using LayerId = u32;
		static constexpr LayerId INVALID_LAYER = UINT32_MAX;

		MeshOverlayManager() = default;
		~MeshOverlayManager() = default;

		static Ptr create() {
			return std::make_shared<MeshOverlayManager>();
		}

		bool init(u32 width, u32 height);

		// Resize root overlay RT and per-layer RTs + camera aspect
		void resizeTo(u32 width, u32 height);

		template<typename T>
		LayerId createLayer() {
			LayerId id = OverlayLayerIdGen<T>::Get();
			return createOverlayInfo(id);
		}

		LayerId createOverlayInfo(LayerId id);
		void destroyLayer(LayerId id);

		void activate(LayerId id);
		void deactivate(LayerId id);

		OverlayLayer* getLayer(LayerId id);
		std::vector<OverlayLayer::Ptr> mOverlayStas() { return mOverlaySta; }
		RenderTargetInfo::Ptr getOverlayRenderTarget() const { return mOverlayRenderTarget; }

		void update();

		using PickLayer = std::pair<Core::SceneInfo::Ptr, Core::CameraInfo::Ptr>;

	private:

		std::unordered_map<u32, OverlayLayer::Ptr> mOverlayMap; // layerId -> layer
		std::vector<OverlayLayer::Ptr> mOverlaySta; // active layers, render order

		RenderTargetInfo::Ptr mOverlayRenderTarget{ nullptr }; 

		u32 mWidth{ 0 };
		u32 mHeight{ 0 };
		f32 mAspect{ 1.0f };
	};

}
