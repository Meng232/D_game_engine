#include "animationAction.h"
#include "keyframeTracks/quaternionKeyframeTrack.h"
#include "../math/interpolants/linearQuaternionInterpolant.h"
#include <memory>

namespace ff {

	AnimationAction::AnimationAction(const AnimationClip::Ptr& clip, const Object3D::Ptr& object) noexcept {
		mName = clip->mName;
		mClip = clip;
		mRoot = object;

		auto tracks = clip->mTracks;
		auto nTracks = tracks.size();

		//mInterpolants当中每一个插值器都对应了一个KeyFrameTrack
		//mPropertyBindings当中的每一个都对应存储一个Interpolant（插值器）的ResultBuffer
		//mPropertyBindings当中的每一个都对应着当前动画的一根骨骼的属性（要么是position 要么是rotation 要么是scale）
		mInterpolants.resize(nTracks);
		mPropertyBindings.resize(nTracks);

		//make interpolants
		for (uint32_t i = 0; i < nTracks; ++i) {
			mInterpolants[i] = tracks[i]->makeInterpolant();
		}

		//make bindings 
		for (uint32_t i = 0; i < nTracks; ++i) {
			mPropertyBindings[i] = PropertyBinding::create(mRoot, tracks[i]->mName, tracks[i]->getValueSize());
			mInterpolants[i]->setBuffer(static_cast<float*>(mPropertyBindings[i]->mBuffer)); 
		}

	}

	AnimationAction::~AnimationAction() noexcept {}

	void AnimationAction::useLinearQuaternionKeyframeInterpolation() noexcept {
		if (!mClip)
			return;
		const auto& tracks = mClip->mTracks;
		const uint32_t n = static_cast<uint32_t>(tracks.size());
		if (mInterpolants.size() != n || mPropertyBindings.size() != n)
			return;
		for (uint32_t i = 0; i < n; ++i) {
			auto qk = std::dynamic_pointer_cast<QuaternionKeyframeTrack>(tracks[i]);
			if (!qk)
				continue;
			mInterpolants[i] = LinearQuaternionInterpolant::create(
				qk->mTimes, qk->mValues, qk->getValueSize());
			mInterpolants[i]->setBuffer(static_cast<float*>(mPropertyBindings[i]->mBuffer));
		}
	}

	void AnimationAction::setLinearQuaternionClipCrossfade(bool linear) noexcept {
		for (auto& pb : mPropertyBindings) {
			if (pb)
				pb->setLinearQuaternionCrossfade(linear);
		}
	}

	void AnimationAction::setAccidentAnimation(const AnimationAction::Ptr& animation){

		mAccidentAnimationAction = animation;

		if (auto accident = mAccidentAnimationAction.lock()) {
			// 校验轨道数量一致（必须保证：走步/跑步的动画轨道一一对应，否则索引越界）

			// 赋值mAccientBuffer：当前动画的binding对应受影响动画的插值器结果
			for (auto& mProper : mPropertyBindings) {
                
				/*
				* 这里不加.也行
				*/
				auto proName = mProper->mParseNames.mNodeName + '.' + mProper->mParseNames.mPropertyName;

				for (int j = 0; j < accident->mPropertyBindings.size() ; ++ j) {
					auto accName = accident->mPropertyBindings[j]->mParseNames.mNodeName + "."
						          + accident->mPropertyBindings[j]->mParseNames.mPropertyName;

					if (proName == accName) {

						mProper->mAccientBuffer = accident->mInterpolants[j]->getResults();

					}

			    }
			}
			
		}

	}

	void AnimationAction::clearAccidentAnimation() noexcept {
		mAccidentAnimationAction.reset();
		for (auto& pb : mPropertyBindings) {
			if (pb)
				pb->mAccientBuffer = nullptr;
		}
	}

	void AnimationAction::play(bool isClear) noexcept {
		if (isClear) {
			mCurrentTime = 0.0f;
			mIsConvert = true;// 这个先写在这里出错了再说

			if (mAccidentAnimationAction.lock() != nullptr) {
				mAccidentAnimationAction.lock()->mDelay = true;
			}

		}
		if (mDelay == true) {
			mDelay = false;
		}
		mRunning = true;
	}

	void AnimationAction::stop() noexcept { 
		mRunning = false;
	}

	void AnimationAction::setMixDurationSeconds(float seconds) noexcept {
		mMixDurationSeconds = (seconds > 0.0f) ? seconds : 0.0f;
	}


	void getFrameMat() {
		//把当前帧的全部骨骼变换给拿出去
	}

	void AnimationAction::update(float deltaTime) noexcept {
		if (!mRunning) {
			return;
		}

		// 混合期间上一段 action 仍要推进插值器（否则 mAccientBuffer 不更新）；SceneManager 只 update 当前段
		if (mIsConvert) {
			if (auto acc = mAccidentAnimationAction.lock()) {
				if (acc->mRunning && acc->mDelay)
					acc->update(deltaTime);
			}
		}

		const float clipDuration = mClip->mDuration;
		const float ticksPerSecond = mClip->mTicksPerSecond;
		const float tpsForMix = (ticksPerSecond > 1.0e-6f) ? ticksPerSecond : 1.0f;

		//2025年12月11日更新注释:
		//这个mCurrentTtime是刻度
		//在读取模型的时候assmip中全部都是刻度

		if (clipDuration > 1.0e-6f)
			mCurrentTime = fmod(mCurrentTime + deltaTime * ticksPerSecond * mSpeed, clipDuration);
		else
			mCurrentTime = 0.0f;

		for (uint32_t i = 0; i < mInterpolants.size(); ++i) {
			mInterpolants[i]->evaluate(mCurrentTime); //进行插值
		}

		if(!mDelay){ //开启延迟播放不执行变换只算
		    for (uint32_t i = 0; i < mPropertyBindings.size(); ++i) {
			    if (!mIsConvert || mAccidentAnimationAction.lock() == nullptr) {
                   mPropertyBindings[i]->apply(); //适配器的值直接指向插值器里的值
			    }
			    else {
				    const float mixDurationTicks = mMixDurationSeconds * tpsForMix;
				    if (mixDurationTicks <= 1.0e-4f) {
					    mPropertyBindings[i]->apply();
					    if (auto acc = mAccidentAnimationAction.lock())
						    acc->stop();
					    mIsConvert = false;
					    continue;
				    }
				    const float value = mCurrentTime / mixDurationTicks;

				    if (!doAnimation(mPropertyBindings[i], value)) {
					    mPropertyBindings[i]->apply();
					    if (auto acc = mAccidentAnimationAction.lock())
						    acc->stop();
				    }
			    }
		    }
		}

	}

	bool AnimationAction::doAnimation(const PropertyBinding::Ptr& src , float value){
		//value是当前动画的播放比例,1 - value是影响动画的比例,不能超过1
		if (value < 0) {
			mIsConvert = false;
			return false;
		}
		if (value >= 1) {
			mIsConvert = false;
			return false;
		}
		src->apply(value);
		return true;
	}
}