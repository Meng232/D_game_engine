#include "GradeLevel.hpp"

#include "../TwoLevel/TwoLevel.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/RenderCore/renderCore.h"

#include "../../../ff/core/object3D.h"
#include "../../../ff/geometries/planeGeometry.h"
#include "../../../ff/loader/textureLoader.h"
#include "../../../ff/material/meshBasicMaterial.h"
#include "../../../ff/objects/mesh.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {
// #region agent log
static void gradeAgentLog(const char* hypothesisId, const char* location, const char* message, const std::string& dataObj) {
	static int sGradeAgentLogCount = 0;
	if (sGradeAgentLogCount >= 48)
		return;
	++sGradeAgentLogCount;
	std::ofstream out("debug-c5a99b.log", std::ios::app);
	if (!out)
		return;
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::system_clock::now().time_since_epoch()).count();
	out << "{\"sessionId\":\"c5a99b\",\"runId\":\"post-fix\",\"hypothesisId\":\"" << hypothesisId << "\",\"location\":\""
	    << location << "\",\"message\":\"" << message << "\",\"data\":" << dataObj << ",\"timestamp\":" << ms << "}\n";
}
// #endregion agent log

// 资源：数字 0–9；扩展名改 mDigitExt
constexpr const char* mFenDir = "assets/TwoLevel/models/fen/";
constexpr const char* mDigitExt = ".png";

// Main 相机局部：个位在锚点，百位十位沿 -X（与剧情图 kPlaneLocal* 同系；太小会几乎看不见）
constexpr f32 mAnchorLocalX = -4.5f;
constexpr f32 mAnchorLocalY = 3.0f;
constexpr f32 mAnchorLocalZ = -5.0f;
constexpr f32 mDigitSpacing = 0.65f;
constexpr f32 mDigitPlaneW = 0.85f;
constexpr f32 mDigitPlaneH = 1.1f;

// Z 差 → 分（0–999）；mScoreUseAbsZ true 用 |ΔZ|（原为 15，已放慢 15 倍）
constexpr f32 mScorePerWorldZUnit = 1.0f;
constexpr bool mScoreUseAbsZ = true;
constexpr int mScoreMax = 999;

std::string mDigitTexturePath(int mDigit) {
	return std::string(mFenDir) + std::to_string(mDigit) + mDigitExt;
}

} // namespace

bool GradeLevel::tryResolveHudContext() {
	auto mLogResolveFail = [](int mCode) {
		// #region agent log
		static int sResolveFailLogs = 0;
		if (sResolveFailLogs < 8) {
			++sResolveFailLogs;
			gradeAgentLog("H1", "GradeLevel.cpp:tryResolveHudContext", "fail",
				std::string("{\"failCode\":") + std::to_string(mCode) + "}");
		}
		// #endregion agent log
	};

	auto mRc = RC::RenderCore::getInstance();
	if (!mRc) {
		mLogResolveFail(1);
		return false;
	}
	auto mVsm = mRc->getVirtualSceneManager();
	if (!mVsm) {
		mLogResolveFail(2);
		return false;
	}
	auto mCi = mVsm->getCamera("Main");
	auto mSi = mVsm->getScene("game");
	if (!mCi) {
		mLogResolveFail(3);
		return false;
	}
	if (!mCi->camera) {
		mLogResolveFail(4);
		return false;
	}
	if (!mSi) {
		mLogResolveFail(5);
		return false;
	}
	if (!mSi->scene) {
		mLogResolveFail(6);
		return false;
	}
	mCamera = mCi->camera;
	mScene = mSi->scene;
	// 与 WaterLevel::init 一致：Main 必须挂在 getScene("game") 返回的 scene 根下，否则子节点不参与主 RT 遍历
	ff::Object3D::Ptr mCamParent = mCamera->getParent();
	const bool mNeededCameraReparent = (mCamParent.get() != mScene.get());
	if (mNeededCameraReparent) {
		if (mCamParent)
			mCamera->removeFromParent();
		mScene->addChild(mCamera);
	}
	// #region agent log
	{
		static bool sLoggedResolveOk = false;
		if (!sLoggedResolveOk) {
			sLoggedResolveOk = true;
			gradeAgentLog("H1", "GradeLevel.cpp:tryResolveHudContext", "success",
				std::string("{\"neededCameraReparent\":") + (mNeededCameraReparent ? "1" : "0") + "}");
		}
	}
	// #endregion agent log
	return true;
}

void GradeLevel::syncHudMeshesToCamera() {
	if (!mCamera || !mScene || !mDigitMeshes[0])
		return;
	mCamera->updateWorldMatrix(true, true);
	const glm::mat4 mCamW = mCamera->getWorldMatrix();
	glm::vec3 mRx = glm::normalize(glm::vec3(mCamW[0]));
	glm::vec3 mUy = glm::normalize(glm::vec3(mCamW[1]));
	glm::vec3 mFz = glm::normalize(glm::vec3(mCamW[2]));
	glm::mat4 mRot(1.0f);
	mRot[0] = glm::vec4(mRx, 0.0f);
	mRot[1] = glm::vec4(mUy, 0.0f);
	mRot[2] = glm::vec4(mFz, 0.0f);
	for (int mIdx = 0; mIdx < 3; ++mIdx) {
		const f32 mLx = mAnchorLocalX - static_cast<f32>(2 - mIdx) * mDigitSpacing;
		const glm::vec4 mWp = mCamW * glm::vec4(mLx, mAnchorLocalY, mAnchorLocalZ, 1.0f);
		const glm::mat4 mM = glm::translate(glm::mat4(1.0f), glm::vec3(mWp)) * mRot;
		mDigitMeshes[static_cast<size_t>(mIdx)]->setLocalMatrix(mM);
	}
}

