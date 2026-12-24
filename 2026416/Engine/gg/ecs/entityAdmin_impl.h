//#pragma once
//	template<typename T, typename ...Args>
//	typename T::Ptr gg::EntityAdmin::addComponent(Entity& entity, Args && ...args)
//	{
//		/*static_assert(std::is_base_of_v<IComponent, T>, "位置:entityAdmin中的addComponent");*/
//
//		auto componentType = T::getStaticComponentID();
//		const auto componentID = entity.getId();
//		//现在的目标是将这个值加入到稠密集中
//
//	}
//
//	template<typename T>
//	void gg::EntityAdmin::deleteComponent(Entity& entity)
//	{
//		static_assert(std::is_base_of_v<IComponent, T>, "删除组件类型不对");
//		auto componentType = T::getStaticComponentID();
//
//		if (componentType >= mComponentUnits.size()) return;
//
//		auto& units = mComponentUnits[componentType];
//		for (auto it = units.begin(); it != units.end(); ++it) {
//			if (it->entityID == entity.getId())
//			{
//				//mComponentUnits[componentType].erase(it);
//				std::swap(*it, units.back()); // 交换到最后一位
//				units.pop_back(); // 尾部删除，O(1)
//				break;
//			}
//		}
//	}
//
//	template<typename T>
//	typename T::Ptr gg::EntityAdmin::getComponent(Entity& entity)
//	{
//		auto cid = T::getStaticComponentID();
//		if (cid >= mComponentUnits.size()) return nullptr;
//		auto& compArr = mComponentUnits[cid];
//		for (const auto& unit : compArr)
//		{
//			if (unit.entityID == entity.getId()) return std::static_pointer_cast<T>(unit.mComponent);
//		}
//		return nullptr;
//	}
//
//	template<typename T, typename... Args>
//	typename T::Ptr gg::EntityAdmin::registerSingleComponent(Args && ... args)
//	{
//		static_assert(std::is_base_of_v<IComponent, T>, "position : entityAdmin - registerSingleComponent,typeError");
//		auto componentType = T::getStaticComponentID();
//		for (const auto& iter : mSingleComponentUnits) {
//			if (iter.type == componentType) {
//				return std::static_pointer_cast<T>(iter.mSingleComponent);
//			}
//		}
//
//		T::Ptr temp = T::create(std::forward<Args>(args)...);
//		mSingleComponentUnits.push_back({ componentType,temp });
//		return temp;
//	}
//
//	template<typename T>
//	typename T::Ptr gg::EntityAdmin::getSingleComponent()
//	{
//		static_assert(std::is_base_of_v<IComponent, T>, "position : entityAdmin - getSingleComponent,typeError getSingleComponent");
//
//		auto componentType = T::getStaticComponentID();
//		for (const auto& iter : mSingleComponentUnits) {
//			if (iter.type == componentType) {
//				return std::static_pointer_cast<T>(iter.mSingleComponent);
//			}
//		}
//		return nullptr;
//	}