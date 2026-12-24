#pragma once

#include "gameCore.h"
#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/globalAllocation/levelBase/mixin/virtualViewMixin.hpp"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"

#include <string>
#include <vector>

/**
 * 区块地图关卡：默认 3 区块循环接龙；在 FF_USE_BLOCK_TEST_MODE=1 下只加载 1 区块且不接龙，便于调试。
 */
class TestMapLoadLevel : public LevelBase, public RC::VirtualViewMixin, public TimerMixin {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	struct ChunkInfo {
		/// 该区块沿前进方向的长度（世界单位）
		f32 length{ 0.0f };
		/// 该区块用于“区块总长度估算”的单格 Z 尺寸（<=0 时回退到全局 mChunkColliderCellZ）
		f32 cellSizeZ{ 0.0f };
		/// 该区块前后长度偏移（世界单位，负值缩短、正值拉长）；作用在总体占地长度上
		f32 lengthOffset{ 0.0f };
		/// 该区块整体相对轨道中心线的左右偏移（世界单位，正=右，负=左）
		f32 lateralOffset{ 0.0f };
	};

	struct ModelInfo {
		std::string modelPath;
		gm::vec3 scale{};
		gm::vec3 position{};
		gm::vec3 rotation{};
		/// 为 true 时 spawn 额外挂 PhysicsAabb + HeroPushReactive（仅主角碰撞可推动）
		bool heroPushReactive{ false };
		/// 相对本实体 Position 的轴对齐包围盒（与 PhysicsAabb 语义一致）
		gm::vec3 heroPushAabbMin{};
		gm::vec3 heroPushAabbMax{};
		/// 主角碰撞时每帧平面位移（世界单位）
		f32 heroPushNudgePerFrame{ 0.14f };
		/// 为 true 时额外挂 CollidableMovable + Speed，走“人物同款”碰撞与撞墙反弹逻辑
		bool heroLikeCollision{ false };
		/// 为 true 时，首次被主角碰到后持续移动到区块刷新（用于“清障”手感）
		bool heroPushSustainMove{ false };
		/// 持续移动速度（世界单位/秒）
		f32 heroPushSustainSpeed{ 8.0f };
		/// 按左右粗分方向（左侧碰撞一律往右，右侧一律往左）
		bool heroPushSideClassifyByXOnly{ true };
		/// 双可动碰撞时按“人物对人物”参数处理
		bool heroPushCollideAsHeroPairLike{ false };
		/// 仅响应人物碰撞（忽略墙和其他非 hero 物体）
		bool heroPushHeroCollisionOnly{ false };
		/// 碰到人/墙时触发“定速定时短位移”（用于木桶等小段滑动）
		bool heroPushTimedMoveOnCollision{ false };
		/// 定时短位移时长（秒）
		f32 heroPushTimedMoveDurationSec{ 0.35f };
		/// 定时短位移速度（世界单位/秒）
		f32 heroPushTimedMoveSpeed{ 4.0f };
		/// 为 true 时 spawn 额外挂 PhysicsAabb + ChainDropReactive（主角 AABB 碰到后锁链沿 −Y 下落）
		bool chainDropReactive{ false };
		/// 相对本实体 Position 的轴对齐包围盒（与 PhysicsAabb 语义一致）
		gm::vec3 chainPhysicsAabbMin{};
		gm::vec3 chainPhysicsAabbMax{};
		f32 chainDropSpeed{ 4.0f };
		f32 chainDropMinWorldY{ -200.0f };
	};

	inline static std::vector<ModelInfo> mOneModelInfos;
	inline static std::vector<ModelInfo> mTwoModelInfos;
	inline static std::vector<ModelInfo> mThreeModelInfos;
	inline static std::vector<ModelInfo> mFourModelInfos;
	inline static std::vector<ModelInfo> mFiveModelInfos;

