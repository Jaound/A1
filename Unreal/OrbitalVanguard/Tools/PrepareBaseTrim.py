"""Build non-colliding modular trusses and underside armor over the unmodified FBXs (metres)."""
import json
import math
import os
from pathlib import Path

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

prepared = Path(os.environ['OV_BASE_STAGE3_PREPARED'])
detail = Path(os.environ['OV_BASE_DETAIL'])
out = Path(os.environ['OV_BASE_TRIM_OUTPUT'])
out.mkdir(parents=True, exist_ok=True)
ports = json.loads((prepared/'FittedPorts/ports.json').read_text())
sources = {name: prepared/f'SM_OV_Base_{name}.fbx' for name in ports}
for name, stage in [('YardSmall',2), ('DockStandard',2), ('StorageVault',1)]:
    sources[name] = detail/f'Stage{stage}'/name/f'SM_OV_Base_{name}.fbx'

up = Vector((0,0,1))
octagon = [(-.55,-1),(.55,-1),(1,-.55),(1,.55),(.55,1),(-.55,1),(-1,.55),(-1,-.55)]
palette = ['HullPlate','Graphite','Titanium']
stats = {}
for name, path in sources.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path),use_image_search=False)
    obj, = [o for o in bpy.context.scene.objects if o.type=='MESH']
    obj.data.transform(obj.matrix_world)
    obj.matrix_world.identity()
    bpy.context.view_layer.update()
    tree = BVHTree.FromObject(obj,bpy.context.evaluated_depsgraph_get())
    verts, faces, slots = [], [], []
    def loft(rings,material,closed=False,cap=False):
        start = len(verts)
        n = len(rings[0])
        for row in rings:
            verts.extend(row)
        for i in range(len(rings) if closed else len(rings)-1):
            a = start+i*n
            b = start+((i+1)%len(rings))*n
            for j in range(n):
                k=(j+1)%n
                faces.append((a+j,a+k,b+k,b+j))
                slots.append(material)
        if cap:
            faces.extend([tuple(range(start+n-1,start-1,-1)),tuple(range(b,b+n))])
            slots.extend([material]*2)
    def spar(a,b,r):
        axis = (b-a).normalized()
        side = axis.cross(up)
        if side.length < .01: side = axis.cross(Vector((1,0,0)))
        side.normalize()
        across = axis.cross(side)
        corners=[r*(side*x+across*y) for x,y in ((1,0),(0,1),(-1,0),(0,-1))]
        loft([[p+c for c in corners] for p in (a,b)],2,cap=True)

    bays = 0
    for key, record in ports.get(name,{}).items():
        if key=='bay_trials': continue
        def local(label):
            x,y,z = record[label]
            return Vector((x,-y,z))*.01
        end, shell = local('face_cm'),local('shell_cm')
        normal = Vector({'XN':(-1,0,0),'XP':(1,0,0),'YN':(0,1,0),'YP':(0,-1,0)}[key])
        side = up.cross(normal)
        # Recover the first straight cross-section from the same measured footprint as the sleeve.
        depths=[]
        for w,h in ((2.4,2.9),(2.1,2.6)):
            for x,z in octagon+[(0,0)]:
                origin=shell+side*x*w+up*z*h+normal*12
                hit=tree.ray_cast(origin,-normal,24)[0]
                if hit is not None: depths.append((hit-shell).dot(normal))
        root=shell+normal*(max(depths,default=0)+.22)
        tip=end-normal*.35
        length=(tip-root).length
        count=max(1,round(length/5))
        def ring(t,extra):
            center=root.lerp(tip,t)
            return [center+side*x*(2.4-.22*t+extra)+up*z*(2.9-.22*t+extra) for x,z in octagon]
        for i in range(count+1):
            t=.04+.92*i/count
            width=min((.52 if i==0 else .24)/max(length,.01),.035)
            depth=.55 if i==0 else .27
            loft([ring(t-width,.04),ring(t-width*.65,depth),ring(t+width*.65,depth),ring(t+width,.04),
                  ring(t+width,-.04),ring(t-width,-.04)],0,closed=True)
        for i in range(count):
            a=ring(.04+.92*i/count,.15)
            b=ring(.04+.92*(i+1)/count,.15)
            for j,k in ((2,3),(6,7),(4,5),(0,1)):
                spar(a[j],b[j],.12)
                spar(a[k if i%2 else j],b[j if i%2 else k],.15)
        bays+=count

    bounds=[Vector(v) for v in obj.bound_box]
    x0,y0,z0=[min(p[i] for p in bounds) for i in range(3)]
    x1,y1,z1=[max(p[i] for p in bounds) for i in range(3)]
    # Work from outside upward. Reject open or sloping patches, including ramps and bay openings.
    nx,ny=[max(3,min(18,round(span/9))) for span in (x1-x0,y1-y0)]
    sx,sy=(x1-x0)/nx,(y1-y0)/ny
    panel_face_start=len(faces)
    panels=0
    for ix in range(nx):
        for iy in range(ny):
            cx,cy=x0+(ix+.5)*sx,y0+(iy+.5)*sy
            w,h=sx*.44,sy*.44
            shape=[(-.82,-1),(.82,-1),(1,-.8),(1,.8),(.82,1),(-.82,1),(-1,.8),(-1,-.8)]
            samples=[]
            for x,y in shape+[(0,0)]:
                hit,n,_,_=tree.ray_cast(Vector((cx+x*w,cy+y*h,z0-3)),up,z1-z0+5)
                if hit is None or abs(n.z)<.87 or hit.z>z0+.24*(z1-z0): break
                samples.append(hit.z)
            if len(samples)!=9 or max(samples)-min(samples)>.65: continue
            z=min(samples)
            def plate(scale,level):
                return [Vector((cx+x*w*scale,cy+y*h*scale,z+level)) for x,y in shape]
            # Stepped lighter armor lip, darker recessed insert and raised peripheral strakes.
            border=ix in (0,nx-1) or iy in (0,ny-1)
            d=min(1.25,.17*min(sx,sy))*(1 if border or ix==nx//2 else .64)
            loft([plate(1,max(samples)-z+.14),plate(1,-.22*d),plate(.93,-d),
                  plate(.73,-d),plate(.69,-.45*d)],0 if border or (ix+iy)%3==0 else 2)
            loft([plate(.69,-.45*d),plate(.66,-.48*d)],1,cap=True)
            panels+=1
    stats[name]=dict(truss_bays=bays,panels=panels,faces=len(faces))
    if faces:
        mesh=bpy.data.meshes.new('ExteriorDetail')
        faces[panel_face_start:]=[f[::-1] for f in faces[panel_face_start:]]
        mesh.from_pydata(verts,[],faces)
        mesh.update()
        part=bpy.data.objects.new('SM_OV_Trim_'+name,mesh)
        bpy.context.collection.objects.link(part)
        for mat in palette: mesh.materials.append(bpy.data.materials.new(mat))
        for poly,slot in zip(mesh.polygons,slots): poly.material_index=slot
        bpy.ops.object.select_all(action='DESELECT')
        part.select_set(True)
        bpy.context.view_layer.objects.active=part
        bpy.context.scene.unit_settings.system='METRIC'
        bpy.ops.export_scene.fbx(filepath=str(out/(part.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False)
    (out/'trim.json').write_text(json.dumps(stats,indent=2))
    print('OV_TRIM',name,stats[name],flush=True)
