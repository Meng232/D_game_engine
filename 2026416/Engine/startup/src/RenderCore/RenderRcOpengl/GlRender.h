#pragma once

#include "../core.h"
#include "../../../../ff/textures/texture.h"

namespace ff {
	class Renderer;
}

namespace RC {

	/// overlay 透传；合成结果经「全屏」水平+垂直两次模糊后贴到窗口（不用径向/外圈模糊）。
	class RcRender {
	public:
		RcRender() = default;
		~RcRender();
		RcRender(const RcRender&) = delete;
		RcRender& operator=(const RcRender&) = delete;

		bool ensureReady();

		/// srcComposite → scratch（横模糊）→ 默认缓冲（纵模糊）；comp 与 scratch 同尺寸。
		bool blurAndPresentComposite(ff::Renderer::Ptr renderer,
			const Core::RenderTargetInfo::Ptr& srcComposite,
			const Core::RenderTargetInfo::Ptr& scratchRt,
			int compW, int compH, int windowW, int windowH);

		bool blendTextureOverFramebuffer(ff::Renderer::Ptr renderer, ff::Texture::Ptr srcTex, int vpW, int vpH);

		void shutdown();

	private:
		unsigned int mProgramPassthrough{ 0 };
		unsigned int mProgramBlur{ 0 };
		unsigned int mVAO{ 0 };
		bool mReady{ false };
		int mLocPassTex{ -1 };
		int mBlurLocTex{ -1 };
		int mBlurLocDir{ -1 };
		int mBlurLocTexel{ -1 };
		int mBlurLocRadius{ -1 };

		static unsigned int compileShader(unsigned int type, const char* src);
		static unsigned int linkProgram(unsigned int vs, unsigned int fs);
	};

} // namespace RC
