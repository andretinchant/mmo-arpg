extends SceneTree
## Entrada real: instancia a cena inicial com apresentação e eventos de teclado.
func _initialize()->void:call_deferred("run")
func key(code:Key,down:bool)->void:
	var event:=InputEventKey.new()
	event.physical_keycode=code
	event.keycode=code
	event.pressed=down
	Input.parse_input_event(event)
func run()->void:
	var scene=load("res://main.tscn").instantiate()
	root.add_child(scene)
	await physics_frame
	await process_frame
	var start:Vector2=scene.player_pos
	key(KEY_D,true)
	for i in 20: await physics_frame
	key(KEY_D,false)
	await physics_frame
	var moved:Vector2=scene.player_pos-start
	if moved.x<=0 or absf(moved.y)>.01:
		push_error("Entrada D não moveu na cena real: "+str(moved))
		quit(1);return
	key(KEY_P,true)
	await physics_frame
	await process_frame
	key(KEY_P,false)
	await physics_frame
	if not scene.paused:
		push_error("P não pausou")
		quit(1);return
	key(KEY_R,true)
	await physics_frame
	await process_frame
	key(KEY_R,false)
	await physics_frame
	if scene.paused or scene.player_pos.distance_to(start)>.05:
		push_error("R não reiniciou")
		quit(1);return
	print("INPUT GODOT OK: D, P, R na cena de entrada; deslocamento ",moved)
	quit()
