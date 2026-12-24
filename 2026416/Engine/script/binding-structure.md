# 脚本绑定结构图

**使用说明**：见 `script/使用说明.md`

（设计文档：`docs/script-binding-plan-v2.md`）

## 最简实现 — ctx 与绑定关系

```
┌─────────────────────────────────────────────────────────────────────┐
│  JS (startGame.js 等)                                                 │
│                                                                       │
│  ctx.spawnEntity()           → 创建空实体                             │
│  ctx.addComponent(ent, name, arg1, arg2, ...)  → 按名字添加组件        │
│  ctx.vv.create / setSkybox / rotateLocal  → 视口相关                   │
│  ctx.getDeltaTime / activateOverlay / updateAnimationTime              │
└─────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────┐
│  C++ 绑定 (script/src/bindings.cpp)                                   │
│                                                                       │
│  duk_spawnEntity     → g_run.cmd->spawnEntity<>()                     │
│  duk_addComponent    → name 查 g_addRegistry → 调用对应 lambda         │
│                       RenderObject 特殊处理（需 level 指针）           │
│  vv / getDeltaTime / activateOverlay / updateAnimationTime            │
└─────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────┐
│  gg::Commands / gg::WorldAdmin / LevelBase                            │
└─────────────────────────────────────────────────────────────────────┘
```

## 组件注册表 (g_addRegistry)

| name         | 参数 schema | C++ 类型            |
|-------------|-------------|---------------------|
| Position    | f,f,f       | Position            |
| Rotation    | f,f,f       | Rotation            |
| MeshPath    | s           | RC::MeshPath        |
| MousePick   | (无)        | RC::MousePick       |
| AnimationState | f,u,f    | RC::AnimationState  |
| RenderObject   | (特殊)    | RC::RenderObject    |

## 文件对应

| 文件                    | 作用                     |
|-------------------------|--------------------------|
| `script/levels/*.js`    | 业务脚本                 |
| `script/src/bindings.cpp` | Duktape 绑定实现       |
| `script/src/scriptEngine.cpp` | 脚本加载             |
| `script/src/scriptRunner.cpp` | load、callUpdate、热重载（.reload 文件） |
| `startup/src/gameLevel.cpp`   | 你的 C++ Level，持 ScriptRunner 调用 js |
