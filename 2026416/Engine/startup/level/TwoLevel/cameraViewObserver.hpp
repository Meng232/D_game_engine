#pragma once

#include "gameCore.h"
#include "../../src/RenderCore/dataConvert.h"
#include "../../src/globalAllocation/levelBase/mixin/virtualViewMixin.hpp"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

/**
 * 调试用自由相机：观察者 + Subject 转发键鼠（仅剩单相机用法，不再单独拆 inputSubject 文件）
 */
class IInputObserver {
public:
	virtual ~IInputObserver() = default;
	virtual void onKeyState(const gi::GameKeyState& state) = 0;
	virtual void onMouseDown(f64 mouseX, f64 mouseY) = 0;
	virtual void onMouseUp(f64 mouseX, f64 mouseY) = 0;
	virtual void onMouseMove(f64 dx, f64 dy) = 0;
};

class InputSubject {
public:
	void attach(IInputObserver* obs) {
		if (obs && std::find(mObservers.begin(), mObservers.end(), obs) == mObservers.end())
			mObservers.push_back(obs);
	}
	void detach(IInputObserver* obs) {
		auto it = std::find(mObservers.begin(), mObservers.end(), obs);
		if (it != mObservers.end()) mObservers.erase(it);
	}
	void notifyKeyState(const gi::GameKeyState& state) {
		for (auto* o : mObservers) o->onKeyState(state);
	}
	void notifyMouseDown(f64 x, f64 y) {
		for (auto* o : mObservers) o->onMouseDown(x, y);
	}
	void notifyMouseUp(f64 x, f64 y) {
		for (auto* o : mObservers) o->onMouseUp(x, y);
	}
	void notifyMouseMove(f64 dx, f64 dy, IInputObserver* activeOnly) {
		if (activeOnly) activeOnly->onMouseMove(dx, dy);
		else for (auto* o : mObservers) o->onMouseMove(dx, dy);
	}
private:
	std::vector<IInputObserver*> mObservers;
};

/**
 * 单相机：WASD 仅 XZ 平移；Space/Ctrl 调俯仰；鼠标拖拽偏航/俯仰（可 alwaysMouseLook）
 */
class CameraViewObserver : public IInputObserver {
public:
	using VvApi = RC::VirtualViewMixin::Api;

	CameraViewObserver(std::string cameraName, int viewportMinX, int viewportMaxX,
		gi::GameKey keyFwd, gi::GameKey keyBack, gi::GameKey keyLeft, gi::GameKey keyRight,
		VvApi* vvApi, bool alwaysMouseLook = false)
		: mCameraName(std::move(cameraName))
		, mViewportMinX(viewportMinX)
		, mViewportMaxX(viewportMaxX)
		, mKeyFwd(keyFwd)
		, mKeyBack(keyBack)
		, mKeyLeft(keyLeft)
		, mKeyRight(keyRight)
		, mVV(vvApi)
		, mAlwaysMouseLook(alwaysMouseLook)
	{}

	bool isInMyViewport(f64 mouseX) const {
		return mouseX >= mViewportMinX && mouseX < mViewportMaxX;
	}

	void onKeyState(const gi::GameKeyState& state) override {
		if (!mVV) return;
		const f32 moveSpeed = 0.5f;
		auto horiz = [](gm::vec3 v) -> gm::vec3 {
			v[1] = 0.0f;
			const f32 len2 = v[0] * v[0] + v[2] * v[2];
			if (len2 > 1.0e-10f)
				return gm::normalize(v);
			return gm::vec3{ 0.0f, 0.0f, -1.0f };
		};

		auto pos = mVV->getPosition(mCameraName);
		const gm::vec3 fwdH = horiz(mVV->getForward(mCameraName));
		const gm::vec3 rightH = horiz(mVV->getRight(mCameraName));
		gm::vec3 dir = { 0.0f, 0.0f, 0.0f };
		if (state.test(static_cast<size_t>(mKeyFwd))) {
			dir[0] += fwdH[0]; dir[2] += fwdH[2];
		}
		if (state.test(static_cast<size_t>(mKeyBack))) {
			dir[0] -= fwdH[0]; dir[2] -= fwdH[2];
		}
		if (state.test(static_cast<size_t>(mKeyLeft))) {
			dir[0] -= rightH[0]; dir[2] -= rightH[2];
		}
		if (state.test(static_cast<size_t>(mKeyRight))) {
			dir[0] += rightH[0]; dir[2] += rightH[2];
		}
		if (dir[0] != 0.0f || dir[2] != 0.0f) {
			dir = gm::normalize(dir);
			pos[0] += dir[0] * moveSpeed;
			pos[2] += dir[2] * moveSpeed;
			mVV->setPosition(mCameraName, pos);
		}

		const f32 keyPitchStepDeg = 1.15f;
		bool pitchChanged = false;
		if (state.test(static_cast<size_t>(gi::GameKey::Space))) {
			mPitchAccum += keyPitchStepDeg;
			pitchChanged = true;
		}
		if (state.test(static_cast<size_t>(gi::GameKey::Ctrl))) {
			mPitchAccum -= keyPitchStepDeg;
			pitchChanged = true;
		}
		if (pitchChanged) {
			const f32 maxPitch = 85.0f;
			if (mPitchAccum < -maxPitch) mPitchAccum = -maxPitch;
			else if (mPitchAccum > maxPitch) mPitchAccum = maxPitch;
			const f32 pitchDelta = mPitchAccum - mLastPitch;
			mLastPitch = mPitchAccum;
			mVV->rotateYawPitch(mCameraName, 0.0f, pitchDelta);
		}
	}

