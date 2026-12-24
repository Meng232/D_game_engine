#include "TestMapLoadLevel.hpp"
#include "ChainDropReactive.hpp"

#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h" // RC::RenderObject, RC::MeshPath
#include "../Component/Phycically/CollidableMovable.hpp"
#include "../Component/Phycically/HeroPushReactive.hpp"
#include "../Component/Phycically/PlanarKinetics.hpp"
#include "../Component/Phycically/PhysicsAabb.hpp"
#include "../Component/Phycically/Speed.hpp"
#include "../MapLevel/mapLevelScene.hpp"
#include "../TwoLevel/TwoLevel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_set>

static constexpr u32 kLoopChunkSlotCount = 3u;
/// logical：0=区块1，1=2，2=3，3=4教学，4=5。1/2/3 各 2 份物理包以免窗口内出现同号相邻接龙（如 1,2,2）。
/// 物理包下标：0–1→logical0，2–3→1，4–5→2，6→3，7→4。
static constexpr u32 kChunkPhysBundleCount = 8u;
static bool gTestMapModelsPrewarmed = false;

static std::array<std::vector<gg::EntityID>, kChunkPhysBundleCount> gChunkBundleEntityIds{};
struct HeroPushResetSpec {
	gg::EntityID entity{ 0 };
	gm::vec3 localPosition{};
};
static std::array<std::vector<HeroPushResetSpec>, kChunkPhysBundleCount> gChunkBundleHeroPushResetSpecs{};
static std::array<gm::vec3, kChunkPhysBundleCount> gBundleAnchorWorld{};
static std::array<u32, kLoopChunkSlotCount> gChunkSlotPhysBundle{}; // 每可见槽当前绑定的物理包
static std::array<std::vector<gg::EntityID>, kLoopChunkSlotCount> gChunkSlotEntityIds{};
static std::array<gm::vec3, kLoopChunkSlotCount> gChunkSlotAnchorsWorld{};
static std::array<f32, kLoopChunkSlotCount> gChunkSlotLengths{ 0.0f, 0.0f, 0.0f };
static std::array<u32, kLoopChunkSlotCount> gChunkSlotLogicalIds{ 0u, 0u, 0u };
static bool gChunkLoopTutorialPending = false;
static u32 gPostTutorialSpawnCount = 0u;
/// 玩家沿跑道方向越过区块「中点门」的次数（含教学块）；第 9 次视为胜利
// 区块中点门控：用于胜利判定
static bool gWasPastGate = false;
// 胜利阶段：0=尚未经过 five 区块中点；1=已经经过 five 中点，等待其后一个区块的中点；2=已胜利
static u32 gVictoryPhase = 0u;
static bool gGameVictory = false;
static std::vector<std::vector<u32>>* heziForLogicalSlot(u32 slot);
static TestMapLoadLevel::ChunkInfo* chunkInfoForLogicalSlot(u32 slot);

/// 接龙延时：-1 表示未在计时；>=0 为 getCurrentTime() 时刻开始满足门控
static f64 gChunkLoopArmStartedAt = -1.0;
static f64 gChunkLoopNextArmAllowedAt = 0.0;

