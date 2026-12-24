#pragma once
#include "../gameBase.h"
#include "entity.h"
#include "entityAdmin.h"
#include "../tools/sparseSet.h"

enum class OptionType {
    With,
    Without, 
    Option 
};

template <typename... Args> struct With {};
template <typename... Args> struct Option {};
template <typename... Args> struct Without {};

template <typename T> struct OptionExtractor;

template <typename... Args>
struct OptionExtractor<With<Args...>> { 
    using args = std::tuple<Args...>;  
    static constexpr OptionType type = OptionType::With;
};

template <typename...Args>
struct OptionExtractor<Without<Args...>> { 
    using args = std::tuple<Args...>; 
    static constexpr OptionType type = OptionType::Without;
};

template <typename... Args>
struct OptionExtractor<Option<Args...>> { 
    using args = std::tuple<Args...>;  
    static constexpr OptionType type = OptionType::Option;
};

template <typename T>
struct IsMutilOption {
    static constexpr bool value = false;
};

template <typename... Args>
struct IsMutilOption<With<Args...>> {
    static constexpr bool value = true;
};

template <typename... Args>
struct IsMutilOption<Option<Args...>> {
    static constexpr bool value = true;
};

template <typename... Args>
struct IsMutilOption<Without<Args...>> {
    static constexpr bool value = true;
};

template <typename T> //
constexpr bool IsMutilOptionV = IsMutilOption<T>::value;

namespace gg {


    class Querier final {
    public:
        using Compare = uint8_t; 
        using CompareAnsMask = std::bitset<64>;

        using QueryEmtitiesSparseSet = sparse_set<QueryEntity>;

        Querier(WorldAdmin& _worldAdmin) : mWorldAdmin(_worldAdmin) {}
        ~Querier(){}

        std::vector<EntityID> Query(std::vector<EntityID>* ent);

        template <typename T>
        std::vector<EntityID> Query() {
            return Query<T>(nullptr);
        }

        template <typename T>
        std::vector<EntityID> Query(std::vector<EntityID> ent) {
            return Query<T>(&ent);
        }

        template <typename T>
        std::vector<EntityID> Query(std::vector<EntityID>* ent)
        { 
            queryEntities.clear();
            std::vector<EntityID> entities; 
            std::vector<ComponentID> withoutEntities; 

            if constexpr (IsMutilOptionV<T>)
            { 
                Compare compare = 0;
                CompareAnsMask compareMask;
                Compare saveCompare = 0;

                doQuety<T>(withoutEntities , compare , saveCompare , compareMask );

                FinalCompareEntities(entities, compareMask, saveCompare,ent);
                withoutNewEntities(entities , withoutEntities); 

                return entities;
            }
            else 
            {
                return {};
            }
            return {};
        }

        template<typename T>
        bool isHasComponent(EntityID entityID) {
            auto index = IDGenerator<T>::Get();
            auto iter = mWorldAdmin.mComponentMap.find(index);
            if (iter != mWorldAdmin.mComponentMap.end()) {
                auto& componentInfo = iter->second;

                if (componentInfo.sparseSet.has(entityID)) {
                    return true; 
                };
            }
            return false;
        }

        template<typename T>
        bool isHasComponent() {
            auto index = IDGenerator<T>::Get();
            if (mWorldAdmin.mComponentMap.find(index) != mWorldAdmin.mComponentMap.end()) {
                return true;
            }
            return false;
        }


        template<typename T>
        T* getComponent(EntityID entityID) {

            auto index = IDGenerator<T>::Get();
            auto iter = mWorldAdmin.mComponentMap.find(index);
            if (iter != mWorldAdmin.mComponentMap.end()) {

                auto& componentInfo = iter->second;

                if (!componentInfo.sparseSet.has(entityID)) {

                    assertm("no have component", false);
                }

                auto comIndex = componentInfo.sparseSet.get(entityID);

                return static_cast<T*>(componentInfo.pool.instances[*comIndex]);
            }

            return nullptr;
        }

