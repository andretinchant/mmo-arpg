extends Node3D
## Visual autoral de protótipo: nós editáveis, malhas orgânicas parametrizadas.
## Somente apresenta estado do jogo; jamais altera regras, HP, drops ou posições.
var game
var floors: Array[Node3D] = []
var actors: Dictionary = {}
var corpses: Dictionary = {}
var mats: Dictionary = {}
var player: Node3D
var crew: Node3D
var doors: Array[Node3D] = []
var tentacle_icon: Texture2D
var ui_keys: Label
var cam: Camera3D
var target_ring: Node3D
var ui_title: Label
var hud_layer: CanvasLayer
var zone_active := true
var ui_hint: Label
var ui_stats: Label
var ui_results: Label
var card_box: VBoxContainer
var last_card_signature := ""
var last_floor := -1
var last_run := -1
var clock := 0.0
var nodes_ready := false
const GOLD := Color("#f6ba55")
const TEAL := Color("#46d7cf")
const IVORY := Color("#e5d4b0")
const INK := Color("#0d1a23")
const SKIN := Color("#824e42")
const CORAL := Color("#c45a47")
const STEEL := Color("#3e4c58")

func _ready() -> void:
	if game == null:
		return
	_build_world()
	_build_hud()
	nodes_ready = true

func _mat(c: Color, metal := 0.0, rough := 0.66, emit := 0.0) -> StandardMaterial3D:
	var key := str(c) + str(metal) + str(rough) + str(emit)
	if mats.has(key):
		return mats[key]
	var m := StandardMaterial3D.new()
	m.albedo_color = c
	m.metallic = metal
	m.roughness = rough
	if emit > 0:
		m.emission_enabled = true
		m.emission = c
		m.emission_energy_multiplier = emit
	mats[key] = m
	return m

func _group(parent: Node3D, pos := Vector3.ZERO, label := "") -> Node3D:
	var n := Node3D.new()
	if not label.is_empty():
		n.name = label
	parent.add_child(n)
	n.position = pos
	return n

func _mesh(parent: Node3D, shape: Mesh, pos: Vector3, m: Material, scale_value := Vector3.ONE) -> MeshInstance3D:
	var n := MeshInstance3D.new()
	n.mesh = shape
	n.material_override = m
	parent.add_child(n)
	n.position = pos
	n.scale = scale_value
	return n

func _box(parent: Node3D, pos: Vector3, size: Vector3, c: Color, metal := 0.0, emit := 0.0) -> MeshInstance3D:
	var shape := BoxMesh.new()
	shape.size = size
	return _mesh(parent,shape,pos,_mat(c,metal,0.65,emit))

func _ball(parent: Node3D, pos: Vector3, size: Vector3, c: Color, metal := 0.0, emit := 0.0) -> MeshInstance3D:
	var shape := SphereMesh.new()
	shape.radius = 0.5
	shape.height = 1.0
	shape.radial_segments = 16
	shape.rings = 8
	return _mesh(parent,shape,pos,_mat(c,metal,0.65,emit),size)

func _ring(parent: Node3D, radius: float, width: float, pos: Vector3, c: Color, emit := 0.0) -> MeshInstance3D:
	var shape := TorusMesh.new()
	shape.inner_radius = maxf(0.01,radius-width)
	shape.outer_radius = radius
	shape.rings = 32
	shape.ring_segments = 8
	return _mesh(parent,shape,pos,_mat(c,0.35,0.4,emit))

