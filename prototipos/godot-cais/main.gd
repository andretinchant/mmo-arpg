extends Node3D
## Recorte Godot local, determinístico. O renderer lê estado; não atribui loot.
const EAST := Vector2(41,14)
const WEST := Vector2(7,11.8)
const COIL := Vector2(23.5,7)
const SEAL := Vector2(8,25)
const ENTRY := Vector2(.8,5)
const EXIT := Vector2(6,5)
const OUTSIDE := Vector2(-1.6,5)
const CONDITIONS := ["Preservado", "Danificado", "Irrecuperável", "Preservado", "Danificado", "Preservado", "Preservado"]
const RARITIES := ["Comum","Comum","Comum","Incomum","Raro","Comum","Raro"]
const RESP_CONDITIONS := ["Preservado","Danificado","Irrecuperável"]
const RESP_RARITIES := ["Incomum","Comum","Raro","Comum"]
const WINDOW := 150.0
const COLLECT := 3.2
var east := EAST
var west := WEST
var coil := COIL
var seal := SEAL
var entry := ENTRY
var exit_point := EXIT
var crew_outside := OUTSIDE
var decks: Array = [
	{"rect":Rect2(0,0,14,13),"floor":0}, {"rect":Rect2(14,4,20,6),"floor":0}, {"rect":Rect2(34,0,14,16),"floor":0},
	{"rect":Rect2(34,12,14,14),"floor":1}, {"rect":Rect2(20,20,14,6),"floor":1}, {"rect":Rect2(20,4,7,16),"floor":1},
	{"rect":Rect2(0,10,16,18),"floor":2}]
var player_pos := EXIT
var player_floor := 0
var player_hp := 100
var player_dir := Vector2.RIGHT
var player_height := 0.0
var enemies: Array[Dictionary] = []
var crew_pos := OUTSIDE
var crew_floor := 0
var crew_height := 0.0
var crew_hp := 60
var crew_status := "waiting"
var stage := "combat"
var module := false
var habilidade := "Novato"
var remaining := 0.0
var corpses: Array[Dictionary] = []
var events: Array[Dictionary] = []
var confirmed := {"Comum":0,"Incomum":0,"Raro":0}
var stock := {"Comum":0,"Incomum":0,"Raro":0}
var respawn_count := 0
var respawn_limit := 4
var clock := 0.0
var hint := ""
var goal := Vector2.ZERO
var status := ""
var threat: Dictionary = {}
var paused := false
var run_id := 0
# Sede e saldo são da guilda local, não do personagem. Nenhuma persistência externa.
var zone := "guilda"
var guild_pos := Vector2(0,-3)
var guild_entry := Vector2(0,6)
var guild_select := Vector2(-4,0)
var guild_inventory := Vector2(4,0)
var guild_bounds := Rect2(-8,-7,16,14)
var guild_hint := ""
var guild_status := ""
var guild_notice := "Prepare a equipe e entre no Cais."
var completed_runs := 0
var last_run_loot := {"Comum":0,"Incomum":0,"Raro":0}
var last_run_events: Array[Dictionary] = []
var _guild_visual: Node3D
var _player_travel := 0.0
var _player_duration := 0.0
var _player_dest := 0
var _crew_travel := 0.0
var _crew_duration := 0.0
var _crew_dest := 0
var _crew_route := 0
var _crew_target := -1
var _gather := 0.0
var _respawn_timer := 5.0
var _attack_cd := 0.0
var _roll_cd := 0.0
var _roll := 0.0
var _roll_dir := Vector2.ZERO
var _net_cd := 0.0
var _pull_cd := 0.0
var _inv := 0.0
var _serial := 0
var _keys := {}
var _visual: Node3D
var _test_mode := false

func _ready() -> void:
	reset()
	# A apresentação é separada e opcional apenas na suíte de lógica headless.
	_test_mode = "--logic-test" in OS.get_cmdline_user_args()
	if not _test_mode:
		var visual_script = load("res://visual.gd")
		if visual_script == null:
			push_error("Apresentação não encontrada.")
			get_tree().quit(1)
			return
		_visual = visual_script.new()
		_visual.game = self
		add_child(_visual)
		var guild_script = load("res://guild_visual.gd")
		if guild_script == null:
			push_error("Apresentação da sede não encontrada.")
			get_tree().quit(1)
			return
		_guild_visual=guild_script.new()
		_guild_visual.game=self
		add_child(_guild_visual)
		activate_zone()
	update_guild_hint()

