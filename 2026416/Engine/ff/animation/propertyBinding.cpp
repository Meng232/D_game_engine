#include "propertyBinding.h"
#include "../objects/skinnedMesh.h"
#include <glm/gtc/quaternion.hpp>

namespace ff {

	PropertyBinding::PropertyBinding(
		const Object3D::Ptr& root,
		const std::string& trackName,
		const size_t& valueSize
	) noexcept {
		//对于每一个KeyFrameTrack，其名字的构成方式为：骨骼名+"."+属性名
		// 所以可以构造一个正则表达式，通过分组匹配，第一个分组装的是骨骼名，第二个分组装的是属性名
		// 举例：
		// trackName = leftArm.position
		//
		std::smatch result;
		//[\\S]匹配任何非空格字符
		std::regex pattern = std::regex("([\\S]+)\\.(\\w+)");

		if (std::regex_search(trackName, result, pattern)) {
			mParseNames.mNodeName = result[1];//leftArm
			mParseNames.mPropertyName = result[2];//position
		}

		mNode = findeNode(root, mParseNames.mNodeName);

		//make buffer
		//todo: we need to know the datatype
		mBuffer = new unsigned char[valueSize * sizeof(float)];
	}

	PropertyBinding::~PropertyBinding() noexcept {
		delete[] mBuffer; //这里删除内存,因为 mBuffer 以及mAccidentBuffer 和 插值器里面的resultBuffer是同一块内存,只能删除一次
	}

	Object3D::Ptr PropertyBinding::findeNode(const Object3D::Ptr& object, const std::string& nodeName) noexcept {
		if (object->mName == nodeName && object->mIsBone) {
			return object;
		}

		auto children = object->getChildren();
		for (uint32_t i = 0; i < children.size(); ++i) {
			auto child = children[i];
			auto bone = findeNode(child, nodeName);

			if (bone) {
				return bone;
			}
		}

		return nullptr;
	}

	/*
	* 2026年2月1日更新,骨骼动画线性播放
	*/
	void PropertyBinding::apply(float value) noexcept {

		if (!mNode) return;

		if (mParseNames.mPropertyName == "position") {
			float* buffer = static_cast<float*>(mBuffer);
			//std::cout << "Applying position: " << buffer[0] << ", " << buffer[1] << ", " << buffer[2] << std::endl;

			if (mAccientBuffer == nullptr|| (*mAccientBuffer) == nullptr || value < 0 || value > 1) { //不存在受影响动画的情况下
                mNode->setPosition(buffer[0], buffer[1], buffer[2]);
			}
			else {
				//纯在受影响动画就要用一套线性插值了
				//传入俩位置然后进行插值我想一想
				float newBufferX = (( (*mAccientBuffer)[0] * (1 - value)) + buffer[0] * value);
				float newBufferY = (((*mAccientBuffer)[1] * (1 - value)) + buffer[1] * value);
				float newBufferZ = (((*mAccientBuffer)[2] * (1 - value)) + buffer[2] * value);

				mNode->setPosition(newBufferX, newBufferY, newBufferZ);
			}
			mNode->mNeedsUpdateMatrix = true;

			return;
		}

		if (mParseNames.mPropertyName == "quaternion") {
			float* buffer = static_cast<float*>(mBuffer);
			//mNode->setQuaternion(buffer[0], buffer[1], buffer[2], buffer[3]);
			if (mAccientBuffer == nullptr || (*mAccientBuffer) == nullptr || value < 0 || value > 1) { //不存在受影响动画的情况下
				mNode->setQuaternion(buffer[0], buffer[1], buffer[2], buffer[3]);
			}
			else {
				const float w0 = 1.0f - value;
				glm::quat q1((*mAccientBuffer)[3], (*mAccientBuffer)[0], (*mAccientBuffer)[1], (*mAccientBuffer)[2]);
				glm::quat q2(buffer[3], buffer[0], buffer[1], buffer[2]);
				// q 与 -q 表示同一旋转；取与 q1 点积为正的一侧，避免 slerp/NLerp 绕远路造成肢体扭曲
				if (glm::dot(q1, q2) < 0.0f)
					q2 = -q2;
				glm::quat result;
				if (mLinearQuaternionCrossfade) {
					result = glm::normalize(glm::quat(
						w0 * q1.w + value * q2.w,
						w0 * q1.x + value * q2.x,
						w0 * q1.y + value * q2.y,
						w0 * q1.z + value * q2.z));
				}
				else {
					result = glm::slerp(q1, q2, value);
				}
				mNode->setQuaternion(result);
			}

			mNode->mNeedsUpdateMatrix = true;

			return;
		}

		if (mParseNames.mPropertyName == "scale") {
			float* buffer = static_cast<float*>(mBuffer);

			//mNode->setScale(buffer[0], buffer[1], buffer[2]);

			if (mAccientBuffer == nullptr || (*mAccientBuffer) == nullptr || value < 0 || value > 1) { //不存在受影响动画的情况下
				mNode->setScale(buffer[0], buffer[1], buffer[2]);
			}
			else {
				//纯在受影响动画就要用一套线性插值了
				//传入俩位置然后进行插值我想一想
				float newBufferX = (((*mAccientBuffer)[0] * (1 - value)) + buffer[0] * value);
				float newBufferY = (((*mAccientBuffer)[1] * (1 - value)) + buffer[1] * value);
				float newBufferZ = (((*mAccientBuffer)[2] * (1 - value)) + buffer[2] * value);

				mNode->setScale(newBufferX, newBufferY, newBufferZ);
			}

			mNode->mNeedsUpdateMatrix = true;

			return;
		}
	}
}