# Swept tapering tubes: smooth organic tentacles, coral and pipes; each editable mesh.
func _tube(parent: Node3D, points: PackedVector3Array, radii: PackedFloat32Array, c: Color, metal := 0.0) -> MeshInstance3D:
	var vertices := PackedVector3Array()
	var ix := PackedInt32Array()
	const SIDES := 10
	for i in range(points.size()):
		var tangent := (points[mini(i+1,points.size()-1)]-points[maxi(0,i-1)]).normalized()
		var ref := Vector3.UP if absf(tangent.dot(Vector3.UP)) < 0.95 else Vector3.RIGHT
		var u := tangent.cross(ref).normalized()
		var v := u.cross(tangent).normalized()
		for j in range(SIDES):
			var a := TAU*float(j)/SIDES
			vertices.append(points[i]+(u*cos(a)+v*sin(a))*radii[i])
	for i in range(points.size()-1):
		for j in range(SIDES):
			var a := i*SIDES+j
			var b := i*SIDES+(j+1)%SIDES
			ix.append_array(PackedInt32Array([a,b,a+SIDES,b,b+SIDES,a+SIDES]))
	var arr := []
	arr.resize(Mesh.ARRAY_MAX)
	arr[Mesh.ARRAY_VERTEX]=vertices
	arr[Mesh.ARRAY_INDEX]=ix
	var raw := ArrayMesh.new()
	raw.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arr)
	var st := SurfaceTool.new()
	st.create_from(raw,0)
	st.generate_normals()
	var material := _mat(c,metal).duplicate() as StandardMaterial3D
	material.cull_mode = BaseMaterial3D.CULL_DISABLED
	return _mesh(parent,st.commit(),Vector3.ZERO,material)

# Ruffled nacre shells, not spheres: irregular overlapping scalloped layers.
func _shell(parent: Node3D, pos: Vector3, radius: float, c := IVORY) -> MeshInstance3D:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const RADIAL := 5
	const ARC := 32
	for i in range(RADIAL):
		for j in range(ARC):
			var p := _shell_p(float(i)/RADIAL,TAU*float(j)/ARC,radius)
			var q := _shell_p(float(i+1)/RADIAL,TAU*float(j)/ARC,radius)
			var r := _shell_p(float(i+1)/RADIAL,TAU*float(j+1)/ARC,radius)
			var s := _shell_p(float(i)/RADIAL,TAU*float(j+1)/ARC,radius)
			for pt in [p,q,r,p,r,s]:
				st.add_vertex(pt)
	st.generate_normals()
	var material := _mat(c,0.15,0.38).duplicate() as StandardMaterial3D
	material.cull_mode=BaseMaterial3D.CULL_DISABLED
	return _mesh(parent,st.commit(),pos,material)

func _shell_p(t: float,a: float,r: float) -> Vector3:
	var scallop := 1.0 + 0.105*cos(8*a)*t + 0.065*sin(3*a)
	return Vector3(cos(a)*r*t*scallop,(0.21*sin(t*PI)+0.07*t*cos(8*a))*r,sin(a)*r*t*scallop*0.75)

func _world(p: Vector2, floor_num: int, rise := 0.0) -> Vector3:
	return Vector3(p.x,6.0*floor_num+rise,p.y)

func _label(parent: Node3D, pos: Vector3, title: String, color: Color, font_size := 32) -> Label3D:
	var l := Label3D.new()
	parent.add_child(l)
	l.position=pos
	l.text=title
	l.modulate=color
	l.font_size=font_size
	l.outline_size=8
	l.pixel_size=0.009
	l.billboard=BaseMaterial3D.BILLBOARD_ENABLED
	l.no_depth_test=true
	return l

