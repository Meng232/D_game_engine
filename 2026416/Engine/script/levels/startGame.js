// C++ 在 Level 首次 init 时调用一次；ctx 由 bindings 提供
function init(ctx) {
  ctx.print("init called");
  //ctx.vv.create("Main", "game", 1920, 1080, 0, 0, 1920, 1080);
  //ctx.vv.setSkybox("game", ["assets/textures/greenM.png"]);
  //ctx.activateOverlay();

  //var ent = ctx.spawnEntity();
  //ctx.addComponent(ent, "Position", 0, 0, -5);
  //ctx.addComponent(ent, "Rotation", 0, 0, 0);
  //ctx.addComponent(ent, "RenderObject");
  //ctx.addComponent(ent, "MeshPath", "assets/models/finalfinal.glb");
  //ctx.addComponent(ent, "AnimationState", 0, 0, 0.2);
  //ctx.addComponent(ent, "MousePick");
}

// C++ 每帧调用；修改后在同目录创建 startGame.js.reload 写入 true 即可热重载
function update(ctx) {
  //ctx.vv.rotateLocal("Main", 0, 0.1, 0);
    //ctx.updateAnimationTime(ctx.getDeltaTime());
    /*ctx.print("update");*/

}

// C++ 在 Level destroy 时调用
function destroy(ctx) {
}

//本无敌帅气大王不愧是天才
