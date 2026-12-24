#pragma once
#include "../gameBase.h"
#include "entityAdmin.h"
#include "querier.hpp"
#include "entity.h"
#include "hierarchy.hpp"
#include <type_traits>

namespace gg {

	// ReadMemorySize_TOOLS: component custom memory size (TComp avoids Windows T macro)
	template <typename TComp, typename = void>
	struct ReadMemorySize_TOOLS
	{
		static size_t Get() {
			
			return static_cast<size_t>(1024 * 1024); // 默认 1MiB，未定义 MemorySize 的组件共用此预分配
		}
	};
	template<typename TComp>
	struct ReadMemorySize_TOOLS<TComp, std::void_t<decltype(TComp::MemorySize)>>
	{
		static size_t Get() {
			return TComp::MemorySize; // custom size
		}
	};

	// BindEntity_Tools: component cache entity helper

	template <typename TComp, typename = void>
	struct BindEntity_Tools : std::false_type{};

	template <typename TComp>
	struct BindEntity_Tools<TComp, std::void_t<decltype(std::declval<TComp>().BindEntity(std::declval<EntityID>(), std::declval<WorldAdmin&>()))>> : std::true_type{};

	template <typename TComp>
	inline void BindComToEnt(TComp* com, EntityID ent, WorldAdmin& adm)
	{
		if constexpr (BindEntity_Tools<TComp>::value) {
			com->BindEntity(ent, adm);
		}
	}


	class Commands final {
	public:
		friend class WorldAdmin;

		Commands(WorldAdmin& _worldAdmin) : mWorldAdmin(_worldAdmin){}
		~Commands(){}

		Commands(const Commands&) = delete;
		Commands& operator=(const Commands&) = delete;

		// 保留移动构造（可选，验证用）
		Commands(Commands&&) = default;
		Commands& operator=(Commands&&) = default;

		using SparseNodeVec = sparse_set<char>;

		struct ActionInfo 
		{
			using EntitiesSet = sparse_set<std::vector<ComponentID>>;
			EntitiesSet changeEnt; //变更实体
			EntitiesSet removeEntities;
		};

		struct CacheComponents {
			ComponentID componentType;
			void* value; 
			using Deleter = void(*)(void*);
			using Func = std::function<std::pair<void*, uint32_t>(WorldAdmin&,void*)>;
			Func ComponentCreate;
			Deleter deleter;//析构
		};

		struct CacheCreateEntities {
			EntityID entity; //这个实体本身
			std::vector<CacheComponents> components;//所有组件们
		};

		struct CacheDestroyComponent {
			//用于指定实体来删除这个组件
			EntityID entity;
			std::vector<ComponentID> componentType;
			CacheDestroyComponent(EntityID id):entity(id){}
		};

		struct CacheDestroySingleComponent {
			CacheDestroySingleComponent() {}
			SingleComponentID singleComponentID{}; //只存id
		};
	public:
		/*
		* 延迟创键以及删除
		*/
		template <typename ... Args>
		EntityID spawnEntity(Args&& ... args) {
			EntityID entity;
			entity = EntityGennerator::Gen();//分配唯一实体id

            CacheCreateEntities cacheEntity;
			cacheEntity.entity = entity;

			if constexpr (sizeof ... (Args) != 0) {
				doSpawn<Args...>(cacheEntity,std::forward<Args>(args) ... );
			}
			mCreateCacheEntities.push_back(cacheEntity);
			return entity;
		}

		template<typename T>
		T* getComponent(EntityID entity) {
			auto index = IDGenerator<T>::Get();

			auto com = mWorldAdmin.mComponentMap.find(index);

			if (com == mWorldAdmin.mComponentMap.end()) {
				return nullptr;
			}

			auto& comInfo = com->second;
			auto entIndex = comInfo.sparseSet.get(entity);
			if (entIndex == nullptr) {
				assertm("getComponent is nullptr", false);
				return nullptr;
			}
			return static_cast<T*>(comInfo.pool.instances[*entIndex]);
		}

