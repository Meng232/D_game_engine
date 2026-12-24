#include "surroundCameraControl.h"
#include "surroundCameraControl.h"
#include "surroundCameraControl.h"

namespace ff {
	SurroundCameraControl::SurroundCameraControl(const Camera::Ptr& camera) noexcept :CameraControl(camera) {
		mRadius = glm::length(mCamera->getPosition() - mSurroundTarget);
		//一开始需要更新这样update就会更新半径
		mNeedsUpdatePosition = true;
		//第一帧我要算内部的角度
		//反三角函数计算角度
		mPitchAngle = glm::degrees(asin((mCamera->getPosition().y - mSurroundTarget.y) / mRadius));
		float horizontalDistance = sqrt(mRadius * mRadius - (mCamera->getPosition().y - mSurroundTarget.y) * (mCamera->getPosition().y - mSurroundTarget.y));
		mYawAngle = glm::degrees(acos((mCamera->getPosition().x - mSurroundTarget.x) / horizontalDistance));

	}
	SurroundCameraControl::~SurroundCameraControl() noexcept {}
	void SurroundCameraControl::setSpeed(float speed) noexcept {
		mSpeed = speed;
	}
	void SurroundCameraControl::setSensitivity(float s) noexcept {
		mSensitivity = s;
	}

	void SurroundCameraControl::onKeyboard(const KeyBoardState& action) noexcept {
		//对于环绕摄像机来说，键盘不做任何处理
		//但是在游戏引擎中就不一样了
	}


	void SurroundCameraControl::onMouseAction(const MouseAction& action) noexcept {
		if (action == MouseAction::LeftDown) {
			mRotationState = true;
		}
		else if (action == MouseAction::LeftUp) {
			mRotationState = false;
			//用来标定，是否第一次按下鼠标
			mMouseStateReset = true;
		}
	}

	void SurroundCameraControl::onMouseMove(double xpos, double ypos) noexcept {
		if (!mRotationState) {
			return;
		}
		
		if (mMouseStateReset) {
			mMouseStateReset = false;
		}
		else {
			//开始判断环绕摄像机
			
			float dx = xpos - mCurrentMousePosition.x;
			float dy = mCurrentMousePosition.y - ypos;//操作系统中左上角是原点,所以y是反的

			float angleX = dx * mSensitivity;
			float angleY = dy * mSensitivity;

			mPitchAngle += angleY;
			mYawAngle += angleX;
			mYawAngle = std::fmod(mYawAngle,360);

			//我感觉这里计算多余了
			if (mPitchAngle >= 90.0f) {
				mPitchAngle = 89.0f;
			}

			if (mPitchAngle <= -90.0f) {
				mPitchAngle = -89.0f;
			}
		}
		mNeedsUpdatePosition = true;
		//保存当前位置
		mCurrentMousePosition.x = xpos;
		mCurrentMousePosition.y = ypos;
	}


	void SurroundCameraControl::isOpen(double xpos, double ypos,float pitchMax,float yawMax) noexcept {
			//开始判断环绕摄像机
		 // 首次初始化鼠标位置，直接记录并返回
		if (glm::all(glm::equal(mCurrentMousePosition, glm::vec2(0.0f)))) {
			mCurrentMousePosition = glm::vec2(xpos, ypos);
			return;
		}

		// 计算这一帧的鼠标偏移（屏幕坐标系→相机坐标系）
		float dx = (float)(xpos - mCurrentMousePosition.x);
		float dy = (float)(mCurrentMousePosition.y - ypos);

		// 转为角度增量
		float angleX = dx * mSensitivity;
		float angleY = dy * mSensitivity;

		// 先算出“想要的新角度”，再 clamping（关键：先算再限幅，而不是边算边限）
		float desiredPitch = mPitchAngle + angleY;
		float desiredYaw = mYawAngle + angleX;

		// ==============================================
		// 正确限幅：直接 clamp 到范围，不搞反逻辑、不搞奇怪 -1
		// ==============================================
		mPitchAngle = std::clamp(desiredPitch, -pitchMax, pitchMax);
		mYawAngle = std::clamp(desiredYaw, -yawMax, yawMax);

		// 角度绕 360° 规整（可选，不影响边界）
		mYawAngle = std::fmod(mYawAngle, 360.0f);

		// ==============================================
		// 核心：必须每帧都更新鼠标基准，否则 dx/dy 爆炸 → 相机卡死
		// ==============================================
		mCurrentMousePosition = { xpos, ypos };

		mNeedsUpdatePosition = true;
		//if (mCurrentMousePosition == glm::vec2(0.0f)) {
		//	std::cout << "第一次" << std::endl;
		//	mCurrentMousePosition = glm::vec2(xpos, ypos);
		//	return ;
		//};

		//	float dx = xpos - mCurrentMousePosition.x;
		//	float dy = mCurrentMousePosition.y - ypos;//操作系统中左上角是原点,所以y是反的

		//	float angleX = dx * mSensitivity;
		//	float angleY = dy * mSensitivity;

		//	if (mPitchAngle + angleY >= pitchMax) {
		//		mPitchAngle = pitchMax -1;
		//		return ;
		//	}
		//	else if (mPitchAngle - angleY <= -pitchMax) {
		//		mPitchAngle = -pitchMax + 1;
		//		return ;
		//	}
		//	else {
  //              mPitchAngle += angleY;
		//	}

		//	if (mYawAngle + angleX >= yawMax) {
		//		mYawAngle = yawMax - 1;
		//		return;
		//	}
		//	else if (mYawAngle + angleX <= -yawMax) {
		//		mYawAngle = -yawMax + 1;
		//		return;
		//	}
		//	else {
  //              mYawAngle += angleX;
		//		mYawAngle = std::fmod(mYawAngle, 360);
		//	}
		//	
		//mNeedsUpdatePosition = true;
		////保存当前位置
		//mCurrentMousePosition.x = xpos;
		//mCurrentMousePosition.y = ypos;
	}
	
