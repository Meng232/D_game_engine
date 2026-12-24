#include "inputManager.h"
#include "../renderCore.h"


void RC::InputManager::GameMouseMoveCallback(f64 x, f64 y)
{
	mLastMouseX = x;
	mLastMouseY = y;
	auto callbacks = mMouseMoveCallbackList.getDense();
	for (auto& callback : *callbacks) {
		callback(x, y);
	}
}

void RC::InputManager::GameMouseActionCallback(gi::MouseAction action)
{
	if (action.state == gi::MouseState::Press) {
		mLastClickX = mLastMouseX;
		mLastClickY = mLastMouseY;
		if (mMousePickInfo && mMousePickInfo->isValid()) {
			mPickRequested = true;
			mPickRequestX = mLastClickX;
			mPickRequestY = mLastClickY;
		}
	}
	auto callbacks = mMouseActionCallbackList.getDense();
	for (auto& callback : *callbacks) {
		callback(action);
	}
}

void RC::InputManager::GameKeyboardActionCallback(gi::GameKeyState keyAction)
{
	//std::cout << "keyboard action in GameKeyboardActionCallback" << std::endl;

	auto callbacks = mKeyBoardCallbackList.getDense();
	for (auto& callback : *callbacks) {
		callback(keyAction);
	}

}

void RC::InputManager::init() {
	if (mRenderer == nullptr) {
		assert(((void)"do not init render in InputManager init", false));
	}
	mMousePickInfo = Core::MousePickInfo::create();
	auto mouseMoveCallback = std::bind(&InputManager::GameMouseMoveCallback, this, std::placeholders::_1, std::placeholders::_2);
	mRenderer->setMouseMoveCallback(mouseMoveCallback);
	auto mouseActionCallback = std::bind(&InputManager::GameMouseActionCallback, this, std::placeholders::_1);
	mRenderer->setMouseActionCallback(mouseActionCallback);
	auto keyboardActionCallback = std::bind(&InputManager::GameKeyboardActionCallback, this, std::placeholders::_1);
	mRenderer->setKeyboardActionCallback(keyboardActionCallback);
}
void RC::InputManager::addMouseActionCallback(u32 id ,MouseActionCallback back)
{
	mMouseActionCallbackList.push(id,back);
}
void RC::InputManager::addMouseMoveCallback(u32 id, MouseMoveCallback back)
{
	mMouseMoveCallbackList.push(id, back);
}
void RC::InputManager::addKeyBoardCallback(u32 id, KeyBoardCallback back)
{
	mKeyBoardCallbackList.push(id, back);
}
void RC::InputManager::removeCallback(u32 id)
{
	mKeyBoardCallbackList.remove(id);
	mMouseActionCallbackList.remove(id);
	mMouseMoveCallbackList.remove(id);
}

u32 RC::InputManager::registerPickEntity(gg::EntityID entity)
{
	if (!mMousePickInfo || !mMousePickInfo->isValid()) return 0;
	if (mEntityToPickId.find(entity) != mEntityToPickId.end()) {
		return mEntityToPickId[entity];
	}
	auto it = mGroupPool.find(entity);
	if (it == mGroupPool.end() || !it->second.group) return 0;
	Core::GroupInfo* groupInfo = &it->second;
	u32 pickId = mNextPickId++;
	mEntityToPickId[entity] = pickId;
	mPickIdToEntity[pickId] = entity;
	mMousePickInfo->setID(*groupInfo, pickId);
	return pickId;
}

void RC::InputManager::unregisterPickEntity(gg::EntityID entity)
{
	if (!mMousePickInfo || !mMousePickInfo->isValid()) return;
	auto it = mEntityToPickId.find(entity);
	if (it == mEntityToPickId.end()) return;
	u32 pickId = it->second;
	mMousePickInfo->removeID(pickId);
	mEntityToPickId.erase(it);
	mPickIdToEntity.erase(pickId);
}

std::optional<gg::EntityID> RC::InputManager::pickEntityAtScreen(float mouseX, float mouseY)
{
	/*
	* 当前仅处理overlay中可被点选物体,因为overlay没有抗锯齿MSAA,后续加入射线点选后适配virtual
	*/

	if (!mMousePickInfo || !mMousePickInfo->isValid() || !mRenderer) return std::nullopt;

	auto ovrManager = RenderCore::getInstance()->getMeshOverlayManager();
	if (!ovrManager) return std::nullopt;

	auto layers = ovrManager->mOverlayStas();
	for (int i = static_cast<int>(layers.size()) - 1; i >= 0; --i) {
		const auto& layer = layers[i];
		if (!layer || !layer->scene || !layer->camera || !layer->renderTarget) continue;
		mRenderer->render->setRenderTarget(layer->renderTarget->getRenderTarget());
		const u32 pid = mMousePickInfo->renderPick(mRenderer, layer->scene, layer->camera, mouseX, mouseY);
		mRenderer->render->setRenderTarget(nullptr);
		if (pid != 0) {
			if (const auto it = mPickIdToEntity.find(pid); it != mPickIdToEntity.end())
				return it->second;
		}
	}
	return std::nullopt;
}

void RC::InputManager::processPickRequest()
{
	mPickedEntity = std::nullopt;
	if (!mPickRequested || !mMousePickInfo || !mMousePickInfo->isValid() || !mRenderer) {
		mPickRequested = false;
		return;
	}
	mPickRequested = false;

	mPickedEntity = pickEntityAtScreen(
		static_cast<float>(mPickRequestX),
		static_cast<float>(mPickRequestY)
	);
}