func _build_world() -> void:
	var environment := WorldEnvironment.new()
	var env := Environment.new()
	env.background_mode=Environment.BG_COLOR
	env.background_color=Color("#122d3b")
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("#d2c3ae")
	env.ambient_light_energy=0.65
	env.tonemap_mode=Environment.TONE_MAPPER_FILMIC
	add_child(environment)
	environment.environment=env
	var sun := DirectionalLight3D.new()
	add_child(sun)
	sun.rotation_degrees=Vector3(-56,-32,0)
	sun.light_color=Color("#ffe3ba")
	sun.light_energy=1.45
	sun.shadow_enabled=true
	var fill := DirectionalLight3D.new()
	add_child(fill)
	fill.rotation_degrees=Vector3(-40,145,0)
	fill.light_color=Color("#90c8df")
	fill.light_energy=0.55
	cam=Camera3D.new()
	add_child(cam)
	cam.projection=Camera3D.PROJECTION_ORTHOGONAL
	cam.size=21.0
	cam.far=130.0
	cam.current=true
	for i in range(3):
		floors.append(_group(self,Vector3.ZERO,"Piso%d"%i))
	# Água baixa, ondulações e estruturas sobrepostas.
	_box(self,Vector3(24,-0.95,14),Vector3(78,0.2,58),Color("#125c63"),0.25)
	var rng := RandomNumberGenerator.new()
	rng.seed=4702
	for i in range(85):
		var p := Vector3(rng.randf_range(-8,56),-0.82,rng.randf_range(-7,35))
		var ripple := _ring(self,rng.randf_range(0.35,1.7),0.032,p,Color("#318887"))
		ripple.scale.z=0.65
	for d in game.decks:
		var r: Rect2=d.rect
		var floor_num: int=d.floor
		_deck(r,floor_num)
	# Projetado a partir dos destinos reais: sinalização, não obstáculos falsos.
	_station(game.east,0,"ELEVADOR",TEAL)
	_station(game.east,1,"ELEVADOR",TEAL)
	_station(game.west,0,"ELEVADOR",TEAL)
	_station(game.west,2,"ELEVADOR",TEAL)
	_station(game.coil,1,"INDUTOR",TEAL)
	_station(game.seal,2,"ECLUSA",GOLD)
	_station(game.entry,0,"EQUIPE",GOLD)
	# A porta física do ensaio é apenas visual, as folhas se afastam ao despachar.
	for side in [-1,1]:
		var post := _group(floors[0],Vector3(0,0,game.entry.y+side*1.35))
		_box(post,Vector3(0,.85,0),Vector3(.38,1.7,.38),STEEL,.5)
		_box(post,Vector3(0,1.65,0),Vector3(.46,.16,.46),TEAL,.35,.8)
		var leaf := _group(floors[0])
		_box(leaf,Vector3(0,.6,0),Vector3(.18,1.2,1.18),STEEL,.4)
		_box(leaf,Vector3(0,1.12,0),Vector3(.23,.13,1.22),GOLD,.5,.45)
		doors.append(leaf)
	_station(game.exit_point,0,"SAÍDA",TEAL)
	player=_human(self,CORAL,false)
	crew=_human(self,IVORY,true)
	target_ring=_group(self)
	_ring(target_ring,0.65,0.10,Vector3(0,0.065,0),GOLD,1.0)

func _deck(r: Rect2, f: int) -> void:
	var parent := floors[f]
	var z := float(f)*6.0
	var center := r.get_center()
	_box(parent,_world(center,f,-0.34),Vector3(r.size.x,0.68,r.size.y),Color("#27383f"),0.25)
	# Paving panels: warm highlights and black seam lines; map bounds unchanged.
	var nx := maxi(1,ceili(r.size.x/2.7))
	var ny := maxi(1,ceili(r.size.y/2.6))
	for i in range(nx):
		for j in range(ny):
			var w := r.size.x/nx
			var h := r.size.y/ny
			var c := Color("#676b70").lerp(Color("#9d8f79"),float((i*13+j*7)%5)/8.0)
			_box(parent,Vector3(r.position.x+(i+0.5)*w,z-0.045,r.position.y+(j+0.5)*h),Vector3(w-0.045,0.09,h-0.045),c,0.13)
	# Bronze margins and amber beacons avoid the interior traversable lane.
	for sign_value in [-1,1]:
		var zz := center.y+float(sign_value)*(r.size.y/2-0.13)
		_box(parent,Vector3(center.x,z+0.06,zz),Vector3(r.size.x,0.12,0.13),Color("#ad8b55"),0.65)
		for i in range(1,nx,2):
			var x := r.position.x+float(i)*r.size.x/nx
			var p := Vector3(x,z,zz+float(sign_value)*0.45)
			_lamp(parent,p)
			if i%4==1:
				_shell_stack(parent,p+Vector3(0,-0.1,float(sign_value)*0.85),0.70)
	# Embedded technical strips and edge pipes form a coherent port, no collisions.
	var pipe_a := Vector3(r.position.x,z-0.2,r.position.y-0.23)
	var pipe_b := Vector3(r.end.x,z-0.2,r.position.y-0.23)
	_tube(parent,PackedVector3Array([pipe_a,pipe_b]),PackedFloat32Array([0.10,0.10]),Color("#22323a"),0.6)
	for i in range(1,nx):
		_box(parent,Vector3(r.position.x+i*r.size.x/nx,z+0.025,r.position.y+0.45),Vector3(0.9,0.04,0.07),TEAL,0.2,0.85)
	if f>0:
		for x in [r.position.x+0.45,r.end.x-0.45]:
			for zz in [r.position.y+0.55,r.end.y-0.55]:
				_box(parent,Vector3(x,z-2.6,zz),Vector3(0.7,4.6,0.7),Color("#38464b"),0.45)

