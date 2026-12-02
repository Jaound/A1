"""Render the base construction catalog in OVBase::Kind order with Blender -b -P."""
import os
import subprocess
import tempfile
from pathlib import Path

import bpy
from mathutils import Vector

assets = Path(os.environ.get("OV_BASE_ASSET_ROOT", Path(__file__).resolve().parents[4] / "OrbitalVanguardAssets"))
source = assets / "Source" / "Base"
folders = (
    "기지 코어 모듈", "일자 통로 모듈", "사거리 통로 모듈", "자원 저장소", "소형 조선소", "소형 접안 모듈",
    "중형 조선소", "대형 조선소", "초대형 조선소", "중형 접안 모듈", "대형 접안 모듈", "초대형 접안 모듈",
    "물류 터미널 모듈", "연구소 모듈", "영웅 아카데미 모듈", "인원 지원소", "방어 플랫폼 모듈", "레이더 모듈", "기지 보호 모듈",
)
output = Path(os.environ.get("OV_CATALOG_OUTPUT", Path(tempfile.gettempdir()) / "OVBaseCatalog"))
output.mkdir(parents=True, exist_ok=True)
for index, folder in enumerate(folders):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    model, = (source / folder).rglob("*.fbx")
    bpy.ops.import_scene.fbx(filepath=str(model))
    scene = bpy.context.scene
    points = [obj.matrix_world @ Vector(p) for obj in scene.objects if obj.type == "MESH" for p in obj.bound_box]
    center = Vector([(min(p[j] for p in points) + max(p[j] for p in points)) / 2 for j in range(3)])
    radius = max((p-center).length for p in points)
    bpy.ops.object.camera_add(location=center + Vector((-1.3, -1.6, 1.1)).normalized() * radius * 3)
    camera = bpy.context.object
    camera.rotation_euler = (center-camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    rotation = camera.rotation_euler.to_matrix().transposed()
    local = [rotation @ (p-center) for p in points]
    camera.data.ortho_scale = 2.06 * max(max(abs(p.x), abs(p.y)) for p in local)
    camera.data.clip_start = max(.001, radius / 1000)
    camera.data.clip_end = radius * 8
    scene.camera = camera
    scene.render.engine = "BLENDER_WORKBENCH"
    shade = scene.display.shading
    shade.light = "STUDIO"
    shade.color_type = "SINGLE"
    shade.single_color = (.57,.72,.79)
    shade.show_cavity = True
    shade.show_shadows = True
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = 256
    scene.render.resolution_percentage = 100
    scene.render.filepath = str(output / f"module{index:02}.png")
    bpy.ops.render.render(write_still=True)
subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(output/"module%02d.png"),
                "-vf", "tile=5x4", "-frames:v", "1", str(output/"T_BaseCatalog.png")], check=True)
