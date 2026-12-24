#include "../gameBase.h"
namespace gg {

	//这是一个最简单的分配id的方式，并没有考虑id的回收再利用
	using ID = uint32_t;

	class Identity {
	public:
		Identity() = delete;
		~Identity() = delete;
		static ID generateID() { return ++mCurrentID; }

	private:

		static ID mCurrentID;

	};

}