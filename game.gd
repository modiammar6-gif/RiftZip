extends Node3D
const MAPS=[
["#############","#...#...#...#","#.#...#...#.#","#.###...###.#","#.....#.....#","###.#...#.###","#...#...#...#","#.#...#...#.#","#...#...#...#","#############"],
["#############","#...........#","#.###.#.###.#","#...#...#...#","##....#....##","#..##...##..#","#....#.#....#","#.##.....##.#","#....###....#","#############"]]
const NAMES=["SODA","LIME","KITE","NOVA","PLUM","MINT","SUN"]
const COLORS=["ff536e","bafa53","55beff","ff933b","bc85ff","44ffcc","ffdb50"]
const PORT=34210
const WHITE=Color("f4f8ff")
const INK=Color("10162c")
var world=Node3D.new()
var cam=Camera3D.new()
var ui=CanvasLayer.new()
var panel=Control.new()
var accent=Color("51ffcf")
var zone=0
var grid=AStarGrid2D.new()
var stations=[]
var actors=[]
var lamps=[]
var peers=[1]
var me=0
var humans=1
var phase="menu"
var state={}
var moves={}
var goals={}
var vote={}
var witness={}
var cooldown=0.
var delay=0.
var sync=0.
var drag=-1
var origin=Vector2.ZERO
var stick=Vector2.ZERO
var puzzle=-1
var sequence=[]
var tick=0.
var status
var action
var special
var address
var hint
var material={}
var client=false
var online=false
var role=0
var mapdot
var markers=[]
var ballot
var sound=AudioStreamPlayer.new()

func _ready():
 add_child(world)
 add_child(cam)
 add_child(ui)
 ui.add_child(panel)
 panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
 panel.mouse_filter=Control.MOUSE_FILTER_IGNORE
 add_child(sound)
 var env=Environment.new()
 env.background_mode=Environment.BG_COLOR
 env.background_color=Color("080e20")
 env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
 env.ambient_light_color=Color("ccdfff")
 env.ambient_light_energy=0.65
 cam.environment=env
 cam.fov=49
 var sun=DirectionalLight3D.new()
 add_child(sun)
 sun.rotation_degrees=Vector3(-55,-35,0)
 sun.light_energy=1.1
 multiplayer.peer_connected.connect(connected)
 multiplayer.peer_disconnected.connect(disconnected)
 multiplayer.connection_failed.connect(func(): home("Connection failed"))
 multiplayer.server_disconnected.connect(func(): home("Host left"))
 home()

func beep(freq=600):
 var wav=AudioStreamWAV.new()
 wav.mix_rate=22050
 var data=PackedByteArray()
 for i in 2205:
  data.append(int(75*sin(TAU*i*freq/22050.)*(1-i/2205.))&255)
 wav.data=data
 sound.stream=wav
 sound.play()

func shape(parent,pos,size,c,kind=0,lit=false):
 var m=MeshInstance3D.new()
 if kind==0: m.mesh=BoxMesh.new()
 elif kind==1:
  m.mesh=SphereMesh.new()
  m.mesh.radial_segments=24
  m.mesh.rings=12
 else:
  m.mesh=CylinderMesh.new()
  m.mesh.radial_segments=24
 m.scale=size if kind!=2 else size*Vector3(1,.5,1)
 m.position=pos
 var key=str(c,lit)
 if !material.has(key):
  var mat=StandardMaterial3D.new()
  mat.albedo_color=c
  mat.roughness=.32
  if lit: mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
  material[key]=mat
 m.material_override=material[key]
 parent.add_child(m)
 return m

