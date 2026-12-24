#pragma once
#include "entityAdmin.h"
#include "entity.h"
#include "../gameBase.h"

namespace gg {
    class Resources final {
    public:
        Resources(WorldAdmin& world) : mWorldAdmin(world) {}
        ~Resources(){}

        template <typename T>
        bool isHas() const {
            //这里是不应该写
            auto index = SingleIDGenerator<T>::Get();
            auto pInfo = mWorldAdmin.mSingleComponents.has(index);
            return pInfo;

        }

        template <typename T>
        T* get() {
            auto index = SingleIDGenerator<T>::Get();
            if (!isHas<T>()) {
                assertm("singleComponent not have, error get", false);
            }
            //有问题单例组件没有创键函数就无法使用
            auto singleComInfo = mWorldAdmin.mSingleComponents.get(index);

            void* elem = singleComInfo->mSingleComponent;
            return static_cast<T*>(elem);
        }

    private:
        WorldAdmin& mWorldAdmin;
    };
}