#pragma once

#include "../../../src/component/basisComponent.h"

/**
 * 游戏侧 AABB 组件（最简单用法）。
 * min / max 为相对实体 Position 的偏移（世界 XYZ 轴，不随 yaw 旋转盒子——便于先做碰撞/调试）；
 * 世界对角点近似为 position + min、position + max。
 */
struct PhysicsAabb : public WorldChange<PhysicsAabb> {
	gm::vec3 min{};
	gm::vec3 max{};

	PhysicsAabb() = default;

	PhysicsAabb(gm::vec3 minB, gm::vec3 maxB) : min(minB), max(maxB) {}

	PhysicsAabb(f32 minX, f32 minY, f32 minZ, f32 maxX, f32 maxY, f32 maxZ)
		: min{ minX, minY, minZ }, max{ maxX, maxY, maxZ } {}
};