func orb(pos,i):
 var root=Node3D.new()
 world.add_child(root)
 root.position=pos
 var col=Color(COLORS[i])
 shape(root,Vector3.ZERO,Vector3.ONE*1.5,col,1)
 shape(root,Vector3.ZERO,Vector3(1.53,.22,1.53),INK,2)
 for j in 34:
  var a=TAU*j/34
  var tooth=shape(root,Vector3(.765*sin(a),.035*(1 if j%2 else -1),.765*cos(a)),Vector3(.105,.115,.045),WHITE)
  tooth.rotation.y=a
 for x in [-.24,.24]:
  shape(root,Vector3(x,.3,.64),Vector3(.136,.31,.12),INK,1)
  shape(root,Vector3(x,.36,.698),Vector3.ONE*.044,WHITE,1)
 var gold=Color("ffbf30")
 shape(root,Vector3(.36,0,.7),Vector3(.24,.24,.14),gold)
 for x in [.29,.43]: shape(root,Vector3(x,-.21,.8),Vector3(.05,.29,.06),gold)
 shape(root,Vector3(.36,-.35,.8),Vector3(.19,.06,.06),gold)
 return root

func clear_ui():
 for n in panel.get_children():
  panel.remove_child(n)
  n.queue_free()
 drag=-1
 stick=Vector2.ZERO
 puzzle=-1

func style(c):
 var b=StyleBoxFlat.new()
 b.bg_color=c
 b.set_corner_radius_all(15)
 return b

func label(s,x,y,w,h,fs=22,c=WHITE,bg=null):
 var l=Label.new()
 l.text=s
 l.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
 l.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
 l.add_theme_font_size_override("font_size",fs)
 l.add_theme_color_override("font_color",c)
 if bg!=null: l.add_theme_stylebox_override("normal",style(bg))
 panel.add_child(l)
 l.position=Vector2(x,y)
 l.size=Vector2(w,h)
 return l

func button(s,x,y,w,cb,hot=false,h=62):
 var b=Button.new()
 b.text=s
 b.position=Vector2(x,y)
 b.size=Vector2(w,h)
 b.add_theme_font_size_override("font_size",21)
 for k in ["normal","hover","pressed","focus"]:
  b.add_theme_stylebox_override(k,style((accent if hot else Color("273455")).lightened(.12 if k=="hover" else 0.)))
 for k in ["font_color","font_hover_color","font_pressed_color","font_focus_color"]:
  b.add_theme_color_override(k,INK if hot else WHITE)
 b.focus_mode=Control.FOCUS_NONE
 b.pressed.connect(func(): beep();cb.call())
 panel.add_child(b)
 return b

func wipe():
 for n in world.get_children(): n.queue_free()
 actors.clear()
 lamps.clear()
 stations.clear()

func home(note=""):
 if online:
  online=false
  multiplayer.multiplayer_peer.close()
  multiplayer.multiplayer_peer=OfflineMultiplayerPeer.new()
 client=false
 peers=[1]
 me=0
 phase="menu"
 clear_ui()
 wipe()
 accent=Color("59ffd1" if zone==0 else "ffbc57")
 cam.position=Vector3(0,1,9)
 cam.look_at(Vector3.ZERO)
 for i in 90:
  shape(world,Vector3(randf_range(-15,15),randf_range(-9,9),-6),Vector3.ONE*randf_range(.02,.09),accent,0,true)
 for i in 3:
  var a=orb([Vector3(2,.2,0),Vector3(4,2,-2),Vector3(.3,-2,-1)][i],[0,2,1][i])
  a.scale=Vector3.ONE*(2.5 if i==0 else 1.15)
  actors.append(a)
 label("S O C I A L    /    D E D U C T I O N      +      07",55,36,480,40,17,accent)
 label("RIFTZIP",48,63,500,130,104)
 button(["01     TIDAL ARRAY     ›","02     CINDER VAULT     ›"][zone],80,224,430,func(): zone=1-zone;home())
 button("SOLO   /   "+["RANDOM ROLE","MENDER","RIPPER"][role],80,300,430,func(): role=(role+1)%3;home())
 button("PLAY SOLO",80,376,430,func(): start_match(),true,78)
 button("HOST LAN",80,470,205,func(): network(true))
 button("JOIN LAN",305,470,205,func(): network(false))
 address=LineEdit.new()
 panel.add_child(address)
 address.placeholder_text="Host IPv4 address to join"
 address.position=Vector2(80,546)
 address.size=Vector2(430,55)
 address.add_theme_font_size_override("font_size",21)
 hint=label(note,20,610,560,60,19,accent)
 button("HOW TO PLAY",989,616,230,guide)

