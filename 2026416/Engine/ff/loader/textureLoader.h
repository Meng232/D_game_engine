#pragma once
#include "loader.h"
#include "../textures/texture.h"

namespace ff {

	class TextureLoader:public Loader {
	public:
		TextureLoader() noexcept;

		~TextureLoader() noexcept;

		// 硬盘路径或内存图像流；stb 解码时统一做垂直翻转，与 OpenGL 纹理原点及常见 mesh UV 约定一致。
		static Texture::Ptr load(const std::string& path, unsigned char* dataIn = nullptr, uint32_t widthIn = 0, uint32_t heightIn = 0);
	};
}
