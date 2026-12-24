#include "EntityCreateLevel.hpp"

#include "../AnimationLevel/AnimationLevel.hpp"
#include "../TwoLevel/TwoLevel.hpp"
#include "../PhysicsLevel/physicsDebugBoxes.h"
#include "../Component/Phycically/CollidableMovable.hpp"
#include "../Component/Phycically/PhysicsAabb.hpp"
#include "../Component/Phycically/PlanarKinetics.hpp"
#include "../Component/Phycically/Speed.hpp"
#include "../TestMapLoadLevel/TestMapLoadLevel.hpp"
#include "../../../ff/loader/assimpLoader.h"

#include <string>


gg::EntityID EntityCreateLevel::spawnHeroAt(gg::Commands& cmd, f32 x, f32 y, f32 z, f32 idleAnimPhase, const PhysicsAabb& heroAabb) {
	//return cmd.spawnEntity<
	//	Position,
	//	Rotation,
	//	Scale,
	//	RC::RenderObject,
	//	RC::MeshPath,
	//	RC::Material,
	//	RC::AnimationState,
	//	Speed,
	//	PlanarKinetics,
	//	Direction,
	//	PhysicsAabb,
	//	CollidableMovable,
	//    aaa
	//>(
	//	Position(x, y, z),
	//	Rotation(0.0f, 0.0f, 0.0f),
	//	Scale(1.0f, 1.0f, 1.0f),
	//	RC::RenderObject("game"),
	//	RC::MeshPath("assets/TwoLevel/models/rural/ruralPerson.glb"),
	//	RC::Material(RC::MaterialType::Phong,
	//		RC::Uniforms(RC::make_uniform(RC::MaterialInfo::DiffuseMap, std::string("assets/TwoLevel/models/rural/texture0.png")))),
	//	RC::AnimationState(idleAnimPhase, AnimationLevel::mClipRun, 0.2f),
	//	Speed{},
	//	PlanarKinetics{},
	//	Direction{},
	//	PhysicsAabb(heroAabb),
	//	CollidableMovable{},
	//	aaa()
	//);

	// 不挂 RC::Material：与街景房子相同，由 Assimp 按 glb 生成 ff::MeshPbrMaterial（含 BASE_COLOR / MR 等）
	return cmd.spawnEntity<
		Position,
		Rotation,
		Scale,
		RC::RenderObject,
		RC::MeshPath,
		RC::AnimationState,
		Speed,
		PlanarKinetics,
		Direction,
		PhysicsAabb,
		CollidableMovable
	>(
		Position(x, y, z),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(2.0f, 2.2f, 2.0f),
		RC::RenderObject("game"),
		RC::MeshPath("assets/TwoLevel/models/rural/ruralPerson.glb"),
		RC::AnimationState(idleAnimPhase, AnimationLevel::mClipIdle, 0.2f),
		Speed{},
		PlanarKinetics{},
		Direction{},
		PhysicsAabb(heroAabb),
		CollidableMovable{}
	);
}

gg::EntityID EntityCreateLevel::spawnHeroTwoAt(gg::Commands& cmd, f32 x, f32 y, f32 z, f32 idleAnimPhase,
	const PhysicsAabb& heroAabb) {
	return cmd.spawnEntity<
		Position,
		Rotation,
		Scale,
		RC::RenderObject,
		RC::MeshPath,
		RC::AnimationState,
		Speed,
		PlanarKinetics,
		Direction,
		PhysicsAabb,
		CollidableMovable
	>(
		Position(x, y, z),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(2.0f, 2.2f, 2.0f),
		RC::RenderObject("game"),
		RC::MeshPath("assets/TwoLevel/models/person/personTwoP2.glb"),
		RC::AnimationState(idleAnimPhase, AnimationLevel::mP2Stop, 0.3f),
		Speed{},
		PlanarKinetics{},
		Direction{},
		PhysicsAabb(heroAabb),
		CollidableMovable{}
	);
}

void EntityCreateLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)adm;

	(void)ff::AssimpLoader::load("assets/TwoLevel/models/rural/ruralPerson.glb");
	(void)ff::AssimpLoader::load("assets/TwoLevel/models/person/personTwoP2.glb");

	TwoLevel::clearEntityRegistry();

	map_level_scene::spawnDirectionalLight(cmd);
	f32 spawnZ = 0.0f;
#if !FF_USE_BLOCK_TEST_MODE
	// 教学区块从世界原点累计：人物出生在教学块（区块4）中点。
	const f32 cellZ = (TestMapLoadLevel::mFourChunkInfo.cellSizeZ > 1.0e-5f)
		? TestMapLoadLevel::mFourChunkInfo.cellSizeZ
		: TestMapLoadLevel::mChunkColliderCellZ;
	if (!TestMapLoadLevel::mModelFourHezi.empty() && cellZ > 1.0e-5f)
		spawnZ = static_cast<f32>(TestMapLoadLevel::mModelFourHezi.size()) * cellZ * 0.5f;
#endif
	// 整体沿 +Z（前进方向）平移，修正出生点相对场景的位置
	spawnZ += 10.0f;
	const gg::EntityID h1 = spawnHeroAt(cmd, 0.0f, 0.0f, spawnZ, AnimationLevel::mIdleAnimTimePhaseHeroOne,
		PhysicsAabb{ -0.9f, 0.0f, -0.9f, 0.9f, 3.6f, 0.9f });
	const gg::EntityID h2 = spawnHeroTwoAt(cmd, 2.0f, 0.0f, spawnZ, AnimationLevel::mIdleAnimTimePhaseHeroTwo,
		PhysicsAabb{ -0.99f, 0.0f, -0.99f, 0.99f, 3.51f, 0.99f });

	// 名字自拟，与其它子系统约定同一字符串即可
	if (map_level_scene::mDirectionalLightId)
		TwoLevel::registerEntity("directionalLight", map_level_scene::mDirectionalLightId);
	if (h1) TwoLevel::registerEntity("heroOne", h1);
	if (h2) TwoLevel::registerEntity("heroTwo", h2);

	for (int i = 0; i < kCoupleRopeBeadCount; ++i) {
		const gg::EntityID bead = physics_debug_spawn_rope_bead(cmd, kCoupleRopeBeadUniformScale, i);
		if (bead)
			TwoLevel::registerEntity("coupleRopeBead" + std::to_string(i), bead);
	}

	// 静态障碍：PhysicsAabb + Position，不要 CollidableMovable，仍参与 AABB 相交检测、挡人但不互推。
}
