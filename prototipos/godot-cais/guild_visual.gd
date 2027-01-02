extends Node3D
## Apresentação da sede pessoal. Não altera estado, não cria itens, contratos ou produção.
var game
var active := false
var camera: Camera3D
var canvas: CanvasLayer
var avatar: Node3D
var sash: MeshInstance3D
var title: Label
var prompt_label: Label
var inventory_label: Label
var result_label: Label
var notice_label: Label
var selection_label: Label3D
var cards: VBoxContainer
var signature := ""
var mats: Dictionary = {}
var ready_visual := false
const INK := Color("#13242b")
const STONE := Color("#77786e")
const STEEL := Color("#445762")
const WOOD := Color("#866546")
const BRONZE := Color("#a98952")
const GOLD := Color("#f6ba55")
const TEAL := Color("#55ddcc")
const IVORY := Color("#e5d4b0")
const CORAL := Color("#bd5e45")

func _ready() -> void:
	if game == null:
		return
	_build_room()
	_build_hud()
	ready_visual=true
	set_zone_active(game.zone=="guilda")

func set_zone_active(is_active: bool) -> void:
	active=is_active
	visible=active
	if is_instance_valid(canvas):
		canvas.visible=active
	if is_instance_valid(camera):
		camera.current=active
	if active and ready_visual:
		signature=""
		_update_view(0.0)

func _mat(c: Color,metal := 0.0,rough := 0.65,emission := 0.0) -> StandardMaterial3D:
	var k := str(c)+"/"+str(metal)+"/"+str(rough)+"/"+str(emission)
	if mats.has(k):
		return mats[k]
	var m := StandardMaterial3D.new()
	m.albedo_color=c
	m.metallic=metal
	m.roughness=rough
	if emission>0:
		m.emission_enabled=true
		m.emission=c
		m.emission_energy_multiplier=emission
	mats[k]=m
	return m

func _group(parent: Node3D,p := Vector3.ZERO,n := "") -> Node3D:
	var g := Node3D.new()
	if not n.is_empty():
		g.name=n
	parent.add_child(g)
	g.position=p
	return g

func _mesh(parent: Node3D,mesh: Mesh,p: Vector3,c: Color,metal := 0.0,emit := 0.0) -> MeshInstance3D:
	var n := MeshInstance3D.new()
	n.mesh=mesh
	n.material_override=_mat(c,metal,0.6,emit)
	parent.add_child(n)
	n.position=p
	return n

func _box(parent: Node3D,p: Vector3,size: Vector3,c: Color,metal := 0.0,emit := 0.0) -> MeshInstance3D:
	var b := BoxMesh.new()
	b.size=size
	return _mesh(parent,b,p,c,metal,emit)

func _sphere(parent: Node3D,p: Vector3,size: Vector3,c: Color,metal := 0.0,emit := 0.0) -> MeshInstance3D:
	var s := SphereMesh.new()
	s.radius=0.5
	s.height=1
	s.radial_segments=16
	s.rings=8
	var node := _mesh(parent,s,p,c,metal,emit)
	node.scale=size
	return node

func _cylinder(parent: Node3D,p: Vector3,radius: float,height: float,c: Color,metal := 0.0,emit := 0.0) -> MeshInstance3D:
	var s := CylinderMesh.new()
	s.top_radius=radius
	s.bottom_radius=radius
	s.height=height
	s.radial_segments=20
	return _mesh(parent,s,p,c,metal,emit)

func _ring(parent: Node3D,p: Vector3,radius: float,width: float,c: Color,emit := 0.0) -> MeshInstance3D:
	var s := TorusMesh.new()
	s.inner_radius=maxf(0.01,radius-width)
	s.outer_radius=radius
	s.rings=32
	s.ring_segments=8
	return _mesh(parent,s,p,c,0.45,emit)

func _beam(parent: Node3D,a: Vector3,b: Vector3,width: float,c: Color,metal := 0.0) -> MeshInstance3D:
	var delta := b-a
	var n := _box(parent,(a+b)/2.0,Vector3(width,width,delta.length()),c,metal)
	if delta.length_squared()>0.001:
		n.look_at(n.global_position+delta,Vector3.UP if absf(delta.normalized().dot(Vector3.UP))<0.95 else Vector3.RIGHT)
	return n

