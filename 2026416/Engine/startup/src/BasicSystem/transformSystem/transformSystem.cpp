#pragma once
#include "../../component/basisComponent.h"
#include "../../component/sceneSystem.h"
#include "../../RenderCore/renderCore.h"



void doPosition(gm::vec3 pos, gg::EntityID entity) {
	auto sceneManager = RC::RenderCore::getInstance()->getSceneManager();
	sceneManager->setObjectPosition(pos[0], pos[1], pos[2], entity);
}

void doRotate(gm::vec3 rot, gg::EntityID entity) {
	auto sceneManager = RC::RenderCore::getInstance()->getSceneManager();
	sceneManager->setObjectRotate(rot[0], rot[1], rot[2], entity);
}

void doScale(gm::vec3 rot, gg::EntityID entity) {
	auto sceneManager = RC::RenderCore::getInstance()->getSceneManager();
	sceneManager->setScale(rot[0], rot[1], rot[2], entity);
}

namespace RC {
void updateRenderPosition(gg::Commands& cmd, gg::WorldAdmin& adm) {


    auto querier = adm.querier;
	auto entPosition = querier->Query<With<Position>>( cmd.getChangeEntites<Position>() );
	auto RenderPosEnts = querier->Query<Option<RC::RenderObject, RC::DirectionalLight>>(entPosition);
	//std::cout << entPosition.size() << std::endl;
	//std::cout << RenderPosEnts.size() << std::endl;

	for (const auto& entity : RenderPosEnts)
	{
		if (querier->isHasComponent<Position>(entity)) 
		{
			auto posCom = querier->getComponent<Position>(entity);
			//std::cout << "succeed to run updateRenderPositionSystem" << std::endl;
			doPosition(posCom->getPosition(), entity);

		}
	}
}

void updateRenderRotate(gg::Commands& cmd, gg::WorldAdmin& adm) {

	auto querier = adm.querier;
	auto ent = querier->Query<With<Rotation>>(cmd.getChangeEntites<Rotation>());
	auto Ents = querier->Query<Option<RC::RenderObject, RC::DirectionalLight>>(ent);

	for (const auto& entity : Ents)
	{
		if (querier->isHasComponent<Rotation>(entity))
		{

			auto com = querier->getComponent<Rotation>(entity);
			//std::cout << "succeed to run updateRenderPositionSystem" << std::endl;
			doRotate(com->getRotation(), entity);
		}
	}
}

void updateRenderScale(gg::Commands& cmd, gg::WorldAdmin& adm) {

	auto querier = adm.querier;
	auto ent = querier->Query<With<Scale>>(cmd.getChangeEntites<Scale>());
	auto Ents = querier->Query<Option<RC::RenderObject, RC::DirectionalLight>>(ent);

	for (const auto& entity : Ents)
	{
		if (querier->isHasComponent<Scale>(entity))
		{
			auto com = querier->getComponent<Scale>(entity);
			//std::cout << "succeed to run updateRenderPositionSystem" << std::endl;
			doScale(com->getScale(), entity);
		}
	}
}

}