		template<typename T>
		Commands& addComponent(EntityID entity,T&& com) {
			ComponentID index = IDGenerator<T>::Get();
			addChangeEntity(entity, index);
			BindComToEnt(std::addressof(com), entity, mWorldAdmin);

			auto comPoolIter = mWorldAdmin.mComponentMap.find(index);
			if (comPoolIter == mWorldAdmin.mComponentMap.end()) {
				size_t _momerySize = ReadMemorySize_TOOLS<T>::Get();
				size_t _comTypeSize = sizeof(T);
				size_t _comAlignSize = alignof(T);

				mWorldAdmin.mComponentMap.emplace(
					index,
					WorldAdmin::ComponentInfo(
						[](void* a)->void {
							if (a != nullptr) {
								static_cast<T*>(a) -> ~T();
								a = nullptr;
							}
						},
						_momerySize,
						_comTypeSize,
						_comAlignSize
					)
				);
			}

			auto& iter = mWorldAdmin.mComponentMap[index];

			auto [no,id] = iter.pool.Create<T>(com);
			if (iter.sparseSet.has(entity)) {
				assert(((void)"error has entity in addComponent", false));
			}
			else {
				iter.sparseSet.push(entity, id);
			}


			/*CacheCreateEntities cacheEntitySet;
			cacheEntitySet.entity = entity;

			CacheComponents cacheComponet;
			cacheComponet.componentType = index;
			cacheComponet.value = new T(std::forward<T>(com));
			cacheComponet.ComponentCreate = [index](WorldAdmin& adm, void* componentValue)->std::pair<void*, uint32_t>
				{
					T* valPtr = static_cast<T*>(componentValue);
					return adm.mComponentMap[index].pool.Create<T>(*valPtr);
				};
			cacheComponet.deleter = [](void* value)->void {
				if (value != nullptr) {
					delete static_cast<T*>(value);
				}
				};

			cacheEntitySet.components.emplace_back(std::move(cacheComponet)); 

			mCreateCacheEntities.emplace_back(cacheEntitySet);*/
			return *this;
		}

		template<typename T>
		Commands& addComponent(EntityID entity) {
			return addComponent<T>(entity, T{});
		}

		template <typename ... Args>
		Commands& removeEntities(Args&& ... args) { //这里万能引用有点多余了,好像没办法传入右值

			if constexpr (sizeof ... (args) != 0) {
				doRemoveEntities(std::forward<Args>(args) ...);
			}

			return *this;
		}
		//延迟删除组件
		template<typename ...Args>
		Commands& removeComponent(EntityID entity) {
			
			CacheDestroyComponent cacheDestroyComponent(entity);

			if constexpr (sizeof ... (Args) != 0) {
				doRemoveComponent<Args...>(cacheDestroyComponent); 
				mCacheDestroyComponent.push_back(cacheDestroyComponent);
			}

			return *this; //完美
		}

		template <typename ...Args>
		Commands& setResources() {

			if constexpr (sizeof ... (Args) != 0) {
				doResources<Args...>();
			}
			else {
				assertm("resource no have", false);
			}
			return *this;
		}

		template <typename ...Args>
		Commands& setResources(Args&& ... args) {
			if constexpr (sizeof ... (Args) != 0 && sizeof ... (args) != 0) {
				dodoResources<Args...>(std::forward<Args>(args) ... );
			}
			else {
				assertm("resource no have", false);
			}

			return *this;
		}