func guide():
 clear_ui()
 label("FIELD MANUAL",65,48,1150,95,46,accent,INK)
 label("Seven spheres. One hidden Ripper.\n\nMENDERS    Restore all six relays or vote out the Ripper.\nFollow the signal and tap the numbered pulses in ascending order.\n\nRIPPER    Split isolated Menders until only one remains.\nJam the grid to erase a repair. Watch out for witnesses.\n\nReport broken shells to vote. A tie spares everyone.\nWalk with WASD or drag on the left. E interacts. Q jams.\nEliminated players can watch until the next round.",65,153,1150,430,24,WHITE,INK)
 button("BACK",480,610,320,home,true)

func network(host):
 var p=ENetMultiplayerPeer.new()
 var err=p.create_server(PORT,6) if host else p.create_client(address.text.strip_edges(),PORT)
 if err:
  hint.text="Check the address or port"
  return
 client=!host
 online=true
 multiplayer.multiplayer_peer=p
 phase="lobby"
 clear_ui()
 hint=label("Connecting…",70,180,1140,240,26,WHITE,INK)
 if host:
  lobby()
  button("LAUNCH WITH BOTS",425,458,430,start_match,true)
 button("LEAVE",425,550,430,home)

func connected(id):
 if client: return
 if phase!="lobby":
  multiplayer.multiplayer_peer.disconnect_peer(id)
  return
 peers.append(id)
 lobby()

func disconnected(id):
 if client: return
 if phase=="lobby":
  peers.erase(id)
  lobby()
 elif id in peers:
  var i=peers.find(id)
  peers[i]=-1
  moves.erase(i)
  vote.erase(i)

func lobby():
 var ips=[]
 for ip in IP.get_local_addresses():
  if ip.contains(".") and !ip.contains(":") and !ip.begins_with("127."): ips.append(ip)
 hint.text="LAN    /    %d of 7 connected\n%s\nEmpty seats become bots."%[peers.size(),", ".join(ips)]
 for id in peers.slice(1): waiting.rpc_id(id,peers.size())

@rpc("authority","reliable")
func waiting(n):
 hint.text="Connected    /    %d of 7\nWaiting for host"%n

