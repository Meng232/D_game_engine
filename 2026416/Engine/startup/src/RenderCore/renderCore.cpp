#include "renderCore.h"
#include "../../../ff/loader/textureLoader.h"
#include "../../../ff/render/renderer.h"
#include <glm/glm.hpp>
#include <unordered_map>

namespace RC {

	namespace {

	/// 将 overlay RT 按 alpha 叠到 dst（可为 aggregate virtual 或 mainFbo）；失败时调用方应回退 blit。
	static bool compositeOverlayWithAlphaBlend(ff::Renderer::Ptr renderer, RcRender& rc,
		const Core::RenderTargetInfo::Ptr& dstRt, const Core::RenderTargetInfo::Ptr& overlayInfo, int compW, int compH) {
		if (!renderer || !overlayInfo || !overlayInfo->getRenderTarget() || compW <= 0 || compH <= 0)
			return false;
		ff::Texture::Ptr ovTex = overlayInfo->getRenderTarget()->getTexture();
		if (!ovTex)
			return false;
		if (dstRt && dstRt->getRenderTarget())
			renderer->setRenderTarget(dstRt->getRenderTarget());
		else
			renderer->setRenderTarget(nullptr);
		renderer->setViewport(glm::vec4(0.0f, 0.0f, static_cast<float>(compW), static_cast<float>(compH)));
		const bool ok = rc.blendTextureOverFramebuffer(renderer, ovTex, compW, compH);
		renderer->setRenderTarget(nullptr);
		return ok;
	}

	} // namespace

	RenderCore::RenderCore() {
	}

	void RenderCore::setDirectScreenOverlay(const std::string& imagePath, float opacity) {
		mDirectScreenOverlayPath = imagePath;
		mDirectScreenOverlayOpacity = opacity;
	}

	void RenderCore::clearDirectScreenOverlay() {
		mDirectScreenOverlayPath.clear();
	}

	// Resize compositing / intermediate RTs when GLFW framebuffer size changes
	void RenderCore::syncDrawablesToFramebuffer(int w, int h) {
		if (w <= 0 || h <= 0) return;
		const u32 uw = static_cast<u32>(w), uh = static_cast<u32>(h);
		if (mFixedDesignCanvas && mCompositeFbo) {
			getVirtualSceneManager()->resizeAggregateTarget(mDesignW, mDesignH);
			getMeshOverlayManager()->resizeTo(mDesignW, mDesignH);
			return;
		}
		if (mCompositeFbo) {
			mDesignW = uw;
			mDesignH = uh;
			mCompositeFbo->setSize(uw, uh);
		}
		getVirtualSceneManager()->resizeAggregateTarget(uw, uh);
		getMeshOverlayManager()->resizeTo(uw, uh);
	}

	u32 RenderCore::getDrawableWidth() const {
		return mRenderer ? static_cast<u32>(mRenderer->getWidth()) : 0u;
	}

	u32 RenderCore::getDrawableHeight() const {
		return mRenderer ? static_cast<u32>(mRenderer->getHeight()) : 0u;
	}

	u32 RenderCore::getRenderBufferWidth() const {
		if (mFixedDesignCanvas && mDesignW > 0u) return mDesignW;
		return getDrawableWidth();
	}

	u32 RenderCore::getRenderBufferHeight() const {
		if (mFixedDesignCanvas && mDesignH > 0u) return mDesignH;
		return getDrawableHeight();
	}

	bool RenderCore::init(u32 width, u32 height, u32 designW, u32 designH)
	{

		mRenderer = RendererInfo::create(width, height);
		mSceneManager = SceneManager::create();

		if (mInputManager == nullptr) {
			mInputManager = InputManager::create();
		}
		mInputManager->init();

		// Drawable size may differ from requested after Renderer/Glfw init
		u32 rw = getDrawableWidth();
		u32 rh = getDrawableHeight();

		if (rw == 0u || rh == 0u) {
			rw = width;
			rh = height;
		}

		mFixedDesignCanvas = (designW > 0u && designH > 0u);
		if (mFixedDesignCanvas) {
			mDesignW = designW;
			mDesignH = designH;
			mCompositeFbo = Core::RenderTargetInfo::create(mDesignW, mDesignH);
		}
		else {
			mDesignW = 0u;
			mDesignH = 0u;
			mCompositeFbo = nullptr;
		}

		const u32 bufW = mFixedDesignCanvas ? mDesignW : rw;
		const u32 bufH = mFixedDesignCanvas ? mDesignH : rh;
		getMeshOverlayManager()->init(bufW, bufH);
		getVirtualSceneManager()->resizeAggregateTarget(bufW, bufH);

		if (mRenderer && mRenderer->render) {
			mRenderer->render->setFrameSizeCallBack([](int cw, int ch) {
				RenderCore::getInstance()->syncDrawablesToFramebuffer(cw, ch);
				});
			syncDrawablesToFramebuffer(static_cast<int>(getDrawableWidth()), static_cast<int>(getDrawableHeight()));
		}

		mRcRender.ensureReady();

		return true;
	}