func _lamp(parent: Node3D,p: Vector3) -> void:
	_box(parent,p+Vector3(0,0.23,0),Vector3(0.38,0.46,0.38),STEEL,0.65)
	_box(parent,p+Vector3(0,0.53,0),Vector3(0.24,0.24,0.24),GOLD,0.4,1.7)
	_box(parent,p+Vector3(0,0.69,0),Vector3(0.36,0.08,0.36),Color("#514330"),0.6)

func _shell_stack(parent: Node3D,p: Vector3,r: float) -> void:
	var n := _group(parent,p)
	_ball(n,Vector3(0,0.22,0),Vector3(r,0.45,r),Color("#705d47"))
	_shell(n,Vector3(0,0.42,0),r,IVORY)
	_shell(n,Vector3(0.12,0.68,0.05),r*0.72,Color("#c9c0a9"))
	_shell(n,Vector3(-0.05,0.91,0.05),r*0.48,IVORY)
	_ball(n,Vector3(0,0.42,r*0.46),Vector3(0.21,0.23,0.09),GOLD,0.2,1.0)
	for i in range(3):
		var a := 2.0*i
		var v := Vector3(cos(a)*r*0.33,0,sin(a)*r*0.33)
		_tube(n,PackedVector3Array([v,v+Vector3(-0.12,0.55,0),v+Vector3(0.13,r*1.6,0.1)]),PackedFloat32Array([0.09,0.056,0.012]),CORAL)

func _station(p: Vector2,f: int,title: String,tint: Color) -> void:
	var n := _group(floors[f],_world(p,f))
	_ring(n,0.78,0.12,Vector3(0,0.065,0),tint,0.6)
	_ring(n,0.52,0.045,Vector3(0,0.07,0),Color("#ddad6e"))
	_label(n,Vector3(0,0.85,0),title,tint,27)

func _human(parent: Node3D,cloth: Color,is_crew: bool) -> Node3D:
	var n := _group(parent)
	_ring(n,0.42,0.055,Vector3(0,0.04,0),TEAL if not is_crew else GOLD,0.4)
	# Sculptural silhouette and layers; cloth/armor are editable placeholders.
	for side in [-1,1]:
		var x := float(side)*0.17
		_ball(n,Vector3(x,0.25,0.02),Vector3(0.27,0.48,0.30),STEEL,0.4)
		_ball(n,Vector3(x,0.085,-0.08),Vector3(0.32,0.18,0.41),Color("#292c2d"))
	_ball(n,Vector3(0,0.71,0.03),Vector3(0.75,0.75,0.48),Color("#48505a"),0.4)
	_ball(n,Vector3(0,1.16,0),Vector3(0.41,0.47,0.40),Color("#bf876e"))
	_ball(n,Vector3(0,1.32,0.06),Vector3(0.45,0.28,0.39),IVORY)
	for side in [-1,1]:
		var x := float(side)*0.40
		_ball(n,Vector3(x,0.85,0),Vector3(0.38,0.40,0.38),STEEL,0.3)
		_ball(n,Vector3(x*1.14,0.58,-0.04),Vector3(0.19,0.50,0.22),Color("#6b726f"),0.3)
	_box(n,Vector3(0,0.60,-0.25),Vector3(0.36,0.12,0.08),GOLD,0.6,0.7)
	# Fabric panel follows back, not a solid cube.
	var cloth_mesh := _shell(n,Vector3(0,0.70,0.26),0.55,cloth)
	cloth_mesh.rotation_degrees=Vector3(90,0,0)
	if not is_crew:
		var blade := _box(n,Vector3(0.54,0.57,-0.62),Vector3(0.14,0.12,1.1),IVORY,0.6)
		blade.rotation_degrees.y=-18
		_box(n,Vector3(0.54,0.63,-0.12),Vector3(0.28,0.11,0.12),GOLD,0.6)
	else:
		_ball(n,Vector3(0,0.75,0.30),Vector3(0.47,0.51,0.28),Color("#ad7846"))
	return n