func cell(p): return Vector2i((p/4).round())
func xyz(p,h): return Vector3(p.x,h,p.y)
func dist(i,j): return state.p[i].distance_to(state.p[j])
func build():
 wipe()
 grid.region=Rect2i(0,0,13,10)
 grid.diagonal_mode=AStarGrid2D.DIAGONAL_MODE_NEVER
 grid.update()
 var dark=Color("213553" if !zone else "49304b")
 var base=Color("426483" if !zone else "875065")
 accent=Color("59ffd1" if !zone else "ffbc57")
 for y in 10:
  for x in 13:
   var p=Vector3(x*4,0,y*4)
   var wall=MAPS[zone][y][x]=="#"
   grid.set_point_solid(Vector2i(x,y),wall)
   if wall:
    shape(world,p,Vector3(4,2.7,4),dark)
    shape(world,p+Vector3.UP*1.36,Vector3(3.88,.08,3.88),INK)
    shape(world,p+Vector3.UP*1.42,Vector3(3,.05,.09),accent,0,true)
    if (x+y)%3==0:
     for k in 4: shape(world,p+Vector3(0,1.43,.42+k*.26),Vector3(1.7,.06,.12),dark)
    elif zone:
     for k in 3:
      shape(world,p+Vector3(k-.8,1.6,0),Vector3(.54,1+k*.4,.54),accent).rotation.z=.34
    else:
     shape(world,p+Vector3.UP*1.56,Vector3(1.65,.3,1.65),base,2)
     shape(world,p+Vector3.UP*1.74,Vector3(1.3,.12,1.3),Color("28aecd"),2)
   else:
    shape(world,p-Vector3.UP*.13,Vector3(3.96,.25,3.96),base.lightened(.04*((x+y)%2)))
    for k in [-1,1]:
     shape(world,p+Vector3(1.72*k,.01,1.72),Vector3(.23,.03,.08),WHITE)
    if [Vector2i(1,1),Vector2i(6,1),Vector2i(11,1),Vector2i(1,8),Vector2i(11,8),Vector2i(6,5)].has(Vector2i(x,y)):
     stations.append(Vector2(x,y)*4)
     shape(world,p,Vector3(3,.27,3),INK,2)
     lamps.append(shape(world,p+Vector3.UP*.15,Vector3(2.7,.08,2.7),accent,2,true))
     shape(world,p+Vector3.UP*.21,Vector3(2.4,.09,2.4),dark,2)
     shape(world,p+Vector3.UP*.35,Vector3(.85,.18,.85),WHITE).rotation.y=.785
 for i in 7:
  var a=orb(Vector3.ZERO,i)
  actors.append(a)
  var tag=Label3D.new()
  tag.text=NAMES[i]+(" • YOU" if i==me else "")
  tag.billboard=BaseMaterial3D.BILLBOARD_ENABLED
  tag.position.y=1.25
  tag.font_size=42
  tag.outline_size=12
  tag.modulate=Color(COLORS[i])
  a.add_child(tag)

func start_match():
 humans=peers.size()
 moves.clear()
 goals.clear()
 witness.clear()
 vote.clear()
 delay=10
 state={"p":[],"life":[],"fixed":[],"bad":randi_range(0,6),"cd":11.,"jam":20.,"msg":"Find the Ripper","timer":0.,"result":"","votes":[]}
 if !online and role: state.bad=0 if role==2 else randi_range(1,6)
 for i in 7:
  state.p.append(Vector2(24,20)+Vector2.from_angle(i*TAU/7)*1.45)
  state.life.append(1)
 for i in 6: state.fixed.append(false)
 for i in range(1,humans):
  if peers[i]>0: begin.rpc_id(peers[i],zone,i,state)
 begin(zone,0,state)

@rpc("authority","reliable")
func begin(z,id,s):
 me=id
 zone=z
 state=s
 build()
 phase="play"
 hud()

func hud():
 clear_ui()
 status=label("",22,22,590,65,21,WHITE,INK)
 hint=label("",625,22,475,65,18,accent,INK)
 button("EXIT",1115,22,140,home)
 action=button("",998,590,255,func(): command("use"),true,98)
 special=button("",998,506,255,func(): command("jam"))
 label("MOVE",48,535,152,152,19,WHITE,Color("14193299"))
 label("",23,99,213,167,10,WHITE,Color("11182ede"))
 for y in 10:
  for x in 13:
   if MAPS[zone][y][x]=="#":
    label("",32+x*15,107+y*15,15,15,8,WHITE,Color("435477"))
 markers.clear()
 for point in stations:
  markers.append(label("",34+point.x*3.75,109+point.y*3.75,11,11,8,WHITE,accent))
 mapdot=label("",0,0,9,9,7,WHITE,WHITE)

func _input(e):
 if phase!="play": return
 if e is InputEventScreenTouch:
  if e.pressed and e.position.x<600 and puzzle<0:
   origin=e.position
   drag=e.index
  elif !e.pressed and drag==e.index:
   drag=-1
   stick=Vector2.ZERO
 if e is InputEventScreenDrag and e.index==drag: stick=((e.position-origin)/75).limit_length()
 if e is InputEventKey and e.pressed and !e.echo:
  if e.keycode==KEY_E and puzzle<0: command("use")
  if e.keycode==KEY_Q: command("jam")
  if e.keycode==KEY_ESCAPE: hud()