        template<typename T>
        std::vector<T*> getComponent() {
            auto index = IDGenerator<T>::Get();
            auto iter = mWorldAdmin.mComponentMap.find(index);

            if (iter == mWorldAdmin.mComponentMap.end()) {
                return {};
            }

            auto& instances = iter->second.pool.instances;

            std::vector<T*> result;
            result.reserve(instances.size());

            for (void* ptr : instances) {
                result.push_back(static_cast<T*>(ptr));
            }

            return result;
        }

    private:

        template <typename T>
        void doQuety(
            std::vector<ComponentID>& withoutEntities ,
            Compare compare , 
            Compare& SaveCompare ,
            CompareAnsMask& compareMask 
        ) {
            if constexpr (IsMutilOptionV<T>) {

                dodoQuety< 0 , typename OptionExtractor<T>::args>(
                    withoutEntities,
                    OptionExtractor<T>::type,
                    compare,
                    SaveCompare,
                    compareMask
                );
            }
        }

        template <size_t index , typename Tuple>
        void dodoQuety(
            std::vector<ComponentID>& withoutEntities,
            OptionType type,
            Compare compare,
            Compare& SaveCompare, 
            CompareAnsMask& compareMask
        ) {

            if constexpr (index < std::tuple_size_v<Tuple>) {
                switch (type) 
                {
                case OptionType::With:
                    doWith<index,Tuple>( withoutEntities , compare , SaveCompare , compareMask);
                    break;
                case OptionType::Option:
                    doOption<index, Tuple>( withoutEntities, compare, SaveCompare, compareMask);
                    break;
                case OptionType::Without:
               
                    doWithout<index, Tuple>(withoutEntities, compare, SaveCompare, compareMask);
                    break;
                }
            }

            

        }

        template <size_t index, typename Tuple>
        void doWith(
            std::vector<ComponentID>& withoutEntities,
            Compare compare,
            Compare& SaveCompare,
            CompareAnsMask& compareMask
        ) {

            using T = std::tuple_element_t<index, Tuple>;
            if constexpr (IsMutilOptionV<T>) { 
                doQuety<T>(withoutEntities, compare, SaveCompare, compareMask);
            }
            else {
               
                compare = SaveCompare++;

                auto componentID = IDGenerator<T>::Get();

                auto& it = mWorldAdmin.mComponentMap.find(componentID);
                if (it != mWorldAdmin.mComponentMap.end()) {

                    auto& componentInfo = it->second;

                   
                    std::vector<EntityID>* entitiesT = componentInfo.sparseSet.getSparse(); //????????????
                

                
                    for (auto entityID : *entitiesT) {
                    
                        if (queryEntities.has(entityID)) {
                            auto Qentity = queryEntities.get(entityID);
                            Qentity->mMask.set(compare);

                            //std::cout << "has" << queryEntities.getDense()->size() << std::endl;
                        }
                        else {
                            auto* Qentity = queryEntities.push(entityID, QueryEntity(entityID));
                            Qentity->mMask.set(compare);
                            //std::cout << "else" << queryEntities.getDense()->size() << std::endl;
                        }
                    }
                }

                dodoQuety < index + 1, Tuple>(withoutEntities,OptionType::With ,compare, SaveCompare, compareMask);
            }
        }
        
