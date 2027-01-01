extends SceneTree
func _initialize():
 call_deferred("test")
func test():
 var g=load("res://game.gd").new()
 root.add_child(g)
 for z in 2:
  g.zone=z
  for role in [1,2]:
   g.role=role
   g.start_match()
   assert(g.stations.size()==6)
   g._process(.01)
   if role==1:
    g.state.p[0]=g.stations[0]
    g.command("use")
    for n in range(1,7): g.pulse(n)
    assert(g.state.fixed[0])
   for t in 6000:
    if g.phase=="end": break
    g.simulate(.05)
   assert(g.phase=="end")
   print(z,role,g.phase,g.state.result)
 quit()
