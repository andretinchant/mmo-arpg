extends SceneTree
## Usa a cena principal e seus métodos, sem simulação paralela.
const DT=1.0/90
var g
var failed:=false
func _initialize()->void: call_deferred("run")
func check(ok:bool,msg:String)->bool:
	if not ok:
		push_error(msg)
		failed=true
	return ok
func frame(move:Vector2=Vector2.ZERO,attack:bool=true,use:bool=false,choose:bool=false)->void:
	g.step(DT,move,attack,use,choose,false,true,true)
func go(target:Vector2,attack:bool=true)->bool:
	for i in 90*55:
		if g.player_pos.distance_to(target)<.19:return true
		if g.player_hp<=0:break
		var next:Vector2=g.path_step(g.player_pos,target,g.player_floor)
		frame(next-g.player_pos,attack)
	return check(false,"movimento falhou: "+str(g.player_pos)+" alvo "+str(target)+" HP "+str(g.player_hp))
func use(expected:String)->bool:
	if not check(g.action()==expected,"ação "+g.action()+" esperada "+expected):return false
	frame(Vector2.ZERO,false,true)
	for i in 400:
		if g._player_travel<=0:return true
		frame(Vector2.ZERO,false)
	return check(false,"elevador travado")
func fight(e:Dictionary)->bool:
	for i in 90*55:
		if e.hp<=0:return true
		if g.player_hp<=0:break
		var move:=Vector2.ZERO
		var diff:Vector2=e.pos-g.player_pos
		if e.phase=="tell":
			var delta:Vector2=g.player_pos-e.pos
			var along:float=delta.dot(e.dir)
			if along>=-.3 and along<=8.3 and absf(delta.cross(e.dir))<1.2:
				move=Vector2(-e.dir.y,e.dir.x)
				if not g.valid(g.player_pos+move*.7,g.player_floor):move=-move
		elif diff.length()>2.2:move=diff
		frame(move)
	return check(false,"duelo falhou: "+str(e)+" jogador HP "+str(g.player_hp))
func guild_go(target:Vector2)->bool:
	for i in 90*10:
		if g.zone!="guilda":return false
		if g.guild_pos.distance_to(target)<.18:return true
		frame(target-g.guild_pos,false)
	return check(false,"caminhada na sede falhou")

func enter_from_guild(experiente:bool)->bool:
	if not check(g.zone=="guilda","esperava sede"):return false
	var before:Dictionary=g.stock.duplicate()
	var old_id:int=g.run_id
	if not guild_go(g.guild_select):return false
	if g.habilidade!=("Experiente" if experiente else "Novato"):
		frame(Vector2.ZERO,false,false,true)
	if not check(g.habilidade==("Experiente" if experiente else "Novato"),"escolha na sede"):return false
	if not guild_go(g.guild_entry):return false
	frame(Vector2.ZERO,false,true)
	return check(g.zone=="cais" and g.run_id==old_id+1 and g.stage=="combat" and g.events.is_empty() and g.corpses.is_empty() and g.stock==before and g.respawn_count==0,"entrada/reentrada")