func activate_zone()->void:
	if is_instance_valid(_visual): _visual.set_zone_active(zone=="cais")
	if is_instance_valid(_guild_visual): _guild_visual.set_zone_active(zone=="guilda")

func guild_action()->String:
	if zone!="guilda":return ""
	if guild_pos.distance_to(guild_select)<1.8:return "select"
	if guild_pos.distance_to(guild_inventory)<1.8:return "inventory"
	if guild_pos.distance_to(guild_entry)<1.8:return "enter"
	return ""

func update_guild_hint()->void:
	guild_hint={"select":"C • alternar sushiman", "inventory":"E • consultar inventário da guilda",
		"enter":"E • entrar no Cais de Âmbar"}.get(guild_action(),"WASD • caminhe pela sede")
	guild_status="Sushiman "+habilidade+" • "+("preservados e danificados." if habilidade=="Experiente" else "somente preservados.")+" Irrecuperáveis não rendem."

func guild_step(dt:float,movement:Vector2,use:bool,choose:bool)->void:
	if movement.length()>.05: player_dir=movement.normalized()
	guild_pos+=movement.normalized()*dt*5.7
	guild_pos.x=clampf(guild_pos.x,guild_bounds.position.x+.3,guild_bounds.end.x-.3)
	guild_pos.y=clampf(guild_pos.y,guild_bounds.position.y+.3,guild_bounds.end.y-.3)
	var a:=guild_action()
	if choose and a=="select":
		habilidade="Experiente" if habilidade=="Novato" else "Novato"
		guild_notice="Equipe escolhida: "+habilidade+". Confirme na porta da incursão."
	if use and a=="inventory":
		guild_notice="Inventário local: "+str(stock.Comum)+" comuns, "+str(stock.Incomum)+" incomuns, "+str(stock.Raro)+" raros."
	if use and a=="enter":
		enter_incursion()
		return
	update_guild_hint()

func enter_incursion()->void:
	if zone!="guilda" or guild_action()!="enter":return
	_reset_incursion()
	zone="cais"
	activate_zone()
	update_hint()

func _return_guild(reason:String,deposit:bool,completed:bool)->void:
	if zone!="cais":return
	release_target()
	# O mesmo evento confirmado na dungeon é fonte do saldo e do histórico da sede.
	# Troca de zona é a barreira de entrega; chamadas repetidas não debitam/creditam.
	last_run_loot={"Comum":0,"Incomum":0,"Raro":0}
	last_run_events.clear()
	if deposit:
		for e in events:
			stock[e.rarity]+=e.qty
			last_run_loot[e.rarity]+=e.qty
			last_run_events.append(e.duplicate(true))
	if completed: completed_runs+=1
	stage="closed"
	threat.clear()
	if crew_status in ["walking","collecting"]:crew_status="done"
	remaining=0
	zone="guilda"
	guild_pos=Vector2(0,3.0)
	paused=false
	guild_notice=reason+" • "+str(last_run_events.size())+" recurso(s) depositado(s)."
	activate_zone()
	update_guild_hint()

func make_enemy(id: int, pos: Vector2, floor_id: int, hp: int, boss: bool = false) -> Dictionary:
	return {"id":id,"pos":pos,"floor":floor_id,"hp":hp,"max_hp":hp,"boss":boss,
		"phase":"approach","phase_time":.6,"aim":pos,"dir":Vector2.RIGHT,"net":0.0,"hit":0.0}

func reset() -> void:
	# R é abandono explícito dentro da incursão (como reset de #66, sem depósito).
	# Na sede, volta ao ponto inicial sem tocar saldo nem seleção.
	if zone=="cais":
		_return_guild("Incursão abandonada sem depósito",false,false)
		return
	guild_pos=Vector2(0,-3)
	paused=false
	update_guild_hint()