func command(cmd):
 if cmd=="use" and state.life[me]==1 and me!=state.bad and body(me)<0:
  var n=nearby(me)
  if n>=0: repair(n)
  return
 if phase=="vote": ballot="Your vote   /   "+("SKIP" if cmd=="-1" else NAMES[int(cmd)])+"    •    Tap to change"
 if client: receive.rpc_id(1,cmd)
 else: perform(me,cmd)

@rpc("any_peer","reliable")
func receive(cmd):
 if client: return
 var i=peers.find(multiplayer.get_remote_sender_id())
 if i>0 and cmd is String: perform(i,cmd)

@rpc("any_peer","unreliable_ordered")
func motion(v):
 if client: return
 var i=peers.find(multiplayer.get_remote_sender_id())
 if i>0 and v is Vector2 and v.is_finite(): moves[i]=v.limit_length()

func body(i):
 for j in 7:
  if state.life[j]==0 and dist(i,j)<3: return j
 return -1

func nearby(i):
 for n in 6:
  if !state.fixed[n] and state.p[i].distance_to(stations[n])<2: return n
 return -1

func target(i):
 var best=-1
 for j in 7:
  if j!=i and state.life[j]==1 and (best<0 or dist(i,j)<dist(i,best)): best=j
 return best

func perform(i,cmd):
 if state.life[i]!=1: return
 if phase=="vote" and cmd.is_valid_int():
  var n=int(cmd)
  if n==-1 or (n>=0 and n<7 and state.life[n]==1): vote[i]=n
  return
 if phase!="play": return
 if cmd=="use" and body(i)>=0:
  state.msg=NAMES[i]+" found "+NAMES[body(i)]
  vote.clear()
  state.timer=22.
  state.votes=[]
  for j in 7:
   if state.life[j]==0: state.life[j]=-1
   if bot(j) and state.life[j]==1 and witness.has(j) and j!=state.bad:
    state.msg+="  •  "+NAMES[j]+" saw "+NAMES[state.bad]
    break
  change("vote")
 elif i==state.bad:
  if cmd=="jam" and state.jam<=0 and true in state.fixed:
   state.fixed[state.fixed.find(true)]=false
   state.jam=32.
   state.msg="Grid jammed • relay offline"
  elif cmd=="use" and state.cd<=0:
   var j=target(i)
   if j>=0 and dist(i,j)<2.65:
    state.life[j]=0
    state.cd=14.
    for k in 7:
     if k!=i and state.life[k]==1 and dist(i,k)<5.4 and visible_path(i,k): witness[k]=true
 elif cmd=="fix" and nearby(i)>=0:
  state.fixed[nearby(i)]=true
  state.msg=NAMES[i]+" restored a relay"

func visible_path(i,k):
 for j in 10:
  if grid.is_point_solid(cell(state.p[i].lerp(state.p[k],j*.1))): return false
 return true

func bot(i): return i>=peers.size() or peers[i]<0

func change(mode):
 if online: transition.rpc(mode,state)
 transition(mode,state)

@rpc("authority","reliable")
func transition(mode,s):
 phase=mode
 state=s
 clear_ui()
 beep(320)
 if phase=="play": hud()
 elif phase=="vote":
  ballot="Select a suspect or skip"
  status=label("",140,45,1000,92,28,accent,INK)
  label(state.msg,140,146,1000,65,22,WHITE,INK)
  var n=0
  for i in 8:
   if i<7 and state.life[i]!=1: continue
   var id=i if i<7 else -1
   var b=button(NAMES[i] if i<7 else "SKIP",165+(n%2)*480,240+floor(n/2.)*90,460,command.bind(str(id)),false,75)
   if i<7: b.add_theme_color_override("font_color",Color(COLORS[i]))
   b.disabled=state.life[me]!=1
   n+=1
  hint=label("",160,610,960,75,20,WHITE,INK)
 else:
  label(state.result,120,125,1040,155,64,accent,INK)
  label(state.msg+"\n"+NAMES[state.bad]+" was the Ripper   /   %d of 6 relays online"%state.fixed.count(true),120,290,1040,130,26,WHITE,INK)
  if !client: button("PLAY AGAIN",420,455,440,start_match,true)
  else: label("Waiting for host",420,455,440,65,22,WHITE,INK)
  button("MAIN MENU",420,545,440,home)