void GradeLevel::removeDigitPlanes() {
	for (auto& mMesh : mDigitMeshes) {
		if (mMesh) {
			mMesh->removeFromParent();
			mMesh = nullptr;
		}
	}
	for (auto& mMat : mDigitMaterials)
		mMat = nullptr;
}

void GradeLevel::ensureDigitPlanes() {
	if (mDigitMeshes[0] || !mCamera || !mScene) {
		// #region agent log
		{
			static int sEarlyLogs = 0;
			if (sEarlyLogs < 6) {
				++sEarlyLogs;
				gradeAgentLog("H2", "GradeLevel.cpp:ensureDigitPlanes", "early_return",
					std::string("{\"hasMesh0\":") + (mDigitMeshes[0] ? "1" : "0") + ",\"hasCamera\":" + (mCamera ? "1" : "0") +
					",\"hasScene\":" + (mScene ? "1" : "0") + "}");
			}
		}
		// #endregion agent log
		return;
	}

	for (int mD = 0; mD < 10; ++mD)
		mDigitTextures[static_cast<size_t>(mD)] = ff::TextureLoader::load(mDigitTexturePath(mD));

	for (int mIdx = 0; mIdx < 3; ++mIdx) {
		ff::PlaneGeometry::Ptr mGeo = ff::PlaneGeometry::create(mDigitPlaneW, mDigitPlaneH, 1, 1);
		ff::MeshBasicMaterial::Ptr mMat = ff::MeshBasicMaterial::create();
		mMat->mDiffuseMap = mDigitTextures[0];
		mMat->mTransparent = true;
		mMat->mOpacity = 1.0f;
		mMat->mDepthTest = false;
		mMat->mDepthWrite = false;
		mMat->mNeedsUpdate = true;
		mDigitMaterials[static_cast<size_t>(mIdx)] = mMat;

		ff::Mesh::Ptr mMesh = ff::Mesh::create(mGeo, mMat);
		mMesh->setScale(1.0f, 1.0f, 1.0f);
		mMesh->mCastShadow = false;
		mScene->addChild(mMesh);
		mDigitMeshes[static_cast<size_t>(mIdx)] = mMesh;
	}

	syncHudMeshesToCamera();
	mLastDisplayedScore = 0;
	refreshDisplayedScore();
	// #region agent log
	{
		static bool sCreatedLogged = false;
		if (!sCreatedLogged) {
			sCreatedLogged = true;
			const bool mCamParent = (mCamera && mCamera->getParent() != nullptr);
			const bool mMeshVis = (mDigitMeshes[0] && mDigitMeshes[0]->mVisible);
			const bool mMeshOnScene = (mDigitMeshes[0] && mDigitMeshes[0]->getParent().get() == mScene.get());
			gradeAgentLog("H2", "GradeLevel.cpp:ensureDigitPlanes", "created_three_meshes",
				std::string("{\"camHasParent\":") + (mCamParent ? "1" : "0") + ",\"mesh0Visible\":" + (mMeshVis ? "1" : "0") +
				",\"meshParentIsGameScene\":" + (mMeshOnScene ? "1" : "0") + "}");
		}
	}
	// #endregion agent log
}

int GradeLevel::computeScoreFromZ(f32 startZ, f32 currentZ) {
	f32 mDz = currentZ - startZ;
	if (mScoreUseAbsZ)
		mDz = std::fabs(mDz);
	else
		mDz = std::max(0.0f, mDz);
	const int mRawScore = static_cast<int>(std::floor(mDz * mScorePerWorldZUnit + 1.0e-4f));
	return std::clamp(mRawScore, 0, mScoreMax);
}

void GradeLevel::refreshDisplayedScore() {
	if (!mDigitMaterials[0])
		return;

	const int mScore = mLastDisplayedScore;
	const int mHundreds = mScore / 100;
	const int mTens = (mScore / 10) % 10;
	const int mOnes = mScore % 10;
	const int mDigitValues[3] = { mHundreds, mTens, mOnes };

	for (int mIdx = 0; mIdx < 3; ++mIdx) {
		ff::MeshBasicMaterial::Ptr& mSlotMat = mDigitMaterials[static_cast<size_t>(mIdx)];
		const int mDigitVal = mDigitValues[mIdx];
		if (mDigitVal < 0 || mDigitVal > 9)
			continue;
		ff::Texture::Ptr mTargetTex = mDigitTextures[static_cast<size_t>(mDigitVal)];
		if (mTargetTex && mSlotMat->mDiffuseMap != mTargetTex) {
			mSlotMat->mDiffuseMap = mTargetTex;
			mSlotMat->mNeedsUpdate = true;
		}
	}
}

void GradeLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;

	// #region agent log
	gradeAgentLog("H4", "GradeLevel.cpp:init", "enter", "{}");
	// #endregion agent log

	if (!tryResolveHudContext()) {
		assert(((void)"GradeLevel: Main / game 未就绪，将在 update 中重试绑定", false));
		mCamera = nullptr;
		mScene = nullptr;
		mLastDisplayedScore = -1;
		// #region agent log
		gradeAgentLog("H4", "GradeLevel.cpp:init", "resolve_failed_deferred", "{}");
		// #endregion agent log
	} else {
		removeDigitPlanes();
		ensureDigitPlanes();
		// #region agent log
		gradeAgentLog("H4", "GradeLevel.cpp:init", "resolve_ok_planes_ensured", "{}");
		// #endregion agent log
	}

	mHasStartZ = false;
	mStartZ = 0.0f;
}

void GradeLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;

	if (!tryResolveHudContext())
		return;

	ensureDigitPlanes();
	if (!mCamera || !mScene || !mDigitMeshes[0]) {
		// #region agent log
		{
			static int sNoMeshLogs = 0;
			if (sNoMeshLogs < 6) {
				++sNoMeshLogs;
				gradeAgentLog("H2", "GradeLevel.cpp:update", "abort_no_camera_or_mesh",
					std::string("{\"hasCamera\":") + (mCamera ? "1" : "0") + ",\"hasMesh0\":" + (mDigitMeshes[0] ? "1" : "0") + "}");
			}
		}
		// #endregion agent log
		return;
	}

	syncHudMeshesToCamera();

	auto* mQuerier = adm.querier;
	if (!mQuerier) {
		// #region agent log
		{
			static int sQ = 0;
			if (sQ++ < 3)
				gradeAgentLog("H3", "GradeLevel.cpp:update", "abort_no_querier", "{}");
		}
		// #endregion agent log
		return;
	}

	gg::EntityID* mHeroOnePtr = TwoLevel::entityPtr("heroOne");
	if (!mHeroOnePtr || !*mHeroOnePtr || !mQuerier->isHasComponent<Position>(*mHeroOnePtr)) {
		// #region agent log
		{
			static int sH = 0;
			if (sH++ < 8) {
				const int mHasPtr = mHeroOnePtr ? 1 : 0;
				const int mId = (mHeroOnePtr && *mHeroOnePtr) ? 1 : 0;
				gradeAgentLog("H3", "GradeLevel.cpp:update", "abort_no_hero_one_position",
					std::string("{\"hasSlot\":") + std::to_string(mHasPtr) + ",\"idNonZero\":" + std::to_string(mId) + "}");
			}
		}
		// #endregion agent log
		return;
	}

	gm::vec3 mMergedPos = mQuerier->getComponent<Position>(*mHeroOnePtr)->getPosition();
	if (gg::EntityID* mHeroTwoPtr = TwoLevel::entityPtr("heroTwo"); mHeroTwoPtr && *mHeroTwoPtr && mQuerier->isHasComponent<Position>(*mHeroTwoPtr)) {
		const gm::vec3 mPosB = mQuerier->getComponent<Position>(*mHeroTwoPtr)->getPosition();
		mMergedPos[0] = (mMergedPos[0] + mPosB[0]) * 0.5f;
		mMergedPos[1] = (mMergedPos[1] + mPosB[1]) * 0.5f;
		mMergedPos[2] = (mMergedPos[2] + mPosB[2]) * 0.5f;
	}

	if (!mHasStartZ) {
		mStartZ = mMergedPos[2];
		mHasStartZ = true;
	}

	const int mScore = computeScoreFromZ(mStartZ, mMergedPos[2]);
	if (mScore != mLastDisplayedScore) {
		mLastDisplayedScore = mScore;
		refreshDisplayedScore();
	}
	// #region agent log
	{
		static int sTick = 0;
		if (++sTick == 30) {
			const bool mParented = (mCamera->getParent() != nullptr);
			const bool mHudOnScene = (mDigitMeshes[0] && mDigitMeshes[0]->getParent().get() == mScene.get());
			gradeAgentLog("H5", "GradeLevel.cpp:update", "tick30_hud_state",
				std::string("{\"score\":") + std::to_string(mLastDisplayedScore) + ",\"camHasParent\":" + (mParented ? "1" : "0") +
				",\"mesh0Vis\":" + (mDigitMeshes[0] && mDigitMeshes[0]->mVisible ? "1" : "0") +
				",\"meshParentIsGameScene\":" + (mHudOnScene ? "1" : "0") + "}");
		}
	}
	// #endregion agent log
}

void GradeLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	removeDigitPlanes();
	mHasStartZ = false;
	mStartZ = 0.0f;
	mLastDisplayedScore = -1;
	for (auto& mTex : mDigitTextures)
		mTex = nullptr;
}

void ff_pin_grade_level_tu() {}

REGISTER_LEVEL(GradeLevel);