func _reset_incursion() -> void:
	run_id += 1
	player_pos = EXIT
	player_floor = 0
	player_height = 0
	player_hp = 100
	player_dir = Vector2.RIGHT
	enemies = [
		make_enemy(0,Vector2(18,7),0,60),make_enemy(1,Vector2(36,6),0,80),
		make_enemy(2,Vector2(44,9),0,60),make_enemy(3,Vector2(38,22),1,80),
		make_enemy(4,Vector2(24,17),1,80),make_enemy(5,Vector2(23,6),0,60),
		make_enemy(6,Vector2(8,22),2,250,true)]
	crew_pos = OUTSIDE
	crew_floor = 0
	crew_height = 0
	crew_hp = 60
	crew_status = "waiting"
	stage = "combat"
	module = false
	remaining = 0
	corpses.clear()
	events.clear()
	confirmed = {"Comum":0,"Incomum":0,"Raro":0}
	respawn_count = 0
	threat.clear()
	paused = false
	_player_travel = 0
	_crew_travel = 0
	_crew_route = 0
	_crew_target = -1
	_gather = 0
	_respawn_timer = 5
	_attack_cd = 0
	_roll_cd = 0
	_roll = 0
	_net_cd = 0
	_pull_cd = 0
	_inv = 0
	_serial = 0
	update_hint()

func valid(p: Vector2, floor_id: int) -> bool:
	for delta in [Vector2(.26,.26),Vector2(-.26,.26),Vector2(.26,-.26),Vector2(-.26,-.26)]:
		var inside := false
		for deck in decks:
			if deck.floor == floor_id and deck.rect.grow(.001).has_point(p+delta):
				inside = true
				break
		if not inside:
			return false
	return true

func moved(p: Vector2, delta: Vector2, floor_id: int) -> Vector2:
	if valid(p+Vector2(delta.x,0),floor_id):
		p.x += delta.x
	if valid(p+Vector2(0,delta.y),floor_id):
		p.y += delta.y
	return p

func path_step(p: Vector2,target: Vector2,floor_id: int) -> Vector2:
	if floor_id == 2 or absf(p.x-target.x)<.28:
		return target
	var spine := 7.0 if floor_id==0 else 23.0
	if absf(p.y-spine)>.28:
		return Vector2(p.x,spine)
	return Vector2(target.x,spine)

func near(point: Vector2) -> bool:
	return player_pos.distance_to(point)<2.0

func action() -> String:
	if zone!="cais" or stage=="closed" or player_hp<=0 or _player_travel>0:
		return ""
	if player_floor!=2 and near(EAST): return "east"
	if player_floor!=1 and near(WEST):
		return "west" if player_floor==2 or module else "locked"
	if player_floor==1 and near(COIL):
		return "drop" if module else "module"
	if player_floor==0 and stage=="return" and near(ENTRY): return "dispatch"
	if player_floor==0 and stage in ["return","extraction"] and near(EXIT): return "finish"
	if player_floor==2 and stage=="extraction" and near(SEAL): return "finish"
	return ""

func interact() -> void:
	match action():
		"east": begin_player_travel(EAST,1 if player_floor==0 else 0)
		"west": begin_player_travel(WEST,2 if player_floor==0 else 0)
		"module":
			module=true
			player_hp=100
		"drop": begin_player_travel(COIL,0,true)
		"dispatch":
			stage="extraction"
			remaining=WINDOW
			crew_status="walking"
		"finish": close_incursion()

func begin_player_travel(point:Vector2,dest:int,drop:bool=false)->void:
	player_pos=point
	_player_dest=dest
	_player_duration=.48 if drop else 1+.35*abs(dest-player_floor)
	_player_travel=_player_duration
	_roll=0

func damage(e:Dictionary, amount:int)->void:
	if e.is_empty() or e.hp<=0 or amount<=0:
		return
	# Guarda e telegrafia não são janelas vulneráveis do guardião.
	if (e.boss or e.id==0) and e.phase!="recover":
		e.hit=.1
		return
	e.hp=maxi(0,e.hp-amount)
	e.hit=.16
	if e.hp==0:
		e.phase="dead"
		if e.id>=100:
			if stage=="extraction" and crew_status in ["walking","collecting"] and respawn_count<clampi(respawn_limit,0,12):
				var i:=respawn_count
				respawn_count+=1
				add_corpse(e,RESP_CONDITIONS[i%3],RESP_RARITIES[i%4],true)
		else:
			add_corpse(e,CONDITIONS[e.id],RARITIES[e.id],false)
		if e.boss and stage=="combat":
			stage="return"
			remaining=0

