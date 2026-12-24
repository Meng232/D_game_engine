#pragma once
#include "../interpolant.h"

namespace ff {

	/// 四元数关键帧：分量线性插值后归一化（NLerp），与 QuaternionInterpolant 的 slerp 相对。
	class LinearQuaternionInterpolant : public Interpolant {
	public:
		using Ptr = std::shared_ptr<LinearQuaternionInterpolant>;
		static Ptr create(
			const std::vector<float>& parameterPositions,
			const std::vector<float>& sampleValues,
			const uint32_t& sampleSize,
			void* resultBuffer = nullptr) {
			return std::make_shared<LinearQuaternionInterpolant>(parameterPositions, sampleValues, sampleSize, resultBuffer);
		}

		LinearQuaternionInterpolant(
			const std::vector<float>& parameterPositions,
			const std::vector<float>& sampleValues,
			const uint32_t& sampleSize,
			void* resultBuffer = nullptr) noexcept;

		~LinearQuaternionInterpolant() noexcept;

	private:
		void interpolateInternal(
			const uint32_t& lastIndex,
			const float& lastPosition,
			const float& nextPosition,
			const float& t) override;
	};
}
