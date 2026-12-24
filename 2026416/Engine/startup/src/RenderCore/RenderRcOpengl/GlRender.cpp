#include "GlRender.h"

#include "../../../../ff/render/renderer.h"
#include <iostream>
#include <string>

namespace RC {

namespace {

static const char* kPresentVs = R"(#version 330 core
out vec2 vUv;
const vec2 kPos[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
void main() {
	vec2 pos = kPos[gl_VertexID];
	gl_Position = vec4(pos, 0.0, 1.0);
	vUv = pos * 0.5 + 0.5;
}
)";

static const char* kPassthroughFs = R"(#version 330 core
in vec2 vUv;
uniform sampler2D uTex;
out vec4 o;
void main() {
	o = texture(uTex, vUv);
}
)";

/// 可分离高斯 5-tap；uDirection 为 (±1,0) 或 (0,±1)；uTexel = vec2(1/w,1/h)；uRadius 缩放采样步长（略大为柔和全屏模糊）
static const char* kBlurFs = R"(#version 330 core
in vec2 vUv;
uniform sampler2D uTex;
uniform vec2 uDirection;
uniform vec2 uTexel;
uniform float uRadius;
out vec4 o;
void main() {
	vec2 s = uTexel * uRadius;
	vec4 c = texture(uTex, vUv) * 0.227027;
	c += texture(uTex, vUv + uDirection * s * 1.384615) * 0.316216;
	c += texture(uTex, vUv - uDirection * s * 1.384615) * 0.316216;
	c += texture(uTex, vUv + uDirection * s * 3.230769) * 0.070270;
	c += texture(uTex, vUv - uDirection * s * 3.230769) * 0.070270;
	o = c;
}
)";

} // namespace

unsigned int RcRender::compileShader(unsigned int type, const char* src) {
	unsigned int s = glCreateShader(type);
	glShaderSource(s, 1, &src, nullptr);
	glCompileShader(s);
	int ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[1024];
		glGetShaderInfoLog(s, 1024, nullptr, log);
		std::cerr << "RcRender shader compile failed:\n" << log << std::endl;
		glDeleteShader(s);
		return 0;
	}
	return s;
}

unsigned int RcRender::linkProgram(unsigned int vs, unsigned int fs) {
	unsigned int p = glCreateProgram();
	glAttachShader(p, vs);
	glAttachShader(p, fs);
	glLinkProgram(p);
	glDeleteShader(vs);
	glDeleteShader(fs);
	int ok = 0;
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log1024[1024];
		glGetProgramInfoLog(p, 1024, nullptr, log1024);
		std::cerr << "RcRender program link failed:\n" << log1024 << std::endl;
		glDeleteProgram(p);
		return 0;
	}
	return p;
}

RcRender::~RcRender() {
	shutdown();
}

void RcRender::shutdown() {
	if (mVAO) {
		glDeleteVertexArrays(1, &mVAO);
		mVAO = 0;
	}
	if (mProgramPassthrough) {
		glDeleteProgram(mProgramPassthrough);
		mProgramPassthrough = 0;
	}
	if (mProgramBlur) {
		glDeleteProgram(mProgramBlur);
		mProgramBlur = 0;
	}
	mReady = false;
	mLocPassTex = -1;
	mBlurLocTex = -1;
	mBlurLocDir = -1;
	mBlurLocTexel = -1;
	mBlurLocRadius = -1;
}

bool RcRender::ensureReady() {
	if (mReady && mProgramPassthrough && mProgramBlur && mVAO)
		return true;

	shutdown();

	unsigned int vs = compileShader(GL_VERTEX_SHADER, kPresentVs);
	unsigned int fsPass = compileShader(GL_FRAGMENT_SHADER, kPassthroughFs);
	unsigned int fsBlur = compileShader(GL_FRAGMENT_SHADER, kBlurFs);
	if (!vs || !fsPass || !fsBlur)
		return false;

	mProgramPassthrough = linkProgram(vs, fsPass);
	unsigned int vs2 = compileShader(GL_VERTEX_SHADER, kPresentVs);
	if (!vs2) {
		shutdown();
		return false;
	}
	mProgramBlur = linkProgram(vs2, fsBlur);

	if (!mProgramPassthrough || !mProgramBlur) {
		shutdown();
		return false;
	}

	mLocPassTex = glGetUniformLocation(mProgramPassthrough, "uTex");
	mBlurLocTex = glGetUniformLocation(mProgramBlur, "uTex");
	mBlurLocDir = glGetUniformLocation(mProgramBlur, "uDirection");
	mBlurLocTexel = glGetUniformLocation(mProgramBlur, "uTexel");
	mBlurLocRadius = glGetUniformLocation(mProgramBlur, "uRadius");
	glGenVertexArrays(1, &mVAO);

	const bool ok = mVAO && mLocPassTex >= 0 && mBlurLocTex >= 0 && mBlurLocDir >= 0
		&& mBlurLocTexel >= 0 && mBlurLocRadius >= 0;
	mReady = ok;
	if (!mReady) {
		std::cerr << "RcRender: missing uniform or VAO\n";
		shutdown();
		return false;
	}
	return true;
}