		template<typename T, typename ...Args>
		Commands& removeResources() {
			//注销单例组件
			auto index = SingleIDGenerator<T>::Get();
			if (!mWorldAdmin.mSingleComponents.has(index)) {
				assertm("remove Resource on have", false);
			}
			else {
				CacheDestroySingleComponent single;
				single.singleComponentID = index;

				mRemoveCacheSingleComponent.push_back(single);
			}

			if constexpr (sizeof...(Args) != 0) {
				removeResources<Args...>();
			}

			return *this;
		}
		//真实创键
		Commands& Execute() {
			//首先
			//有可能我删除了某个实体,然后又去删它的组件
			//现在需要加内容,把层级数给加在删除数组里面哈哈

			Querier querier(mWorldAdmin);

			for (auto entityID : mRemoveCacheEntities) {
				if (querier.isHasComponent<Node>(entityID)) {
					doNodeEntity(entityID,querier,mNodeVisited);
				}
			}
			if (!mNodeVisited.empty()) {
				mRemoveCacheEntities.insert(mRemoveCacheEntities.end(), mNodeVisited.getSparse()->begin(), mNodeVisited.getSparse()->end());
			}

			for (auto entityID : mRemoveCacheEntities) {

				auto vecComponent = mWorldAdmin.entIsHaveComTs.get(entityID); //拿到这个实体的全部组件类型
				if (vecComponent == nullptr)continue;

				for (auto& componentType : *vecComponent) {

					//addRemoveChangeEntity(entityID, componentType);

					auto iter = mWorldAdmin.mComponentMap.find(componentType);
					if (iter != mWorldAdmin.mComponentMap.end()) {

						//注意这里是引用
						auto& componentInfo = iter->second;
						auto* comIndex = componentInfo.sparseSet.get(entityID);
						if (comIndex == nullptr) {continue;}

						componentInfo.pool.Destroy( *comIndex ); //删除组件
						componentInfo.sparseSet.remove(entityID); //删除实体
					}


				}

				mWorldAdmin.entIsHaveComTs.remove(entityID);
			}
			//延迟删除组件

			for (auto& cacDesCom : mCacheDestroyComponent) {
				auto& entityID = cacDesCom.entity;

				for (auto comT : cacDesCom.componentType) {

					//addRemoveChangeEntity(entityID, comT);

					auto iter = mWorldAdmin.mComponentMap.find(comT);
					if (iter != mWorldAdmin.mComponentMap.end()) {
						auto& componentInfo = iter->second;

						if (componentInfo.sparseSet.has(entityID))
						{
							auto comIndex = componentInfo.sparseSet.get(entityID);
							if (comIndex == nullptr) {
								continue;
							}

							componentInfo.pool.Destroy(*comIndex);
							componentInfo.sparseSet.remove(entityID);
						}
					}
				}
			}

			for (auto& single : mRemoveCacheSingleComponent) {

				auto singleID = single.singleComponentID;
				auto* singleInfo = mWorldAdmin.mSingleComponents.get(singleID);

				if (singleInfo == nullptr) { 
					assertm("Single component not found", false);
					continue;
				}

				if (singleInfo->mSingleComponent != nullptr) {
					singleInfo->deleteFunc(singleInfo->mSingleComponent); //删除单例组件内存
				}
				mWorldAdmin.mSingleComponents.remove(singleID); //删除稀疏集对应位置
			}

			for (auto& entity : mCreateCacheEntities) {
				auto entityID = entity.entity;

				for (auto component : entity.components) {

					//addChangeEntity(entityID, component.componentType);

					//有了所有组件的类型
					auto componentType = component.componentType;
					void* componentValue = component.value;

					auto [_No,poolIndex] = component.ComponentCreate(mWorldAdmin, componentValue);

					auto& componentInfo = mWorldAdmin.mComponentMap[componentType];
					componentInfo.sparseSet.push(entityID, poolIndex);

					if (!mWorldAdmin.entIsHaveComTs.has(entityID)) {
						//之前没存在过,先创键一个
						mWorldAdmin.entIsHaveComTs.push(entityID, std::vector<ComponentID> {});
					}
					auto vecComponentType = mWorldAdmin.entIsHaveComTs.get(entityID);
					vecComponentType->push_back(componentType);

					component.deleter(component.value);
				};
			}

			for (auto& hierarchy : mHierarchyChangers) {
				hierarchy.Execute();
			}

			mRemoveCacheEntities.clear();
			mCreateCacheEntities.clear();
			mCacheDestroyComponent.clear();
			mRemoveCacheSingleComponent.clear();
			mHierarchyChangers.clear();
			mNodeVisited.clear();

			return *this;
		}
		
		void clearChangeEntData() {
			mActionInfo.changeEnt.clear();
			mActionInfo.removeEntities.clear();
		}