func _octopus(parent: Node3D,boss: bool,dead := false) -> Node3D:
	var n := _group(parent)
	var palette := Color("#65423d") if dead else SKIN
	# Raised torso / tapering head, overlapping mineral shell shoulders.
	_ball(n,Vector3(0,0.72,0.10),Vector3(0.86,0.94,0.72),palette)
	_ball(n,Vector3(0,1.23,0.08),Vector3(0.66,0.78,0.64),CORAL.darkened(0.16 if dead else 0.0))
	_shell(n,Vector3(0,1.51,0.1),0.40,IVORY)
	# Eye faces -Z, sits in dark socket with amber iris.
	for side in [-1,1]:
		var x := float(side)*0.15
		_ball(n,Vector3(x,1.28,-0.215),Vector3(0.23,0.175,0.12),Color("#342925"))
		_ball(n,Vector3(x,1.27,-0.27),Vector3(0.115,0.105,0.055),GOLD,0.2,0.22)
		_ball(n,Vector3(x,1.27,-0.299),Vector3(0.035,0.075,0.022),INK)
	for side in [-1,1]:
		var x := float(side)
		for k in range(3):
			var plate := _shell(n,Vector3(x*(0.43+0.05*k),1.02-k*0.13,0.08),0.35-k*0.045,IVORY.darkened(k*0.10))
			plate.rotation_degrees.z=x*(20+9*k)
	# Eight distinctly curved appendages; two raised arm/tentacle silhouettes.
	for i in range(8):
		var a := TAU*float(i)/8.0
		var outward := Vector3(cos(a),0,sin(a))
		var side := Vector3(-sin(a),0,cos(a))
		var raised := i==3 or i==5
		var p0 := outward*0.22+Vector3(0,0.61,0)
		var p1 := outward*0.52+Vector3(0,0.35 if not raised else 0.89,0)
		var p2 := outward*0.86+side*0.13+Vector3(0,0.13 if not raised else 0.77,0)
		var p3 := outward*1.02+side*0.31+Vector3(0,0.13 if not raised else 0.63,0)
		_tube(n,PackedVector3Array([p0,p1,p2,p3]),PackedFloat32Array([0.19,0.14,0.085,0.02]),palette)
		for k in range(3):
			var u := lerpf(0.15,0.8,float(k)/2)
			var p := p1.lerp(p2,u)-Vector3(0,0.08,0)
			_ring(n,0.081-u*0.03,0.022,p,IVORY.darkened(0.25))
	# Antagonistic silhouette with trident; visual only.
	_tube(n,PackedVector3Array([Vector3(-0.74,0.68,-0.5),Vector3(-0.74,0.70,-1.7)]),PackedFloat32Array([0.045,0.045]),Color("#6c533c"),0.5)
	for side in [-1,0,1]:
		_tube(n,PackedVector3Array([Vector3(-0.74,0.70,-1.55),Vector3(-0.74+side*0.15,0.70,-1.79),Vector3(-0.74+side*0.15,0.70,-2.02)]),PackedFloat32Array([0.055,0.037,0.006]),IVORY,0.55)
	if boss:
		n.scale=Vector3.ONE*1.55
	if dead:
		n.rotation_degrees.z=74
		n.position.y=0.15
	return n

func _face(n: Node3D,v: Vector2) -> void:
	if v.length_squared()>0.001:
		n.rotation.y=atan2(-v.x,-v.y)

func _build_actor(info: Dictionary) -> Node3D:
	var n := _group(self)
	var model := _octopus(n,bool(info.get("boss",false)))
	model.name="Modelo"
	var ring := _ring(n,1.07 if bool(info.get("boss",false)) else 0.71,0.065,Vector3(0,0.04,0),CORAL,0.4)
	ring.name="Alerta"
	var line := _box(n,Vector3(0,0.07,0),Vector3(1.7,0.045,1.0),Color("#d97b3f"),0.0,0.8)
	line.name="Linha"
	line.visible=false
	var impact := _ring(n,1.55,0.12,Vector3(0,0.07,0),CORAL,1.0)
	impact.name="Impacto"
	impact.visible=false
	var title := _label(n,Vector3(0,2.3 if bool(info.get("boss",false)) else 1.8,0),"",IVORY,28)
	title.name="Estado"
	return n