	bool RenderCore::update() {

		//if (mRenderer && mRenderer->render)
		//	mRenderer->render->syncFramebufferSizeFromWindow();

		mInputManager->processPickRequest();

		if (auto overlay = getMeshOverlayManager()) overlay->update();
		if (mSceneManager) mSceneManager->update();

		auto vsMgr = getVirtualSceneManager();

		vsMgr->update();

		auto& FboVirtual = vsMgr->getVirtualRenderTarget();
		auto& FboOverlay = getMeshOverlayManager()->getOverlayRenderTarget();

		auto& mainFbo = mCompositeFbo;

		if (mRenderer && mRenderer->render && FboVirtual && FboOverlay) {
			const bool hasActiveOverlay = !getMeshOverlayManager()->mOverlayStas().empty();
			const int vw = static_cast<int>(FboVirtual->getWidth()), vh = static_cast<int>(FboVirtual->getHeight());
			const int ow = static_cast<int>(FboOverlay->getWidth()), oh = static_cast<int>(FboOverlay->getHeight());
			if (mainFbo) {
				// mOverlayCompositeAlphaBlend：先叠到 aggregate virtual（与 3D 同尺寸），再 blit 到 core，避免 blit 叠图发黑。
				if (hasActiveOverlay && mOverlayCompositeAlphaBlend) {
					const bool compOk = compositeOverlayWithAlphaBlend(mRenderer->render, mRcRender, FboVirtual, FboOverlay, vw, vh);
					mRenderer->render->blitFramebuffer(FboVirtual->getRenderTarget(), mainFbo->getRenderTarget(), 0, 0, vw, vh, true);
					if (!compOk)
						mRenderer->render->blitFramebuffer(FboOverlay->getRenderTarget(), mainFbo->getRenderTarget(), 0, 0, ow, oh, false);
				}
				else {
					mRenderer->render->blitFramebuffer(FboVirtual->getRenderTarget(), mainFbo->getRenderTarget(), 0, 0, vw, vh, true);
					if (hasActiveOverlay)
						mRenderer->render->blitFramebuffer(FboOverlay->getRenderTarget(), mainFbo->getRenderTarget(), 0, 0, ow, oh, false);
				}
			}
			else {
				const int ww = static_cast<int>(mRenderer->getWidth());
				const int wh = static_cast<int>(mRenderer->getHeight());
				mRenderer->render->setRenderTarget(nullptr);
				mRenderer->render->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
				mRenderer->render->clear(true, true, false);
				if (hasActiveOverlay && mOverlayCompositeAlphaBlend) {
					const bool compOk = compositeOverlayWithAlphaBlend(mRenderer->render, mRcRender, FboVirtual, FboOverlay, vw, vh);
					mRenderer->render->blitFramebuffer(FboVirtual->getRenderTarget(), nullptr, 0, 0, ww, wh, false);
					if (!compOk)
						mRenderer->render->blitFramebuffer(FboOverlay->getRenderTarget(), nullptr, 0, 0, ow, oh, false);
				}
				else {
					mRenderer->render->blitFramebuffer(FboVirtual->getRenderTarget(), nullptr, 0, 0, ww, wh, false);
					if (hasActiveOverlay) {
						bool compOk = false;
						if (mOverlayCompositeAlphaBlend)
							compOk = compositeOverlayWithAlphaBlend(mRenderer->render, mRcRender, nullptr, FboOverlay, ww, wh);
						if (!compOk)
							mRenderer->render->blitFramebuffer(FboOverlay->getRenderTarget(), nullptr, 0, 0, ow, oh, false);
					}
				}
			}
		}

		if (mainFbo && mRenderer && mRenderer->render) {
			int cw = static_cast<int>(mRenderer->getWidth());
			int ch = static_cast<int>(mRenderer->getHeight());
			const int mw = static_cast<int>(mainFbo->getWidth());
			const int mh = static_cast<int>(mainFbo->getHeight());
			if (cw <= 0)
				cw = mw;
			if (ch <= 0)
				ch = mh;
			if (cw > 0 && ch > 0)
				mRenderer->render->blitFramebuffer(mainFbo->getRenderTarget(), nullptr, 0, 0, cw, ch, false);
		}

		if (!mDirectScreenOverlayPath.empty() && mRenderer && mRenderer->render) {
			static std::unordered_map<std::string, ff::Texture::Ptr> s_overlayTex;
			ff::Texture::Ptr tex;
			const auto it = s_overlayTex.find(mDirectScreenOverlayPath);
			if (it == s_overlayTex.end()) {
				tex = ff::TextureLoader::load(mDirectScreenOverlayPath);
				s_overlayTex[mDirectScreenOverlayPath] = tex;
			} else {
				tex = it->second;
			}
			if (tex) {
				mRenderer->render->setRenderTarget(nullptr);
				const int ww = static_cast<int>(mRenderer->getWidth());
				const int wh = static_cast<int>(mRenderer->getHeight());
				if (ww > 0 && wh > 0)
					mRenderer->render->setViewport(glm::vec4(0.0f, 0.0f, static_cast<float>(ww), static_cast<float>(wh)));
				mRenderer->render->drawDirectScreenSpaceQuad(tex, mDirectScreenOverlayOpacity);
			}
		}

		//         ϳ ,
		//mRcRender.FinalRender( mRenderer -> render , mainFbo , mRenderer -> getWidth(), mRenderer->getHeight());

		if (!mainFbo) {
			assert((("error no mainFbo in RenderCore::update", false)));
		}




		if (mRenderer && mRenderer->render)
			mRenderer->render->swap();
		return true;
	}
}
