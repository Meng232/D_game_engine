#pragma once
#include "gameCore.h"


template<typename K>
struct WorldChange {
	gg::EntityID BindingEntity;
	gg::WorldAdmin* worldAdm;

	void BindEntity(gg::EntityID id,gg::WorldAdmin& adm) 
	{
		BindingEntity = id;
		worldAdm = &adm;

		MarkChange<K>();
	}

	template<typename T>
	void MarkChange() {
		if (worldAdm) {
			worldAdm->command->addChangeComponent<T>(BindingEntity);
		}
	}

	auto markOnExit() {
		struct TEMP
		{
			WorldChange* self;
			~TEMP() {
				if (self) { static_cast<K*>(self)->template MarkChange<K>(); }
			}
		};
		return TEMP{ this };
	}
};


struct Position : public WorldChange<Position> {
private:
	gm::vec3 mPosition{0,0,0};

public:
	/*
	* 注意一下聚合类型赋值要用大括号
	*/
	Position(f32 x, f32 y, f32 z) : mPosition{ x,y,z } {  }
	Position() : mPosition{ 0.0f, 0.0f, 0.0f } {}

	void setPosition(f32 x, f32 y, f32 z) {

		auto a = markOnExit();
		mPosition[0] = x;
		mPosition[1] = y;
		mPosition[2] = z;

	}
	template<int pos = 0>
	void setPosition(f32 val) {
		auto a = markOnExit();
		if constexpr (pos >= 3 || pos < 0) {
			assert(((void)"error positionArray in component of Position' setPosition", false));
		}
		mPosition[pos] = val;
	}

	template<u32 pos = 0>
	void addPosition(f32 val) {
		auto a = markOnExit();
		if constexpr (pos >= 3 || pos < 0) {
			assert(((void)"error positionArray in component of Position' setPosition", false));
		}
		mPosition[pos] += val;
	}

	gm::vec3 getPosition() {
		return mPosition;
	}
};

struct Rotation : WorldChange<Rotation>{
private:
	gm::vec3 mRotate{ 0,0,0 };
public:
	Rotation(f32 x, f32 y, f32 z) : mRotate{ x,y,z } {}

	//延迟处理函数
	void LookAt(gm::vec3 lookAt, gm::vec3 position = gm::vec3{ 0.0f,0.0f,0.0f }) 
	{

		auto a = markOnExit();
		gm::vec3 dir = gm::subtract(lookAt, position);
		dir = gm::normalize(dir);
		if (dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2] < 1e-12f) {
			return;
		}
		f32 yawRad = std::atan2(dir[0], dir[2]);
		f32 yawDeg = gm::radians_to_degrees(yawRad);


		f32 pitchRad = std::asin(std::clamp(dir[1], -1.0f, 1.0f));
		f32 pitchDeg = gm::radians_to_degrees(pitchRad);

		mRotate[0] = pitchDeg;
		mRotate[1] = yawDeg;
		mRotate[2] = 0.0f;

	}

	template<u32 pos = 0>
	void setRotation(f32 val) 
	{
		auto a = markOnExit();
		mRotate[pos] = val;
	}

	template<u32 pos = 0>
	void addRotation(f32 val) 
	{
		auto a = markOnExit();
		mRotate[pos] += val;
	}

	gm::vec3 getRotation()
	{
		return mRotate;
	}

};

/// 平面运动方向（世界坐标 XZ，Y 为 0）。默认前向为 +Z。
struct Direction : public WorldChange<Direction> {
private:
	gm::vec3 mDir{ 0.0f, 0.0f, 1.0f };

public:
	Direction() = default;

	void setDirXZ(f32 x, f32 z) {
		auto a = markOnExit();
		mDir[0] = x;
		mDir[1] = 0.0f;
		mDir[2] = z;
	}

	void clearXZ() {
		auto a = markOnExit();
		mDir[0] = 0.0f;
		mDir[1] = 0.0f;
		mDir[2] = 0.0f;
	}

	void negateXZ() {
		auto a = markOnExit();
		mDir[0] = -mDir[0];
		mDir[2] = -mDir[2];
	}

	gm::vec3 getDir() {
		return mDir;
	}
};

struct Scale : WorldChange<Scale> {
private:
	gm::vec3 mScale{ 0,0,0 };

public:
	Scale(f32 x, f32 y, f32 z) : mScale{ x,y,z } {}
	Scale(){}

	template<u32 pos = 0>
	void setScale(f32 val)
	{
		auto a = markOnExit();
		mScale[pos] = val;
	}

	template<u32 pos = 0>
	void addScale(f32 val)
	{
		auto a = markOnExit();
		mScale[pos] += val;
	}

	gm::vec3 getScale() 
	{
		return mScale;
	}

};


struct Name {
	std::string name;
	Name(std::string _n): name(_n){}
};
