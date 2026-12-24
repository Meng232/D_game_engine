#ifndef GG_TOOLS_SPARSESET_H
#define GG_TOOLS_SPARSESET_H

#include <iostream>
#include <vector>
#include <limits>

/*sparse_set
*稀疏集 -> 索引不连续内存连续
*解决哈希表和各种图中内存不连续问题
*/

/*
* 未来实现自动缓存行对齐吧!
*/

using Key = uint32_t;

template<typename T>
class sparse_set {
public:
	//无效值常量
	static constexpr Key INVALID = std::numeric_limits<Key>::max();
public:
	//增
	T* push(Key entityID, const T component) {

		if (entityID >= mSparse.size()) {
			mSparse.resize(entityID + 1, INVALID);
		}
		//稠密数组尾部加入当前需要的真实数据 component 
		Key idx = mDense.size();
		mDense.emplace_back(component);

		mReverse.push_back(entityID);
		//反向推导数组记录一下 
		mSparse[entityID] = idx;

		return &mDense[idx];

	}

	//删 
	void remove(Key entityIndex) {
		if (entityIndex >= mSparse.size() || mSparse[entityIndex] == INVALID) return;

		Key denseIndex = mSparse[entityIndex];
		Key denseTopIndex = mDense.size() - 1;

		if (denseIndex != denseTopIndex) {

			std::swap(mDense[denseIndex], mDense[denseTopIndex]); //交换稠密数组元素

			Key oldDenseIndex = mReverse[denseTopIndex]; //原来稠密数组的尾部元素对应的稀疏值
			mSparse[oldDenseIndex] = denseIndex; //更新稀疏数组,原理尾部的与前面交换了,所以指向交换位置
			mReverse[denseIndex] = oldDenseIndex;
		}

		mDense.pop_back(); //弹出尾部元素
		mReverse.pop_back();
		mSparse[entityIndex] = INVALID;
	}
	//查
	T* get(Key entityIndex) {
		//获取(稠密数组真实数据)组件 
		if (entityIndex >= mSparse.size()) {
			return nullptr;
		}
		Key denseIndex = mSparse[entityIndex]; //获取稠密集的id

		//if(denseIndex >= mDense.size()) return nullptr;
		if (denseIndex >= mDense.size()) {
			std::cout << "稀疏集错误" << std::endl;
		}
		if (denseIndex == INVALID || denseIndex >= mDense.size() ) return nullptr;
		return &mDense[denseIndex];
	}

	bool empty() {
		return mDense.empty();
	}

	void clear() {
		mSparse.clear();
		mDense.clear();
		mReverse.clear();
	}

	std::vector<T>* getDense() {
		return &mDense;
	}
    
	//返回连续的稀疏数组的反向推导数组
    std::vector<Key>* getSparse() {
        return &mReverse;
    }

	bool has(Key id) {
		if (id >= mSparse.size()) {
			return false;
		}
		else if (mSparse[id] == INVALID) {
			return false;
		}
		else {
			return true;
		}
		return false;
	}

	auto begin() { return mDense.begin(); }
	auto end() { return mDense.end(); }

private:
	std::vector<Key> mSparse;//稀疏数组 
	std::vector<T> mDense;  //稠密数组 
	std::vector<Key> mReverse; //反向推导数组,稠密推导稀疏 ,这个反向数组还能当键值连续值
};

#endif // GG_TOOLS_SPARSESET_H