func _rarity_color(rarity: String) -> Color:
	return {"Comum":Color("#c7d0d0"),"Incomum":Color("#6dd58b"),"Raro":Color("#62b6ff")}.get(rarity,IVORY)

func set_zone_active(active:bool)->void:
	zone_active=active
	visible=active
	if is_instance_valid(hud_layer):hud_layer.visible=active
	if active and is_instance_valid(cam):
		cam.current=true
		last_floor=-1
	set_process(active)

func _process(dt: float) -> void:
	if not zone_active or not nodes_ready or not is_instance_valid(game):
		return
	clock += dt
	var pf: int=game.player_floor
	if pf!=last_floor:
		for i in range(floors.size()):
			floors[i].visible = i<=pf
		last_floor=pf
	player.position=Vector3(game.player_pos.x,game.player_height,game.player_pos.y)
	_face(player,game.player_dir)
	var camera_target := player.position+Vector3(0,18,13)
	if cam.position.length_squared()<0.001:
		cam.position=camera_target
	else:
		cam.position=cam.position.lerp(camera_target,1.0-exp(-dt*9.0))
	cam.look_at(cam.position-Vector3(0,18,13),Vector3.UP)
	target_ring.position=_world(game.goal,pf)
	target_ring.visible=game.stage!="closed"
	target_ring.scale=Vector3.ONE*(1.0+sin(clock*3.0)*0.08)
	var open:bool=game.stage=="extraction" or game.stage=="closed"
	for i in doors.size():
		doors[i].position=Vector3(0,0,game.entry.y+(-1 if i==0 else 1)*(1.35 if open else .60))
	crew.visible=game.stage in ["return","extraction","closed"] and game.crew_floor<=pf
	crew.position=Vector3(game.crew_pos.x,game.crew_height,game.crew_pos.y)
	var crew_dead: bool=game.crew_status=="dead"
	crew.rotation_degrees.z=65.0 if crew_dead else 0.0
	var seen := {}
	var list: Array=game.enemies.duplicate()
	if not game.threat.is_empty():
		list.append(game.threat)
	for info in list:
		var id: String=str(info.get("id","threat"))
		seen[id]=true
		if not actors.has(id):
			actors[id]=_build_actor(info)
		var n: Node3D=actors[id]
		var floor_num: int=info.floor
		var hp: int=int(info.hp)
		n.visible=hp>0 and floor_num<=pf
		n.position=_world(info.pos,floor_num)
		var model: Node3D=n.get_node("Modelo")
		_face(model,info.get("dir",Vector2.DOWN))
		var phase: String=str(info.get("phase","approach"))
		model.position.y=0.035*sin(clock*5.0) if phase=="approach" and not game.paused else 0.0
		var ring: MeshInstance3D=n.get_node("Alerta")
		ring.material_override=_mat(TEAL if phase=="recover" else GOLD if phase=="guard" else CORAL,0.05,0.65,0.8)
		var marker: Label3D=n.get_node("Estado")
		var state_name: String={"guard":"GUARDA","tell":"ATAQUE!","recover":"VULNERÁVEL"}.get(phase,"CHEFE" if bool(info.get("boss",false)) else "GUARDIÃO")
		marker.text="%s  %d/%d"%[state_name,hp,int(info.max_hp)]
		marker.modulate=TEAL if phase=="recover" else GOLD if phase=="guard" else IVORY
		var line: MeshInstance3D=n.get_node("Linha")
		var is_line: bool=bool(info.get("boss",false)) or int(info.get("id",-1))==0
		line.visible=phase=="tell" and is_line
		var impact: MeshInstance3D=n.get_node("Impacto")
		impact.visible=phase=="tell" and not is_line
		if line.visible:
			var vec: Vector2=info.get("dir",Vector2.RIGHT)*8.0
			line.rotation.y=atan2(vec.x,vec.y)
			line.position=Vector3(vec.x/2,0.085,vec.y/2)
			line.scale.z=vec.length()
		if impact.visible:
			var offset: Vector2=info.get("aim",info.pos)-info.pos
			impact.position=Vector3(offset.x,0.085,offset.y)
	for id in actors.keys():
		if not seen.has(id):
			actors[id].queue_free()
			actors.erase(id)
	_sync_corpses(pf)
	_update_hud()

