/* 自动生成，请勿手工编辑。运行 script/tools/bindgen.py 重新生成 */

// 从栈 idx 处读取 JS 对象 {0:x,1:y,2:z} 或 {x,y,z}，转为 gm::vec3
static gm::vec3 readVec3(duk_context* ctx, int idx) {
	gm::vec3 v{0,0,0};
	auto num = [&](const char* k) -> float {
		duk_get_prop_string(ctx, idx, k);
		float r = duk_is_number(ctx, -1) ? (f32)duk_to_number(ctx, -1) : 0;
		duk_pop(ctx);
		return r;
	};
	if (duk_has_prop_string(ctx, idx, "0")) { v[0]=num("0"); v[1]=num("1"); v[2]=num("2"); }
	else { v[0]=num("x"); v[1]=num("y"); v[2]=num("z"); }
	return v;
}

static duk_ret_t duk_Position_setPosition(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<Position*>(v);
	p->setPosition((f32)duk_require_number(ctx, 0), (f32)duk_require_number(ctx, 1), (f32)duk_require_number(ctx, 2));
	return dukRetNone(ctx);
}

static duk_ret_t duk_Position_addPosition(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<Position*>(v);
	p->addPosition((f32)duk_require_number(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_Position_getPosition(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<Position*>(v);
	auto result = p->getPosition();
	duk_push_object(ctx);
	duk_push_number(ctx, result[0]); duk_put_prop_string(ctx, -2, "0");
	duk_push_number(ctx, result[1]); duk_put_prop_string(ctx, -2, "1");
	duk_push_number(ctx, result[2]); duk_put_prop_string(ctx, -2, "2");
	return 1;
}

static duk_ret_t duk_AnimationState_setClipIndex(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::AnimationState*>(v);
	p->setClipIndex((u32)duk_require_uint(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_AnimationState_setClipByName(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::AnimationState*>(v);
	p->setClipByName(duk_require_string(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_AnimationState_setTime(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::AnimationState*>(v);
	p->setTime((f32)duk_require_number(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_AnimationState_setCrossfadeDuration(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::AnimationState*>(v);
	p->setCrossfadeDuration((f32)duk_require_number(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_DirectionalLight_setColor(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::DirectionalLight*>(v);
	p->setColor(readVec3(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_DirectionalLight_setDir(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::DirectionalLight*>(v);
	p->setDir(readVec3(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_DirectionalLight_setIntensity(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::DirectionalLight*>(v);
	p->setIntensity((f32)duk_require_number(ctx, 0));
	return dukRetNone(ctx);
}

static duk_ret_t duk_DirectionalLight_setShadowEnabled(duk_context* ctx) {
	duk_push_this(ctx);
	duk_get_prop_string(ctx, -1, "\xFF" "ptr");
	void* v = duk_to_pointer(ctx, -1);
	duk_pop_2(ctx);
	if (!v) return 0;
	auto* p = static_cast<RC::DirectionalLight*>(v);
	p->setShadowEnabled(duk_to_boolean(ctx, 0));
	return dukRetNone(ctx);
}


static void pushPosition(duk_context* ctx, Position* ptr) {
	duk_push_object(ctx);
	duk_push_pointer(ctx, ptr);
	duk_put_prop_string(ctx, -2, "\xFF" "ptr");
	bindFunc(ctx, "setPosition", duk_Position_setPosition, 3);
	bindFunc(ctx, "addPosition", duk_Position_addPosition, 1);
	bindFunc(ctx, "getPosition", duk_Position_getPosition, 0);
}

static void pushAnimationState(duk_context* ctx, RC::AnimationState* ptr) {
	duk_push_object(ctx);
	duk_push_pointer(ctx, ptr);
	duk_put_prop_string(ctx, -2, "\xFF" "ptr");
	bindFunc(ctx, "setClipIndex", duk_AnimationState_setClipIndex, 1);
	bindFunc(ctx, "setClipByName", duk_AnimationState_setClipByName, 1);
	bindFunc(ctx, "setTime", duk_AnimationState_setTime, 1);
	bindFunc(ctx, "setCrossfadeDuration", duk_AnimationState_setCrossfadeDuration, 1);
}

static void pushDirectionalLight(duk_context* ctx, RC::DirectionalLight* ptr) {
	duk_push_object(ctx);
	duk_push_pointer(ctx, ptr);
	duk_put_prop_string(ctx, -2, "\xFF" "ptr");
	bindFunc(ctx, "setColor", duk_DirectionalLight_setColor, 1);
	bindFunc(ctx, "setDir", duk_DirectionalLight_setDir, 1);
	bindFunc(ctx, "setIntensity", duk_DirectionalLight_setIntensity, 1);
	bindFunc(ctx, "setShadowEnabled", duk_DirectionalLight_setShadowEnabled, 1);
}


using GetComponentFn = std::function<void(duk_context*, gg::EntityID)>;
static std::unordered_map<std::string, GetComponentFn> g_getRegistry;

static void registerGetBindings() {
	if (!g_getRegistry.empty()) return;
	g_getRegistry["Position"] = [](duk_context* ctx, gg::EntityID ent) {
		auto* q = g_run.adm->querier;
		auto* p = q->getComponent<Position>(ent);
		if (p) pushPosition(ctx, p);
	};
	g_getRegistry["AnimationState"] = [](duk_context* ctx, gg::EntityID ent) {
		auto* q = g_run.adm->querier;
		auto* p = q->getComponent<RC::AnimationState>(ent);
		if (p) pushAnimationState(ctx, p);
	};
	g_getRegistry["DirectionalLight"] = [](duk_context* ctx, gg::EntityID ent) {
		auto* q = g_run.adm->querier;
		auto* p = q->getComponent<RC::DirectionalLight>(ent);
		if (p) pushDirectionalLight(ctx, p);
	};
}

static duk_ret_t duk_getComponent(duk_context* ctx) {
	if (!g_run.adm || !g_run.adm->querier) return 0;
	gg::EntityID ent = (gg::EntityID)duk_require_uint(ctx, 0);
	const char* name = duk_require_string(ctx, 1);
	auto it = g_getRegistry.find(name);
	if (it == g_getRegistry.end()) { duk_push_undefined(ctx); return 1; }
	it->second(ctx, ent);
	return duk_get_top(ctx) > 0 ? 1 : 0;
}

static void registerAutoBindings(duk_context* duk) {
	registerGetBindings();
	bindFunc(duk, "getComponent", duk_getComponent, 2);
}