#pragma once 
#include "keyframeTrack.h"
#include "../math/interpolants/linearInterpolant.h"

namespace ff {

	KeyframeTrack::KeyframeTrack(
		const std::string& name,
		const std::vector<float>& values,
		const std::vector<float>& times) noexcept {
		mName = name;
		mValues = values;
		mTimes = times;
	}

	KeyframeTrack::~KeyframeTrack() noexcept {}

	//创建对应本KeyFrameTrack的interpolant插值器
	//这里有一个疑问就是我用虚函数实现了2种keyFrameTrack
	//现在在这里默认是用LinearInterpolant插值器
	//但是我可以用getValueSize,通过拿到的大小直接创键不同的插值器,
	//这里用虚函数不就没意义了吗？
	//四元数是4个数,普通的是vec3是3个数

	Interpolant::Ptr KeyframeTrack::makeInterpolant() noexcept {
		return LinearInterpolant::create(mTimes, mValues, getValueSize());
	}

	//获取对应Interpolant的sampleSize，比如position变换，返回3；比如四元数变换，返回4
	uint32_t KeyframeTrack::getValueSize() noexcept {
		return mValues.size() / mTimes.size();
	}

}