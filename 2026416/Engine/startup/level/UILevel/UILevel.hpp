#pragma once
#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/globalAllocation/levelBase/mixin/scriptedLevelMixin.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/RenderCore/core.h"
#include "../TwoLevel/TwoLevel.hpp"

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace {

/// 单位立方体 [-0.5,0.5]³，非索引，与 Physics debug 立方体一致（供 ShaderMaterial 测试）
inline RC::Vbo make_overlay_shader_test_cube_vbo() {
	const f32 v = 0.5f;
	std::vector<f32> positions;
	std::vector<f32> normals;
	std::vector<f32> uvs;
	positions.reserve(36 * 3);
	normals.reserve(36 * 3);
	uvs.reserve(36 * 2);

	auto face = [&](f32 nx, f32 ny, f32 nz,
		f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1,
		f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
		const f32 p[4][3] = { { x0, y0, z0 }, { x1, y1, z1 }, { x2, y2, z2 }, { x3, y3, z3 } };
		const int tri[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
		for (const auto& t : tri) {
			for (int k = 0; k < 3; ++k) {
				const int i = t[k];
				positions.push_back(p[i][0]);
				positions.push_back(p[i][1]);
				positions.push_back(p[i][2]);
				normals.push_back(nx);
				normals.push_back(ny);
				normals.push_back(nz);
				uvs.push_back(0.0f);
				uvs.push_back(0.0f);
			}
		}
	};

	face(0.0f, 0.0f, 1.0f, -v, -v, v, v, -v, v, v, v, v, -v, v, v);
	face(0.0f, 0.0f, -1.0f, v, -v, -v, -v, -v, -v, -v, v, -v, v, v, -v);
	face(0.0f, 1.0f, 0.0f, -v, v, -v, -v, v, v, v, v, v, v, v, -v);
	face(0.0f, -1.0f, 0.0f, -v, -v, v, -v, -v, -v, v, -v, -v, v, -v, v);
	face(1.0f, 0.0f, 0.0f, v, -v, v, v, -v, -v, v, v, -v, v, v, v);
	face(-1.0f, 0.0f, 0.0f, -v, -v, -v, -v, -v, v, -v, v, v, -v, v, -v);

	RC::Vbo vb;
	vb.addVbo("position", 3, std::move(positions));
	vb.addVbo("normal", 3, std::move(normals));
	vb.addVbo("uv", 2, std::move(uvs));
	return vb;
}

} // namespace

/// 背景 2D：独占 overlay 层 id（须与 UILevel::createOverlay 里 createLayer 类型一致）
struct UILevelBackgroundOverlayTag {};
/// 旋转模型与其它可点 UI：独占 overlay 层，渲染在背景层之上；拾取时优先于此层
struct UILevelModelOverlayTag {};

/**
 * UILevel - 第一关选择界面
 * 双层 overlay：background.jpg + 广济桥旋转展示；点击左上角 start.png 进入游戏
 */
class UILevel : public LevelBase,
	public BasicInputSystem,
	public TimerMixin ,
	public script::ScriptedLevelMixin<this> {
public:
	UILevel() = default;
	~UILevel() override = default;

	/// registerLevel 时创建两层 overlay（未激活）；init 里 activate，顺序：背景 → 模型（后激活者先被拾取）
	void createOverlay();

	/// 在指定 overlay 层上放置伪 UI（默认可拾取、透明混合）；layerId 传 0 则用模型层
	gg::EntityID spawnOverlayImageUi(gg::Commands& cmd, gg::WorldAdmin& adm, const gm::vec3& pos,
		f32 width, f32 height, std::string imagePath, u32 overlayLayerId = 0);

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		// 主菜单多层 overlay 依赖 blit 合成；从游戏返回时关掉剧情用的 alpha 叠图
		RC::RenderCore::getInstance()->setOverlayCompositeAlphaBlend(false);
		if (auto mgr = RC::RenderCore::getInstance()->getMeshOverlayManager()) {
			mgr->activate(mBgOverlayLayerId);
			mgr->activate(mMeshOverlayLayerId);
		}

		// 不透明全屏感背景（独立 overlay，无 MousePick）
		mBackgroundEntity = cmd.spawnEntity
		<
			Position,
			Rotation,
			RC::RenderObject,
			RC::MeshPath,
			RC::OverlayPlaneExtent,
			RC::OverlayPlaneOpaque
		>(
			Position(0.0f, 0.0f, -5.5f),
			Rotation(0.0f, 0.0f, 0.0f),
			RC::RenderObject(mBgOverlayLayerId),
			RC::MeshPath("assets/oneUi/textures/background2.png"),
			RC::OverlayPlaneExtent(35.0f, 20.0f),
			RC::OverlayPlaneOpaque{}
		);
		RC::syncSceneMeshForEntityNow(adm, mBackgroundEntity);

		// ShaderMaterial + RC::Uniforms（uTint）测试：单位立方体，overlay 模型层
		//{
		//	RC::Material shaderBoxMat(RC::MaterialType::Custom,
		//		RC::Uniforms(RC::make_uniform("uTint", std::array<float, 3>{ 0.92f, 0.38f, 0.18f })));
		//	shaderBoxMat.vertShader = "assets/shaders/animation_box.vert";
		//	shaderBoxMat.fragShader = "assets/shaders/animation_box.frag";

		//	mShaderBoxEntity = cmd.spawnEntity
		//	<
		//		Position,
		//		Rotation,
		//		Scale,
		//		RC::RenderObject,
		//		RC::Vbo,
		//		RC::Material
		//	>(
		//		Position(4.0f, 0.2f, -4.0f),
		//		Rotation(50.0f, 50.0f, 0.0f),
		//		Scale(0.85f, 0.85f, 0.85f),
		//		RC::RenderObject(mMeshOverlayLayerId),
		//		make_overlay_shader_test_cube_vbo(),
		//		std::move(shaderBoxMat)
		//	);
		//	if (mShaderBoxEntity)
		//		RC::syncSceneMeshForEntityNow(adm, mShaderBoxEntity);
		//}

		//// 广济桥：第二 overlay，仅展示旋转（点开始按钮进游戏，模型不参与拾取）
		//mModelEntity = cmd.spawnEntity
		//<
		//	Position,
		//	Rotation,
		//	Scale,
		//	RC::RenderObject,
		//	RC::MeshPath
		//>(
		//	Position(0.0f, -1.0f, -2.0f),
		//	Rotation(0.0f, 0.0f, 0.0f),
		//	Scale(6.0f, 6.0f, 6.0f),
		//	RC::RenderObject(mMeshOverlayLayerId),
		//	RC::MeshPath("assets/oneUi/models/guangjiqiao.glb")
		//);

		// 左上角「开始游戏」贴图（约 2:1，与 start.png 一致），透明圆角需混合
		mStartGameButtonEntity = spawnOverlayImageUi(cmd, adm,
			gm::vec3{ 7.0f, 4.0f, -5.0f },
			//4.2f, 2.1f,
			5.0f,3.0f,
			"assets/oneUi/textures/start2.png");
	}

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		// 直接乘角速度会导致整圈「阶跃」。与按钮平滑处一致：对用于积分的 dt 做上限。
		const f32 dtRaw = static_cast<f32>(getLastFrameTime());
		f32 dtUi = dtRaw;
		if (!std::isfinite(dtUi) || dtUi < 0.f)
			dtUi = 0.f;
		else if (dtUi > 0.05f)
			dtUi = 0.05f;

		//if (adm.querier->isHasComponent<Rotation>(mModelEntity)) {
		//	adm.querier->getComponent<Rotation>(mModelEntity)->addRotation<1>(
		//		dtUi * 5.0f);
		//}

		//if (mShaderBoxEntity && adm.querier->isHasComponent<Rotation>(mShaderBoxEntity)) {
		//	adm.querier->getComponent<Rotation>(mShaderBoxEntity)->addRotation<1>(
		//		dtUi * 1.0f);
		//}

		// 开始游戏按钮悬停：略放大（平滑），优化手感
		if (mStartGameButtonEntity && adm.querier->isHasComponent<Scale>(mStartGameButtonEntity)) {
			f32 target = 1.0f;
			if (RC::InputManager::Ptr inputMgr = RC::RenderCore::getInstance()->getInputManager()) {
				std::optional<gg::EntityID> ho = inputMgr->pickEntityAtScreen(
					static_cast<float>(getMouseMoveX()),
					static_cast<float>(getMouseMoveY()));
				if (ho.has_value() && ho.value() == mStartGameButtonEntity)
					target = mStartBtnHoverScale;
			}
			const f64 dtRaw = getLastFrameTime();
			const f32 dt = static_cast<f32>((dtRaw > 0.0 && dtRaw < 0.25) ? dtRaw : 0.0);
			const f32 tau = mStartBtnScaleSmoothTau;
			const f32 alpha = (dt > 0.0f && tau > 1.0e-5f) ? (1.0f - std::exp(-dt / tau)) : 1.0f;
			mStartBtnScaleSmooth += (target - mStartBtnScaleSmooth) * alpha;
			auto* sc = adm.querier->getComponent<Scale>(mStartGameButtonEntity);
			sc->setScale<0>(mStartBtnScaleSmooth);
			sc->setScale<1>(mStartBtnScaleSmooth);
			sc->setScale<2>(mStartBtnScaleSmooth);
		}

		auto picked = getPickedEntity();
		if (picked && mStartGameButtonEntity && *picked == mStartGameButtonEntity) {
			TwoLevel::LevelState = LevelSys::State::WaitActive;
			LevelState = LevelSys::State::Destroy;
		}
	}

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)adm;
		for (gg::EntityID u : mPseudoUiEntities) {
			if (u)
				cmd.removeEntities(u);
		}
		mPseudoUiEntities.clear();
		if (mBackgroundEntity)
			cmd.removeEntities(mBackgroundEntity);
		if (mShaderBoxEntity)
			cmd.removeEntities(mShaderBoxEntity);
		cmd.removeEntities(mModelEntity);
		if (auto mgr = RC::RenderCore::getInstance()->getMeshOverlayManager()) {
			mgr->deactivate(mBgOverlayLayerId);
			mgr->deactivate(mMeshOverlayLayerId);
		}
	}

	inline static LevelSys::State LevelState = LevelSys::State::WaitActive;