	void onMouseDown(f64 mouseX, f64 mouseY) override {
		(void)mouseY;
		mIsActive = isInMyViewport(mouseX);
	}

	void onMouseUp(f64 /*mouseX*/, f64 /*mouseY*/) override {
		mIsActive = false;
	}

	void onMouseMove(f64 dx, f64 dy) override {
		if (!mVV || (!mIsActive && !mAlwaysMouseLook)) return;
		const f32 sens = 0.12f;
		mPitchAccum += static_cast<f32>(-dy) * sens;
		const f32 maxPitch = 85.0f;
		mPitchAccum = (mPitchAccum < -maxPitch) ? -maxPitch : (mPitchAccum > maxPitch ? maxPitch : mPitchAccum);
		const f32 pitchDelta = mPitchAccum - mLastPitch;
		mLastPitch = mPitchAccum;
		const f32 yawDelta = static_cast<f32>(-dx) * sens;
		mVV->rotateYawPitch(mCameraName, yawDelta, pitchDelta);
	}

	bool isActive() const { return mIsActive; }

private:
	std::string mCameraName;
	int mViewportMinX{ 0 };
	int mViewportMaxX{ 0 };
	gi::GameKey mKeyFwd, mKeyBack, mKeyLeft, mKeyRight;
	VvApi* mVV{ nullptr };
	bool mIsActive{ false };
	bool mAlwaysMouseLook{ false };
	f32 mPitchAccum{ 0 };
	f32 mLastPitch{ 0 };
};

/**
 * 调试虚拟相机一键装配：create + CameraViewObserver + 每帧从 InputMixin 状态泵入
 * Level 只负责场景实体；相机键鼠全在这里。
 */
struct DebugVirtualCamera {
	using VvApi = RC::VirtualViewMixin::Api;

	/// fboMsaaSamples: 离屏颜色缓冲 MSAA（0 关闭；4/8 常用；与 RenderTarget::Options::mSamples 一致）
	void init(VvApi* vv,
		const std::string& cameraName,
		const std::string& sceneName,
		int width,
		int height,
		const gm::vec3& position,
		const gm::vec3& lookAt,
		bool alwaysMouseLook = false,
		u32 fboMsaaSamples = 0u)
	{
		mCameraName = cameraName;
		mVV = vv;
		vv->create(cameraName, sceneName, static_cast<u32>(width), static_cast<u32>(height), fboMsaaSamples, 0, 0, width, height);
		mObserver = std::make_unique<CameraViewObserver>(
			cameraName, 0, width,
			gi::GameKey::W, gi::GameKey::S, gi::GameKey::A, gi::GameKey::D,
			vv, alwaysMouseLook);
		mSubject.attach(mObserver.get());
		vv->setPosition(cameraName, position[0], position[1], position[2]);
		vv->lookAt(cameraName, lookAt);
	}

	void destroy(VvApi* vv) {
		if (mObserver) mSubject.detach(mObserver.get());
		mObserver.reset();
		if (vv && !mCameraName.empty()) vv->destroy(mCameraName);
		mCameraName.clear();
		mVV = nullptr;
	}

	void pumpFromInput(const gi::GameKeyState& keyboardState,
		const gi::MouseAction& mouseAction,
		gi::MouseXPosition mouseX,
		gi::MouseYPosition mouseY)
	{
		mSubject.notifyKeyState(keyboardState);
		if (mouseAction.state == gi::MouseState::Press && mLastMouseState != gi::MouseState::Press) {
			mLastMouseX = mouseX;
			mLastMouseY = mouseY;
			mSubject.notifyMouseDown(mouseX, mouseY);
		} else if (mouseAction.state == gi::MouseState::Release && mLastMouseState == gi::MouseState::Press) {
			mSubject.notifyMouseUp(mouseX, mouseY);
		}
		mLastMouseState = mouseAction.state;

		f64 dx = 0, dy = 0;
		if (mMouseInitialized) {
			dx = mouseX - mLastMouseX;
			dy = mouseY - mLastMouseY;
		} else {
			mMouseInitialized = true;
		}
		mLastMouseX = mouseX;
		mLastMouseY = mouseY;
		mSubject.notifyMouseMove(dx, dy, mObserver.get());
	}

