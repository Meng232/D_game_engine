#pragma once
#include "../global/base.h"
#include "../core/object3D.h"

namespace ff {

	class Camera:public Object3D {
	public:
		using Ptr = std::shared_ptr<Camera>;
	    
		static Ptr create() {
			return std::make_shared<Camera>();
		}

		Camera() noexcept;

		~Camera() noexcept;

		glm::mat4 updateWorldMatrix(bool updateParent = false, bool updateChildren = false) noexcept override;

		glm::mat4 getWorldMatrixInverse() noexcept { return mWorldMatrixInverse; }

		glm::mat4 getProjectionMatrix() noexcept { return mProjectionMatrix; }

		void setProjectionMatrix(glm::mat4 projectionMatrix) { mProjectionMatrix = projectionMatrix; }

		virtual glm::mat4 updateProjectionMatrix() noexcept {
			std::cout << "error in updateProjectionMaterix of camera.h" << std::endl;
			return mProjectionMatrix;
		} 

	protected:
		glm::mat4 mWorldMatrixInverse = glm::mat4(1.0f);
		glm::mat4 mProjectionMatrix = glm::mat4(1.0f);

	};
}