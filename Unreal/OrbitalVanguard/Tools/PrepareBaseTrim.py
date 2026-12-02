"""Build short face collars and sparse suspended pods from the actual defence platform underside."""
import json
import math
import os
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

prepared = Path(os.environ['OV_BASE_STAGE3_PREPARED'])
detail = Path(os.environ['OV_BASE_DETAIL'])
out = Path(os.environ['OV_BASE_TRIM_OUTPUT'])
out.mkdir(parents=True, exist_ok=True)
ports = json.loads((Path(os.environ.get('OV_BASE_PORT_OUTPUT',prepared/'FittedPorts'))/'ports.json').read_text())
sources = {name: prepared/f'SM_OV_Base_{name}.fbx' for name in ports}
for name,stage in [('YardSmall',2),('DockStandard',2),('StorageVault',1)]:
    sources[name] = detail/f'Stage{stage}'/name/f'SM_OV_Base_{name}.fbx'

up = Vector((0,0,1))
octagon = [(-.55,-1),(.55,-1),(1,-.55),(1,.55),(.55,1),(-.55,1),(-1,.55),(-1,-.55)]
palette = ['HullPlate','Graphite','Titanium']

def source_mesh(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path),use_image_search=False)
    obj, = [o for o in bpy.context.scene.objects if o.type=='MESH']
    obj.data.transform(obj.matrix_world)
    obj.matrix_world.identity()
    bpy.context.view_layer.update()
    return obj

def underside_template():
    obj=source_mesh(sources['DefensePlatform'])
    # Clip below the circular side wall and behind the rectangular access block.
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    for point,normal in [((0,0,13.45),(0,0,1)),((0,-28,0),(0,-1,0))]:
        bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                              plane_co=point,plane_no=normal,clear_outer=True)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.18)
    bm.to_mesh(obj.data)
    bm.free()
    bpy.context.view_layer.objects.active=obj
    obj.data.remesh_voxel_size=.40
    bpy.ops.object.voxel_remesh()
    dec=obj.modifiers.new('Underside silhouette','DECIMATE')
    dec.ratio=min(1,1400/max(1,len(obj.data.polygons)*2))
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.modifier_apply(modifier=dec.name)
    mesh=obj.data
    mesh.calc_loop_triangles()
    points=[(v.co-Vector((12.5,-10.8,13.45)))/19 for v in mesh.vertices]
    triangles=[tuple(t.vertices) for t in mesh.loop_triangles]
    if not 200 <= len(triangles) <= 8192: raise ValueError(("pod triangle budget",len(triangles)))
    return points,triangles