	const std::string& cameraName() const { return mCameraName; }

private:
	std::string mCameraName;
	VvApi* mVV{ nullptr };
	InputSubject mSubject;
	std::unique_ptr<CameraViewObserver> mObserver;
	f64 mLastMouseX{ 0 };
	f64 mLastMouseY{ 0 };
	bool mMouseInitialized{ false };
	gi::MouseState mLastMouseState{ gi::MouseState::Release };
};

#if 0 /* 双半屏测试相机（暂不用）：改 #if 1，TwoLevel 改用 mSplitCam 并取消注释 init/pump */
/**
 * 左右各占半屏；鼠标仅聚焦半屏；WASD/Space/Ctrl 仅最近点击侧。
 */
struct DebugSplitScreenCameras {
	using VvApi = RC::VirtualViewMixin::Api;

	std::unique_ptr<CameraViewObserver> mLeft;
	std::unique_ptr<CameraViewObserver> mRight;
	std::string mNameL;
	std::string mNameR;
	int mSplitX{ 0 };
	VvApi* mVV{ nullptr };

	f64 mLastMouseX{ 0 };
	f64 mLastMouseY{ 0 };
	bool mMouseInitialized{ false };
	gi::MouseState mLastMouseState{ gi::MouseState::Release };
	int mActiveSide{ 0 };

	void init(VvApi* vv,
		const std::string& nameL,
		const std::string& nameR,
		const std::string& sceneName,
		int fullW,
		int fullH,
		const gm::vec3& posL,
		const gm::vec3& lookL,
		const gm::vec3& posR,
		const gm::vec3& lookR,
		bool alwaysMouseLook = false)
	{
		mVV = vv;
		mNameL = nameL;
		mNameR = nameR;
		const int hw = fullW / 2;
		const int rw = fullW - hw;
		mSplitX = hw;
		vv->create(nameL, sceneName, hw, fullH, 0u, 0, 0, hw, fullH);
		vv->create(nameR, sceneName, rw, fullH, 0u, hw, 0, rw, fullH);
		mLeft = std::make_unique<CameraViewObserver>(
			nameL, 0, mSplitX,
			gi::GameKey::W, gi::GameKey::S, gi::GameKey::A, gi::GameKey::D,
			vv, alwaysMouseLook);
		mRight = std::make_unique<CameraViewObserver>(
			nameR, mSplitX, fullW,
			gi::GameKey::W, gi::GameKey::S, gi::GameKey::A, gi::GameKey::D,
			vv, alwaysMouseLook);
		vv->setPosition(nameL, posL[0], posL[1], posL[2]);
		vv->lookAt(nameL, lookL);
		vv->setPosition(nameR, posR[0], posR[1], posR[2]);
		vv->lookAt(nameR, lookR);
	}

	void destroy(VvApi* vv) {
		mLeft.reset();
		mRight.reset();
		if (vv && !mNameL.empty()) vv->destroy(mNameL);
		if (vv && !mNameR.empty()) vv->destroy(mNameR);
		mNameL.clear();
		mNameR.clear();
		mVV = nullptr;
	}

	void pumpFromInput(const gi::GameKeyState& keyboardState,
		const gi::MouseAction& mouseAction,
		gi::MouseXPosition mouseX,
		gi::MouseYPosition mouseY)
	{
		if (mouseAction.state == gi::MouseState::Press && mLastMouseState != gi::MouseState::Press) {
			mLastMouseX = mouseX;
			mLastMouseY = mouseY;
			mLeft->onMouseDown(mouseX, mouseY);
			mRight->onMouseDown(mouseX, mouseY);
			if (mLeft->isActive()) mActiveSide = 0;
			else if (mRight->isActive()) mActiveSide = 1;
		} else if (mouseAction.state == gi::MouseState::Release && mLastMouseState == gi::MouseState::Press) {
			mLeft->onMouseUp(mouseX, mouseY);
			mRight->onMouseUp(mouseX, mouseY);
		}
		mLastMouseState = mouseAction.state;

		f64 dx = 0, dy = 0;
		if (mMouseInitialized) {
			dx = mouseX - mLastMouseX;
			dy = mouseY - mLastMouseY;
		} else {
			mMouseInitialized = true;
		}
		mLastMouseX = mouseX;
		mLastMouseY = mouseY;
		mLeft->onMouseMove(dx, dy);
		mRight->onMouseMove(dx, dy);

		if (mActiveSide == 0)
			mLeft->onKeyState(keyboardState);
		else
			mRight->onKeyState(keyboardState);
	}
};
#endif
