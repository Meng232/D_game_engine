#pragma once

#include "gameCore.h"

namespace gg {
class Commands;
class Querier;
}

/// 在世界空间按 AABB 生成可视化立方体（/unit 立方体 [-0.5,0.5]³ + Scale + Position）。
gg::EntityID physics_debug_spawn_aabb_box(gg::Commands& cmd, const gm::vec3& minB, const gm::vec3& maxB);

/// 单位立方体绳占位（中心原点），每帧用 physics_debug_sync_rope_visual 拉到二人之间。
gg::EntityID physics_debug_spawn_rope_visual(gg::Commands& cmd);
/// 绳长方体：本地 X 为长轴，厚度为 thickness（Scale Y/Z）；世界 XZ 对准 pa→pb。
void physics_debug_sync_rope_visual(gg::Querier* q, gg::EntityID rope, const gm::vec3& pa, const gm::vec3& pb, f32 thickness);

/// 双人体感绳：链珠个数（固定小数组 + 每帧只写 Position，避免堆分配）
inline constexpr int kCoupleRopeBeadCount = 115;
/// 绳珠统一缩放（珠多时略小，减轻重叠感）
inline constexpr f32 kCoupleRopeBeadUniformScale = 0.075f;
/// 二十面体绳珠（中心原点，内接球半径 0.5）；Basic + 顶点色（麻绳色，beadPaletteIndex 轮换）。槽名 coupleRopeBead0…
gg::EntityID physics_debug_spawn_rope_bead(gg::Commands& cmd, f32 uniformScale = kCoupleRopeBeadUniformScale,
	int beadPaletteIndex = 0);