	/*
	* 2026年2月7日更新 , dx和dy由外部传入
	*/
	void SurroundCameraControl::isOpenPersional(double dxpos, double dypos, float pitchMax, float yawMax) noexcept {
		//开始判断环绕摄像机
	

		float dx = dxpos;
		float dy = dypos;

		float angleX = dx * mSensitivity;
		float angleY = dy * mSensitivity;

		if (mPitchAngle + angleY >= pitchMax) {
			mPitchAngle = pitchMax - 0.01;
		}
		else if (mPitchAngle - angleY <= -pitchMax) {
			mPitchAngle = -pitchMax + 0.01;
		}
		else {
			mPitchAngle += angleY;
		}

		if (mYawAngle + angleX >= yawMax) {
			mYawAngle = yawMax - 0.01;
		}
		else if (mYawAngle + angleX <= -yawMax) {
			mYawAngle = -yawMax + 0.01;
		}
		else {
			mYawAngle += angleX;
			mYawAngle = std::fmod(mYawAngle, 360);
		}

		mNeedsUpdatePosition = true;

	}

	void SurroundCameraControl::update(glm::vec3 target) noexcept {
		//现在已经拥有了mPitchAngle 和 mYawAngl


		//现在的问题是如果写在这里的话，我gg里面就不好更新了
		if(target != mSurroundTarget){
			mSurroundTarget = target;
			mNeedsUpdatePosition = true;
		}

		if(mNeedsUpdatePosition){
			
			mCamera -> setPosition(
				mSurroundTarget.x + mRadius * cos(glm::radians(mPitchAngle)) * cos(glm::radians(mYawAngle)),
				mSurroundTarget.y + mRadius * sin(glm::radians(mPitchAngle)),
				mSurroundTarget.z + mRadius * cos(glm::radians(mPitchAngle)) * sin(glm::radians(mYawAngle))
			);
			mCamera->lookAt(mSurroundTarget, glm::vec3(0.0f, 1.0f, 0.0f));
		}

	}

	void SurroundCameraControl::update() noexcept {
		//现在已经拥有了mPitchAngle 和 mYawAngl
		//这个类与上面的不一样,是通过成员变量来更新的
		//更加符合gg的设计理念
		if (mNeedsUpdatePosition) {

			mCamera->setPosition(
				mSurroundTarget.x + mRadius * cos(glm::radians(mPitchAngle)) * cos(glm::radians(mYawAngle)),
				mSurroundTarget.y + mRadius * sin(glm::radians(mPitchAngle)),
				mSurroundTarget.z + mRadius * cos(glm::radians(mPitchAngle)) * sin(glm::radians(mYawAngle))
			);
			mCamera->lookAt(mSurroundTarget, glm::vec3(0.0f, 1.0f, 0.0f));
		}
	}

	void ff::SurroundCameraControl::setTarget(const glm::vec3& target) noexcept
	{
		mSurroundTarget = target;
		mNeedsUpdatePosition = true;
	}

	void ff::SurroundCameraControl::setRadius(const float radius) noexcept {
		mRadius = radius;
	};

	glm::vec3 ff::SurroundCameraControl::getTarget() const noexcept
	{
		return mSurroundTarget;
	}
}