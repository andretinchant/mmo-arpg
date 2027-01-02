extends SceneTree
## Entrada normal da cena, eventos de teclado físicos (sem desligar renderer).
func _initialize()->void:call_deferred("run")
func key(code:Key,down:bool)->void:
	var event:=InputEventKey.new()
	event.physical_keycode=code
	event.keycode=code
	event.pressed=down
	Input.parse_input_event(event)
func tap(code:Key)->void:
	key(code,true)
	await physics_frame
	await process_frame
	key(code,false)
	await physics_frame
	await process_frame
func hold(code:Key,frames:int)->void:
	key(code,true)
	for i in frames: await physics_frame
	key(code,false)
	await physics_frame
	await process_frame
func require(ok:bool,msg:String)->bool:
	if not ok:
		push_error(msg);quit(1)
	return ok
func run()->void:
	var scene=load("res://main.tscn").instantiate()
	root.add_child(scene)
	await physics_frame
	await process_frame
	if not require(scene.zone=="guilda" and scene._guild_visual.canvas.visible and scene._guild_visual.camera.current and not scene._visual.hud_layer.visible,"sede inicial/câmera"):return
	var start:Vector2=scene.guild_pos
	await hold(KEY_D,20)
	var moved:Vector2=scene.guild_pos-start
	if not require(moved.x>0 and absf(moved.y)<.01,"D não moveu: "+str(moved)):return
	await tap(KEY_P)
	if not require(scene.paused,"P não pausou"):return
	await tap(KEY_R)
	if not require(not scene.paused and scene.guild_pos.distance_to(start)<.05,"R da sede não reiniciou"):return
	await hold(KEY_A,42)
	await hold(KEY_S,32)
	if not require(scene.guild_action()=="select","NPC fora de alcance: "+str(scene.guild_pos)):return
	await tap(KEY_C)
	if not require(scene.habilidade=="Experiente","C na sede não funcionou"):return
	await hold(KEY_D,42)
	await hold(KEY_S,62)
	if not require(scene.guild_action()=="enter","porta fora de alcance: "+str(scene.guild_pos)):return
	await tap(KEY_E)
	if not require(scene.zone=="cais" and scene.habilidade=="Experiente" and scene.run_id==1,"E não entrou com equipe"):return
	if not require(scene._visual.hud_layer.visible and scene._visual.cam.current and not scene._guild_visual.canvas.visible,"câmera/HUD Cais"):return
	await tap(KEY_R)
	if not require(scene.zone=="guilda" and scene.run_id==1 and scene.stock.Comum==0 and scene._guild_visual.camera.current and scene._guild_visual.canvas.visible,"R não abandonou para sede"):return
	print("INPUT GODOT OK: sede D/P/R, caminhada C sushiman, E porta, câmeras/HUDs alternados, R volta sem depósito")
	quit()