func repair(n):
 clear_ui()
 puzzle=n
 sequence=[1,2,3,4,5,6]
 sequence.shuffle()
 label("RELAY  0%d     /     TAP  1  →  6"%(n+1),315,135,650,95,28,accent,INK)
 for i in 6:
  var b=button(str(sequence[i]),328+i%3*212,249+floor(i/3.)*115,198,pulse.bind(sequence[i]),false,102)
  b.name="Pulse"+str(sequence[i])
 sequence=[1,2,3,4,5,6]
 button("CANCEL",420,510,440,hud)

func pulse(n):
 if n!=sequence.front():
  beep(120)
  repair(puzzle)
  return
 panel.get_node("Pulse"+str(n)).visible=false
 sequence.pop_front()
 beep(440+n*95)
 if sequence.is_empty():
  command("fix")
  hud()

func ai(i,dt):
 var bad=i==state.bad
 if !bad and body(i)>=0:
  perform(i,"use")
  return
 if bad and state.cd<=0 and target(i)>=0 and dist(i,target(i))<2.6:
  perform(i,"use")
 if bad and state.jam<=0: perform(i,"jam")
 if !bad and delay<=0 and nearby(i)>=0:
  perform(i,"fix")
  delay=15
 if !goals.has(i) or state.p[i].distance_to(goals[i])<.4:
  goals[i]=stations.pick_random()
  if !bad and delay<5 and false in state.fixed: goals[i]=stations[state.fixed.find(false)]
 if bad and state.cd<4 and target(i)>=0: goals[i]=state.p[target(i)]
 var path=grid.get_id_path(cell(state.p[i]),cell(goals[i]))
 var dest=goals[i]
 if path.size()>1:
  dest=Vector2(path[1])*4
  var center=Vector2(path[0])*4
  if dest.x==center.x and abs(state.p[i].x-center.x)>.25: dest=center
  if dest.y==center.y and abs(state.p[i].y-center.y)>.25: dest=center
 state.p[i]=state.p[i].move_toward(dest,dt*(5.2 if bad else 3.65))

func simulate(dt):
 if phase=="vote":
  state.timer-=dt
  var live=[]
  for i in 7:
   if state.life[i]==1: live.append(i)
  for i in live:
   if bot(i) and !vote.has(i) and state.timer<18-i:
    var choices=live.duplicate()
    choices.erase(i)
    vote[i]=state.bad if witness.has(i) else (choices.pick_random() if randf()<.65 else -1)
  state.votes=vote.keys()
  if state.timer<=0 or (vote.size()>=live.size() and state.timer<14):
   var winner=-1
   var high=vote.values().count(-1)
   for i in live:
    var n=vote.values().count(i)
    if n>high:
     high=n
     winner=i
    elif n==high: winner=-1
   state.msg="Tie or skip • all spared"
   if winner>=0:
    state.life[winner]=-1
    state.msg=NAMES[winner]+" was expelled"
   witness.clear()
   state.cd=10.
   change("play")
  return
 delay-=dt
 state.cd=max(0.,state.cd-dt)
 state.jam=max(0.,state.jam-dt)
 for i in 7:
  if state.life[i]!=1: continue
  if bot(i): ai(i,dt)
  else:
   var step=moves.get(i,Vector2.ZERO)*dt*6
   for v in [Vector2(step.x,0),Vector2(0,step.y)]:
    var p=state.p[i]+v
    var ok=true
    for corner in [Vector2(.7,.7),Vector2(-.7,.7),Vector2(.7,-.7),Vector2(-.7,-.7)]:
     if grid.is_point_solid(cell(p+corner)): ok=false
    if ok: state.p[i]=p
  if phase!="play": return
 if state.life[state.bad]!=1 or state.fixed.count(true)==6:
  state.result="MENDERS WIN"
  change("end")
 elif state.life.count(1)<=2:
  state.result="RIPPER WINS"
  change("end")