func route(experiente:bool)->bool:
	if not enter_from_guild(experiente):return false
	if not go(Vector2(8,7)):return false
	if not fight(g.enemies[0]):return false
	if not go(Vector2(41,7)) or not go(g.east) or not use("east"):return false
	if not go(Vector2(41,23)) or not go(Vector2(23.5,23)) or not go(g.coil) or not use("module") or not use("drop"):return false
	if not go(Vector2(7,7)) or not go(g.west) or not use("west"):return false
	if not go(Vector2(8,19)) or not fight(g.enemies[6]):return false
	if not check(g.zone=="cais" and g.stage=="return" and g.remaining==0,"chefe/retorno sem teleporte ou relógio"):return false
	if not go(g.west) or not use("west") or not go(g.entry):return false
	if not check(g.habilidade==("Experiente" if experiente else "Novato"),"escolha persistiu da sede"):return false
	frame(Vector2.ZERO,false,false,true)
	frame(Vector2.ZERO,false,false,true)
	if not check(g.habilidade==("Experiente" if experiente else "Novato"),"troca C na porta preservada"):return false
	if not use("dispatch"):return false
	var floors:={0:true}
	var ids:={}
	for i in 90*150:
		if g.crew_status not in ["walking","collecting"]:break
		if g.player_hp<=0:break
		var before:Vector2=g.crew_pos
		var f:int=g.crew_floor
		var travel:float=g._crew_travel
		var target:Vector2=g.crew_pos
		var transport:=false
		var attack:=true
		if g.player_floor!=g.crew_floor:
			transport=true
			target=g.west if g.player_floor==2 else (g.coil if g.player_floor==1 else (g.east if g.crew_floor==1 else g.west))
		elif g._crew_travel>0:
			transport=true
		elif g._crew_route==0:
			frame(Vector2.ZERO,false)
			continue
		elif not g.threat.is_empty() and g.threat.hp>0 and g.threat.floor==g.player_floor:
			target=g.threat.pos
		var direction:=Vector2.ZERO
		var click:=false
		if g._player_travel<=0:
			if transport:
				if g.player_pos.distance_to(target)<.5 and g.action() in ["east","west","drop"]:click=true
				else:direction=g.path_step(g.player_pos,target,g.player_floor)-g.player_pos
			elif g.player_pos.distance_to(target)>1.35:
				direction=g.path_step(g.player_pos,target,g.player_floor)-g.player_pos
		frame(direction,attack,click)
		if not check(g.crew_pos.distance_to(before)<=3.2*DT+.20,"coletor teleportou"):return false
		if f!=g.crew_floor:
			if not check(travel>0,"troca de piso sem viagem"):return false
			floors[g.crew_floor]=true
		for e in g.events:
			if not check(e.run==g.run_id,"ocorrência de ciclo errado"):return false
			ids[e.id]=true
		if not check(ids.size()==g.events.size(),"evento duplicado"):return false
	if not check(g.crew_status=="done" and floors.size()==3,"equipe não concluiu: "+g.crew_status+" piso "+str(g.crew_floor)+" hp "+str(g.crew_hp)+" tempo "+str(g.remaining)):return false
	if not check(g.events.size()>0 and g.respawn_count<=g.respawn_limit,"loot/limite"):return false
	for c in g.corpses:
		if c.condition=="Irrecuperável" or (not experiente and c.condition=="Danificado"):
			if not check(c.state!="collected","carcaça inelegível coletada"):return false
	var old:Dictionary=g.stock.duplicate()
	var qty:int=g.events.size()
	if g.player_floor==0:
		if not go(g.west) or not use("west"):return false
	elif g.player_floor==1:
		if not go(g.coil) or not use("drop") or not go(g.west) or not use("west"):return false
	var count:int=g.completed_runs
	if not go(g.seal) or not use("finish"):return false
	if not check(g.zone=="guilda" and g.completed_runs==count+1 and g.last_run_events.size()==qty,"retorno à sede/histórico"):return false
	if not guild_go(g.guild_inventory):return false
	frame(Vector2.ZERO,false,true)
	if not check("Inventário local" in g.guild_notice,"consulta estoque na sede"):return false
	var sum:=0
	for rarity in g.confirmed:
		if not check(g.stock[rarity]-old[rarity]==g.confirmed[rarity] and g.last_run_loot[rarity]==g.confirmed[rarity],"estoque divergente por raridade"):return false
		sum+=g.stock[rarity]-old[rarity]
	var settled:Dictionary=g.stock.duplicate()
	g.close_incursion()
	if not check(sum==qty and g.stock==settled,"liquidação repetida"):return false
	print("ROTA GODOT ",g.habilidade,": ",qty," eventos; ",g.respawn_count," carcaças respawn; pisos ",floors.keys(),"; saldo ",g.stock)
	return true
