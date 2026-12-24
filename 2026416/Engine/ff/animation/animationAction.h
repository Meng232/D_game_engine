#pragma once
#include "../global/base.h"
#include "../global/constant.h"
#include "animationClip.h"
#include "../objects/skinnedMesh.h"
#include "propertyBinding.h"
#include "../math/interpolant.h"

namespace ff {

	//1 管理动画的开始 结束 速度
	//2 管理propertyBindings以及interpolants的更新
	class AnimationAction {
	public:
		using Ptr = std::shared_ptr<AnimationAction>;
		static Ptr create(const AnimationClip::Ptr& clip, const Object3D::Ptr& object) {
			return std::make_shared<AnimationAction>(clip, object);
		}

		AnimationAction(const AnimationClip::Ptr& clip, const Object3D::Ptr& object) noexcept;

		~AnimationAction() noexcept;

		void setAccidentAnimation(const AnimationAction::Ptr& animation);

		/// 断开混合链，避免快速切 clip 时 update 递归过深导致栈溢出
		void clearAccidentAnimation() noexcept;

		void update(float deltaTime) noexcept;

		void play(bool isClear = false) noexcept;

		void stop() noexcept;

		void setMixDurationSeconds(float seconds) noexcept;

		/// 将本 clip 中四元数旋转轨的插值从 slerp 改为分量线性+归一化（NLerp），便于与默认骨骼播放对比。
		void useLinearQuaternionKeyframeInterpolation() noexcept;

		/// 与上一段 clip 交叉淡化时，骨骼旋转用 NLerp（否则为 slerp）。仅影响片段混合，不影响关键帧插值方式。
		void setLinearQuaternionClipCrossfade(bool linear) noexcept;

	    bool doAnimation(const PropertyBinding::Ptr& src ,float value);
	public:
		bool mIsConvert = false; //是否开启线性动画变换
		bool mDelay = false; //延迟播放,影响动画打开延迟播放,之后只算插值器,不执行适配器

		std::string mName;//动画名称
		float mSpeed{ 1.0f };//播放速度
		/// 与上一段动画（mAccidentAnimationAction）线性混合的时长，单位：秒；<=0 表示不混合、直接切
		float mMixDurationSeconds{ 0.2f };
		bool mRunning{ false };//动画是否处于播放状态
		//by ticks
		float mCurrentTime{ 0.0f };//用ticks来计数的当前动画播放到了第几个ticks

		AnimationClip::Ptr	mClip{ nullptr };
		Object3D::Ptr		mRoot{ nullptr };//当前读取模型最后结果AssimpResult里面的mObject

		std::vector<PropertyBinding::Ptr>	mPropertyBindings{}; //每个插值器对应的PropertyBindings
		std::vector<Interpolant::Ptr>		mInterpolants{};     //当前mClip里面的每个KeyFrameTrack所对应的插值器集合

		std::weak_ptr<AnimationAction>  mAccidentAnimationAction; //受影响动画
	};
}