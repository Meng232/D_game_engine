#include "textureLoader.h"
#include <stb_image.h>
#include "../global/config.h"
#include "cache.h"

namespace ff {

	TextureLoader::TextureLoader() noexcept {}

	TextureLoader::~TextureLoader() noexcept {}

	Texture::Ptr TextureLoader::load(const std::string& path, unsigned char* dataIn, uint32_t widthIn, uint32_t heightIn) {
		Texture::Ptr texture = nullptr;
		std::string filePath = path;

		if (filePath.empty()) {
			assert(((void)"error in load ff::TextureLoader", false));
			filePath = DefaultTexturePath;
		}

		Source::Ptr source = Cache::getInstance()->getSource(path);

		if (source) {
			texture = Texture::create(source->mWidth, source->mHeight);
			texture->mSource = source;
		}
		else {
			source = Source::create();
			source->mNeedsUpdate = false;

			auto& data = source->mData;

			int picType = 0;
			int width = 0, height = 0;
			uint32_t dataSize{ 0 };
			unsigned char* bits{ nullptr };

			stbi_set_flip_vertically_on_load(true);

			if (dataIn == nullptr) {
				std::fstream file(filePath);
				if (!file.is_open()) {
					assert(((void)"path error in ff::TextureLoader", false));
					filePath = DefaultTexturePath;
				}
				else {
					file.close();
				}

				bits = stbi_load(filePath.c_str(), &width, &height, &picType, toStbImageFormat(TextureFormat::RGBA));
			}
			else {
				uint32_t dataInSize = 0;
				if (!heightIn) {
					dataInSize = widthIn;
				}
				else {
					dataInSize = widthIn * heightIn;
				}

				bits = stbi_load_from_memory(dataIn, static_cast<int>(dataInSize), &width, &height, &picType, toStbImageFormat(TextureFormat::RGBA));
			}

			stbi_set_flip_vertically_on_load(false);

			dataSize = static_cast<uint32_t>(width) * static_cast<uint32_t>(height) * toByteSize(TextureFormat::RGBA);

			if (dataSize && bits) {
				data.resize(dataSize);
				memcpy(data.data(), bits, dataSize);
			}

			stbi_image_free(bits);

			source->mWidth = static_cast<uint32_t>(width);
			source->mHeight = static_cast<uint32_t>(height);
			texture = Texture::create(source->mWidth, source->mHeight);
		}

		texture->mSource = source;
		Cache::getInstance()->cacheSource(filePath, source);

		return texture;
	}
}