func add_corpse(e:Dictionary, condition:String, rarity:String, respawn:bool)->void:
	for c in corpses:
		if c.id==e.id: return
	corpses.append({"id":e.id,"pos":e.pos,"floor":e.floor,"condition":condition,"rarity":rarity,
		"state":"available","respawn":respawn,"route":_crew_route})

func enemy_list()->Array:
	var list:=enemies.duplicate()
	if not threat.is_empty() and threat.hp>0: list.append(threat)
	return list

func player_action(attack:bool,net:bool,pull:bool)->void:
	var nearest:Dictionary={}
	var distance:=9.0
	for e in enemy_list():
		if e.hp>0 and e.floor==player_floor:
			var d:float=player_pos.distance_to(e.pos)
			if d<distance:
				distance=d
				nearest=e
	if net and _net_cd<=0 and not nearest.is_empty():
		nearest.net=3.0
		_net_cd=4
	if pull and module and _pull_cd<=0:
		_pull_cd=3
		for e in enemy_list():
			if e.hp>0 and e.floor==player_floor and e.net>0 and player_pos.distance_to(e.pos)<9:
				e.net=0.0
				damage(e,55)
	if attack and _attack_cd<=0 and _roll<=0:
		_attack_cd=.38
		if not nearest.is_empty() and distance<3.3:
			player_dir=(nearest.pos-player_pos).normalized()
		for e in enemy_list():
			if e.hp>0 and e.floor==player_floor:
				var d:Vector2=e.pos-player_pos
				if d.length()<(3.5 if e.boss else 2.8) and d.dot(player_dir)>-.25:
					damage(e,25)

func update_enemy(e:Dictionary,dt:float,target:Vector2,target_floor:int,crew:bool=false)->void:
	if e.is_empty() or e.hp<=0: return
	e.hit=maxf(0,e.hit-dt)
	e.net=maxf(0,e.net-dt)
	if e.floor!=target_floor:
		return
	var diff:Vector2=target-e.pos
	var duel:bool=e.boss or e.id==0
	e.phase_time=maxf(0,e.phase_time-dt)
	match e.phase:
		"approach":
			if diff.length()< (5.0 if duel else 1.9) and e.phase_time<=0:
				e.phase="guard" if duel else "tell"
				e.phase_time=.72 if duel else .65
				e.aim=target
				e.dir=diff.normalized()
			elif diff.length()< (17.0 if e.boss else 9.0) and diff.length()>1.45 and e.net<=0:
				var waypoint:Vector2=path_step(e.pos,target,e.floor) if crew else target
				e.pos=moved(e.pos,(waypoint-e.pos).limit_length(dt*(3.2 if crew else 2.35)),e.floor)
		"guard":
			if e.phase_time<=0:
				e.phase="tell";e.phase_time=1.05
				e.aim=target;e.dir=diff.normalized()
		"tell":
			if e.phase_time<=0:
				var delta:Vector2=target-e.pos
				var hit:bool=(delta.dot(e.dir)>=0 and delta.dot(e.dir)<=8 and absf(delta.cross(e.dir))<.85) if duel else target.distance_to(e.aim)<1.55
				if hit:
					if crew:
						crew_hp=maxi(0,crew_hp-12)
						if crew_hp==0:
							release_target()
							crew_status="dead"
					elif _inv<=0:
						player_hp=maxi(0,player_hp-(24 if e.boss else 12));_inv=.65
				e.phase="recover";e.phase_time=1.55 if duel else 1.0
		"recover":
			if e.phase_time<=0:
				e.phase="approach";e.phase_time=.45

func eligible(c:Dictionary)->bool:
	return c.state=="available" and c.condition!="Irrecuperável" and (c.condition!="Danificado" or habilidade=="Experiente") and (not c.respawn or c.route==_crew_route)