func checks()->void:
	check(enter_from_guild(false),"entrada fixture")
	# Casos dirigidos da mesma cena e mecânica (sem alegar percurso humano).
	g.stage="return";g.player_pos=g.entry
	frame(Vector2.ZERO,false,false,true)
	check(g.habilidade=="Experiente","seleção não funcionou")
	frame(Vector2.ZERO,false,true)
	check(g.stage=="extraction","entrada não abre")
	g._crew_route=1;g.crew_pos=Vector2(6,7)
	var d:Dictionary=g.make_enemy(100,Vector2(7,7),0,25)
	g.threat=d;g.player_pos=Vector2(6,7);g.player_dir=Vector2.RIGHT
	g.player_action(true,false,false)
	check(d.hp==0 and g.respawn_count==1 and g.corpses.size()==1,"morte não gera corpo")
	g.damage(d,25)
	check(g.corpses.size()==1,"repetiu corpo")
	g.threat=g.make_enemy(101,g.east,0,40)
	g.crew_transport(g.east,1)
	check(g.corpses.size()==1,"despawn gerou corpo")
	g._crew_travel=0
	for n in 8:
		var e:Dictionary=g.make_enemy(102+n,Vector2(4,7),0,40)
		g.damage(e,40)
	check(g.respawn_count==g.respawn_limit and g.corpses.size()==g.respawn_limit,"orçamento respawn")
	g.remaining=.01;g.step(.02)
	check(g.zone=="guilda" and g.stage=="closed" and g.events.is_empty() and g.last_run_events.is_empty(),"timeout sem coleta")
	# Coleta confirmada antes da morte é recuperável, a reserva posterior não.
	check(enter_from_guild(true),"reentrada fixture")
	var original:Dictionary=g.enemies[0]
	original.hp=0
	g.add_corpse(original,"Preservado","Comum",false)
	var segundo:Dictionary=g.enemies[1]
	segundo.hp=0
	g.add_corpse(segundo,"Preservado","Raro",false)
	g.stage="return";g.player_pos=g.entry
	frame(Vector2.ZERO,false,true)
	var prior:Dictionary=g.stock.duplicate()
	g._crew_route=1;g.crew_pos=original.pos
	for i in 90*4: g.advance_crew(DT)
	check(g.events.size()==1 and g.corpses[0].state=="collected","coleta confirmada")
	check(g.confirmed.Comum==1 and g.stock==prior,"crédito antecipado")
	g.crew_pos=segundo.pos
	g.advance_crew(DT)
	check(g.crew_status=="collecting" and g.corpses[1].state=="reserved","reserva seguinte")
	g.crew_hp=12
	g.threat=g.make_enemy(155,g.crew_pos+Vector2(1,0),0,40)
	g.threat.phase="tell";g.threat.phase_time=.001;g.threat.aim=g.crew_pos
	g.advance_threat(DT)
	check(g.crew_hp==0 and g.crew_status=="dead" and g.corpses[1].state=="available","morte NPC não liberou reserva")
	g.player_pos=g.entry
	frame(Vector2.ZERO,false,true,true)
	check(g.crew_status=="dead" and g.stage=="extraction","NPC reentrou depois da morte")
	for floor_id in [0,1,2]:
		g.player_floor=floor_id
		var exit:Vector2=g.exit_point if floor_id==0 else (g.coil if floor_id==1 else g.seal)
		g.player_pos=exit
		g.update_hint()
		check(g.goal==exit,"marcador deve orientar saída após morte")
	g.player_floor=0;g.player_pos=g.exit_point
	frame(Vector2.ZERO,false,true)
	check(g.zone=="guilda" and g.stage=="closed" and g.stock.Comum==prior.Comum+1 and g.stock.Raro==prior.Raro,"liquidação parcial")
	var final:Dictionary=g.stock.duplicate();g.close_incursion()
	check(g.stock==final,"crédito após fechamento repetido")
	# Cais abandonado com confirmação que ainda não chegou à sede: regra #66.
	check(enter_from_guild(false),"entrada para abandono")
	g.stage="return";g.player_pos=g.entry;frame(Vector2.ZERO,false,true)
	var body:Dictionary=g.enemies[0];body.hp=0
	g.add_corpse(body,"Preservado","Comum",false)
	g._crew_route=1;g.crew_pos=body.pos
	for i in 90*4:g.advance_crew(DT)
	check(g.events.size()==1,"fixture aborto criou confirmação")
	var before:Dictionary=g.stock.duplicate()
	var count:int=g.completed_runs
	g.reset()
	check(g.zone=="guilda" and g.stock==before and g.completed_runs==count and g.last_run_events.is_empty(),"abandono creditou")
	g.close_incursion();check(g.stock==before,"abandono liquidou repetição")
	check(enter_from_guild(true),"reentrada depois abandono")
	g.player_hp=0;frame(Vector2.ZERO,false)
	check(g.zone=="guilda" and g.stock==before and g.last_run_events.is_empty(),"morte antes do chefe creditou")
	# Timeout e derrota do jogador pós-confirmação depositam apenas confirmados.
	for by_timeout in [true,false]:
		check(enter_from_guild(false),"entrada para fechamento")
		g.stage="return";g.player_pos=g.entry;frame(Vector2.ZERO,false,true)
		var dead_body:Dictionary=g.enemies[0];dead_body.hp=0
		g.add_corpse(dead_body,"Preservado","Raro",false)
		var next_body:Dictionary=g.enemies[1];next_body.hp=0
		g.add_corpse(next_body,"Preservado","Incomum",false)
		g._crew_route=1;g.crew_pos=dead_body.pos
		for i in 90*4:g.advance_crew(DT)
		check(g.events.size()==1,"uma confirmação antes de encerramento")
		var saved:Dictionary=g.stock.duplicate()
		if by_timeout:g.remaining=.001
		else:g.player_hp=0
		frame(Vector2.ZERO,false)
		check(g.zone=="guilda" and g.stock.Raro==saved.Raro+1 and g.stock.Incomum==saved.Incomum and g.last_run_events.size()==1,"fechamento perdeu/duplicou confirmado")
		g.close_incursion();check(g.stock.Raro==saved.Raro+1,"fechamento repetido alterou saldo")
	print("CASOS GODOT: morte, timeout, entrega parcial, abandono sem depósito e reentrada")
func run()->void:
	g=load("res://main.tscn").instantiate()
	root.add_child(g)
	await process_frame
	if route(false):route(true)
	checks()
	print("GODOT TEST ", "FALHOU" if failed else "OK")
	quit(1 if failed else 0)
