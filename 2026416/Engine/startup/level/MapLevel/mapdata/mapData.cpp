#include "mapData.hpp"

#include "gameCore.h"
#include "../../../src/component/basisComponent.h"
#include "../../../src/component/sceneSystem.h"
#include "../../Component/Phycically/PhysicsAabb.hpp"

#include <utility>

namespace map_level_data {

void initMapDataModulePlaceholder() {}

namespace {

/// 碰撞用网格：与地表 gMapFloor 数据独立；1=墙（尺寸 mBoundaryCell*）；此处为外圈围墙、内圈全空。
std::vector<std::vector<int>> gMapBoundary{
	{ 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 0, 0, 0, 0, 0, 1 },
	{ 1, 1, 1, 1, 1, 1, 1 },
};

/// 地表可视网格：可与 gMapBoundary 不同维；1=铺一块 plane（尺寸见 MapLevel 里 mFloorCell*）
/// 仅中间 3 行铺地（行下标 5~7，13 行格的正中）
std::vector<std::vector<int>> gMapFloor{


	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 1, 1, 1, 1, 1, 0 },
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0 },
};

} // namespace


std::vector<std::vector<int>>& mapBoundaryGrid() {
	return gMapBoundary;
}

std::vector<std::vector<int>>& mapFloorGrid() {
	return gMapFloor;
}

void spawnMapBoundaryColliders(gg::Commands& cmd, f32 cellLength, f32 cellWidth, f32 cellHeight,
	int worldOriginGridX, int worldOriginGridY) {
	if (cellLength <= 0.0f || cellWidth <= 0.0f || cellHeight <= 0.0f)
		return;

	const f32 halfX = cellLength * 0.5f;
	const f32 halfY = cellHeight * 0.5f;
	const f32 halfZ = cellWidth * 0.5f;

	for (int gx = 0; gx < static_cast<int>(gMapBoundary.size()); ++gx) {
		const std::vector<int>& row = gMapBoundary[static_cast<size_t>(gx)];
		for (int gy = 0; gy < static_cast<int>(row.size()); ++gy) {
			if (row[static_cast<size_t>(gy)] != 1)
				continue;

			const f32 cx = (static_cast<f32>(gy) - static_cast<f32>(worldOriginGridY)) * cellLength;
			const f32 cz = (static_cast<f32>(gx) - static_cast<f32>(worldOriginGridX)) * cellWidth;
			const f32 cy = halfY;

			cmd.spawnEntity<Position, PhysicsAabb>(
				Position(cx, cy, cz),
				PhysicsAabb(-halfX, -halfY, -halfZ, halfX, halfY, halfZ));
		}
	}
}

void spawnMapFloorPlanes(gg::Commands& cmd, f32 cellLength, f32 cellWidth,
	int worldOriginGridX, int worldOriginGridY) {
	if (cellLength <= 0.0f || cellWidth <= 0.0f)
		return;

	// 合并为一块网格、一次 GPU 上传；大地图若每格单独 VBO 易 GL_OUT_OF_MEMORY。
	std::vector<f32> positions;
	std::vector<f32> normals;
	std::vector<f32> uvs;
	std::vector<u32> indices;
	const f32 halfX = cellLength * 0.5f;
	const f32 halfZ = cellWidth * 0.5f;

	for (int gx = 0; gx < static_cast<int>(gMapFloor.size()); ++gx) {
		const std::vector<int>& row = gMapFloor[static_cast<size_t>(gx)];
		for (int gy = 0; gy < static_cast<int>(row.size()); ++gy) {
			if (row[static_cast<size_t>(gy)] != 1)
				continue;

			const f32 cx = (static_cast<f32>(gy) - static_cast<f32>(worldOriginGridY)) * cellLength;
			const f32 cz = (static_cast<f32>(gx) - static_cast<f32>(worldOriginGridX)) * cellWidth;

			const u32 base = static_cast<u32>(positions.size() / 3);
			const f32 corners[4][3] = {
				{ cx - halfX, 0.0f, cz - halfZ },
				{ cx + halfX, 0.0f, cz - halfZ },
				{ cx - halfX, 0.0f, cz + halfZ },
				{ cx + halfX, 0.0f, cz + halfZ }
			};
			const f32 cornerUv[4][2] = {
				{ 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }
			};
			for (int k = 0; k < 4; ++k) {
				positions.push_back(corners[k][0]);
				positions.push_back(corners[k][1]);
				positions.push_back(corners[k][2]);
				normals.push_back(0.0f);
				normals.push_back(1.0f);
				normals.push_back(0.0f);
				uvs.push_back(cornerUv[k][0]);
				uvs.push_back(cornerUv[k][1]);
			}
			indices.push_back(base + 0);
			indices.push_back(base + 1);
			indices.push_back(base + 2);
			indices.push_back(base + 1);
			indices.push_back(base + 3);
			indices.push_back(base + 2);
		}
	}

	if (positions.empty())
		return;

	RC::Vbo vbo;
	vbo.addVbo("position", 3, std::move(positions));
	vbo.addVbo("normal", 3, std::move(normals));
	vbo.addVbo("uv", 2, std::move(uvs));
	vbo.addVbo("index", 1, std::move(indices));

	cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::Vbo, RC::Material, RC::Uniforms>(
		Position(0.0f, 0.0f, 0.0f),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(1.0f, 1.0f, 1.0f),
		RC::RenderObject("game"),
		std::move(vbo),
		RC::Material(RC::MaterialType::PBR),
		RC::Uniforms(RC::make_uniform(RC::MaterialInfo::DiffuseMap,
			std::string("assets/oneUi/textures/shyBoxBlueshyandGreenground.png"))));
}

} // namespace map_level_data