func release_target()->void:
	if _crew_target>=0 and corpses[_crew_target].state=="reserved":
		corpses[_crew_target].state="available"
	_crew_target=-1
	_gather=0

func crew_move(target:Vector2,dt:float)->bool:
	var waypoint:=path_step(crew_pos,target,crew_floor)
	crew_pos=moved(crew_pos,(waypoint-crew_pos).limit_length(dt*3.2),crew_floor)
	return crew_pos.distance_to(target)<.18

func crew_transport(point:Vector2,dest:int,drop:bool=false)->void:
	crew_pos=point
	_crew_dest=dest
	_crew_duration=.48 if drop else 1+.35*abs(dest-crew_floor)
	_crew_travel=_crew_duration
	threat.clear() # não é derrota
	_respawn_timer=5

func advance_crew(dt:float)->void:
	if not crew_status in ["walking","collecting"]: return
	if _crew_travel>0:
		_crew_travel=maxf(0,_crew_travel-dt)
		crew_height=lerpf(crew_floor*6.0,_crew_dest*6.0,1-_crew_travel/_crew_duration)
		if _crew_travel<=0:
			crew_floor=_crew_dest
			_crew_route+=1
		return
	if _crew_route==0:
		crew_pos.x=minf(ENTRY.x,crew_pos.x+dt*3.2)
		if crew_pos.x>=ENTRY.x: _crew_route=1
		return
	if _crew_target<0:
		var best:=1e6
		for i in corpses.size():
			var c:Dictionary=corpses[i]
			if c.floor==crew_floor and eligible(c):
				var d:float=crew_pos.distance_to(c.pos)
				if d<best:
					best=d;_crew_target=i
		if _crew_target>=0:
			corpses[_crew_target].state="reserved";_gather=COLLECT
	if _crew_target>=0:
		var c:Dictionary=corpses[_crew_target]
		if crew_status=="walking" and crew_move(c.pos,dt): crew_status="collecting"
		if crew_status=="collecting":
			_gather=maxf(0,_gather-dt)
			if _gather<=0:
				c.state="collected"
				events.append({"id":c.id,"run":run_id,"rarity":c.rarity,"name":"Tentáculo de polvo","qty":1,"at":clock})
				confirmed[c.rarity]+=1
				_crew_target=-1;crew_status="walking"
		return
	match _crew_route:
		1:
			if crew_move(EAST,dt): crew_transport(EAST,1)
		2:
			if crew_move(COIL,dt): crew_transport(COIL,0,true)
		3:
			if crew_move(WEST,dt): crew_transport(WEST,2)
		4:
			if crew_move(SEAL,dt): crew_status="done";threat.clear()

func advance_threat(dt:float)->void:
	if not crew_status in ["walking","collecting"] or _crew_travel>0 or _crew_route==0:
		return
	if threat.is_empty() or threat.hp<=0:
		_respawn_timer=maxf(0,_respawn_timer-dt)
		if _respawn_timer<=0:
			for delta in [Vector2(4.4,0),Vector2(-4.4,0),Vector2(0,-4.4),Vector2(0,4.4)]:
				var spawn:Vector2=crew_pos+delta
				if valid(spawn,crew_floor):
					_serial+=1
					threat=make_enemy(100+_serial,spawn,crew_floor,40)
					_respawn_timer=9
					break
	else:
		update_enemy(threat,dt,crew_pos,crew_floor,true)
		if crew_status=="dead": threat.clear()

func close_incursion(reason:String="Retorno da incursão")->void:
	if zone!="cais" or stage not in ["return","extraction"]:return
	_return_guild(reason,true,true)

