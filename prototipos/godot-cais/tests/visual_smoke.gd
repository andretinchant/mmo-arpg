extends SceneTree
## Fixture de apresentação, não substitui rota real em tests/route.gd.
func _initialize():call_deferred("probe")
func probe():
	var scene=load("res://main.tscn").instantiate()
	root.add_child(scene)
	await process_frame
	var hub=scene._guild_visual
	var visual=scene._visual
	assert(scene.zone=="guilda" and hub.visible and hub.canvas.visible and hub.camera.current)
	assert(not visual.visible and not visual.hud_layer.visible)
	scene.guild_pos=scene.guild_entry
	scene.guild_step(.01,Vector2.ZERO,true,false)
	scene.paused=true
	scene.stage="extraction"
	scene.crew_status="collecting"
	scene.remaining=72.0
	scene.corpses.append({"id":0,"pos":Vector2(7,5),"floor":0,"condition":"Preservado","rarity":"Comum","state":"available","respawn":false})
	scene.events.append({"id":1,"run":scene.run_id,"rarity":"Comum","name":"Tentáculo de polvo","qty":1,"at":scene.clock})
	scene.events.append({"id":2,"run":scene.run_id,"rarity":"Raro","name":"Tentáculo de polvo","qty":1,"at":scene.clock})
	scene.confirmed["Comum"]=1
	scene.confirmed["Raro"]=1
	scene.enemies[0].phase="tell"
	scene.enemies[0].dir=Vector2.RIGHT
	scene.enemies[1].phase="tell"
	scene.enemies[1].aim=scene.player_pos
	await process_frame
	await process_frame
	assert(visual.visible and visual.hud_layer.visible and visual.cam.current)
	assert(not hub.visible and not hub.canvas.visible)
	assert(visual.card_box.get_child_count()==2)
	assert(visual.corpses.has("0"))
	assert(visual.actors["0"].get_node("Linha").visible)
	assert(visual.actors["0"].get_node("Linha").scale.z==8.0)
	assert(visual.actors["1"].get_node("Impacto").visible)
	assert("Raro 1" in visual.ui_results.text)
	scene.close_incursion()
	await process_frame
	await process_frame
	assert(scene.zone=="guilda" and hub.visible and hub.canvas.visible and hub.camera.current)
	assert(hub.cards.get_child_count()==2 and "Raro  1" in hub.inventory_label.text)
	assert(not visual.visible and not visual.hud_layer.visible)
	assert(scene.last_run_events.size()==2 and scene.stock.Comum==1 and scene.stock.Raro==1)
	scene.guild_pos=scene.guild_entry
	scene.guild_step(.01,Vector2.ZERO,true,false)
	scene.paused=true
	await process_frame
	await process_frame
	assert(visual.card_box.get_child_count()==1)
	assert(visual.corpses.is_empty())
	print("VISUAL SMOKE OK: sede/Cais câmeras, 2 cards, corpo, alertas, retorno cards e estoque, reentrada limpa")
	quit()
