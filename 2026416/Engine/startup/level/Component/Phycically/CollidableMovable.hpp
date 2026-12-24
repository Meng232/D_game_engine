#pragma once

#include "../../../src/component/basisComponent.h"

/**
 * 可移动碰撞体：与 PhysicsAabb + Position 同用；互推参与者一律靠本标记（含双主角）。
 * 需要被输入/惯性驱动时再加 Speed、Direction 等。
 */
struct CollidableMovable : public WorldChange<CollidableMovable> {
	CollidableMovable() = default;
};
