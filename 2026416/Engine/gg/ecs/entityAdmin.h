#pragma once
#include "../gameBase.h"
#include "entity.h"
#include "../tools/sparseSet.h" //稀疏集

#define assertm(a,b) assert(((void)a,b));

namespace gg {





    class Resources;
    class Commands;
    class Querier;
    class Events;

	class WorldAdmin final{ 
	public:

        friend class Resources;
        friend class Commands;
        friend class Register;
        friend class Querier;

       // WorldAdmin():querier(*this),command(*this){}
        WorldAdmin();
        ~WorldAdmin();


        using ComSize = uint32_t;

        /*
        * 这里可以用variant,但是使用逻辑太乱了,不如vector来的直接
        */
        using UpdateSystem = void(*)(Commands&, WorldAdmin&);
        using HierarchyUpdateSystem = void(*)(Commands&, WorldAdmin&, std::optional<EntityID>, EntityID);
        using StartUpSystem = void(*)(Commands&,WorldAdmin&);



        struct SingleComponentInfo;
        using EntitySparseSets = sparse_set<ComSize>;
        using SingleComponentSparseSets = sparse_set<SingleComponentInfo>;
        using EntityFindComponent = sparse_set<std::vector<ComponentID>>;
		
        void startUpdata();
        void update();

    private:
        std::vector<EntityID> getHasNodeEntities();

        void doHierarchySystem(
            std::vector<Commands>& cmdList,
            std::optional<EntityID> parent,
            EntityID entity,
            HierarchyUpdateSystem system
        );

        // calculate alignSize tool
        // 计算内存偏移量工具函数,
        inline static char* alignPtr(char* ptr, size_t align) {
            // 把指针转成整数，计算需要补齐的字节数
            uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
            size_t padding = (align - (addr % align)) % align;
            return ptr + padding;
        }

	public: 
        struct ComponentPool final {
            /*
            * 2026,2月8日重构,自定义内存分配,预内存分配,内存完全连续
            */
            std::vector<void*> instances;   // 组件指针，位置固定
            std::vector<ComSize> freeList;   // 空闲索引栈（代替 cache）

            std::vector<char> buffer; // 预分配内存
            size_t comTypeSize; //当前组件占用内存大小
            size_t comTypeAlign; //内存对齐

            using DestroyFunc = std::function<void(void*)>; 

            DestroyFunc destroy;


            ComponentPool(
                DestroyFunc d,
                size_t _resizeSize,
                size_t _comTypeSize,
                size_t _comTypeAlign
            ) : 
                destroy(std::move(d)),
                comTypeSize(_comTypeSize),
                comTypeAlign(_comTypeAlign)
            {
                buffer.resize(_resizeSize); //预分配内存
            }

            ~ComponentPool() {
                for (int i = 0; i < instances.size(); i++) {
                    if (instances[i] != nullptr) {
                        destroy(instances[i]); //自动删除所有内存
                    }
                    
                }
            }

