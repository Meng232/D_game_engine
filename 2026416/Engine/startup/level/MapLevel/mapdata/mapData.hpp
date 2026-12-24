#pragma once

#include <vector>

typedef float f32;

namespace gg {
class Commands;
}

namespace map_level_data {

/// 桩：主程序可在此挂钩；默认地图数据见 mapBoundaryGrid()。
void initMapDataModulePlaceholder();

/// 碰撞网格：dynamic[x][y]，1=墙 0=空（可与地表网格维数、数据均不同；spawn 前可改）。
std::vector<std::vector<int>>& mapBoundaryGrid();

/// 地表可视网格：1=在该格中心生成贴地平面，0=不生成（格子尺寸可与碰撞网格分开配）。
std::vector<std::vector<int>>& mapFloorGrid();

/// 在世界中生成地图碰撞体：mapBoundaryGrid 中 1 处放 AABB；cellLength/cellWidth/cellHeight 为碰撞格子的世界 X、Z、Y。
/// 世界 XZ (0,0)：落在格子 (worldOriginGridX, worldOriginGridY) 的中心（x 自上而下 0，y 左到右 0）。
void spawnMapBoundaryColliders(gg::Commands& cmd, f32 cellLength, f32 cellWidth, f32 cellHeight,
	int worldOriginGridX, int worldOriginGridY);

/// 按 mapFloorGrid 生成水平面：合并为一整块网格单实体，避免大地图每格单独上传 VBO 触发 GL_OUT_OF_MEMORY。
void spawnMapFloorPlanes(gg::Commands& cmd, f32 cellLength, f32 cellWidth,
	int worldOriginGridX, int worldOriginGridY);

} // namespace map_level_data