        template<size_t index , typename Tuple>
        void doOption(
            std::vector<ComponentID>& withoutEntities,
            Compare compare,
            Compare& SaveCompare,
            CompareAnsMask& compareMask
        ) {
           
            using T = std::tuple_element_t<index, Tuple>;
            if constexpr (IsMutilOptionV<T>) {
               
                doQuety<T>(withoutEntities,compare, SaveCompare,compareMask);
            }
            else {
               

                if (compare >= SaveCompare) {

                    SaveCompare = compare;
                    SaveCompare ++;
                }

                compareMask.set(compare);

                auto componentID = IDGenerator<T>::Get();
                auto& it = mWorldAdmin.mComponentMap.find(componentID);

                if (it != mWorldAdmin.mComponentMap.end()) {
                    auto& componentInfo = it->second;

                    std::vector<EntityID>* entitiesT = componentInfo.sparseSet.getSparse(); 

                    for (auto entityID : *entitiesT) {
                        if (queryEntities.has(entityID)) {
                            auto Qentity = queryEntities.get(entityID);
                            Qentity->mMask.set(compare);
                        }
                        else {
                            auto Qentity = queryEntities.push(entityID, QueryEntity(entityID));
                            Qentity->mMask.set(compare);
                        }
                    }

                }
                dodoQuety<index + 1, Tuple>(withoutEntities,OptionType::Option, compare, SaveCompare, compareMask);
            }
        }

        template<size_t index , typename Tuple>
        void doWithout(
            std::vector<ComponentID>& withoutEntities,
            Compare compare,
            Compare& SaveCompare,
            CompareAnsMask& compareMask
        ) {

            /*std::cout << "doWithout: compare" << compare << "SaveCompare" << SaveCompare << std::endl;
            for (int i = 0; i < compareMask.size(); i++) {
                if (compareMask.test(i)) {
                    std::cout << "1";
                    continue;
                }
                std::cout << "0";
            }
            std::cout << std::endl;*/

            using T = std::tuple_element_t<index, Tuple>;

            if constexpr (IsMutilOptionV<T>) {

                assertm("Without<With<A,B>> or Without<Option<a,b>> is error)", false); 
     
            }
            else {
                auto componentType = IDGenerator<T>::Get();
                withoutEntities.push_back(componentType);
                dodoQuety<index + 1, Tuple>( withoutEntities,OptionType::Without,compare, SaveCompare, compareMask);
            }
        }

        void withoutNewEntities(std::vector<EntityID>& entities,std::vector<ComponentID>& withoutEntities )
        {
            if (withoutEntities.empty() ) {
                return;
            }
            for (auto componentType : withoutEntities) {
                for (int i = entities.size() - 1; i >= 0; --i) {

                    if (mWorldAdmin.mComponentMap[componentType].sparseSet.has(entities[i])) {

                        std::swap(entities[i], entities.back());
                        entities.pop_back(); 
                    }

                }
            }
        }

        void FinalCompareEntities(std::vector<EntityID>& entities, CompareAnsMask& mask, Compare& saveCompare,std::vector<EntityID>* targer = nullptr)
        {
        
            auto* vecQueryEntities = queryEntities.getDense();
            if (vecQueryEntities == nullptr || vecQueryEntities->empty() || saveCompare == 0) return;
            CompareAnsMask text;
            for (int i = 0; i < saveCompare; i++) {
                if (mask.test(i)) {
                    continue;
                }
                text.set(i);
            }
            text.set(saveCompare - 1); 
         
            for (int i = static_cast<int>(vecQueryEntities->size()) - 1; i >= 0; --i) {
                if ((vecQueryEntities->at(i).mMask & text) != text) {
                    std::swap(vecQueryEntities->at(i), vecQueryEntities->back());
                    vecQueryEntities->pop_back();
                }
            }

            /*
            * 注意一下还没支持bool
            */
            sparse_set<int> resultMay;

            for (int i = 0; i < static_cast<int>(vecQueryEntities->size()); i++) {
               // entities.push_back(vecQueryEntities->at(i).entity);
                resultMay.push(vecQueryEntities->at(i).entity,true);
            }

            /*
            *  2026,3,12核心更新在这里筛选外部传入的实体数组符合条件
            */
            if (targer != nullptr ) {
                for (auto tar : *(targer) ) {
                    if (resultMay.has(tar)) {
                        entities.push_back(tar);
                    }
                }
            }
            else {
                entities = *resultMay.getSparse();
            }
        }
    private:
        QueryEmtitiesSparseSet queryEntities;
        WorldAdmin& mWorldAdmin;
    };
}//gg
