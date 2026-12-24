#include "bone.h"
#include "../log/debugLog.h"

namespace ff {

	Bone::Bone() noexcept {
		mIsBone = true;
	}

	Bone::~Bone() noexcept {}

	glm::mat4 Bone::updateWorldMatrix(bool updateParent, bool updateChildren) noexcept {
		if (!mParent.expired() && updateParent) {
			auto parent = mParent.lock();
			parent->updateWorldMatrix(true, false);
		}

		updateMatrix();

		mWorldMatrix = mLocalMatrix;

		if (!mParent.expired()) {
			auto parent = mParent.lock();

			//因为这颗树是 object3d -> bonebase -> bone1 -> bone 2
			//因为骨骼世界与3D世界隔离所以不能将object3d带入了,
			if (parent->mIsBone) {
				mWorldMatrix = parent->getWorldMatrix() * mWorldMatrix;
			}
		}
 
		//没有动画，就启用Nodematrix
		if (mLocalMatrix == glm::mat4(1.0)) {
			mWorldMatrix = mWorldMatrix * mNodeMatrix;
		}

		if (updateChildren) {
			for (auto& child : mChildren) {
				child->updateWorldMatrix(false, true);
			}
		}

		return mWorldMatrix;
		
	}
}