	inline static ChunkInfo mOneChunkInfo{ 0.0f, 2.900f, 0.0f, 0.0f };
	inline static ChunkInfo mTwoChunkInfo{ 0.0f, 2.900f, 0.0f, 0.0f };
	inline static ChunkInfo mThreeChunkInfo{ 0.0f, 2.900f, 0.0f, 0.0f };
	inline static ChunkInfo mFourChunkInfo{ 0.0f, 2.900f, 0.0f, 0.0f };
	inline static ChunkInfo mFiveChunkInfo{ 0.0f, 2.950f, 0.0f, 5.50f };

	/// 相邻区块的「一步」方向与基准：块 k 原点 = k × effectiveStep；循环平移 3×effectiveStep
	inline static gm::vec3 mWorldPosition{ 0.0f, 0.0f, 20.0f };
	/// 对 mWorldPosition 整体缩放（默认 1）。只调块与块远近：优先改这个或改下面「一步长度」
	inline static f32 mChunkSpacingScale{ 4.90f };
	/// 一步的世界长度（米）；>0 时强制每块间距为该长度，方向与 mWorldPosition 相同；0 表示不用，仅用 mWorldPosition×Scale
	inline static f32 mChunkSpacingDistance{ 0.0f };

	/// 碰撞格子（与 mChunkColliderCell* 配合；高度 Y 恒为满格 cellY）：
	/// 0 无 | 1 满格 | 2 宽(X)半格 | 3 长(Z)半格 | 4 宽长各半 | 5 宽长各 1/4（格心）
	/// | 6/7：X 同 5 贴左/右；Z 总长 mHeziType6And7LengthZ（世界单位）
	/// | 8/9：X 满格宽；Z 总长为格深 1/4，分别贴格子 −Z / +Z 侧；其它值不生成
	inline static std::vector<std::vector<u32>> mModelOneHezi;
	inline static std::vector<std::vector<u32>> mModelTwoHezi;
	inline static std::vector<std::vector<u32>> mModelThreeHezi;
	inline static std::vector<std::vector<u32>> mModelFourHezi;
	inline static std::vector<std::vector<u32>> mModelFiveHezi;

	inline static std::vector<std::vector<u32>> mModelTwoFenpei;
	inline static std::vector<std::vector<u32>> mModelThreeFenpei;

	/// 区块内碰撞体格子世界尺寸（与 MapLevel 围墙格类似）
	inline static f32 mChunkColliderCellX{ 3.0f };
	inline static f32 mChunkColliderCellZ{ 3.0f };
	inline static f32 mChunkColliderCellY{ 3.0f };

	/// Hezi 编码 6、7：沿 Z 的总长度（世界单位），与 cellZ 无关
	inline static f32 mHeziType6And7LengthZ{ 3.0f };

	/// 位置门控：玩家沿步长投影 > 队首锚点 + 该系数 × 一步长度 时才开始下面的延时（0.5≈队首块中点附近）
	inline static f32 mChunkLoopMidThreshold{ 0.5f };
	/// 满足位置门控后，再经过这么多秒（TimerManager 时间）才执行一次接龙
	inline static f64 mChunkLoopRecycleDelaySec{ 0.45 };
	/// 接龙后短时间内不再进入门控计时，避免同一区域连续触发（秒）
	inline static f64 mChunkLoopPostRecycleCooldownSec{ 0.08 };
	inline static std::string mChunkLoopTrackerName{ "heroOne" };

	TestMapLoadLevel() = default;
	~TestMapLoadLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	/// 仅预热模型读取（Assimp），不生成实体；可在进入 TwoLevel 前调用以减轻首帧卡顿。
	static void prewarmModelsOnce();
	/// 教学阶段是否仍在进行中（第4区块未走出时为 true）。
	static bool isTutorialPhaseActive();

	/// 是否已达到胜利条件（跑到第 9 个区块中点）
	static bool isGameVictory() noexcept;
};

void ff_pin_test_map_load_level_tu();
