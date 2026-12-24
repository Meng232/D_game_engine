#pragma once
#include "../../global/base.h"
#include "../renderTarget.h"
#include "../../global/eventDispatcher.h"

namespace ff {

	class DriverRenderTarget {
	public:
		using Ptr = std::shared_ptr<DriverRenderTarget>;
		static Ptr create() { return std::make_shared<DriverRenderTarget>(); }

		DriverRenderTarget() noexcept;

		~DriverRenderTarget() noexcept;

		void generateFrameBuffer() noexcept;

	public:
		GLuint	mFrameBuffer{ 0 };
		//默认深度缓冲
		GLuint	mDepthRenderBuffer{ 0 };
	};

	//对于RenderTarget，其本质还是Texture相关的内容，只不过通过DriverRenderTarget生成FrameBufferObject，对于其
	//ColorAttachment or DepthAttachment的解析，仍然处于Texture相关的解析当中，所以解析RenderTarget的任务就交给了DriverTextures
	class DriverRenderTargets {
	public:
		using Ptr = std::shared_ptr<DriverRenderTargets>;
		static Ptr create() { return std::make_shared<DriverRenderTargets>(); }

		DriverRenderTargets() noexcept;

		~DriverRenderTargets() noexcept;

		DriverRenderTarget::Ptr get(const RenderTarget::Ptr& renderTarget) noexcept;

		void onRenderTargetDispose(const EventBase::Ptr& e);
		
	private:
		std::unordered_map<ID, DriverRenderTarget::Ptr> mRenderTargets{};
	};
}