            template<typename T>
            std::pair<void*, ComSize> Create(T value) { 

                if (comTypeSize == 0) {
                    // 空结构体特殊处理，所有空结构体共享同一个地址
                    static char emptyBuffer[1]; // 1字节占位符
                    if (!freeList.empty()) 
                    {
                        size_t idx = freeList.back();
                        freeList.pop_back();
                        instances[idx] = static_cast<void*>(emptyBuffer);
                        return { instances[idx], idx };
                    }
                    else 
                    {
                        size_t idx = instances.size();
                        instances.push_back(static_cast<void*>(emptyBuffer));
                        return { instances[idx], idx };
                    }
                }




                if (!freeList.empty()) {
                    size_t idx = freeList.back();
                    freeList.pop_back();

                    /*if (instances[idx] != nullptr) {
                        static_cast<T*>(instances[idx])->~T();
                        instances[idx] = nullptr;
                    }*/

                    if (instances[idx] != nullptr) {
                        destroy(instances[idx]); 
                    }
                    

                    size_t elementSize = std::max(comTypeSize, static_cast<size_t>(1));
                    size_t elementAlign = std::max(comTypeAlign, static_cast<size_t>(1));
                    auto comBufferIdx = idx * (elementSize + elementAlign);

                    //auto comBufferIdx = idx * (comTypeSize + comTypeAlign); //comTypeAlign防止重叠

                    if (comBufferIdx + elementSize + elementAlign > buffer.size()) {
                        assert(((void*)"components are mach too big , will be enlarge ,组件爆内存了", false));
                        buffer.resize(comBufferIdx + comTypeSize + comTypeAlign);
                    }

                    char* BufferPtr = &buffer[comBufferIdx]; //拿到缓存buffer位置的地址
                    char* lastAlignPtr = WorldAdmin::alignPtr(BufferPtr,comTypeAlign); //拿到对齐后的地址
                    instances[idx] = new (lastAlignPtr) T(value); //创键内存
                    return { instances[idx], idx };
                }
                else {
                    size_t idx = instances.size();


                    size_t elementSize = std::max(comTypeSize, static_cast<size_t>(1));
                    size_t elementAlign = std::max(comTypeAlign, static_cast<size_t>(1));

                   // auto comBufferIdx = idx * comTypeSize;
                    auto comBufferIdx = idx * (elementSize + elementAlign);

                    //auto comBufferIdx = idx * (comTypeSize + comTypeAlign); //comTypeAlign防止重叠

                    if (comBufferIdx + elementSize + elementAlign > buffer.size()) {
                        assert(((void*)"components are mach too big , will be enlarge ,组件爆内存了", false));
                        buffer.resize(comBufferIdx + comTypeSize + comTypeAlign);
                    }

                    char* BufferPtr = &buffer[comBufferIdx]; //拿到缓存buffer位置的地址
                    char* lastAlignPtr = WorldAdmin::alignPtr(BufferPtr, comTypeAlign); //拿到对齐后的地址
                    instances.push_back((new (lastAlignPtr) T(value))); //创键内存


                    return { instances[idx], idx };
                }
            }

            void Destroy(ComSize idx) {
                assert(idx < instances.size());
                destroy(instances[idx]);
                freeList.push_back(idx); // 标记该索引为空闲
            }

        };
        struct ComponentInfo final {
            ComponentPool pool;
            //这里来存储用有这个组件的实体,组件对应pool里面位置的索引
            EntitySparseSets sparseSet;

            ComponentInfo(
                ComponentPool::DestroyFunc destroy,
                size_t _resizeSize,
                size_t _comTypeSize,
                size_t _comTypeAlign
            )
                : pool(destroy,_resizeSize,_comTypeSize,_comTypeAlign) {
            }
            ComponentInfo() : pool(nullptr,0,0,0) {} //防止lambda报错
        };
        using ComponentMap = std::unordered_map<ComponentID, ComponentInfo>;
        ComponentMap mComponentMap; //稀疏集存储组件,键值对应实体id

        EntityFindComponent entIsHaveComTs;

        struct SingleComponentInfo {
            void* mSingleComponent{ nullptr };
            using Delete = std::function<void(void*)>;

            Delete deleteFunc;
            SingleComponentInfo(void* _sing,Delete _delete):mSingleComponent(_sing),deleteFunc(_delete){}
            SingleComponentInfo(){}

            ~SingleComponentInfo() {
                //deleteFunc(mSingleComponent);
            }
        };
        SingleComponentSparseSets mSingleComponents; //单例组件数组s

        std::vector<UpdateSystem> mUpdateSystems;
        std::vector<StartUpSystem> mStartUpSystems;
        std::vector<HierarchyUpdateSystem> mHierarchyUpdateSustems;

        std::vector<EntityID> mCacheEntities; //当前帧变动过的实体
        std::vector<EntityID> mCacheRemoveEntities; //当前帧删除的实体
        //这里用unorderedmap也不会重复,用set保险一点

        std::unordered_map<ComponentID, std::unordered_set<EntityID>> mFrameCacheComMap; //当前帧变动过的组件,以及对应的实体们
        
        bool isUpdateNodeEntityCache = true; //属于懒标记
        std::vector<EntityID> mHasNodeEntityCacheVec; //缓存拥有Node节点的实体

        std::vector<Commands> mCmdList;
      
    public:
        Querier* querier;
        Commands* command;
        Events* events;
        Resources* recource;
	};

}//namespace gg