private:
	u32 mBgOverlayLayerId{ 0 };
	u32 mMeshOverlayLayerId{ 0 };
	gg::EntityID mBackgroundEntity{ 0 };
	gg::EntityID mShaderBoxEntity{ 0 };
	gg::EntityID mModelEntity{ 0 };
	gg::EntityID mStartGameButtonEntity{ 0 };
	std::vector<gg::EntityID> mPseudoUiEntities{};
	/// 悬停时缩放到原尺寸的倍数（仅开始按钮）
	f32 mStartBtnHoverScale{ 1.085f };
	/// 缩放跟随时间常数 τ（秒），越小跟手越快
	f32 mStartBtnScaleSmoothTau{ 0.072f };
	f32 mStartBtnScaleSmooth{ 1.0f };
};

inline void UILevel::createOverlay() {
	auto mgr = RC::RenderCore::getInstance()->getMeshOverlayManager();
	if (!mgr) return;
	mBgOverlayLayerId = mgr->createLayer<UILevelBackgroundOverlayTag>();
	mMeshOverlayLayerId = mgr->createLayer<UILevelModelOverlayTag>();
}

inline gg::EntityID UILevel::spawnOverlayImageUi(gg::Commands& cmd, gg::WorldAdmin& adm, const gm::vec3& pos,
	f32 width, f32 height, std::string imagePath, u32 overlayLayerId)
{
	if (!adm.querier || width <= 0.0f || height <= 0.0f || imagePath.empty())
		return 0;

	const u32 layer = (overlayLayerId != 0u) ? overlayLayerId : mMeshOverlayLayerId;

	const gg::EntityID e = cmd.spawnEntity
	<
		Position,
		Rotation,
		Scale,
		RC::RenderObject,
		RC::MeshPath,
		RC::OverlayPlaneExtent,
		RC::MousePick
	>(
		Position(pos[0], pos[1], pos[2]),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(1.0f, 1.0f, 1.0f),
		RC::RenderObject(layer),
		RC::MeshPath(std::move(imagePath)),
		RC::OverlayPlaneExtent(width, height),
		RC::MousePick()
	);

	if (e) {
		mPseudoUiEntities.push_back(e);
		RC::syncSceneMeshForEntityNow(adm, e);
	}
	return e;
}

REGISTER_LEVEL(UILevel);
