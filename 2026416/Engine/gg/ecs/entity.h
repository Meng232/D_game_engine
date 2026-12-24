#pragma once
#include "../gameBase.h"


namespace gg {

	using EntityID = uint32_t;
	using ComponentID = uint32_t;
	using SingleComponentID = uint32_t;

	using FindMask = std::bitset<64>; 

	struct EntityGennerator{
		static uint32_t Gen() {
			return mEntityID++;
		}
		inline static uint32_t mEntityID = 0;
	};

	struct Component {}; 
	struct SingleComponent{};

		struct GlobalComponentIndex {
			static uint32_t Next() {
				static uint32_t next_id = 0;
				return next_id++;
			}
		};

		struct GlobalResourceIndex {
			static uint32_t Next() {
				static uint32_t next_id = 0;
				return next_id++;
			}
		};

		template<typename T>
		struct ComponentTypeID {
			static uint32_t Get() {
				static uint32_t id = GlobalComponentIndex::Next();
				return id;
			}
		};

		template<typename T>
		struct ResourceTypeID {
			static uint32_t Get() {
				static uint32_t id = GlobalResourceIndex::Next();
				return id;
			}
		};

		template<typename T> using IDGenerator = ComponentTypeID<T>;
		template<typename T> using SingleIDGenerator = ResourceTypeID<T>;

	

	struct QueryEntity {
		EntityID entity;
		FindMask mMask;
		QueryEntity(EntityID _entity):entity(_entity){}
	};

}