func _sync_corpses(pf: int) -> void:
	var seen := {}
	for data in game.corpses:
		var id: String=str(data.id)
		seen[id]=true
		if not corpses.has(id):
			var n := _group(self)
			_octopus(n,false,true)
			var label := _label(n,Vector3(0,0.74,0),"",IVORY,25)
			label.name="Info"
			corpses[id]=n
		var n: Node3D=corpses[id]
		n.position=_world(data.pos,data.floor)
		n.visible=data.floor<=pf
		var marker: Label3D=n.get_node("Info")
		var state: String=str(data.state)
		var condition: String=str(data.condition)
		var rarity: String=str(data.rarity)
		marker.visible=game.stage=="return" or game.stage=="extraction"
		var reason:String=condition
		if condition=="Irrecuperável": reason="NÃO APROVEITÁVEL"
		elif condition=="Danificado" and game.habilidade=="Novato": reason="REQUER EXPERIENTE"
		marker.text=("%s • %s"%[rarity,reason]) if state=="available" else ("RECOLHIDO" if state=="collected" else "COLETA")
		marker.modulate=_rarity_color(rarity) if state!="collected" else Color("#96b9b8")
	for id in corpses.keys():
		if not seen.has(id):
			corpses[id].queue_free()
			corpses.erase(id)

func _panel(color := Color("#172630e8"),border := Color("#576b71")) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color=color
	style.border_color=border
	style.set_border_width_all(2)
	style.set_corner_radius_all(7)
	style.content_margin_left=12
	style.content_margin_right=12
	style.content_margin_top=8
	style.content_margin_bottom=8
	return style

func _hud_label(parent: Control, size_value: int, color: Color) -> Label:
	var l := Label.new()
	parent.add_child(l)
	l.add_theme_font_size_override("font_size",size_value)
	l.add_theme_color_override("font_color",color)
	l.mouse_filter=Control.MOUSE_FILTER_IGNORE
	return l

func _build_hud() -> void:
	var layer := CanvasLayer.new()
	hud_layer=layer
	add_child(layer)
	var root := Control.new()
	layer.add_child(root)
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var top := PanelContainer.new()
	root.add_child(top)
	top.set_anchors_and_offsets_preset(Control.PRESET_TOP_WIDE)
	top.offset_left=20
	top.offset_right=-20
	top.offset_top=14
	top.mouse_filter=Control.MOUSE_FILTER_IGNORE
	top.add_theme_stylebox_override("panel",_panel())
	var vb := VBoxContainer.new()
	top.add_child(vb)
	vb.mouse_filter=Control.MOUSE_FILTER_IGNORE
	ui_title=_hud_label(vb,21,GOLD)
	ui_stats=_hud_label(vb,16,TEAL)
	ui_hint=_hud_label(vb,16,IVORY)
	ui_hint.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	var right := PanelContainer.new()
	root.add_child(right)
	right.set_anchors_and_offsets_preset(Control.PRESET_TOP_RIGHT)
	right.offset_left=-310
	right.offset_right=-20
	right.offset_top=130
	right.mouse_filter=Control.MOUSE_FILTER_IGNORE
	right.add_theme_stylebox_override("panel",_panel())
	var list := VBoxContainer.new()
	right.add_child(list)
	list.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var title := _hud_label(list,17,GOLD)
	title.text="RECURSOS CONFIRMADOS"
	card_box=VBoxContainer.new()
	list.add_child(card_box)
	card_box.mouse_filter=Control.MOUSE_FILTER_IGNORE
	ui_results=_hud_label(list,15,IVORY)
	ui_results.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	var bottom := PanelContainer.new()
	root.add_child(bottom)
	bottom.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_WIDE)
	bottom.offset_top=-52
	bottom.offset_bottom=-10
	bottom.offset_left=20
	bottom.offset_right=-20
	bottom.mouse_filter=Control.MOUSE_FILTER_IGNORE
	bottom.add_theme_stylebox_override("panel",_panel())
	ui_keys = _hud_label(bottom,15,IVORY)
	ui_keys.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
	ui_keys.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	# Pictograma original monocromático com curva e ventosas; sem recurso externo.
	var img := Image.new()
	var svg := '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64"><path d="M14 49 C4 22 15 8 36 12 C55 16 58 32 44 43 C33 51 24 42 29 35" fill="none" stroke="#ffffff" stroke-width="9" stroke-linecap="round"/><g fill="#b7d4d1"><circle cx="14" cy="31" r="2.5"/><circle cx="19" cy="21" r="2.5"/><circle cx="29" cy="16" r="2.5"/><circle cx="39" cy="19" r="2.5"/><circle cx="48" cy="29" r="2.5"/></g></svg>'
	if img.load_svg_from_string(svg)==OK:
		tentacle_icon=ImageTexture.create_from_image(img)