		// 创键层级关系
		HierarchyChanger* hierarchy(EntityID entity){
            mHierarchyChangers.emplace_back(HierarchyChanger(entity,mWorldAdmin));
			return &mHierarchyChangers.back();
		}


		//用户不要调用
		std::vector<EntityID> getCmdEntities(){
			return *mActionInfo.changeEnt.getSparse();
		}

		std::vector<ComponentID> getCmdComponent(EntityID ent) {
			return *mActionInfo.changeEnt.get(ent);
		}

		//用户不要调用
		std::vector<EntityID> getCmdRemoveEntities() {
			return *mActionInfo.removeEntities.getSparse();
		}

		std::vector<EntityID> getChangeEntites() {
			return mWorldAdmin.mCacheEntities;
		}
		std::vector<EntityID> getRemoveEntites() {
			return mWorldAdmin.mCacheRemoveEntities;
		}

		template<typename T>
		std::vector<EntityID> getChangeEntites() {
			auto index = IDGenerator<T>::Get();
			if (auto iter = mWorldAdmin.mFrameCacheComMap.find(index);
				iter != mWorldAdmin.mFrameCacheComMap.end()) {
				return std::vector<EntityID>(iter->second.begin(), iter->second.end());
			}

			return std::vector<EntityID>{};
		}

		template<typename T>
		void addChangeComponent(EntityID ent) {
			auto index = IDGenerator<T>::Get();

			// 过滤无效组件ID
			if (index == UINT_MAX) return;

			if (!mActionInfo.changeEnt.has(ent)) {
				mActionInfo.changeEnt.push(ent, std::vector<ComponentID>{index}); // 初始化时直接加有效ID
			}
			else {
				auto vec = mActionInfo.changeEnt.get(ent);
				// 避免重复添加同一组件ID
				if (std::find(vec->begin(), vec->end(), index) == vec->end()) {
					vec->push_back(index);
				}
			}
		}
	private:
		template <typename T ,typename ... Args>
		void doSpawn(CacheCreateEntities& cacheEntity,T&& val , Args&& ... args) {

			auto index = IDGenerator<T>::Get();
            addChangeEntity(cacheEntity.entity, index);
			

			auto ComPool = mWorldAdmin.mComponentMap.find(index);
			if (ComPool == mWorldAdmin.mComponentMap.end()) {

				size_t _momerySize = ReadMemorySize_TOOLS<T>::Get();
				size_t _comTypeSize = sizeof(T);
				size_t _comAlignSize = alignof(T);

				mWorldAdmin.mComponentMap.emplace(
					index,
					WorldAdmin::ComponentInfo(
						[&](void* a)->void { 
							if(a != nullptr){
							    static_cast<T*>(a) -> ~T();
							    a = nullptr; 
							}
						},
						_momerySize,
						_comTypeSize,
						_comAlignSize
					)
				);

			}

			CacheComponents cacheComponet;
			cacheComponet.componentType = index;
			cacheComponet.value = new T(std::forward<T>(val));

			BindComToEnt(static_cast<T*>(cacheComponet.value), cacheEntity.entity,mWorldAdmin);


			cacheComponet.ComponentCreate = [index](WorldAdmin& adm, void* componentValue)->std::pair<void*, uint32_t>
			    {
					T* valPtr = static_cast<T*>(componentValue);
					return adm.mComponentMap[index].pool.Create<T>(*valPtr);
			    };
			cacheComponet.deleter = [](void* value)->void {
				if (value != nullptr) {
					delete static_cast<T*>(value);
				}
			};

			cacheEntity.components.emplace_back(std::move(cacheComponet)); // <---这里会调用push_back 会导致拷贝调用析构,现在我把析构改掉了

			if constexpr (sizeof ... (Args) != 0 && sizeof ... (args) != 0 ) 
			{
				doSpawn<Args...>(cacheEntity,std::forward<Args>(args) ... );
			}

		}

