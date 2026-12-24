#include "linearQuaternionInterpolant.h"
#include <glm/gtc/quaternion.hpp>

namespace ff {

	LinearQuaternionInterpolant::LinearQuaternionInterpolant(
		const std::vector<float>& parameterPositions,
		const std::vector<float>& sampleValues,
		const uint32_t& sampleSize,
		void* resultBuffer) noexcept :
		Interpolant(parameterPositions, sampleValues, sampleSize, resultBuffer) {}

	LinearQuaternionInterpolant::~LinearQuaternionInterpolant() noexcept {}

	void LinearQuaternionInterpolant::interpolateInternal(
		const uint32_t& lastIndex,
		const float& lastPosition,
		const float& nextPosition,
		const float& t) {

		auto offsetLast = lastIndex * mSampleSize;
		auto offsetNext = offsetLast + mSampleSize;
		const float weight = (t - lastPosition) / (nextPosition - lastPosition);
		const float wl = 1.0f - weight;

		glm::quat lastQuat(
			mSampleValues[offsetLast + 3],
			mSampleValues[offsetLast + 0],
			mSampleValues[offsetLast + 1],
			mSampleValues[offsetLast + 2]
		);
		glm::quat nextQuat(
			mSampleValues[offsetNext + 3],
			mSampleValues[offsetNext + 0],
			mSampleValues[offsetNext + 1],
			mSampleValues[offsetNext + 2]
		);

		glm::quat mixed(
			wl * lastQuat.w + weight * nextQuat.w,
			wl * lastQuat.x + weight * nextQuat.x,
			wl * lastQuat.y + weight * nextQuat.y,
			wl * lastQuat.z + weight * nextQuat.z
		);
		glm::quat resultQuat = glm::normalize(mixed);

		mResultBuffer[0] = resultQuat.x;
		mResultBuffer[1] = resultQuat.y;
		mResultBuffer[2] = resultQuat.z;
		mResultBuffer[3] = resultQuat.w;
	}
}