func _update_hud() -> void:
	var stage: String=game.stage
	ui_keys.text="WASD / setas Movimento  •  J / clique Ataque  •  E Interagir  •  Espaço / Q / F Habilidades  •  R Abandonar sem depósito  •  P Pausa"
	if stage=="return": ui_keys.text+="  •  C troca coletor na porta"
	var status_name: String={"combat":"INCURSÃO","return":"RETORNO","extraction":"EXTRAÇÃO PROTEGIDA","closed":"ENCERRADA"}.get(stage,stage)
	ui_title.text="CAIS DE ÂMBAR  /  %s  •  ANDAR %d%s"%[status_name,game.player_floor+1,"  |  PAUSA" if game.paused else ""]
	ui_stats.text="VIDA %d  •  COLETOR %s / %d HP  •  %s  •  Janela %.0fs  •  Carcaças %d/%d"%[int(game.player_hp),str(game.crew_status),int(game.crew_hp),str(game.habilidade),maxf(0.0,float(game.remaining)),int(game.respawn_count),int(game.respawn_limit)]
	ui_hint.text=str(game.hint)+"  "+str(game.status)
	var counts := []
	for r in ["Comum","Incomum","Raro"]:
		counts.append("%s %d / saldo %d"%[r,int(game.confirmed.get(r,0)),int(game.stock.get(r,0))])
	ui_results.text=("Confirmado nesta incursão / saldo depositado" if stage!="closed" else "Retorno liquidado / saldo local")+"\n"+"\n".join(counts)
	if int(game.run_id)!=last_run:
		last_run=game.run_id
		last_card_signature=""
	var signature: String=str(game.events)
	if signature==last_card_signature:
		return
	last_card_signature=signature
	for child in card_box.get_children():
		card_box.remove_child(child)
		child.queue_free()
	var events: Array=game.events
	if events.is_empty():
		var no_items := _hud_label(card_box,14,Color("#a6b6b8"))
		no_items.text="Aguardando coleta validada."
	for i in range(maxi(0,events.size()-3),events.size()):
		var item: Dictionary=events[i]
		var rarity: String=str(item.get("rarity","Comum"))
		var color := _rarity_color(rarity)
		var panel := PanelContainer.new()
		card_box.add_child(panel)
		panel.mouse_filter=Control.MOUSE_FILTER_IGNORE
		panel.add_theme_stylebox_override("panel",_panel(Color("#243740"),color))
		var content := HBoxContainer.new()
		panel.add_child(content)
		content.mouse_filter=Control.MOUSE_FILTER_IGNORE
		if tentacle_icon:
			var icon := TextureRect.new()
			content.add_child(icon)
			icon.texture=tentacle_icon
			icon.custom_minimum_size=Vector2(38,38)
			icon.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
			icon.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_CENTERED
			icon.modulate=color
			icon.mouse_filter=Control.MOUSE_FILTER_IGNORE
		var rows := VBoxContainer.new()
		content.add_child(rows)
		rows.mouse_filter=Control.MOUSE_FILTER_IGNORE
		var name_label := _hud_label(rows,17,color)
		name_label.text="+%d  %s"%[int(item.get("qty",1)),str(item.get("name","Tentáculo"))]
		var rar := _hud_label(rows,14,color)
		rar.text=rarity+"  •  CONFIRMADO"