static f32 vecDot(const gm::vec3& a, const gm::vec3& b) {
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static f32 vecLen(const gm::vec3& v) {
	return std::sqrt(vecDot(v, v));
}

static f32 chunkLengthFromHeziRows(u32 logicalSlot) {
	auto* hezi = heziForLogicalSlot(logicalSlot);
	if (!hezi || hezi->empty())
		return 0.0f;
	auto* cinfo = chunkInfoForLogicalSlot(logicalSlot);
	const f32 cellZ = (cinfo && cinfo->cellSizeZ > 1.0e-5f) ? cinfo->cellSizeZ : TestMapLoadLevel::mChunkColliderCellZ;
	if (cellZ <= 1.0e-5f)
		return 0.0f;
	return static_cast<f32>(hezi->size()) * cellZ;
}

static f32 chunkLengthForLogicalSlot(u32 logicalSlot) {
	f32 len = chunkLengthFromHeziRows(logicalSlot);
	auto* cinfo = chunkInfoForLogicalSlot(logicalSlot);
	if (len <= 1.0e-5f && cinfo && cinfo->length > 1.0e-5f)
		len = cinfo->length;
	if (cinfo)
		len += cinfo->lengthOffset;
	if (len <= 1.0e-5f)
		len = 1.0f;
	return len;
}

static f32 chunkLateralForLogicalSlot(u32 logicalSlot) {
	auto* cinfo = chunkInfoForLogicalSlot(logicalSlot);
	return cinfo ? cinfo->lateralOffset : 0.0f;
}

static u32 nextLogicalSlotAfterTutorial() {
	// 教学块已占 4；首槽接龙后全局顺序为 4,1,2,3,1,2,3,5，再 1,2,3 循环。
	// logical: 0=1,1=2,2=3,3=4,4=5 → 首块后追加 3,1,2,3,1,2,3,5。
	static constexpr u32 kPreamble[] = { 2u, 0u, 1u, 2u, 0u, 1u, 2u, 4u };
	if (gPostTutorialSpawnCount < static_cast<u32>(std::size(kPreamble))) {
		return kPreamble[gPostTutorialSpawnCount++];
	}
	const u32 idx = (gPostTutorialSpawnCount - static_cast<u32>(std::size(kPreamble))) % 3u;
	++gPostTutorialSpawnCount;
	return idx; // 0,1,2 => 1,2,3 循环
}

static gm::vec3 lateralRightFromStep(const gm::vec3& step) {
	const f32 len = vecLen(step);
	if (len <= 1.0e-5f)
		return { 1.0f, 0.0f, 0.0f };
	const f32 dx = step[0] / len;
	const f32 dz = step[2] / len;
	return { dz, 0.0f, -dx };
}

static f32 chunkLengthFromModelOneHeziZ() {
	if (TestMapLoadLevel::mModelOneHezi.empty())
		return 0.0f;
	const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
	if (cellZ <= 1.0e-5f)
		return 0.0f;
	return static_cast<f32>(TestMapLoadLevel::mModelOneHezi.size()) * cellZ;
}

static f32 tutorialChunkForwardSpan() {
	const auto& hezi = TestMapLoadLevel::mModelFourHezi;
	if (hezi.empty())
		return 0.0f;
	const f32 cellZ = (TestMapLoadLevel::mFourChunkInfo.cellSizeZ > 1.0e-5f)
		? TestMapLoadLevel::mFourChunkInfo.cellSizeZ
		: TestMapLoadLevel::mChunkColliderCellZ;
	if (cellZ <= 1.0e-5f)
		return 0.0f;
	return static_cast<f32>(hezi.size()) * cellZ;
}

/// 实际「块间距」向量：先 mWorldPosition×mChunkSpacingScale，若 mChunkSpacingDistance>0 再按该长度归一拉伸
static gm::vec3 chunkStepWorld() {
	const gm::vec3& w = TestMapLoadLevel::mWorldPosition;
	const f32 sc = TestMapLoadLevel::mChunkSpacingScale;
	gm::vec3 v = { w[0] * sc, w[1] * sc, w[2] * sc };
	const f32 len = vecLen(v);
	gm::vec3 dir = { 0.0f, 0.0f, 1.0f };
	if (len > 1e-5f)
		dir = { v[0] / len, v[1] / len, v[2] / len };

	// 以一区块碰撞网格真实长度作为一步长度：rows * mChunkColliderCellZ
	const f32 chunkLen = chunkLengthFromModelOneHeziZ();
	if (chunkLen > 1e-5f)
		return { dir[0] * chunkLen, dir[1] * chunkLen, dir[2] * chunkLen };

	// 回退：沿旧参数（若设置了固定一步长度则优先）
	const f32 dist = TestMapLoadLevel::mChunkSpacingDistance;
	if (dist > 1e-5f)
		return { dir[0] * dist, dir[1] * dist, dir[2] * dist };
	return v;
}

static void addDeltaToEntities(gg::WorldAdmin& adm, std::vector<gg::EntityID>& ids, const gm::vec3& d) {
	auto* q = adm.querier;
	if (!q)
		return;
	for (gg::EntityID e : ids) {
		if (!e || !q->isHasComponent<Position>(e))
			continue;
		auto* pos = q->getComponent<Position>(e);
		const gm::vec3 p = pos->getPosition();
		pos->setPosition(p[0] + d[0], p[1] + d[1], p[2] + d[2]);
	}
}

static void spawnPhysChunkBundleAt(gg::Commands& cmd, u32 physIdx, const gm::vec3& origin);
static u32 logicalSlotForPhysBundle(u32 physIdx) {
	if (physIdx >= 6u)
		return physIdx == 6u ? 3u : 4u;
	return physIdx / 2u;
}

static void movePhysBundleToAnchor(gg::WorldAdmin& adm, gg::Querier* q, u32 physIdx, const gm::vec3& targetAnchor) {
	if (physIdx >= kChunkPhysBundleCount || gChunkBundleEntityIds[physIdx].empty())
		return;
	gm::vec3& cur = gBundleAnchorWorld[physIdx];
	const gm::vec3 d = {
		targetAnchor[0] - cur[0],
		targetAnchor[1] - cur[1],
		targetAnchor[2] - cur[2]
	};
	if (vecLen(d) > 1.0e-4f)
		addDeltaToEntities(adm, gChunkBundleEntityIds[physIdx], d);
	cur = targetAnchor;
	if (!q)
		return;
	for (gg::EntityID e : gChunkBundleEntityIds[physIdx]) {
		if (!e || !q->isHasComponent<ChainDropReactive>(e))
			continue;
		q->getComponent<ChainDropReactive>(e)->setTriggered(false);
	}
	for (const auto& spec : gChunkBundleHeroPushResetSpecs[physIdx]) {
		if (!spec.entity || !q->isHasComponent<Position>(spec.entity))
			continue;
		auto* pos = q->getComponent<Position>(spec.entity);
		pos->setPosition(
			targetAnchor[0] + spec.localPosition[0],
			targetAnchor[1] + spec.localPosition[1],
			targetAnchor[2] + spec.localPosition[2]);
		if (q->isHasComponent<Speed>(spec.entity))
			q->getComponent<Speed>(spec.entity)->clearMotion();
		if (q->isHasComponent<HeroPushReactive>(spec.entity))
			q->getComponent<HeroPushReactive>(spec.entity)->timedMoveRemainSec = 0.0f;
	}
}

/// 为三个 logical 类型各选一个物理包（同 logical 的 1/2/3 用双份之一，避免与另两槽冲突）。
static void assignPhysBundlesToSlots(u32 t0, u32 t1, u32 t2, std::array<u32, kLoopChunkSlotCount>& outPhys) {
	std::array<bool, kChunkPhysBundleCount> used{};
	auto claim = [&](u32 logical) -> u32 {
		if (logical == 3u) {
			used[6] = true;
			return 6u;
		}
		if (logical == 4u) {
			used[7] = true;
			return 7u;
		}
		const u32 a = logical * 2u;
		const u32 b = a + 1u;
		if (!used[a]) {
			used[a] = true;
			return a;
		}
		used[b] = true;
		return b;
	};
	outPhys[0] = claim(t0);
	outPhys[1] = claim(t1);
	outPhys[2] = claim(t2);
}

static void destroyChunkBundles(gg::Commands& cmd) {
	for (auto& b : gChunkBundleEntityIds) {
		for (gg::EntityID e : b) {
			if (e)
				cmd.removeEntities(e);
		}
		b.clear();
	}
	for (u32 i = 0; i < kChunkPhysBundleCount; ++i)
		gBundleAnchorWorld[i] = { 0.0f, 0.0f, 0.0f };
	for (auto& specs : gChunkBundleHeroPushResetSpecs)
		specs.clear();
}

static std::vector<TestMapLoadLevel::ModelInfo>* modelsForLogicalSlot(u32 slot) {
	switch (slot) {
	case 0: return &TestMapLoadLevel::mOneModelInfos;
	case 1: return &TestMapLoadLevel::mTwoModelInfos;
	case 2: return &TestMapLoadLevel::mThreeModelInfos;
	case 3: return &TestMapLoadLevel::mFourModelInfos;
	case 4: return &TestMapLoadLevel::mFiveModelInfos;
	default: return nullptr;
	}
}

static TestMapLoadLevel::ChunkInfo* chunkInfoForLogicalSlot(u32 slot) {
	switch (slot) {
	case 0: return &TestMapLoadLevel::mOneChunkInfo;
	case 1: return &TestMapLoadLevel::mTwoChunkInfo;
	case 2: return &TestMapLoadLevel::mThreeChunkInfo;
	case 3: return &TestMapLoadLevel::mFourChunkInfo;
	case 4: return &TestMapLoadLevel::mFiveChunkInfo;
	default: return nullptr;
	}
}

static std::vector<std::vector<u32>>* heziForLogicalSlot(u32 slot) {
	switch (slot) {
	case 0: return &TestMapLoadLevel::mModelOneHezi;
	case 1: return &TestMapLoadLevel::mModelTwoHezi;
	case 2: return &TestMapLoadLevel::mModelThreeHezi;
	case 3: return &TestMapLoadLevel::mModelFourHezi;
	case 4: return &TestMapLoadLevel::mModelFiveHezi;
	default: return nullptr;
	}
}

static void ensureDefaultChunkOneIfEmpty() {
	auto& one = TestMapLoadLevel::mOneModelInfos;
	if (!one.empty())
		return;

	float scaleII = 2.4f;
	//float scaleII = 1.8f;
	float houseScale = 3.0f;

	TestMapLoadLevel::ModelInfo m;
	m.modelPath = "assets/TwoLevel/models/houseOne/hy.glb";
	m.scale = { houseScale, houseScale, houseScale };
	m.position = { 0.0f, 0.0f, 0.0f };
	m.rotation = { 0.0f, 0.0f, 0.0f };
	one.push_back(std::move(m));

	TestMapLoadLevel::ModelInfo mainQiao;
	mainQiao.modelPath = "assets/TwoLevel/models/mainQiao/mainqq.glb";
	mainQiao.scale = { scaleII, scaleII, scaleII };
	mainQiao.position = { 0.0f, -20.7f, 0.0f };
	mainQiao.rotation = { 0.0f, 90.0f, 0.0f };
	one.push_back(std::move(mainQiao));



	TestMapLoadLevel::ModelInfo trea; //树干

	trea.modelPath = "assets/TwoLevel/models/trea/trea.glb";
	//trea.position = gm::vec3{ -4.0f, 0.0f, 28.0f };
	trea.position = gm::vec3{ -4.0f, 0.0f, 28.0f };
	trea.scale = gm::vec3{ 15.0f, 15.0f, 15.0f };
	trea.rotation = gm::vec3{ 0.0f, 90.0f, 50.0f };

	trea.heroPushReactive = true;
	trea.heroPushAabbMin = gm::vec3{ -3.0f, -3.0f, -9.0f };
	trea.heroPushAabbMax = gm::vec3{ 3.0f, 3.0f, 9.0f };
	trea.heroPushNudgePerFrame = 0.26f;
	trea.heroLikeCollision = true;
	trea.heroPushSustainMove = true;
	trea.heroPushSustainSpeed = 12.0f;
	trea.heroPushSideClassifyByXOnly = true;
	trea.heroPushCollideAsHeroPairLike = true;
	trea.heroPushHeroCollisionOnly = true;
	one.push_back(std::move(trea));


	TestMapLoadLevel::ModelInfo mutong; //木桶

	mutong.modelPath = "assets/TwoLevel/models/wooden/wooden.glb";
	mutong.position = gm::vec3{ 7.0f, 0.0f, 28.0f };
	mutong.scale = gm::vec3{ 5.0f, 5.0f, 5.0f };
	mutong.rotation = gm::vec3{ 0.0f, 0.0f, 0.0f };

	mutong.heroPushReactive = true;
	mutong.heroPushAabbMin = gm::vec3{ -2.3f, -2.3f, -2.3f };
	mutong.heroPushAabbMax = gm::vec3{ 2.3f, 2.3f, 2.3f };
	mutong.heroPushNudgePerFrame = 0.05f;
	mutong.heroLikeCollision = true;
	mutong.heroPushTimedMoveOnCollision = true;
	mutong.heroPushTimedMoveDurationSec = 0.28f;
	mutong.heroPushTimedMoveSpeed = 4.2f;
	one.push_back(std::move(mutong));


	if (TestMapLoadLevel::mModelOneHezi.empty()) {
		TestMapLoadLevel::mModelOneHezi = {
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 1, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 1, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 1, 1, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 1, 1, 6, 0, 0, 0, 0, 0, 2 ,1,0,0},
			{ 0,1,1,1, 1, 7, 0, 0, 0, 0, 1, 1, 2 ,1,0,0},
			{ 1,1,1,1, 1, 6, 0, 0, 0, 0, 6, 1, 1 ,1,1,1},
			{ 0,0,0,2, 0, 0, 0, 0, 0, 0, 0, 0, 2 ,1,0,0},
			{ 0,0,0,2, 0, 0, 0, 0, 0, 0, 0, 0, 2 ,1,0,0},
			{ 0,0,0,2, 0, 0, 0, 0, 0, 0, 0, 0, 2 ,0,0,0},
			{ 1,1,1,2, 1, 7, 0, 0, 0, 0, 6, 1, 2 ,0,0,0},
			{ 0,0,0,0, 0, 1, 1, 6, 0, 0, 0, 0, 2 ,1,1,1},
			{ 0,0,0,0, 0, 0, 1, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
			//{ 0,0,0,0, 0, 0, 0, 6, 0, 0, 0, 0, 2 ,0,0,0},
		};
	}
	if (TestMapLoadLevel::mOneChunkInfo.length <= 0.0f) {
		TestMapLoadLevel::mOneChunkInfo.length = chunkLengthFromModelOneHeziZ();
	}
}

static void ensureDefaultChunkTwoIfEmpty() {


	float scaleII = 2.4f;
//	float scaleII = 1.8f;

	float houseScale = 20.0f;
	auto& two = TestMapLoadLevel::mTwoModelInfos;
	if (!two.empty())
		return;
	TestMapLoadLevel::ModelInfo m;
	m.modelPath = "assets/TwoLevel/models/houseTwo/jjj.glb";
	m.scale = { houseScale, houseScale, houseScale };
	m.position = { 3.0f, 12.0f, 0.0f };
	m.rotation = { 0.0f, 0.0f, 0.0f };
	two.push_back(std::move(m));

	TestMapLoadLevel::ModelInfo mainQiao;
	mainQiao.modelPath = "assets/TwoLevel/models/mainQiao/mainqq.glb";
	mainQiao.scale = { scaleII, scaleII, scaleII };
	mainQiao.position = { 0.0f, -20.7f, 0.0f };
	mainQiao.rotation = { 0.0f, 90.0f, 0.0f };
	two.push_back(std::move(mainQiao));

	//float scaleII = 20.0f;
	////float scaleII = 1.8f;

	//float houseScale = 20.0f;
	//auto& two = TestMapLoadLevel::mTwoModelInfos;
	//if (!two.empty())
	//	return;
	//TestMapLoadLevel::ModelInfo m;
	//m.modelPath = "assets/TwoLevel/models/houseTwo/jjj.glb";
	//m.scale = { houseScale, houseScale, houseScale };
	//m.position = { 3.0f, 12.0f, 0.0f };
	//m.rotation = { 0.0f, 0.0f, 0.0f };
	//two.push_back(std::move(m));

	//TestMapLoadLevel::ModelInfo mainQiao;
	//mainQiao.modelPath = "assets/TwoLevel/models/mainQiao/textureQiaodun.glb";
	//mainQiao.scale = { scaleII, scaleII, scaleII };
	//mainQiao.position = { 0.0f, 0.0f, 0.0f };
	//mainQiao.rotation = { 0.0f, 90.0f, 0.0f };
	//two.push_back(std::move(mainQiao));





	TestMapLoadLevel::ModelInfo trea; //树干

	trea.modelPath = "assets/TwoLevel/models/trea/trea.glb";
	//trea.position = gm::vec3{ -4.0f, 0.0f, 28.0f };
	trea.position = gm::vec3{ 15.50f, -2.0f, 28.0f };
	trea.scale = gm::vec3{ 15.0f, 15.0f, 15.0f };
	trea.rotation = gm::vec3{ 0.0f, 90.0f, -50.0f };

	trea.heroPushReactive = true;
	trea.heroPushAabbMin = gm::vec3{ -4.50f, -3.0f, -9.0f };
	trea.heroPushAabbMax = gm::vec3{ 3.0f, 3.0f, 9.0f };
	trea.heroPushNudgePerFrame = 0.26f;
	trea.heroLikeCollision = true;
	trea.heroPushSustainMove = true;
	trea.heroPushSustainSpeed = 12.0f;
	trea.heroPushSideClassifyByXOnly = true;
	trea.heroPushCollideAsHeroPairLike = true;
	trea.heroPushHeroCollisionOnly = true;
	two.push_back(std::move(trea));


	TestMapLoadLevel::ModelInfo mutong; //木桶

	mutong.modelPath = "assets/TwoLevel/models/wooden/wooden.glb";
	mutong.position = gm::vec3{ -1.0f, 0.0f, 28.0f };
	mutong.scale = gm::vec3{ 5.0f, 5.0f, 5.0f };
	mutong.rotation = gm::vec3{ 0.0f, 0.0f, 0.0f };

	mutong.heroPushReactive = true;
	mutong.heroPushAabbMin = gm::vec3{ -2.3f, -2.3f, -2.3f };
	mutong.heroPushAabbMax = gm::vec3{ 2.3f, 2.3f, 2.3f };
	mutong.heroPushNudgePerFrame = 0.05f;
	mutong.heroLikeCollision = true;
	mutong.heroPushTimedMoveOnCollision = true;
	mutong.heroPushTimedMoveDurationSec = 0.28f;
	mutong.heroPushTimedMoveSpeed = 4.2f;
	two.push_back(std::move(mutong));


	TestMapLoadLevel::ModelInfo mutongT; //木桶

	mutongT.modelPath = "assets/TwoLevel/models/wooden/wooden.glb";
	mutongT.position = gm::vec3{ -1.0f, 0.0f, -40.0f };
	mutongT.scale = gm::vec3{ 5.0f, 5.0f, 5.0f };
	mutongT.rotation = gm::vec3{ 0.0f, 0.0f, 0.0f };

	mutongT.heroPushReactive = true;
	mutongT.heroPushAabbMin = gm::vec3{ -2.3f, -2.3f, -2.3f };
	mutongT.heroPushAabbMax = gm::vec3{ 2.3f, 2.3f, 2.3f };
	mutongT.heroPushNudgePerFrame = 0.05f;
	mutongT.heroLikeCollision = true;
	mutongT.heroPushTimedMoveOnCollision = true;
	mutongT.heroPushTimedMoveDurationSec = 0.28f;
	mutongT.heroPushTimedMoveSpeed = 4.2f;
	two.push_back(std::move(mutongT));



	if (TestMapLoadLevel::mModelTwoHezi.empty()) {
		TestMapLoadLevel::mModelTwoHezi = {
			//{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 1, 1, 6, 0, 0, 0, 0, 2, 1, 1, 0 },
			{ 0, 0, 0, 1, 1, 1, 9, 9, 0, 0, 9, 9, 2, 1, 0, 0 },
			{ 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1 },
			{ 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 1, 1, 1, 2, 1, 1, 9, 9, 0, 0, 9, 9, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 1, 1, 6, 0, 0, 0, 0, 2, 1, 1, 1 },
			{ 0, 0, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			//{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			//{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
		};
	}
	if (TestMapLoadLevel::mTwoChunkInfo.length <= 0.0f) {
		const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
		if (cellZ > 1.0e-5f)
			TestMapLoadLevel::mTwoChunkInfo.length = static_cast<f32>(TestMapLoadLevel::mModelTwoHezi.size()) * cellZ;
	}
}

static void ensureDefaultChunkThreeIfEmpty() {
	auto& three = TestMapLoadLevel::mThreeModelInfos;

	float modelScale = 20.0f;
	float houseScale = 2.4f;

	if (three.empty()) {
		TestMapLoadLevel::ModelInfo m;
		m.modelPath = "assets/TwoLevel/models/houseThree/threehhh.glb";
		m.scale = { modelScale, modelScale, modelScale };
		m.position = { 0.0f, 9.50f, 0.0f };
		m.rotation = { 0.0f, 0.0f, 0.0f };
		three.push_back(std::move(m));

		TestMapLoadLevel::ModelInfo mainQiao;
		mainQiao.modelPath = "assets/TwoLevel/models/mainQiao/mainqq.glb";
		mainQiao.scale = { houseScale, houseScale, houseScale };
		mainQiao.position = { 0.0f, -20.7f, 0.0f };
		mainQiao.rotation = { 0.0f, 90.0f, 0.0f };
		three.push_back(std::move(mainQiao));
	}

	if (TestMapLoadLevel::mModelThreeHezi.empty()) {
		TestMapLoadLevel::mModelThreeHezi = {
		//	{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 1, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 5, 2, 1, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 5, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 5, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 5, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 1, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
			//{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
		//	{ 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 2, 0, 0, 0 },
		};
	}
	if (TestMapLoadLevel::mThreeChunkInfo.length <= 0.0f) {
		const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
		if (cellZ > 1.0e-5f)
			TestMapLoadLevel::mThreeChunkInfo.length = static_cast<f32>(TestMapLoadLevel::mModelThreeHezi.size()) * cellZ;
	}
}

static void ensureDefaultChunkFourIfEmpty() {
	auto& four = TestMapLoadLevel::mFourModelInfos;
	if (four.empty()) {
		TestMapLoadLevel::ModelInfo mainQiao;
		mainQiao.modelPath = "assets/TwoLevel/models/mainQiao/mainqq.glb";
		mainQiao.scale = { 2.4f, 2.4f, 2.4f };
		mainQiao.position = { 0.0f, -20.7f, 0.0f };
		mainQiao.rotation = { 0.0f, 90.0f, 0.0f };
		four.push_back(std::move(mainQiao));
	}

	// 四区块默认碰撞网格（独立定义，不再从三区块复制），可直接在这里开调。
	if (TestMapLoadLevel::mModelFourHezi.empty()) {
		TestMapLoadLevel::mModelFourHezi = {
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,1,6, 0,0,0,0, 2,1,0,0 },
			{ 0,0,0,0, 0,1,1,6, 0,0,0,0, 2,1,1,0 },
			{ 1,1,1,1, 1,1,1,6, 0,0,0,0, 2,1,1,1 },
			{ 1,1,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 },
			{ 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,2,1 },
			{ 1,6,0,0, 0,0,0,0, 0,0,0,0, 2,1,1,1 },
			{ 1,1,0,0, 0,0,0,0, 0,0,0,0, 2,1,1,0 },
			{ 1,1,1,1, 1,1,1,6, 0,0,0,0, 2,1,0,0 },
			{ 0,0,0,0, 0,1,1,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,1,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
			{ 0,0,0,0, 0,0,0,6, 0,0,0,0, 2,0,0,0 },
		};
	}
	if (TestMapLoadLevel::mFourChunkInfo.length <= 0.0f) {
		const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
		if (cellZ > 1.0e-5f)
			TestMapLoadLevel::mFourChunkInfo.length = static_cast<f32>(TestMapLoadLevel::mModelFourHezi.size()) * cellZ;
	}
}

static void ensureDefaultChunkFiveIfEmpty() {
	auto& five = TestMapLoadLevel::mFiveModelInfos;
	if (five.empty()) {
		float scale = 12.0f;

		for (int i = 0; i < 9; i++) {
			TestMapLoadLevel::ModelInfo chuan;
			chuan.modelPath = "assets/TwoLevel/models//chuan/chuanTex7.glb";
			chuan.position = gm::vec3{ 0.0f, -1.0f, (i - 4) * 16.0f };
			chuan.scale = gm::vec3{ scale * 1.3f, scale * 0.7f, scale * 1.2f };
			chuan.rotation = gm::vec3{ 0.0f, 180.0f, 0.0f };
			five.push_back(std::move(chuan));
		}

		// 锁链：相对实体 Position 的 PhysicsAabb；开 FF_DEBUG_PHYSICS_AABB 对齐猫贴图盒后改这两组数即可
		const gm::vec3 kSuolianPhysicsAabbMin{ -0.3f, -0.3f, -2.50f };
		const gm::vec3 kSuolianPhysicsAabbMax{ 0.3f, 0.3f, 2.50f };

		const float suolianScale = 1.0f;
		for (int i = 0; i < 18; i++) {
			TestMapLoadLevel::ModelInfo suolian;
			suolian.modelPath = "assets/TwoLevel/models/chuan/shuolianTes.glb";

			int frag = 0;
			if (i % 2 == 0)
				frag = 1;
			const int yfrag = i / 2;
			suolian.position = gm::vec3{ frag * 9.5f - 4.8f, 1.60f, yfrag * 16.0f - 56.0f };
			suolian.scale = gm::vec3{ suolianScale * 3.0f, suolianScale * 3.0f, suolianScale * 3.0f };
			suolian.rotation = gm::vec3{ 0.0f, 90.0f, 0.0f };
			suolian.chainDropReactive = true;
			suolian.chainPhysicsAabbMin = kSuolianPhysicsAabbMin;
			suolian.chainPhysicsAabbMax = kSuolianPhysicsAabbMax;
			five.push_back(std::move(suolian));
		}
	}

	if (TestMapLoadLevel::mModelFiveHezi.empty()) {
		TestMapLoadLevel::mModelFiveHezi = {
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
		    { 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 },
			{ 0,0,0,0, 0,1,6,0, 0,7,1,0, 0,0,0,0 }
		};
	}
	if (TestMapLoadLevel::mFiveChunkInfo.length <= 0.0f) {
		const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
		if (cellZ > 1.0e-5f)
			TestMapLoadLevel::mFiveChunkInfo.length = static_cast<f32>(TestMapLoadLevel::mModelFiveHezi.size()) * cellZ;
	}
}

static void spawnModelsForChunkAt(gg::Commands& cmd, u32 physIdx, const gm::vec3& chunkOrigin,
	const std::vector<TestMapLoadLevel::ModelInfo>& infos, std::vector<gg::EntityID>& outEntityIds) {
	auto& resetSpecs = gChunkBundleHeroPushResetSpecs[physIdx];
	for (const auto& mi : infos) {
		if (mi.modelPath.empty())
			continue;
		const f32 wx = chunkOrigin[0] + mi.position[0];
		const f32 wy = chunkOrigin[1] + mi.position[1];
		const f32 wz = chunkOrigin[2] + mi.position[2];
		gg::EntityID id{};
		if (mi.heroPushReactive && mi.chainDropReactive) {
			id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath, PhysicsAabb, HeroPushReactive, ChainDropReactive>(
				Position(wx, wy, wz),
				Rotation(mi.rotation[0], mi.rotation[1], mi.rotation[2]),
				Scale(mi.scale[0], mi.scale[1], mi.scale[2]),
				RC::RenderObject("game"),
				RC::MeshPath(mi.modelPath),
				PhysicsAabb(
					mi.heroPushAabbMin[0], mi.heroPushAabbMin[1], mi.heroPushAabbMin[2],
					mi.heroPushAabbMax[0], mi.heroPushAabbMax[1], mi.heroPushAabbMax[2]),
				HeroPushReactive(mi.heroPushNudgePerFrame),
				ChainDropReactive(mi.chainDropSpeed, mi.chainDropMinWorldY));
		}
		else if (mi.heroPushReactive && mi.heroLikeCollision) {
			id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath, PhysicsAabb, HeroPushReactive, CollidableMovable, Speed, PlanarKinetics>(
				Position(wx, wy, wz),
				Rotation(mi.rotation[0], mi.rotation[1], mi.rotation[2]),
				Scale(mi.scale[0], mi.scale[1], mi.scale[2]),
				RC::RenderObject("game"),
				RC::MeshPath(mi.modelPath),
				PhysicsAabb(
					mi.heroPushAabbMin[0], mi.heroPushAabbMin[1], mi.heroPushAabbMin[2],
					mi.heroPushAabbMax[0], mi.heroPushAabbMax[1], mi.heroPushAabbMax[2]),
				HeroPushReactive(
					mi.heroPushNudgePerFrame,
					mi.heroPushSustainMove,
					mi.heroPushSustainSpeed,
					mi.heroPushSideClassifyByXOnly,
					mi.heroPushCollideAsHeroPairLike,
					mi.heroPushHeroCollisionOnly,
					mi.heroPushTimedMoveOnCollision,
					mi.heroPushTimedMoveDurationSec,
					mi.heroPushTimedMoveSpeed),
				CollidableMovable{},
				Speed{},
				PlanarKinetics{});
		}
		else if (mi.heroPushReactive) {
			id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath, PhysicsAabb, HeroPushReactive>(
				Position(wx, wy, wz),
				Rotation(mi.rotation[0], mi.rotation[1], mi.rotation[2]),
				Scale(mi.scale[0], mi.scale[1], mi.scale[2]),
				RC::RenderObject("game"),
				RC::MeshPath(mi.modelPath),
				PhysicsAabb(
					mi.heroPushAabbMin[0], mi.heroPushAabbMin[1], mi.heroPushAabbMin[2],
					mi.heroPushAabbMax[0], mi.heroPushAabbMax[1], mi.heroPushAabbMax[2]),
				HeroPushReactive(
					mi.heroPushNudgePerFrame,
					mi.heroPushSustainMove,
					mi.heroPushSustainSpeed,
					mi.heroPushSideClassifyByXOnly,
					mi.heroPushCollideAsHeroPairLike,
					mi.heroPushHeroCollisionOnly,
					mi.heroPushTimedMoveOnCollision,
					mi.heroPushTimedMoveDurationSec,
					mi.heroPushTimedMoveSpeed));
		}
		else if (mi.chainDropReactive) {
			id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath, PhysicsAabb, ChainDropReactive>(
				Position(wx, wy, wz),
				Rotation(mi.rotation[0], mi.rotation[1], mi.rotation[2]),
				Scale(mi.scale[0], mi.scale[1], mi.scale[2]),
				RC::RenderObject("game"),
				RC::MeshPath(mi.modelPath),
				PhysicsAabb(
					mi.chainPhysicsAabbMin[0], mi.chainPhysicsAabbMin[1], mi.chainPhysicsAabbMin[2],
					mi.chainPhysicsAabbMax[0], mi.chainPhysicsAabbMax[1], mi.chainPhysicsAabbMax[2]),
				ChainDropReactive(mi.chainDropSpeed, mi.chainDropMinWorldY));
		}
		else {
			id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath>(
				Position(wx, wy, wz),
				Rotation(mi.rotation[0], mi.rotation[1], mi.rotation[2]),
				Scale(mi.scale[0], mi.scale[1], mi.scale[2]),
				RC::RenderObject("game"),
				RC::MeshPath(mi.modelPath));
		}
		if (id) {
			outEntityIds.push_back(id);
			if (mi.heroPushReactive) {
				resetSpecs.push_back(HeroPushResetSpec{
					id,
					gm::vec3{ mi.position[0], mi.position[1], mi.position[2] }
				});
			}
		}
	}
}

/// 0 无；1～7 同前；8/9：X 满格；Z 总长 cellZ/4，贴格 −Z / +Z（outOffsetZ）。Y 半高恒为 cellY/2。
static bool colliderSpecFromHeziCode(u32 code, f32 cellX, f32 cellZ, f32 cellY,
	f32& outHalfX, f32& outHalfY, f32& outHalfZ, f32& outOffsetX, f32& outOffsetZ) {
	outOffsetX = 0.0f;
	outOffsetZ = 0.0f;
	outHalfY = cellY * 0.5f;
	switch (code) {
	case 0:
		return false;
	case 1:
		outHalfX = cellX * 0.5f;
		outHalfZ = cellZ * 0.5f;
		return true;
	case 2:
		outHalfX = cellX * 0.25f;
		outHalfZ = cellZ * 0.5f;
		return true;
	case 3:
		outHalfX = cellX * 0.5f;
		outHalfZ = cellZ * 0.25f;
		return true;
	case 4:
		outHalfX = cellX * 0.25f;
		outHalfZ = cellZ * 0.25f;
		return true;
	case 5:
		outHalfX = cellX * 0.125f;
		outHalfZ = cellZ * 0.125f;
		return true;
	case 6: {
		outHalfX = cellX * 0.125f;
		outHalfZ = TestMapLoadLevel::mHeziType6And7LengthZ * 0.5f;
		outOffsetX = -3.0f * cellX / 8.0f;
		return true;
	}
	case 7: {
		outHalfX = cellX * 0.125f;
		outHalfZ = TestMapLoadLevel::mHeziType6And7LengthZ * 0.5f;
		outOffsetX = 3.0f * cellX / 8.0f;
		return true;
	}
	case 8: {
		outHalfX = cellX * 0.5f;
		outHalfZ = cellZ * 0.125f;
		outOffsetZ = -3.0f * cellZ / 8.0f;
		return true;
	}
	case 9: {
		outHalfX = cellX * 0.5f;
		outHalfZ = cellZ * 0.125f;
		outOffsetZ = 3.0f * cellZ / 8.0f;
		return true;
	}
	default:
		return false;
	}
}

static void spawnCollidersForChunkAt(gg::Commands& cmd, const gm::vec3& chunkOrigin,
	const std::vector<std::vector<u32>>& hezi, std::vector<gg::EntityID>& outEntityIds) {
	if (hezi.empty())
		return;
	const f32 cellX = TestMapLoadLevel::mChunkColliderCellX;
	const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
	const f32 cellY = TestMapLoadLevel::mChunkColliderCellY;
	if (cellX <= 0.0f || cellZ <= 0.0f || cellY <= 0.0f)
		return;

	const int rows = static_cast<int>(hezi.size());
	const int cols = static_cast<int>(hezi[0].size());
	const f32 cellHalfX = cellX * 0.5f;
	const f32 cellHalfZ = cellZ * 0.5f;
	const f32 spanX = static_cast<f32>(cols) * cellX;
	const f32 spanZ = static_cast<f32>(rows) * cellZ;

	for (int gx = 0; gx < rows; ++gx) {
		const auto& row = hezi[static_cast<size_t>(gx)];
		for (int gy = 0; gy < static_cast<int>(row.size()) && gy < cols; ++gy) {
			const u32 code = row[static_cast<size_t>(gy)];
			f32 halfX = 0.0f;
			f32 halfY = 0.0f;
			f32 halfZ = 0.0f;
			f32 offX = 0.0f;
			f32 offZ = 0.0f;
			if (!colliderSpecFromHeziCode(code, cellX, cellZ, cellY, halfX, halfY, halfZ, offX, offZ))
				continue;
			const f32 cx = chunkOrigin[0] - spanX * 0.5f + static_cast<f32>(gy) * cellX + cellHalfX + offX;
			const f32 cz = chunkOrigin[2] - spanZ * 0.5f + static_cast<f32>(gx) * cellZ + cellHalfZ + offZ;
			const f32 cy = chunkOrigin[1] + halfY;
			const gg::EntityID id = cmd.spawnEntity<Position, PhysicsAabb>(
				Position(cx, cy, cz),
				PhysicsAabb(-halfX, -halfY, -halfZ, halfX, halfY, halfZ));
			if (id)
				outEntityIds.push_back(id);
		}
	}
}

static void spawnPhysChunkBundleAt(gg::Commands& cmd, u32 physIdx, const gm::vec3& origin) {
	if (physIdx >= kChunkPhysBundleCount)
		return;
	const u32 logicalSlot = logicalSlotForPhysBundle(physIdx);
	auto& out = gChunkBundleEntityIds[physIdx];
	out.clear();
	gChunkBundleHeroPushResetSpecs[physIdx].clear();
	if (auto* infos = modelsForLogicalSlot(logicalSlot); infos && !infos->empty())
		spawnModelsForChunkAt(cmd, physIdx, origin, *infos, out);
	if (auto* hezi = heziForLogicalSlot(logicalSlot); hezi && !hezi->empty())
		spawnCollidersForChunkAt(cmd, origin, *hezi, out);
	gBundleAnchorWorld[physIdx] = origin;
}

void TestMapLoadLevel::prewarmModelsOnce() {
	if (gTestMapModelsPrewarmed)
		return;

	ensureDefaultChunkOneIfEmpty();
	ensureDefaultChunkTwoIfEmpty();
	ensureDefaultChunkThreeIfEmpty();
	ensureDefaultChunkFourIfEmpty();
	ensureDefaultChunkFiveIfEmpty();

	std::unordered_set<std::string> uniqueModelPaths{};
	auto collect = [&](const std::vector<ModelInfo>& infos) {
		for (const auto& mi : infos) {
			if (!mi.modelPath.empty())
				uniqueModelPaths.insert(mi.modelPath);
		}
	};
	collect(mOneModelInfos);
	collect(mTwoModelInfos);
	collect(mThreeModelInfos);
	collect(mFourModelInfos);
	collect(mFiveModelInfos);

	for (const auto& path : uniqueModelPaths)
		(void)ff::AssimpLoader::load(path);

	gTestMapModelsPrewarmed = true;
}

bool TestMapLoadLevel::isTutorialPhaseActive() {
#if FF_USE_BLOCK_TEST_MODE
	return false;
#else
	return gChunkLoopTutorialPending;
#endif
}

bool TestMapLoadLevel::isGameVictory() noexcept {
	return gGameVictory;
}

void TestMapLoadLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)adm;
	prewarmModelsOnce();
	vv.setSkybox("game", { "assets/TwoLevel/textures/newBackground.png" });
	map_level_scene::spawnDirectionalLight(cmd);
	vv.setAmbientLight("game", { 0.35f, 0.35f, 0.38f });

	destroyChunkBundles(cmd);
	for (auto& bucket : gChunkSlotEntityIds)
		bucket.clear();
	for (auto& len : gChunkSlotLengths)
		len = 0.0f;
	for (auto& id : gChunkSlotLogicalIds)
		id = 0u;
	for (auto& pb : gChunkSlotPhysBundle)
		pb = 0u;
	gChunkLoopArmStartedAt = -1.0;
	gChunkLoopNextArmAllowedAt = 0.0;
	gChunkLoopTutorialPending = false;
	gPostTutorialSpawnCount = 0u;
	gWasPastGate = false;
	gVictoryPhase = 0u;
	gGameVictory = false;

	ensureDefaultChunkOneIfEmpty();
	ensureDefaultChunkTwoIfEmpty();
	ensureDefaultChunkThreeIfEmpty();
	ensureDefaultChunkFourIfEmpty();
	ensureDefaultChunkFiveIfEmpty();

	const gm::vec3 step = chunkStepWorld();
	const f32 stepLen = vecLen(step);
	const gm::vec3 dir = (stepLen > 1.0e-5f) ? gm::vec3{ step[0] / stepLen, step[1] / stepLen, step[2] / stepLen } : gm::vec3{ 0.0f, 0.0f, 1.0f };
	const gm::vec3 right = lateralRightFromStep(step);

#if FF_USE_BLOCK_TEST_MODE
	{
		// 调试单块：logical 0=区块1，1=2…4=5；物理包 0–1→logical0，改 logicalSlot/physBundle 可换块
		const u32 logicalSlot = 1u;
		const u32 physBundle = 2u;
		const f32 chunkLen = chunkLengthForLogicalSlot(logicalSlot);
		const f32 lateral = chunkLateralForLogicalSlot(logicalSlot);
		const f32 centerForward = chunkLen * 0.5f;
		const gm::vec3 origin = {
			dir[0] * centerForward + right[0] * lateral,
			dir[1] * centerForward + right[1] * lateral,
			dir[2] * centerForward + right[2] * lateral
		};
		spawnPhysChunkBundleAt(cmd, physBundle, origin);
		gChunkSlotAnchorsWorld[0] = origin;
		gChunkSlotLengths[0] = chunkLen;
		gChunkSlotLogicalIds[0] = logicalSlot;
		gChunkSlotPhysBundle[0] = physBundle;
		gChunkSlotEntityIds[0] = gChunkBundleEntityIds[physBundle];
	}
	return;
#else
	// init 同一帧内实体尚未进入 Querier，不能 movePhysBundleToAnchor→getComponent；可见三包直接 spawn 在锚点，其余在远处 staging。
	std::array<u32, kLoopChunkSlotCount> phys{};
	assignPhysBundlesToSlots(3u, 0u, 1u, phys);

	std::array<gm::vec3, kLoopChunkSlotCount> slotOrigins{};
	f32 cursorForward = 0.0f;
	for (u32 slot = 0; slot < kLoopChunkSlotCount; ++slot) {
		const u32 logicalSlot = (slot == 0u) ? 3u : (slot == 1u ? 0u : 1u);
		const f32 chunkLen = chunkLengthForLogicalSlot(logicalSlot);
		const f32 lateral = chunkLateralForLogicalSlot(logicalSlot);
		const f32 centerForward = cursorForward + chunkLen * 0.5f;
		const gm::vec3 origin = {
			dir[0] * centerForward + right[0] * lateral,
			dir[1] * centerForward + right[1] * lateral,
			dir[2] * centerForward + right[2] * lateral
		};
		slotOrigins[slot] = origin;
		gChunkSlotAnchorsWorld[slot] = origin;
		gChunkSlotLengths[slot] = chunkLen;
		gChunkSlotLogicalIds[slot] = logicalSlot;
		gChunkSlotPhysBundle[slot] = phys[slot];
		cursorForward += chunkLen;
	}

	const f32 hideBack = 12000.0f;
	const f32 sideSep = 5000.0f;
	for (u32 t = 0; t < kChunkPhysBundleCount; ++t) {
		gm::vec3 spawnAt{};
		u32 onSlot = kLoopChunkSlotCount;
		for (u32 s = 0; s < kLoopChunkSlotCount; ++s) {
			if (phys[s] == t) {
				onSlot = s;
				break;
			}
		}
		if (onSlot < kLoopChunkSlotCount)
			spawnAt = slotOrigins[onSlot];
		else {
			spawnAt = {
				-dir[0] * hideBack - right[0] * sideSep * static_cast<f32>(t),
				-dir[1] * hideBack - right[1] * sideSep * static_cast<f32>(t),
				-dir[2] * hideBack - right[2] * sideSep * static_cast<f32>(t)
			};
		}
		spawnPhysChunkBundleAt(cmd, t, spawnAt);
	}

	for (u32 slot = 0; slot < kLoopChunkSlotCount; ++slot)
		gChunkSlotEntityIds[slot] = gChunkBundleEntityIds[phys[slot]];
	gChunkLoopTutorialPending = true;
#endif
}

void TestMapLoadLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	updateTestMapChainDropEntities(adm);
#if FF_USE_BLOCK_TEST_MODE
	(void)cmd;
	return;
#endif
	(void)cmd;

	const gm::vec3 step = chunkStepWorld();
	const f32 stepLen = vecLen(step);
	if (stepLen < 1e-5f)
		return;

	auto* q = adm.querier;
	if (!q)
		return;

	const gg::EntityID tracker = TwoLevel::entity(mChunkLoopTrackerName);
	if (!tracker || !q->isHasComponent<Position>(tracker))
		return;
	auto* pTrack = q->getComponent<Position>(tracker);
	if (!pTrack)
		return;
	const gm::vec3 pt = pTrack->getPosition();

	const f32 invLen = 1.0f / stepLen;
	const f32 tPlayer = vecDot(pt, step) * invLen;
	const f32 tHead = vecDot(gChunkSlotAnchorsWorld[0], step) * invLen;
	const bool pastGate = tPlayer > tHead + mChunkLoopMidThreshold * gChunkSlotLengths[0];

	const f64 now = getCurrentTime();

	// 胜利判定：经过 five 区块（logicalId=4）中点即算胜利。
	if (!gChunkLoopTutorialPending) {
		if (!gWasPastGate && pastGate) {
			const u32 headLogical = gChunkSlotLogicalIds[0];
			if (gVictoryPhase == 0u && headLogical == 4u) {
				gGameVictory = true;
				gVictoryPhase = 2u;
			}
		}
		gWasPastGate = pastGate;
	}

	if (gGameVictory)
		return;

	if (gChunkLoopTutorialPending) {
		// 以教学块前沿（最大 Z）为终点：任意一个主角超过前沿才切入正常跑酷。
		f32 tAnyHero = tPlayer;
		if (const gg::EntityID heroTwo = TwoLevel::entity("heroTwo"); heroTwo) {
			if (auto* p2 = q->getComponent<Position>(heroTwo)) {
				const f32 t2 = vecDot(p2->getPosition(), step) * invLen;
				if (t2 > tAnyHero)
					tAnyHero = t2;
			}
		}
		const f32 halfSpan = tutorialChunkForwardSpan() * 0.5f;
		const f32 tutorialExitT = tHead + ((halfSpan > 1.0e-5f) ? halfSpan : (stepLen * 0.5f));
		if (tAnyHero <= tutorialExitT)
			return;
		gChunkLoopTutorialPending = false;
		gChunkLoopArmStartedAt = -1.0;
		gChunkLoopNextArmAllowedAt = now;
		// 继续往下执行一次正常接龙：把教学块换成后续序列第一个区块（3）。
	}

	if (!pastGate) {
		gChunkLoopArmStartedAt = -1.0;
		return;
	}

	if (now < gChunkLoopNextArmAllowedAt)
		return;

	if (gChunkLoopArmStartedAt < 0.0)
		gChunkLoopArmStartedAt = now;

	if (now - gChunkLoopArmStartedAt < mChunkLoopRecycleDelaySec)
		return;

	const u32 nextLogical = nextLogicalSlotAfterTutorial();
	const f32 nextLen = chunkLengthForLogicalSlot(nextLogical);
	const f32 nextLateral = chunkLateralForLogicalSlot(nextLogical);
	const gm::vec3 dir = { step[0] * invLen, step[1] * invLen, step[2] * invLen };
	const gm::vec3 right = lateralRightFromStep(step);
	const f32 tTail = vecDot(gChunkSlotAnchorsWorld[2], step) * invLen;
	const f32 nextCenterT = tTail + (gChunkSlotLengths[2] + nextLen) * 0.5f;
	const gm::vec3 nextAnchor = {
		dir[0] * nextCenterT + right[0] * nextLateral,
		dir[1] * nextCenterT + right[1] * nextLateral,
		dir[2] * nextCenterT + right[2] * nextLateral
	};

	const gm::vec3 newA0 = gChunkSlotAnchorsWorld[1];
	const gm::vec3 newA1 = gChunkSlotAnchorsWorld[2];
	const gm::vec3 newA2 = nextAnchor;
	const u32 newT0 = gChunkSlotLogicalIds[1];
	const u32 newT1 = gChunkSlotLogicalIds[2];
	const u32 newT2 = nextLogical;

	std::array<u32, kLoopChunkSlotCount> phys{};
	assignPhysBundlesToSlots(newT0, newT1, newT2, phys);

	movePhysBundleToAnchor(adm, q, phys[0], newA0);
	movePhysBundleToAnchor(adm, q, phys[1], newA1);
	movePhysBundleToAnchor(adm, q, phys[2], newA2);

	gChunkSlotAnchorsWorld[0] = newA0;
	gChunkSlotAnchorsWorld[1] = newA1;
	gChunkSlotAnchorsWorld[2] = newA2;
	gChunkSlotLengths[0] = chunkLengthForLogicalSlot(newT0);
	gChunkSlotLengths[1] = chunkLengthForLogicalSlot(newT1);
	gChunkSlotLengths[2] = chunkLengthForLogicalSlot(newT2);
	gChunkSlotLogicalIds[0] = newT0;
	gChunkSlotLogicalIds[1] = newT1;
	gChunkSlotLogicalIds[2] = newT2;
	gChunkSlotPhysBundle[0] = phys[0];
	gChunkSlotPhysBundle[1] = phys[1];
	gChunkSlotPhysBundle[2] = phys[2];
	gChunkSlotEntityIds[0] = gChunkBundleEntityIds[phys[0]];
	gChunkSlotEntityIds[1] = gChunkBundleEntityIds[phys[1]];
	gChunkSlotEntityIds[2] = gChunkBundleEntityIds[phys[2]];

	gChunkLoopArmStartedAt = -1.0;
	gChunkLoopNextArmAllowedAt = now + mChunkLoopPostRecycleCooldownSec;
}

void TestMapLoadLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)adm;
	destroyChunkBundles(cmd);
	for (auto& bucket : gChunkSlotEntityIds)
		bucket.clear();
	gChunkLoopArmStartedAt = -1.0;
	gChunkLoopNextArmAllowedAt = 0.0;
}

void ff_pin_test_map_load_level_tu() {
	ff_pin_chain_drop_reactive_tu();
}

REGISTER_LEVEL(TestMapLoadLevel);
