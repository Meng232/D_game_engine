#pragma once

#include "../../../src/component/basisComponent.h"

#include <algorithm>
#include <cmath>

/// XZ 平面速率：输入目标 mDriveTarget + mHeading；碰撞叠加 mKnockV*。位移由 PhysicsLevel 积分。
struct Speed : public WorldChange<Speed> {
private:
	f32 mDriveTarget{ 0.0f };
	f32 mLinear{ 0.0f };
	f32 mKnockVx{ 0.0f };
	f32 mKnockVz{ 0.0f };
	f32 mHeadingX{ 0.0f };
	f32 mHeadingZ{ 1.0f };

public:
	Speed() = default;

	void clearMotion() {
		auto a = markOnExit();
		mDriveTarget = 0.0f;
		mLinear = 0.0f;
		mKnockVx = 0.0f;
		mKnockVz = 0.0f;
		mHeadingX = 0.0f;
		mHeadingZ = 1.0f;
	}

	void setDriveTarget(f32 t) {
		auto a = markOnExit();
		mDriveTarget = (t > 0.0f && std::isfinite(static_cast<double>(t))) ? t : 0.0f;
	}
	f32 getDriveTarget() const { return mDriveTarget; }

	void setHeadingXz(f32 x, f32 z) {
		auto a = markOnExit();
		mHeadingX = x;
		mHeadingZ = z;
	}
	void getHeadingXz(f32& x, f32& z) const {
		x = mHeadingX;
		z = mHeadingZ;
	}

	f32 getLinear() const { return mLinear; }
	f32 getKnockVx() const { return mKnockVx; }
	f32 getKnockVz() const { return mKnockVz; }

	/// 逼近 mDriveTarget；knock 按指数衰减
	void integrateScalars(f32 dt, f32 accelUp, f32 brakeDown, f32 knockDragPerSec) {
		auto a = markOnExit();
		if (dt <= 0.0f || !std::isfinite(static_cast<double>(dt)))
			return;
		const f32 dTarget = mDriveTarget;
		if (mLinear < dTarget)
			mLinear = std::min(dTarget, mLinear + accelUp * dt);
		else if (mLinear > dTarget)
			mLinear = std::max(dTarget, mLinear - brakeDown * dt);

		const f32 drag = std::exp(-knockDragPerSec * dt);
		mKnockVx *= drag;
		mKnockVz *= drag;
		if (std::fabs(mKnockVx) + std::fabs(mKnockVz) < 1e-5f) {
			mKnockVx = 0.0f;
			mKnockVz = 0.0f;
		}
	}

	void addKnockVelocity(f32 vx, f32 vz) {
		auto a = markOnExit();
		if (std::isfinite(static_cast<double>(vx)))
			mKnockVx += vx;
		if (std::isfinite(static_cast<double>(vz)))
			mKnockVz += vz;
	}

	/// 将平面 knock 模长限制在 maxLen（≤0 表示不处理）
	void clampKnockPlanarMagnitude(f32 maxLen) {
		auto a = markOnExit();
		if (maxLen <= 0.0f || !std::isfinite(static_cast<double>(maxLen)))
			return;
		const f32 lx = mKnockVx;
		const f32 lz = mKnockVz;
		const f32 len2 = lx * lx + lz * lz;
		const f32 cap2 = maxLen * maxLen;
		if (!std::isfinite(static_cast<double>(len2)) || len2 <= cap2 + 1e-8f)
			return;
		const f32 len = std::sqrt(len2);
		if (len < 1e-8f) {
			mKnockVx = 0.0f;
			mKnockVz = 0.0f;
			return;
		}
		const f32 s = maxLen / len;
		mKnockVx = lx * s;
		mKnockVz = lz * s;
	}
};