func _label3(parent: Node3D,p: Vector3,s: String,c: Color,size := 33) -> Label3D:
	var l := Label3D.new()
	parent.add_child(l)
	l.position=p
	l.text=s
	l.modulate=c
	l.font_size=size
	l.outline_size=8
	l.pixel_size=0.009
	l.billboard=BaseMaterial3D.BILLBOARD_ENABLED
	l.no_depth_test=true
	return l

func _point(p: Vector2,y := 0.0) -> Vector3:
	return Vector3(p.x,y,p.y)

func _build_room() -> void:
	var room := _group(self,Vector3.ZERO,"Sede")
	var r: Rect2=game.guild_bounds
	_box(room,_point(r.get_center(),-0.32),Vector3(r.size.x+0.35,0.64,r.size.y+0.35),INK,0.25)
	# Pavimento quadriculado com juntas, passadeira central e contorno fundido.
	var xx := ceili(r.size.x/1.4)
	var yy := ceili(r.size.y/1.4)
	for i in range(xx):
		for j in range(yy):
			var w := r.size.x/xx
			var h := r.size.y/yy
			var p := Vector2(r.position.x+(i+.5)*w,r.position.y+(j+.5)*h)
			var col := STONE.lerp(Color("#baa37f"),float((i*13+j*7)%7)/13)
			_box(room,_point(p,-0.035),Vector3(w-.035,.07,h-.035),col,0.10)
	_box(room,Vector3(0,0.018,0),Vector3(2.45,.035,11.6),Color("#456365"))
	for s in [-1,1]:
		_box(room,Vector3(s*1.18,0.049,0),Vector3(.085,.035,11.6),BRONZE,0.5)
		_box(room,Vector3(s*(r.size.x/2+.08),.38,0),Vector3(.26,.76,r.size.y),STEEL,.3)
		_box(room,Vector3(s*(r.size.x/2+.08),.79,0),Vector3(.42,.11,r.size.y),BRONZE,.55)
	_box(room,Vector3(0,1.0,r.position.y-.07),Vector3(r.size.x,.2+1.8,.32),Color("#43565b"),.3)
	_box(room,Vector3(0,2.05,r.position.y-.07),Vector3(r.size.x,.16,.46),BRONZE,.55)
	# Isolados no fundo, janelas e luzes como o Cais, sem teto ocultando o avatar.
	for x in [-6,-3,0,3,6]:
		_box(room,Vector3(x,1.12,r.position.y+.12),Vector3(1.05,1.02,.12),INK,.4)
		_box(room,Vector3(x,1.12,r.position.y+.21),Vector3(.84,.80,.07),TEAL,.1,.6)
		_box(room,Vector3(x,1.12,r.position.y+.27),Vector3(.10,.85,.08),BRONZE,.65)
		_box(room,Vector3(x,1.52,r.position.y+.27),Vector3(.90,.10,.08),BRONZE,.65)
	for x in [-7.4,7.4]:
		for z in [-5.6,-1.6,2.4,5.6]:
			_lantern(room,Vector3(x,.0,z))
	var emblem := _group(room,Vector3(0,.06,-3.0),"Brasao")
	_ring(emblem,Vector3.ZERO,1.24,.075,BRONZE,.25)
	_ring(emblem,Vector3.ZERO,.96,.035,TEAL,.35)
	for i in range(8):
		var a := TAU*i/8.0
		var piece := _box(emblem,Vector3(sin(a)*.58,0,cos(a)*.58),Vector3(.065,.05,1.02),BRONZE,.6)
		piece.rotation.y=a
	# Interações correspondem estritamente às posições publicadas pelo jogo.
	_kitchen(room,game.guild_select)
	_storage(room,game.guild_inventory)
	_forge(room,Vector2(-5,-4.4))
	_workbench(room,Vector2(5,-4.4))
	_portal(room,game.guild_entry)
	_banner(room,Vector3(0,1.95,r.position.y+.22))
	avatar=_person(room,"hero")
	camera=Camera3D.new()
	add_child(camera)
	camera.projection=Camera3D.PROJECTION_ORTHOGONAL
	camera.size=20.0
	camera.far=100.0
	camera.position=Vector3(0,17,12)
	camera.look_at(Vector3(0,0,0),Vector3.UP)
	var key := DirectionalLight3D.new()
	add_child(key)
	key.rotation_degrees=Vector3(-52,-32,0)
	key.light_color=Color("#ffe2b4")
	key.light_energy=1.35
	key.shadow_enabled=true
	var fill := DirectionalLight3D.new()
	add_child(fill)
	fill.rotation_degrees=Vector3(-48,150,0)
	fill.light_color=Color("#9acfe2")
	fill.light_energy=.5