		template <typename T ,typename ... Args>
		void doResources() {
			//只用默认构造
			using DecayT = std::decay_t<T>;
			auto singleComType = SingleIDGenerator<DecayT>::Get();
			if (mWorldAdmin.mSingleComponents.has(singleComType)) {
				assertm("resource(singleComponent) is have", false);
				return;
			}
			else {
				WorldAdmin::SingleComponentInfo singleComponent(
					new T(),
					[](void* elem) {
						delete static_cast<T*>(elem);
					}
				);
				mWorldAdmin.mSingleComponents.push(singleComType, singleComponent);
			}

			if constexpr (sizeof ... (Args) != 0) {
				doResources<Args...>();
			}
		}

		template <typename T , typename ...Args>
		void dodoResources(T&& value , Args&& ... args) {
			//带参单例构造
			using DecayT = std::decay_t<T>;
			auto singleComType = SingleIDGenerator<DecayT>::Get();
			if (mWorldAdmin.mSingleComponents.has(singleComType)) {
				assertm("resource(singleComponent) is have", false);
				return;
			}
			else {
				WorldAdmin::SingleComponentInfo singleComponent(
					new T(std::forward<T>(value)),
					[](void* elem) {
						delete static_cast<T*>(elem);
					}
				);
				mWorldAdmin.mSingleComponents.push(singleComType, singleComponent);
			}

			if constexpr (sizeof ... (Args) != 0 && sizeof ... (args) != 0 ) {
				dodoResources<Args...>(std::forward<Args>(args) ... );
			}
			/*else if (sizeof ... (Args) != 0){
				doResources<Args ... >();
			}*/
		}

		template <typename T ,typename ... Args>
		void doRemoveComponent(CacheDestroyComponent& cacheDestroyComponent) {
			auto componentType = IDGenerator<T>::Get();
			addRemoveChangeEntity(cacheDestroyComponent.entity, componentType);
			cacheDestroyComponent.componentType.push_back(componentType);

			if constexpr (sizeof ... (Args) != 0) {
				doRemoveComponent<Args...>(cacheDestroyComponent);
			}
		}

		template <typename ... Args>
		void doRemoveEntities(EntityID entity,Args&& ... args) {
			mRemoveCacheEntities.push_back(entity);
			addRemoveChangeEntity(entity);
			if constexpr (sizeof ... (args) != 0) {
				doRemoveEntities(args...);
			}
		}

		void doNodeEntity(EntityID& entity,Querier& querier, SparseNodeVec& entities) {
			if (entities.has(entity))return;
			entities.push(entity, 1);

			if (querier.isHasComponent<Node>(entity)) {
				auto node = querier.getComponent<Node>(entity);
				auto& chi = node->children;
				if (!chi.empty()) {
					for (auto ch : chi) {
						doNodeEntity(ch, querier, entities);
					}
				}
			}
		}


		void addChangeEntity(EntityID ent, ComponentID index = UINT_MAX) {

			// 过滤无效组件ID
			if (index == UINT_MAX) return;

			if (!mActionInfo.changeEnt.has(ent)) {
				mActionInfo.changeEnt.push(ent, std::vector<ComponentID>{index}); // 初始化时直接加有效ID
			}
			else {
				auto vec = mActionInfo.changeEnt.get(ent);
				if (std::find(vec->begin(), vec->end(), index) == vec->end()) {
					vec->push_back(index);
				}
			}
		}

		void addRemoveChangeEntity(EntityID ent, ComponentID index = UINT_MAX) {
			if (!mActionInfo.removeEntities.has(ent)) {
				mActionInfo.removeEntities.push(ent, std::vector<ComponentID>{});
			}
			if (index != UINT_MAX) {
				auto vec = mActionInfo.removeEntities.get(ent);
				if (std::find(vec->begin(), vec->end(), index) == vec->end()) {
					vec->push_back(index);
				}
			}
		}

	private:

		std::vector<EntityID> mRemoveCacheEntities; 
		std::vector<CacheCreateEntities> mCreateCacheEntities; 
		std::vector<CacheDestroyComponent> mCacheDestroyComponent; 
		std::vector<CacheDestroySingleComponent> mRemoveCacheSingleComponent; 
        std::vector<HierarchyChanger> mHierarchyChangers;

		ActionInfo mActionInfo;
		SparseNodeVec mNodeVisited; 

		WorldAdmin& mWorldAdmin;
	};
}