#pragma once
#include "../gameBase.h"
#include "entityAdmin.h"

namespace gg {
	/*
	* 负责系统注册
	*/
	class Register{
	public:
		Register(WorldAdmin& _worldAdmin):mWorldAdmin(_worldAdmin) {}
		~Register() {}

		Register* registerSystem(WorldAdmin::UpdateSystem system, u32 compare = 0){
			//mWorldAdmin.mUpdateSystems.push_back(system);// <-这里要考虑一下用不用move呢?

			mCacheUpdateSystem.push_back( CacheUpdateSystem(system, compare = 0) );
			return this;
		}
		Register* registerHierarchySystem(WorldAdmin::HierarchyUpdateSystem system, u32 compare = 0) {
			//mWorldAdmin.mHierarchyUpdateSustems.push_back(system);
			mCacheHierarchyUpdateSystem.push_back( CacheHierarchyUpdateSystem(system, compare) );
			return this;
		}

		Register* registerStartSystem(WorldAdmin::StartUpSystem system , u32 compare = 0) {
			//mWorldAdmin.mStartUpSystems.push_back(system);
			mCacheStarupUpdateSystem.push_back(CacheStarupUpdateSystem(system, compare));
			return this;
		}

		Register* regStart(WorldAdmin::StartUpSystem system) {
			mWorldAdmin.mStartUpSystems.push_back(system);
			return this;
		}

		//构建系统
		Register* build() {
			std::sort(mCacheUpdateSystem.begin(), mCacheUpdateSystem.end());//按照大小排好序哈哈
			std::sort(mCacheStarupUpdateSystem.begin(), mCacheStarupUpdateSystem.end());
			std::sort(mCacheHierarchyUpdateSystem.begin(), mCacheHierarchyUpdateSystem.end());

			mCacheUpdateSystem.reserve(mCacheUpdateSystem.size());
			mCacheStarupUpdateSystem.reserve(mCacheStarupUpdateSystem.size());
			mCacheHierarchyUpdateSystem.reserve(mCacheHierarchyUpdateSystem.size());

			for (auto& cacheSystem : mCacheUpdateSystem) {
				mWorldAdmin.mUpdateSystems.push_back(cacheSystem.system);
			}
			for (auto& cacheSystem : mCacheStarupUpdateSystem) {
				mWorldAdmin.mStartUpSystems.push_back(cacheSystem.system);
			}
			for (auto& cacheSystem : mCacheHierarchyUpdateSystem) {
				mWorldAdmin.mHierarchyUpdateSustems.push_back(cacheSystem.system);
			}
			return this;
		}

	private:
		
		struct CacheUpdateSystem {
			WorldAdmin::UpdateSystem system;
			u32 compare;
			CacheUpdateSystem(WorldAdmin::UpdateSystem _system,u32 _compare):system(_system),compare(_compare){}

			bool operator < (const CacheUpdateSystem& d)const {
				return this->compare < d.compare;
			}
			bool operator > (const CacheUpdateSystem& d)const {
				return this->compare > d.compare;
			}
		};
		struct CacheStarupUpdateSystem {
			WorldAdmin::StartUpSystem system;
			u32 compare;
			CacheStarupUpdateSystem(WorldAdmin::StartUpSystem _system, u32 _compare) :system(_system), compare(_compare) {}

			bool operator < (const CacheStarupUpdateSystem& d)const {
				return this->compare < d.compare;
			}
			bool operator > (const CacheStarupUpdateSystem& d)const {
				return this->compare > d.compare;
			}
		};
		struct CacheHierarchyUpdateSystem {
			WorldAdmin::HierarchyUpdateSystem system;
			u32 compare;
			CacheHierarchyUpdateSystem(WorldAdmin::HierarchyUpdateSystem _system, u32 _compare) :system(_system), compare(_compare) {}

			bool operator < (const CacheHierarchyUpdateSystem& d)const {
				return this->compare < d.compare;
			}
			bool operator > (const CacheHierarchyUpdateSystem& d)const {
				return this->compare > d.compare;
			}
		};

		std::vector<CacheUpdateSystem> mCacheUpdateSystem;
		std::vector<CacheStarupUpdateSystem> mCacheStarupUpdateSystem;
		std::vector<CacheHierarchyUpdateSystem> mCacheHierarchyUpdateSystem;
		WorldAdmin& mWorldAdmin;
	};
}