func _lantern(parent: Node3D,p: Vector3) -> void:
	_box(parent,p+Vector3(0,.23,0),Vector3(.35,.46,.35),STEEL,.45)
	_box(parent,p+Vector3(0,.57,0),Vector3(.24,.32,.24),GOLD,.1,1.6)
	_box(parent,p+Vector3(0,.77,0),Vector3(.38,.1,.38),BRONZE,.6)

func _banner(parent: Node3D,p: Vector3) -> void:
	var n := _group(parent,p)
	_box(n,Vector3(0,0,0),Vector3(1.9,.13,.12),BRONZE,.7)
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var a := Vector3(-.75,-.08,.025)
	var b := Vector3(.75,-.08,.025)
	var c := Vector3(.75,-1.05,.03)
	var d := Vector3(0,-1.36,.12)
	var e := Vector3(-.75,-1.05,.03)
	for v in [a,b,c,a,c,d,a,d,e]:
		st.add_vertex(v)
	st.generate_normals()
	var inst := _mesh(n,st.commit(),Vector3.ZERO,CORAL)
	var m := _mat(CORAL).duplicate() as StandardMaterial3D
	m.cull_mode=BaseMaterial3D.CULL_DISABLED
	inst.material_override=m
	_sphere(n,Vector3(0,-.50,.08),Vector3(.37,.37,.06),GOLD,.5)

func _marker(parent: Node3D,p: Vector2,c: Color) -> void:
	_ring(parent,_point(p,.055),.87,.10,c,.6)
	_ring(parent,_point(p,.057),.68,.035,BRONZE,.1)

func _counter(parent: Node3D,p: Vector3,size: Vector3) -> Node3D:
	var n := _group(parent,p)
	_box(n,Vector3(0,.43,0),Vector3(size.x,.82,size.z),WOOD)
	_box(n,Vector3(0,.88,0),Vector3(size.x+.17,.13,size.z+.18),Color("#bdad88"),.12)
	_box(n,Vector3(0,.22,-size.z/2-.01),Vector3(size.x-.12,.10,.07),BRONZE,.55)
	for s in [-1,1]:
		_box(n,Vector3(s*(size.x/2-.11),.42,-size.z/2-.04),Vector3(.12,.75,.10),STEEL,.35)
	return n

func _person(parent: Node3D,kind: String) -> Node3D:
	var n := _group(parent)
	var hero := kind=="hero"
	var cook := kind=="cook"
	var smith := kind=="smith"
	var body_color := STEEL if hero or smith else Color("#32756e")
	if smith:
		n.scale=Vector3(1.18,1.13,1.18)
	for side in [-1,1]:
		var x := float(side)*.17
		_sphere(n,Vector3(x,.24,.02),Vector3(.27,.43,.30),STEEL,.35)
		_sphere(n,Vector3(x,.085,-.07),Vector3(.32,.18,.41),INK)
	_sphere(n,Vector3(0,.68,.03),Vector3(.74,.73,.52),body_color,.25)
	_sphere(n,Vector3(0,1.15,0),Vector3(.42,.48,.42),Color("#b67d60"))
	for side in [-1,1]:
		var x := float(side)*.39
		_sphere(n,Vector3(x,.85,0),Vector3(.34,.34,.34),body_color,.35)
		_sphere(n,Vector3(x*1.12,.58,-.04),Vector3(.19,.48,.22),Color("#af866b") if cook or smith else STEEL)
	_sphere(n,Vector3(0,1.30,.06),Vector3(.46,.29,.39),IVORY if hero else Color("#44362e"))
	if hero:
		_sphere(n,Vector3(0,.72,.33),Vector3(.66,.70,.10),CORAL)
		_box(n,Vector3(.54,.58,-.62),Vector3(.13,.11,1.08),IVORY,.65).rotation_degrees.y=-18
		_box(n,Vector3(.54,.65,-.12),Vector3(.28,.10,.12),GOLD,.65)
		_ring(n,Vector3(0,.042,0),.37,.055,TEAL,.65)
	elif cook:
		_cylinder(n,Vector3(0,1.43,0),.25,.31,IVORY)
		_sphere(n,Vector3(0,1.64,0),Vector3(.54,.23,.54),IVORY)
		_box(n,Vector3(0,.62,-.25),Vector3(.46,.58,.07),IVORY)
		_box(n,Vector3(.5,.65,-.28),Vector3(.13,.08,.55),IVORY,.35)
	else:
		_box(n,Vector3(0,.62,-.28),Vector3(.59,.57,.10),Color("#704b34"))
		_box(n,Vector3(0,.95,-.21),Vector3(.38,.10,.09),BRONZE,.5)
		_box(n,Vector3(.44,.62,-.10),Vector3(.10,.11,.60),WOOD)
		_box(n,Vector3(.44,.62,-.43),Vector3(.33,.24,.20),STEEL,.65)
	return n

