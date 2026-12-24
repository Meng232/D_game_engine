#pragma once
#include "../../../gameCore.h"
#include "../core.h"
#include <vector>
#include <unordered_map>
#include <deque>
#include <unordered_set>
#include <optional>

namespace RC {

	// 按类型分配 overlay 层 id，与 LevelIdGen 模式一致
	template<typename T>
	struct OverlayLayerIdGen {
		static u32 Get() {
			static u32 id = sNextId++;
			return id;
		}
	private:
		inline static u32 sNextId{ 0 };
	};

	// 单个 overlay 层：独立 scene + 独立 camera（group 统一存 Core::mGroupPool）
	struct OverlayLayer {
		u32 layerId{ 0 };
		Core::SceneInfo::Ptr scene{ nullptr };
		Core::CameraInfo::Ptr camera{ nullptr };
	};

	// 多 overlay 管理器：激活队列决定渲染顺序，先激活先渲染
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

		// 按类型创建层，id 由 OverlayLayerIdGen<T>::Get() 决定，外部可通过 OverlayLayerIdGen<MyLevel>::Get() 拿 id
		template<typename T>
		LayerId createLayer() {
			LayerId id = OverlayLayerIdGen<T>::Get();
			return createLayerWithId(id);
		}

		// 创建层（内部用，或需要自增 id 时）
		LayerId createLayerWithId(LayerId id);
		void destroyLayer(LayerId id);

		void activate(LayerId id);
		void deactivate(LayerId id);

		// 内部 API：SceneManager、basicProcessOverlayScene 使用
		OverlayLayer* getLayer(LayerId id);

		void update();
		void renderAll(ff::Renderer::Ptr renderer);

		// 方案 A：按视觉层级返回 pick 层，最上层在前（最后激活的 overlay 最先）
		using PickLayer = std::pair<Core::SceneInfo::Ptr, Core::CameraInfo::Ptr>;
		std::vector<PickLayer> getPickLayersTopFirst() const;

	private:
		std::vector<OverlayLayer> mLayers;
		std::deque<LayerId> mActiveOrder;
		std::unordered_set<LayerId> mActiveSet;
		u32 mNextLayerId{ 0 };
		u32 mWidth{ 0 };
		u32 mHeight{ 0 };
		f32 mAspect{ 1.0f };
	};

} // namespace RC
