#pragma once
#include "gameCore.h"

/*
* 时代的眼泪,已于2026年3月19日删除
*/
namespace RC {

	struct SkyBox {
		bool mNeedUpdate = true;
		std::vector<std::string> path;
		SkyBox(std::vector<std::string> _path, bool _n = true) : path(_path), mNeedUpdate(_n) {}
	};

}
