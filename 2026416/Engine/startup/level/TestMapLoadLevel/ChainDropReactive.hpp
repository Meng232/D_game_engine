#pragma once

#include "gameCore.h"
#include "../../src/component/basisComponent.h"

/**
 * 锁链类实体标记：与 PhysicsAabb + Position + RC::RenderObject（及 MeshPath 等渲染组件）同挂。
 * 与 heroOne / heroTwo 的 PhysicsAabb 发生 3D 重叠后触发，之后实体世界 Y 以 dropSpeed 下降，不低于 minWorldY。
 *
 * 手动 spawn 示例（在任意 Level 的 init 里，数值请按调试包围盒改）：
 *   cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath, PhysicsAabb, ChainDropReactive>(
 *     Position(x,y,z), Rotation(...), Scale(...), RC::RenderObject("game"), RC::MeshPath("...glb"),
 *     PhysicsAabb(minX,minY,minZ,maxX,maxY,maxZ), ChainDropReactive(4.0f, -200.0f));
 */
struct ChainDropReactive : public WorldChange<ChainDropReactive> {
	bool triggered{ false };
	/// 下坠速度（世界单位/秒，沿 −Y）
	f32 dropSpeed{ 4.0f };
	/// Y 下限（世界坐标）
	f32 minWorldY{ -200.0f };

	ChainDropReactive() = default;

	ChainDropReactive(f32 speed, f32 minY) : dropSpeed(speed), minWorldY(minY) {}

	void setTriggered(bool v) {
		auto a = markOnExit();
		triggered = v;
	}
};

void updateTestMapChainDropEntities(gg::WorldAdmin& adm);

void ff_pin_chain_drop_reactive_tu();
