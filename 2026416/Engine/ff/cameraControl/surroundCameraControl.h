#pragma once
#include "cameraControl.h"
#include "../global/constant.h"

namespace ff {
	class SurroundCameraControl :public CameraControl {
	public:
		using Ptr = std::shared_ptr<SurroundCameraControl>;
		static Ptr create(const Camera::Ptr& camera) {
			return std::make_shared<SurroundCameraControl>(camera);
		}
		SurroundCameraControl(const Camera::Ptr& camera) noexcept;
		~SurroundCameraControl() noexcept;

		void setSpeed(float speed) noexcept;

		void setSensitivity(float s) noexcept;

		void onKeyboard(const KeyBoardState& action) noexcept override;

		void onMouseAction(const MouseAction& action) noexcept override;

		void onMouseMove(double xpos, double ypos) noexcept override;

		void isOpen(double xpos, double ypos, float pitchMax = 90.0f, float yawAngle = 90.0f) noexcept;

		//不如dx,dy自己传入
		void isOpenPersional(double xpos, double ypos, float pitchMax = 90.0f, float yawAngle = 90.0f) noexcept;

		void update(glm::vec3 target) noexcept;

		void update() noexcept;

		void setTarget(const glm::vec3& target) noexcept ;

		void setRadius(const float radius) noexcept; 

		glm::vec3 getTarget() const noexcept;

	private:

		float       mSpeed{ 0.1f };//移动速度
		float		mSensitivity{ 0.1f };
		float       mRadius{ 0.0 };//环绕半径

		glm::vec3   mSurroundTarget = glm::vec3(0.0f);//环绕目标点
		glm::vec2	mCurrentMousePosition = glm::vec2(0.0f); 
	
		bool		mRotationState = false;//是否正在旋转
		bool		mMouseStateReset = true;//是否第一次按下鼠标

		float		mPitchAngle{ 0.0f }; //初始角度
		float		mYawAngle{ -90.0f };

		bool        mNeedsUpdatePosition{ false };//是否需要更新位置
	};
}