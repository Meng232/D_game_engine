#pragma once

#include "../../../src/component/basisComponent.h"

#include <cmath>

/// 平面合成速度（驱动 + 击退）：每帧末由 PhysicsLevel 从 Speed 写入。
/// 动画等用 getMagnitude() 与单位方向相对人物面朝比对。
struct PlanarKinetics : public WorldChange<PlanarKinetics> {
private:
	f32 mDirX{ 0.0f };
	f32 mDirZ{ 1.0f };
	f32 mMagnitude{ 0.0f };

public:
	void setFromPlanarVelocity(f32 vx, f32 vz) {
		auto a = markOnExit();
		const f32 len2 = vx * vx + vz * vz;
		if (!std::isfinite(static_cast<double>(len2)) || len2 < 1e-12f) {
			mDirX = 0.0f;
			mDirZ = 1.0f;
			mMagnitude = 0.0f;
			return;
		}
		const f32 len = std::sqrt(len2);
		const f32 inv = 1.0f / len;
		mDirX = vx * inv;
		mDirZ = vz * inv;
		mMagnitude = len;
	}

	f32 getDirX() const { return mDirX; }
	f32 getDirZ() const { return mDirZ; }
	f32 getMagnitude() const { return mMagnitude; }
};