bool RcRender::blurAndPresentComposite(ff::Renderer::Ptr renderer,
	const Core::RenderTargetInfo::Ptr& srcComposite,
	const Core::RenderTargetInfo::Ptr& scratchRt,
	int compW, int compH, int windowW, int windowH) {
	if (!renderer || !srcComposite || !scratchRt || compW <= 0 || compH <= 0 || windowW <= 0 || windowH <= 0)
		return false;
	if (static_cast<int>(scratchRt->getWidth()) != compW || static_cast<int>(scratchRt->getHeight()) != compH)
		return false;

	ff::RenderTarget::Ptr srcRt = srcComposite->getRenderTarget();
	ff::RenderTarget::Ptr scratch = scratchRt->getRenderTarget();
	if (!srcRt || !scratch || srcRt->getSamples() > 0u || scratch->getSamples() > 0u)
		return false;
	ff::Texture::Ptr srcTex = srcRt->getTexture();
	ff::Texture::Ptr scratchTex = scratch->getTexture();
	if (!srcTex || !scratchTex)
		return false;
	if (!ensureReady())
		return false;

	const unsigned int glSrc = renderer->getTextureGpuHandle(srcTex);
	const unsigned int glScratch = renderer->getTextureGpuHandle(scratchTex);
	if (glSrc == 0u || glScratch == 0u)
		return false;

	const float blurRadius = 0.85f;
	const glm::vec2 texel(1.0f / static_cast<float>(compW), 1.0f / static_cast<float>(compH));

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	// Pass 1: horizontal blur → scratch
	renderer->setRenderTarget(scratch);
	renderer->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	renderer->clear(true, true, false);
	renderer->setViewport(glm::vec4(0.0f, 0.0f, static_cast<float>(compW), static_cast<float>(compH)));
	glUseProgram(mProgramBlur);
	glUniform2f(mBlurLocTexel, texel.x, texel.y);
	glUniform1f(mBlurLocRadius, blurRadius);
	glUniform2f(mBlurLocDir, 1.0f, 0.0f);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, glSrc);
	glUniform1i(mBlurLocTex, 0);
	glBindVertexArray(mVAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);

	// Pass 2: vertical blur → default framebuffer（铺满窗口）
	renderer->setRenderTarget(nullptr);
	renderer->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	renderer->clear(true, true, false);
	renderer->setViewport(glm::vec4(0.0f, 0.0f, static_cast<float>(windowW), static_cast<float>(windowH)));
	glUniform2f(mBlurLocTexel, texel.x, texel.y);
	glUniform1f(mBlurLocRadius, blurRadius);
	glUniform2f(mBlurLocDir, 0.0f, 1.0f);
	glBindTexture(GL_TEXTURE_2D, glScratch);
	glUniform1i(mBlurLocTex, 0);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glUseProgram(0);
	glEnable(GL_DEPTH_TEST);

	return true;
}

bool RcRender::blendTextureOverFramebuffer(ff::Renderer::Ptr renderer, ff::Texture::Ptr srcTex, int vpW, int vpH) {
	if (!renderer || !srcTex || vpW <= 0 || vpH <= 0)
		return false;
	if (!ensureReady())
		return false;
	const unsigned int glTex = renderer->getTextureGpuHandle(srcTex);
	if (glTex == 0u)
		return false;

	GLboolean depthWas = glIsEnabled(GL_DEPTH_TEST);
	GLboolean blendWas = glIsEnabled(GL_BLEND);

	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	// overlay RT 内 RGB 已为预乘、A 为正确覆盖度；须用预乘叠图，避免再乘一次 A 导致全透明/看不见
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	glUseProgram(mProgramPassthrough);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, glTex);
	glUniform1i(mLocPassTex, 0);
	glBindVertexArray(mVAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glUseProgram(0);

	glDisable(GL_BLEND);
	if (blendWas) glEnable(GL_BLEND);
	if (depthWas) glEnable(GL_DEPTH_TEST);
	return true;
}

} // namespace RC<｜tool▁call▁end｜><｜tool▁call▁begin｜>