func _kitchen(parent: Node3D,p: Vector2) -> void:
	var n := _group(parent,_point(p),"Sushiman")
	_marker(parent,p,TEAL)
	# O NPC fica ao lado da coordenada de uso, bem visível da câmera.
	var cook := _person(n,"cook")
	cook.position=Vector3(-.9,0,-.6)
	var counter := _counter(n,Vector3(-.25,0,-1.65),Vector3(1.9,.9,.72))
	_box(counter,Vector3(.25,.99,-.02),Vector3(.65,.045,.48),WOOD)
	_box(counter,Vector3(.15,1.02,.08),Vector3(.40,.045,.1),IVORY,.5)
	for i in range(3):
		_cylinder(counter,Vector3(-.56+i*.28,1.05,.04),.13,.15,TEAL.darkened(.5))
	_label3(n,Vector3(-.1,2.15,-.9),"SUSHIMAN",TEAL)
	selection_label=_label3(n,Vector3(-.1,1.80,-.9),"C  •  escolher habilidade",IVORY,26)

func _storage(parent: Node3D,p: Vector2) -> void:
	var n := _group(parent,_point(p),"Armazem")
	_marker(parent,p,GOLD)
	for i in range(3):
		var x := -1.02+i*1.02
		var crate := _group(n,Vector3(x,0,-1.42))
		_box(crate,Vector3(0,.33,0),Vector3(.86,.66,.82),WOOD)
		_box(crate,Vector3(0,.72,0),Vector3(.94,.10,.89),BRONZE,.55)
		for s in [-1,1]:
			_box(crate,Vector3(s*.32,.36,-.43),Vector3(.07,.64,.08),STEEL,.35)
		_box(crate,Vector3(0,.42,-.45),Vector3(.36,.14,.04),_rarity(["Comum","Incomum","Raro"][i]),0.2,.25)
	_label3(n,Vector3(0,1.86,-1.42),"ARMAZÉM",GOLD)
	_label3(n,Vector3(0,1.52,-1.42),"E  •  consultar saldo",IVORY,26)

func _forge(parent: Node3D,p: Vector2) -> void:
	var n := _group(parent,_point(p),"ForjaDecorativa")
	_box(n,Vector3(-.38,.45,-.57),Vector3(1.38,.90,.96),STEEL,.45)
	_box(n,Vector3(-.38,.93,-.57),Vector3(1.51,.18,1.03),BRONZE,.7)
	_box(n,Vector3(-.38,.50,-.045),Vector3(.73,.52,.04),Color("#37261e"))
	_box(n,Vector3(-.38,.28,-.005),Vector3(.59,.22,.035),Color("#fa8437"),.1,1.8)
	for i in range(4):
		_sphere(n,Vector3(-.68+i*.19,.88,-.57),Vector3(.24,.22,.28),Color("#f59135"),0.,1.5)
	_cylinder(n,Vector3(-.38,1.34,-.85),.21,.75,STEEL,.55)
	var anvil := _group(n,Vector3(.86,0,-.32))
	_box(anvil,Vector3(0,.21,0),Vector3(.52,.42,.48),WOOD)
	_box(anvil,Vector3(0,.53,0),Vector3(.38,.25,.35),STEEL,.55)
	_box(anvil,Vector3(0,.72,0),Vector3(.85,.20,.45),STEEL,.65)
	var smith := _person(n,"smith")
	smith.position=Vector3(.78,0,-.96)
	_label3(n,Vector3(0,2.18,-.70),"FORJA & FERREIRO",GOLD)
	_label3(n,Vector3(0,1.83,-.70),"Mostruário  •  produção futura",IVORY,24)