pod_points,pod_faces=underside_template()
stats={}
for name,path in sources.items():
    obj=source_mesh(path)
    tree=BVHTree.FromObject(obj,bpy.context.evaluated_depsgraph_get())
    verts,faces,slots=[],[],[]
    def loft(rings,slot,closed=False,cap=False):
        n=len(rings[0])
        start=len(verts)
        for ring in rings: verts.extend(ring)
        for i in range(len(rings) if closed else len(rings)-1):
            a=start+i*n
            b=start+((i+1)%len(rings))*n
            for j in range(n):
                k=(j+1)%n
                faces.append((a+j,a+k,b+k,b+j))
                slots.append(slot)
        if cap:
            faces.extend([tuple(range(start+n-1,start-1,-1)),tuple(range(b,b+n))])
            slots.extend([slot,slot])

    for key,ref in ports.get(name,{}).items():
        if key=='bay_trials': continue
        x,y,z=ref['face_cm']
        center=Vector((x,-y,z))*.01
        axis=Vector(dict(XN=(-1,0,0),XP=(1,0,0),YN=(0,1,0),YP=(0,-1,0))[ref['physical']])
        side=up.cross(axis)
        loft([[center+axis*d+side*x*w+up*y*h for x,y in octagon]
              for d,w,h in [(-.43,2.36,2.86),(-.35,2.47,2.97),(-.19,2.47,2.97),(-.16,2.26,2.76)]],2)

    bounds=list(map(Vector,obj.bound_box))
    low=Vector([min(v[i] for v in bounds) for i in range(3)])
    high=Vector([max(v[i] for v in bounds) for i in range(3)])
    span=high-low
    radius=max(2.1,min(8.2,min(span.x,span.y)*.103))
    gap=max(.85,radius*.32)
    candidates=[]
    for ix in range(1,21):
        for iy in range(1,15):
            x=low.x+span.x*ix/21
            y=low.y+span.y*iy/15
            zs=[]
            for dx,dy in [(0,0)]+[(math.cos(a*math.pi/4),math.sin(a*math.pi/4)) for a in range(8)]:
                p,n,_,_=tree.ray_cast(Vector((x+radius*dx,y+radius*dy,low.z-1)),up,span.z+2)
                if p is None or abs(n.z)<.82 or p.z>low.z+.26*span.z: break
                zs.append(p.z)
            if len(zs)==9 and max(zs)-min(zs)<.75: candidates.append((x,y,min(zs)))
    pods=[]
    # No suspended duplicate underneath modules with an existing sculpted belly.
    if name not in ('DefensePlatform','ShieldBastion','ResearchLab'):
        columns=3 if span.x>120 else 2
        for i in range(columns):
            for j in range(2):
                x=low.x+span.x*(.22+.56*i/(columns-1))
                y=low.y+span.y*(.26+.48*j)
                choices=[p for p in candidates if all(math.hypot(p[0]-a,p[1]-b)>3.15*radius for a,b,_ in pods)]
                if not choices: continue
                p=min(choices,key=lambda p:math.hypot(p[0]-x,p[1]-y))
                if math.hypot(p[0]-x,p[1]-y)<=max(1.8*radius,.19*min(span.x,span.y)): pods.append(p)
    circle=[(math.cos(a*math.tau/24),math.sin(a*math.tau/24)) for a in range(24)]
    for x,y,z in pods:
        datum=Vector((x,y,z-gap))
        start=len(verts)
        verts.extend(datum+v*radius for v in pod_points)
        for f in pod_faces:
            faces.append(tuple(start+k for k in f))
            h=pod_points[f[0]].z
            slots.append(0 if h>-.08 else 2 if h>-.28 else 1)
        def disc(r,h):
            return [datum+Vector((dx*r,dy*r,h)) for dx,dy in circle]
        # The small donor's lattice falls below pixel size at fleet-camera distances.
        # Retain its funnel in the centre and carry the ring and braces in the silhouette.
        loft([disc(radius*.96,-radius*.12),disc(radius,-radius*.075),disc(radius,.015),
              disc(radius*.94,radius*.04),disc(radius*.20,radius*.04)],0,cap=True)
        loft([disc(radius*.76,-radius*.30),disc(radius*.79,-radius*.27),
              disc(radius*.79,-radius*.22),disc(radius*.75,-radius*.20)],2)
        loft([disc(radius*.20,-radius*.55),disc(radius*.32,-radius*.40),
              disc(radius*.61,-radius*.31),disc(radius*.70,-radius*.27)],1)
        for i in range(12):
            a=i*math.tau/12
            b=(i+1)*math.tau/12
            def brace(angle1,r1,h1,angle2,r2,h2):
                ends=[datum+Vector((math.cos(t)*r*radius,math.sin(t)*r*radius,h*radius))
                      for t,r,h in [(angle1,r1,h1),(angle2,r2,h2)]]
                axis=(ends[1]-ends[0]).normalized()
                side=axis.cross(up).normalized()*radius*.025
                across=axis.cross(side)
                loft([[end+v for v in [side,across,-side,-across]] for end in ends],2,cap=True)
            brace(a,.96,-.095,b,.77,-.245)
            brace(b,.96,-.095,a,.77,-.245)
        loft([disc(radius*.22,0),disc(radius*.17,gap*.32),disc(radius*.17,gap+.8)],1,cap=True)
    stats[name]=dict(pods=len(pods),radius_m=radius,clear_gap_m=gap,faces=len(faces))
    if not faces: raise ValueError((name,'no replacement geometry'))
    mesh=bpy.data.meshes.new('ExteriorDetail')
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