@rpc("authority","unreliable_ordered")
func snapshot(s,mode):
 if phase==mode: state=s

func _process(dt):
 tick+=dt
 if phase in ["menu","lobby"]:
  for i in actors.size():
   actors[i].rotation=Vector3(-.16,.35*sin(tick+i),.19*cos(tick+i))
  return
 if phase=="end": return
 var v=Vector2(Input.get_axis("ui_left","ui_right"),Input.get_axis("ui_up","ui_down"))
 v+=Vector2(int(Input.is_key_pressed(KEY_D))-int(Input.is_key_pressed(KEY_A)),int(Input.is_key_pressed(KEY_S))-int(Input.is_key_pressed(KEY_W)))
 v=(v+stick).limit_length() if puzzle<0 and phase=="play" else Vector2.ZERO
 sync-=dt
 if !client:
  moves[0]=v
  simulate(min(dt,.08))
  if online and sync<=0: snapshot.rpc(state,phase)
 elif sync<=0: motion.rpc_id(1,v)
 if sync<=0: sync=.05
 if phase=="end": return
 if phase=="vote":
  status.text="TRIBUNAL     /     %ds     /     %d votes"%[ceil(state.timer),state.votes.size()]
  hint.text=ballot if state.life[me]==1 else "Spectating"
  return
 var focus=me if state.life[me]==1 else state.life.find(1)
 var pos=xyz(state.p[focus],0)
 cam.position=pos+Vector3(0,17,10)
 cam.look_at(pos)
 for i in 7:
  var a=actors[i]
  a.visible=state.life[i]>=0
  a.position=xyz(state.p[i],.93+.09*sin(tick*4+i) if state.life[i]==1 else .21)
  a.scale.y=1 if state.life[i]==1 else .25
  a.rotation.x=-.48
  a.rotation.z=.09*sin(tick*3+i)
 for i in 6:
  if puzzle<0: markers[i].visible=!state.fixed[i]
  lamps[i].visible=!state.fixed[i]
  lamps[i].scale.x=2.8+.16*sin(tick*5)
  lamps[i].scale.z=lamps[i].scale.x
 if puzzle>=0:
  if state.life[me]!=1 or state.fixed[puzzle]: hud()
  return
 mapdot.position=Vector2(35,110)+state.p[focus]*3.75
 var bad=me==state.bad
 var live=state.life[me]==1
 status.text="%s   /   %s   •   %d of 6 online"%[NAMES[me],"SPECTATING" if !live else ("RIPPER" if bad else "MENDER"),state.fixed.count(true)]
 hint.text=state.msg
 action.visible=live
 special.visible=live and bad
 special.text="JAM   %ds"%ceil(state.jam) if state.jam>0 else "JAM   [Q]"
 if body(me)>=0: action.text="REPORT   [E]"
 elif bad: action.text="SPLIT   %ds"%ceil(state.cd) if state.cd>0 else ("SPLIT   [E]" if target(me)>=0 and dist(me,target(me))<2.65 else "GET CLOSER")
 elif nearby(me)>=0: action.text="RESTORE   [E]"
 else:
  var d=Vector2(999,999)
  for i in 6:
   var diff=stations[i]-state.p[me]
   if !state.fixed[i] and diff.length()<d.length(): d=diff
  action.text="RELAY   "+["E","SE","S","SW","W","NW","N","NE"][posmod(roundi(d.angle()*4/PI),8)]+"   %dm"%d.length()