func _workbench(parent: Node3D,p: Vector2) -> void:
	var n := _group(parent,_point(p),"BancadaDecorativa")
	var top := _counter(n,Vector3(0,0,-.65),Vector3(2.2,.9,.80))
	for x in [-.63,0,.63]:
		_box(top,Vector3(x,1.0,0),Vector3(.42,.13,.34),STEEL,.35)
		_box(top,Vector3(x,1.09,.04),Vector3(.12,.07,.07),GOLD,.5)
	for x in [-.94,.94]:
		_box(n,Vector3(x,1.30,-1.15),Vector3(.11,.95,.14),STEEL,.4)
	_box(n,Vector3(0,1.75,-1.15),Vector3(2.05,.11,.42),WOOD)
	for i in range(4):
		_cylinder(n,Vector3(-.70+i*.46,1.92,-1.14),.14,.26,BRONZE,.4)
	_label3(n,Vector3(0,2.57,-.71),"BANCADA DE DISPOSITIVOS",TEAL,29)
	_label3(n,Vector3(0,2.24,-.71),"Mostruário  •  sem receita ativa",IVORY,24)

func _portal(parent: Node3D,p: Vector2) -> void:
	var n := _group(parent,_point(p),"Portal")
	_marker(parent,p,TEAL)
	# Arco tecnológico visível, não uma parede invisível.
	for side in [-1,1]:
		_box(n,Vector3(side*1.18,.91,.60),Vector3(.35,1.82,.40),STEEL,.6)
		_box(n,Vector3(side*1.18,1.2,.37),Vector3(.20,.45,.07),GOLD,.1,1)
	var arch := _ring(n,Vector3(0,1.35,.59),1.18,.18,BRONZE,.15)
	arch.rotation.x=PI/2
	var glow := _ring(n,Vector3(0,1.35,.55),1.02,.06,TEAL,1.5)
	glow.rotation.x=PI/2
	_box(n,Vector3(0,.065,.62),Vector3(2.27,.13,.50),STEEL,.65)
	_label3(n,Vector3(0,2.96,0),"CAIS DE ÂMBAR",GOLD)
	_label3(n,Vector3(0,2.57,0),"E  •  entrar na incursão",TEAL,29)

func _rarity(s: String) -> Color:
	return {"Comum":Color("#cbd1cc"),"Incomum":Color("#6dd58b"),"Raro":Color("#62b6ff")}.get(s,IVORY)

func _style(color := Color("#172630ec"),border := Color("#577378")) -> StyleBoxFlat:
	var s := StyleBoxFlat.new()
	s.bg_color=color
	s.border_color=border
	s.set_border_width_all(2)
	s.set_corner_radius_all(7)
	s.content_margin_left=13
	s.content_margin_right=13
	s.content_margin_top=9
	s.content_margin_bottom=9
	return s

func _ui_label(parent: Control,size: int,c: Color) -> Label:
	var l := Label.new()
	parent.add_child(l)
	l.add_theme_font_size_override("font_size",size)
	l.add_theme_color_override("font_color",c)
	l.mouse_filter=Control.MOUSE_FILTER_IGNORE
	return l

func _panel(parent: Control,anchor: int,offsets: Vector4) -> PanelContainer:
	var p := PanelContainer.new()
	parent.add_child(p)
	p.set_anchors_and_offsets_preset(anchor)
	p.offset_left=offsets.x
	p.offset_top=offsets.y
	p.offset_right=offsets.z
	p.offset_bottom=offsets.w
	p.mouse_filter=Control.MOUSE_FILTER_IGNORE
	p.add_theme_stylebox_override("panel",_style())
	return p

func _build_hud() -> void:
	canvas=CanvasLayer.new()
	add_child(canvas)
	var root := Control.new()
	canvas.add_child(root)
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var top := _panel(root,Control.PRESET_TOP_WIDE,Vector4(20,14,-20,110))
	var nav := VBoxContainer.new()
	top.add_child(nav)
	nav.mouse_filter=Control.MOUSE_FILTER_IGNORE
	title=_ui_label(nav,22,GOLD)
	prompt_label=_ui_label(nav,16,TEAL)
	notice_label=_ui_label(nav,15,IVORY)
	notice_label.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	var inventory := _panel(root,Control.PRESET_TOP_RIGHT,Vector4(-292,124,-20,0))
	var info := VBoxContainer.new()
	inventory.add_child(info)
	info.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var heading := _ui_label(info,18,GOLD)
	heading.text="ARMAZÉM DA GUILDA"
	inventory_label=_ui_label(info,16,IVORY)
	result_label=_ui_label(info,15,TEAL)
	var subheading := _ui_label(info,15,GOLD)
	subheading.text="ÚLTIMA INCURSÃO  /  CONFIRMADOS"
	cards=VBoxContainer.new()
	info.add_child(cards)
	cards.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var footer := _panel(root,Control.PRESET_BOTTOM_WIDE,Vector4(20,-54,-20,-10))
	var key := _ui_label(footer,15,IVORY)
	key.text="WASD / setas  Andar    •    C junto ao sushiman  Preparar coletor    •    E no armazém ou portal  Interagir    •    P  Pausar"
	key.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
	key.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART

func _process(dt: float) -> void:
	if not active or not ready_visual or not is_instance_valid(game):
		return
	_update_view(dt)

func _update_view(dt: float) -> void:
	avatar.position=_point(game.guild_pos)
	var dir: Vector2=game.player_dir
	if dir.length_squared()>.001:
		avatar.rotation.y=atan2(-dir.x,-dir.y)
	# Câmara fixa elevada enquadra o interior e preserva orientação do trajeto.
	camera.position=Vector3(0,17,12)
	camera.look_at(Vector3.ZERO,Vector3.UP)
	title.text="SEDE DA GUILDA  /  PREPARAÇÃO%s"%("  •  PAUSA" if game.paused else "")
	prompt_label.text=str(game.guild_hint)+"    "+str(game.guild_status)
	notice_label.text=str(game.guild_notice)
	selection_label.text="C  •  "+str(game.habilidade)
	var stock_rows: PackedStringArray=[]
	var result_rows: PackedStringArray=[]
	for r in ["Comum","Incomum","Raro"]:
		stock_rows.append("%s  %d"%[r,int(game.stock.get(r,0))])
		result_rows.append("%s %d"%[r,int(game.last_run_loot.get(r,0))])
	inventory_label.text="Saldo confirmado\n"+"\n".join(stock_rows)
	result_label.text="Retornos encerrados: %d\nÚltimo retorno: %s"%[int(game.completed_runs)," • ".join(result_rows)]
	var events: Array=game.last_run_events
	var key: String=str(events)+str(game.completed_runs)
	if key==signature:
		return
	signature=key
	for child in cards.get_children():
		cards.remove_child(child)
		child.queue_free()
	if events.is_empty():
		var empty := _ui_label(cards,14,Color("#a7bbbb"))
		empty.text="Sem recursos confirmados."
	for i in range(maxi(0,events.size()-3),events.size()):
		var item: Dictionary=events[i]
		var r: String=str(item.get("rarity","Comum"))
		var color := _rarity(r)
		var panel := PanelContainer.new()
		cards.add_child(panel)
		panel.add_theme_stylebox_override("panel",_style(Color("#283b43"),color))
		panel.mouse_filter=Control.MOUSE_FILTER_IGNORE
		var row := HBoxContainer.new()
		panel.add_child(row)
		row.mouse_filter=Control.MOUSE_FILTER_IGNORE
		# Pictograma original, textura vetorial de tentáculo, sem asset externo.
		var icon := TextureRect.new()
		var svg := '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48"><path d="M9 39C4 20 28 41 34 24C39 9 21 5 19 16C17 23 26 25 26 18" fill="none" stroke="#%s" stroke-width="7" stroke-linecap="round"/><circle cx="11" cy="31" r="2" fill="#eee1c7"/><circle cx="21" cy="33" r="2" fill="#eee1c7"/><circle cx="30" cy="28" r="2" fill="#eee1c7"/></svg>'%color.to_html(false)
		var img := Image.new()
		if img.load_svg_from_string(svg,1.0)==OK:
			icon.texture=ImageTexture.create_from_image(img)
		icon.custom_minimum_size=Vector2(36,36)
		icon.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
		icon.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		icon.mouse_filter=Control.MOUSE_FILTER_IGNORE
		row.add_child(icon)
		var col := VBoxContainer.new()
		row.add_child(col)
		col.mouse_filter=Control.MOUSE_FILTER_IGNORE
		var value := _ui_label(col,15,color)
		value.text="+%d  %s"%[int(item.get("qty",1)),str(item.get("name","Tentáculo"))]
		var rarity := _ui_label(col,13,color)
		rarity.text=r+"  •  CONFIRMADO"
