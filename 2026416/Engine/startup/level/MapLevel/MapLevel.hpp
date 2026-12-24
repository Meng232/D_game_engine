#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/RenderCore/core.h"
#include "../../src/globalAllocation/levelBase/mixin/virtualViewMixin.hpp"
#include "mapdata/mapData.hpp"
#include "mapLevelScene.hpp"

/**
 * MapLevel — 场景背景：天空盒与 mapData 铺地 / 碰撞；不创建相机与主角。
 */
class MapLevel : public LevelBase, public RC::VirtualViewMixin {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	/// 碰撞网格每格在世界上的尺寸：长=X、宽=Z、高=Y；墙盒 AABB 贴地（底 y=0）。
	inline static f32 mBoundaryCellLength = 3.0f;
	inline static f32 mBoundaryCellWidth = 3.0f;
	inline static f32 mBoundaryCellHeight = 3.0f;
	/// 地表可视网格每格在世界上的尺寸（可与碰撞格子不同，便于调试对齐/错层）。
	inline static f32 mFloorCellLength = 4.0f;
	inline static f32 mFloorCellWidth = 4.0f;
	/// 碰撞网格：世界 XZ 原点落在该格中心（mapBoundaryGrid 索引：x 自上而下 0，y 从左到右 0）。
	inline static int mBoundaryWorldOriginGridX = 5;
	inline static int mBoundaryWorldOriginGridY = 3;
	/// 地表网格：独立原点（默认与碰撞一致，可按需改到不同格）。
	inline static int mFloorWorldOriginGridX = 5;
	inline static int mFloorWorldOriginGridY = 3;


	inline static f32 mSize = 40; //读取模型的距离

	inline static std::string oneModelPath = "assets/TwoLevel/models/houseOne/hy.glb";
	inline static gm::vec3 oneModelScale = { 1.0f, 1.0f, 1.0f };
	/// 相对「街线」锚点的平移：最终位置 = (mHouseLineX + x, y, 轨道Z + z)。
	inline static gm::vec3 oneModelPosition = { 0.0f, 0.0f, 0.0f };

	inline static std::string twoModelPath = "assets/TwoLevel/models/houseTwo/twofinalhouse.glb";
	inline static gm::vec3 twoModelScale = { 13.0f, 13.0f, 13.0f };
	inline static gm::vec3 twoModelPosition = { 0.0f, 6.0f, 0.0f };

	/// 循环街景房子：只生成这么多实例，走过队首一整格间距就接到队尾 Z 后面（沿 +Z 前进）。
	inline static int mHousePoolCount = 4;
	inline static f32 mHouseLineX = 0.0f;
	/// 第一栋房的 Z（队首）；角色在原点朝 +Z 时应取正值，房子排在行进前方。
	inline static f32 mHouseStartZ = 10.0f;

	MapLevel() = default;
	~MapLevel() override = default;

	inline static gg::EntityID mAmbientLight;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)adm;
		vv.setSkybox("game", { "assets/TwoLevel/textures/shyBoxGreatWall.png" });
		map_level_data::spawnMapFloorPlanes(cmd, mFloorCellLength, mFloorCellWidth,
			mFloorWorldOriginGridX, mFloorWorldOriginGridY);
		map_level_data::spawnMapBoundaryColliders(cmd, mBoundaryCellLength, mBoundaryCellWidth,
			mBoundaryCellHeight, mBoundaryWorldOriginGridX, mBoundaryWorldOriginGridY);

		map_level_scene::spawnDirectionalLight(cmd);
		if (mHousePoolCount > 0)
			map_level_scene::spawnLoopingStreetHouses(cmd, mSize, mHouseLineX, mHouseStartZ, mHousePoolCount,
				oneModelPath, twoModelPath, oneModelScale, twoModelScale, oneModelPosition, twoModelPosition);

		vv.setAmbientLight("game", { 0.3, 0.3, 0.3 });
	}

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		map_level_scene::updateLoopingStreetHouses(adm);
	}

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}
};

REGISTER_LEVEL(MapLevel);
