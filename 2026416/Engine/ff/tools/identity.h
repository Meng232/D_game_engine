#pragma once
#include "../global/base.h"

namespace ff {

	//这是一个最简单的分配id的方式，并没有考虑id的回收再利用
	//等全部完事之后再写ID回收吧
	class Identity {
	public:
		static ID generateID() { return ++mCurrentID; }

	private:
		static ID mCurrentID;
	};
	

	class IdColor {
	public:
		static glm::vec3 generateColor(){

			if (!mCache.empty()) {
				auto cache = mCache.back();
				mCache.pop_back();
				return cache;
			}

			++mColor;

			uint8_t r = (mColor >> 16) & 0xFF;
			uint8_t g = (mColor >> 8) & 0xFF;  
			uint8_t b = mColor & 0xFF;         
			//这里最大id已经超过千万,所以没用a通道,如果未来有这个需求就加个a,id最大就上不知道多少亿了

			return glm::vec3( r / 255.0f , g / 255.0f , b / 255.0f);
		}

		static void destroyColor(glm::vec3 color) {
			if (color.r == 0 && color.g == 0 && color.b == 0) return;
			mCache.push_back(color);
		}

	private:
		inline static uint32_t mColor = 1;
		inline static std::vector<glm::vec3> mCache = {};
	};
}