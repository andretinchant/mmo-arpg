extends SceneTree
func _initialize():
	call_deferred("probe")
func probe():
	var scene=load("res://main.tscn").instantiate()
	root.add_child(scene)
	await process_frame
	scene.paused=true
	scene.stage="extraction"
	scene.crew_status="collecting"
	scene.remaining=72.0
	scene.corpses.append({"id":0,"pos":Vector2(7,5),"floor":0,"condition":"Preservado","rarity":"Comum","state":"available","respawn":false})
	scene.events.append({"id":0,"rarity":"Comum","name":"Tentáculo de polvo","qty":1,"at":scene.clock})
	scene.events.append({"id":2,"rarity":"Raro","name":"Tentáculo de polvo","qty":1,"at":scene.clock})
	scene.confirmed["Comum"]=1
	scene.confirmed["Raro"]=1
	scene.enemies[0].phase="tell"
	scene.enemies[0].dir=Vector2.RIGHT
	scene.enemies[1].phase="tell"
	scene.enemies[1].aim=scene.player_pos
	await process_frame
	await process_frame
	var visual=scene._visual
	assert(visual.card_box.get_child_count()==2)
	assert(visual.corpses.has("0"))
	assert(visual.actors["0"].get_node("Linha").visible)
	assert(visual.actors["0"].get_node("Linha").scale.z==8.0)
	assert(visual.actors["1"].get_node("Impacto").visible)
	assert("Raro 1" in visual.ui_results.text)
	scene.reset()
	scene.paused=true
	await process_frame
	await process_frame
	assert(visual.card_box.get_child_count()==1)
	assert(visual.corpses.is_empty())
	print("VISUAL SMOKE OK: 2 cards, corpse, line+circle, reset")
	quit()
