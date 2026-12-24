#pragma once
#include "../gameBase.h"
#include "entityAdmin.h"

// EVENT_WRITE: use GetWriter to avoid Windows macro conflict
#define EVENT_WRITE(T,data) \
do{\
   gg::Events::getInstance()->GetWriter<T>().write(std::forward<T>(data));\
} while (0)

// EVENT_READ: use GetReader to avoid Windows macro conflict
#define EVENT_READ(T, data) \
([&]() -> bool { \
auto* pData = gg::Events::getInstance()->GetReader<T>().getData(); \
if (pData != nullptr) { \
	data = *pData; \
		return true; \
} \
return false; \
})()

namespace gg {

	/*
	*  现在写入事件有一个bug,就是在worldadmin中更新内部的event的excute,导致除了内部的ecent只有调用immed才有用
	* 2026年2月6日更新,解决以上问题
	* 改成单例
	* 
	* the class has a bug,it is uninclude worldAdmin' event must using Immed
	* update on 2026.2.6 , process the bug , 
	* instense
	*/
	template<typename T>
	struct EventData {
		static bool has() {
			return !mDatas.empty();
		}
		static void push(T&& a) {
			mDatas.push_back(std::forward<T>(a));
		}

		static std::vector<T>* getDatas() {
			return &mDatas;
		}
		static T* getData() {
			if (!mDatas.empty()) {
				return &mDatas[0];
			}
			return nullptr;
		}
		static void clear() {
			mDatas.clear();
		}
		inline static std::vector<T> mDatas;
	};

	template <typename T>
	class EventWriter;

	template <typename T>
	class EventReader;

	class Events {
	public:
		Events() {

		}
		~Events() {
		}

	    static Events* getInstance() 
		{
			if (mEvent == nullptr) {
				mEvent = new Events();
			}
			return mEvent;
		}

		template <typename T>
		auto GetWriter();

		template <typename T>
		auto GetReader();

		template <typename T>
		void clear() {
			EventData<T> e;
			e.clear();
		}

		void Execute() {
			for (size_t i = 0; i < cacheRemoveFunc.size(); ++i) {
				cacheRemoveFunc[i]();
			}
			cacheRemoveFunc.clear();
			for (size_t i = 0; i < cacheWriteFunc.size(); ++i) {
				cacheWriteFunc[i]();
			}
			cacheWriteFunc.clear();
		}

		void pushCacheRemove(std::function<void()> f) { cacheRemoveFunc.push_back(std::move(f)); }
		void pushCacheWrite(std::function<void()> f) { cacheWriteFunc.push_back(std::move(f)); }

	private:
		using EventCacheRemoveFunc = std::function<void(void)>;
		using EventCacheWriteFunc = std::function<void(void)>;

		std::vector<EventCacheRemoveFunc> cacheRemoveFunc;
		std::vector<EventCacheWriteFunc> cacheWriteFunc;

	private:
	    inline static Events* mEvent = nullptr;

	};

	template <typename T>
	class EventWriter final {
	public:
		EventWriter(Events& _event) :mEvent(_event){}

		void write(T&& wit) {
			mEvent.pushCacheWrite([wit = std::move(wit)]() mutable {
				EventData<T>::push(std::move(wit));
			});
		}

		void writeImmed(T&& wit) {
			EventData<T>::push(std::forward<T>(wit)); //立即插入
		}

	private:
		Events& mEvent;
	};

	template <typename T>
	class EventReader final {
	public:
		EventReader(Events& _event):mEvent(_event){}
		bool has() const { return EventData<T>::has(); }

	    std::vector<T>* getDatas() {
			mEvent.pushCacheRemove([]() { EventData<T>::clear(); });
			return EventData<T>::getDatas();
		}
		T* getData() {
			mEvent.pushCacheRemove([]() { EventData<T>::clear(); });
			return EventData<T>::getData();
		}

		void clear() { EventData<T>::clear(); }
		operator bool() const { return has(); }

	private:
		Events& mEvent;
	};

	template <typename T>
	auto Events::GetWriter() {
		return EventWriter<T>(*this);
	}

	template <typename T>
	auto Events::GetReader() {
		return EventReader<T>(*this);
	}

}