func step(dt:float,movement:Vector2=Vector2.ZERO,attack:bool=false,use:bool=false,choose:bool=false,roll:bool=false,net:bool=false,pull:bool=false)->void:
	if paused:return
	clock+=dt
	if zone=="guilda":
		guild_step(dt,movement,use,choose)
		return
	if stage=="closed":return
	if player_hp<=0:
		if stage in ["return","extraction"]:close_incursion("Derrota durante a extração")
		else:_return_guild("Derrota antes da extração",false,true)
		update_hint();return
	for name in ["_attack_cd","_roll_cd","_roll","_net_cd","_pull_cd","_inv"]:
		set(name,maxf(0,get(name)-dt))
	if stage=="extraction":
		remaining=maxf(0,remaining-dt)
		if remaining<=0:
			close_incursion("Janela de extração encerrada");update_hint();return
		advance_crew(dt);advance_threat(dt)
	if _player_travel>0:
		_player_travel=maxf(0,_player_travel-dt)
		player_height=lerpf(player_floor*6.0,_player_dest*6.0,1-_player_travel/_player_duration)
		if _player_travel<=0:
			player_floor=_player_dest
			_inv=.65
		update_hint();return
	if choose and action()=="dispatch": habilidade="Experiente" if habilidade=="Novato" else "Novato"
	if use:interact()
	if _player_travel>0 or stage=="closed":update_hint();return
	if movement.length()>.05: player_dir=movement.normalized()
	if roll and _roll_cd<=0:
		_roll=.19;_roll_cd=1.1;_inv=.32;_roll_dir=player_dir
	player_pos=moved(player_pos,(_roll_dir*16 if _roll>0 else movement.normalized()*5.7)*dt,player_floor)
	player_action(attack,net,pull)
	for e in enemies: update_enemy(e,dt,player_pos,player_floor)
	if player_hp<=0:
		if stage in ["return","extraction"]:close_incursion("Derrota durante a extração")
		else:_return_guild("Derrota antes da extração",false,true)
	update_hint()

func update_hint()->void:
	match stage:
		"combat":
			if player_floor==2:goal=Vector2(8,22);status="GUARDIÃO • leia a linha de ataque e contra-ataque no cansaço."
			elif player_floor==1:goal=path_step(player_pos,COIL,1);status="Ative o indutor e salte."
			elif module:goal=path_step(player_pos,WEST,0);status="Módulo obtido • elevador oeste."
			else:goal=path_step(player_pos,EAST,0);status="Avance ao elevador leste."
		"return":
			goal=WEST if player_floor==2 else (EAST if player_floor==1 else path_step(player_pos,ENTRY,0))
			status="Chefe vencido • equipe aguarda na entrada; relógio ainda parado."
		"extraction":
			if crew_status in ["walking","collecting"]:
				goal=path_step(player_pos,crew_pos,player_floor) if player_floor==crew_floor else (WEST if player_floor==2 else (COIL if player_floor==1 else (EAST if crew_floor==1 else WEST)))
				status="Proteja a equipe"
			else:
				goal=SEAL if player_floor==2 else path_step(player_pos,COIL if player_floor==1 else EXIT,player_floor)
				status=("Equipe morta" if crew_status=="dead" else "Rota concluída")+" • siga o marcador para retornar com confirmados."
		"closed":
			goal=player_pos;status="INCURSÃO ENCERRADA • Retorno à sede."

	hint={"east":"E • elevador leste","west":"E • elevador oeste","locked":"Indutor necessário","module":"E • ativar indutor","drop":"E • salto","dispatch":"C • trocar coletor / E • despachar","finish":"E • retornar"}.get(action(),"")

func pressed(key:Key)->bool:
	var down:=Input.is_physical_key_pressed(key)
	var just:bool=down and not _keys.get(key,false)
	_keys[key]=down
	return just

func _physics_process(dt:float)->void:
	if _test_mode:return
	if pressed(KEY_R):reset();return
	if pressed(KEY_P):paused=not paused
	var movement:=Vector2(float(Input.is_physical_key_pressed(KEY_D) or Input.is_physical_key_pressed(KEY_RIGHT))-float(Input.is_physical_key_pressed(KEY_A) or Input.is_physical_key_pressed(KEY_LEFT)),float(Input.is_physical_key_pressed(KEY_S) or Input.is_physical_key_pressed(KEY_DOWN))-float(Input.is_physical_key_pressed(KEY_W) or Input.is_physical_key_pressed(KEY_UP)))
	step(minf(dt,.05),movement,Input.is_physical_key_pressed(KEY_J) or Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT),pressed(KEY_E),pressed(KEY_C),pressed(KEY_SPACE),pressed(KEY_Q),pressed(KEY_F))
