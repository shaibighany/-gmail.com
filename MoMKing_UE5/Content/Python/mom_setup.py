"""
Master of Monsters KING - one-click editor setup.

Run inside the Unreal Editor:  Tools > Execute Python Script... > Content/Python/mom_setup.py
(or in the Output Log, Python mode:  py "mom_setup.py")

It does, and is safe to run again:
  1. Imports RawAssets/ (UI pictures, music, button sound) into /Game/MoM/...
  2. Copies RawAssets/Movies/menu-bg.mp4 to Content/Movies (animated menu background)
  3. Builds the red/cyan glasses material  /Game/MoM/Materials/M_MoM_Anaglyph
  4. Creates the two levels  /Game/MoM/Maps/L_MainMenu  and  /Game/MoM/Maps/L_Battle
     (L_Battle = placeholder hex battlefield with towers, to test 3D and the glasses mode)

UNTESTED: written without access to the editor. If a step fails, the Output Log says which one.
"""
import os
import shutil
import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
RAW = os.path.join(PROJECT, "RawAssets")
CONTENT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log("[MoM setup] " + msg)


# ---------------------------------------------------------------- 1. import
def import_folder(src_dir, dest_path, exts):
    if not os.path.isdir(src_dir):
        unreal.log_warning("[MoM setup] missing folder " + src_dir)
        return []
    tasks = []
    for name in sorted(os.listdir(src_dir)):
        if os.path.splitext(name)[1].lower() not in exts:
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(src_dir, name)
        t.destination_path = dest_path
        t.automated = True
        t.replace_existing = True
        t.save = True
        tasks.append(t)
    AT.import_asset_tasks(tasks)
    paths = []
    for t in tasks:
        paths.extend(t.imported_object_paths or [])
    log("imported %d files into %s" % (len(paths), dest_path))
    return paths


def setup_ui_textures(paths):
    for p in paths:
        tex = unreal.load_asset(p)
        if not isinstance(tex, unreal.Texture2D):
            continue
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)  # UserInterface2D (RGBA)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("never_stream", True)
        EAL.save_loaded_asset(tex)


def setup_music(paths):
    for p in paths:
        snd = unreal.load_asset(p)
        if isinstance(snd, unreal.SoundWave):
            snd.set_editor_property("looping", False)
            try:
                snd.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
            except Exception:
                pass
            EAL.save_loaded_asset(snd)


def step_import():
    ui = import_folder(os.path.join(RAW, "UI"), "/Game/MoM/UI", {".png", ".jpg", ".jpeg"})
    setup_ui_textures(ui)
    music = import_folder(os.path.join(RAW, "Audio", "Music"), "/Game/MoM/Audio/Music", {".ogg", ".wav", ".flac"})
    setup_music(music)
    import_folder(os.path.join(RAW, "Audio", "SFX"), "/Game/MoM/Audio/SFX", {".wav", ".ogg"})
    fonts = os.path.join(RAW, "Fonts")
    if os.path.isdir(fonts):
        # Optional: put an Arabic .ttf here and rename the resulting Font asset to F_MoM_Arabic
        import_folder(fonts, "/Game/MoM/UI/Fonts", {".ttf", ".otf"})


def step_movies():
    src = os.path.join(RAW, "Movies")
    dst = os.path.join(CONTENT, "Movies")
    if not os.path.isdir(src):
        return
    os.makedirs(dst, exist_ok=True)
    for name in os.listdir(src):
        shutil.copy2(os.path.join(src, name), os.path.join(dst, name))
    log("movies copied to " + dst)


# ---------------------------------------------------------------- 2. anaglyph material
ANAGLYPH_HLSL = r"""
// L = left eye picture, R = right eye picture (both already tone-mapped)
float3 lumW = float3(0.299, 0.587, 0.114);
float lumL = dot(L, lumW);
float lumR = dot(R, lumW);
// Style 0 = full colour, 1 = half colour (gentler), 2 = gray (least eye strain)
if (Style < 0.5) return float3(L.r, R.g, R.b);
if (Style < 1.5) return float3(lumL, R.g, R.b);
return float3(lumL, lumR, lumR);
"""


def enum_value(enum_cls, *names):
    for n in names:
        if hasattr(enum_cls, n):
            return getattr(enum_cls, n)
    raise AttributeError("none of %s in %s" % (names, enum_cls))


def step_material():
    path = "/Game/MoM/Materials/M_MoM_Anaglyph"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mat = AT.create_asset("M_MoM_Anaglyph", "/Game/MoM/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", enum_value(
        unreal.BlendableLocation, "BL_SCENE_COLOR_AFTER_TONEMAPPING", "BL_AFTER_TONEMAPPING"))

    default_tex = unreal.load_asset("/Engine/EngineResources/Black")
    screen = MEL.create_material_expression(mat, unreal.MaterialExpressionScreenPosition, -900, 0)

    def eye(name, y):
        s = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -600, y)
        s.set_editor_property("parameter_name", name)
        if default_tex:
            s.set_editor_property("texture", default_tex)
        # Render targets are created with bForceLinearGamma -> read raw values
        s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        MEL.connect_material_expressions(screen, "ViewportUV", s, "UVs")
        return s

    left = eye("LeftEye", -200)
    right = eye("RightEye", 150)
    style = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 450)
    style.set_editor_property("parameter_name", "Style")
    style.set_editor_property("default_value", 1.0)

    custom = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -250, 0)
    custom.set_editor_property("code", ANAGLYPH_HLSL)
    custom.set_editor_property("description", "MoM Anaglyph")
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for n in ("L", "R", "Style"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        inputs.append(ci)
    custom.set_editor_property("inputs", inputs)
    MEL.connect_material_expressions(left, "RGB", custom, "L")
    MEL.connect_material_expressions(right, "RGB", custom, "R")
    MEL.connect_material_expressions(style, "", custom, "Style")
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("built " + path)


# ---------------------------------------------------------------- 3. levels
def spawn(cls, loc, rot=unreal.Rotator(0, 0, 0)):
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    return eas.spawn_actor_from_class(cls, unreal.Vector(*loc), rot)


def mesh_actor(mesh_path, loc, scale, label):
    a = spawn(unreal.StaticMeshActor, loc)
    a.static_mesh_component.set_static_mesh(unreal.load_asset(mesh_path))
    a.set_actor_scale3d(unreal.Vector(*scale))
    a.set_actor_label(label)
    return a


def lighting():
    sun = spawn(unreal.DirectionalLight, (0, 0, 1000), unreal.Rotator(0, -40, 35))
    sun.light_component.set_editor_property("intensity", 8.0)
    try:
        sun.light_component.set_editor_property("atmosphere_sun_light", True)
    except Exception:
        pass
    spawn(unreal.SkyAtmosphere, (0, 0, 0))
    sky = spawn(unreal.SkyLight, (0, 0, 500))
    sky.light_component.set_editor_property("real_time_capture", True)
    spawn(unreal.ExponentialHeightFog, (0, 0, 0))


def set_game_mode(class_path):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm = unreal.load_class(None, class_path)
    if gm:
        world.get_world_settings().set_editor_property("default_game_mode", gm)


def step_levels():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

    # Main menu: the menu is UI over a video, the level only needs light
    if not EAL.does_asset_exist("/Game/MoM/Maps/L_MainMenu"):
        les.new_level("/Game/MoM/Maps/L_MainMenu")
        lighting()
        spawn(unreal.PlayerStart, (0, 0, 200))
        set_game_mode("/Script/MoMKing.MoMMenuGameMode")
        les.save_current_level()
        log("created L_MainMenu")

    # Battle: placeholder hex field + towers so depth is easy to see with the glasses
    if not EAL.does_asset_exist("/Game/MoM/Maps/L_Battle"):
        les.new_level("/Game/MoM/Maps/L_Battle")
        lighting()
        size = 200.0  # hex radius in cm
        import math
        w = math.sqrt(3) * size
        for row in range(10):
            for col in range(12):
                x = col * w + (w / 2 if row % 2 else 0) - 6 * w
                y = row * 1.5 * size - 7.5 * size
                # GUESS placeholder: cylinder = hex tile until the real hex meshes exist
                mesh_actor("/Engine/BasicShapes/Cylinder", (x, y, 0), (3.4, 3.4, 0.2), "Hex_%d_%d" % (row, col))
        for i, (x, y) in enumerate([(-900, -700), (900, 700), (0, 0), (-1200, 800), (1200, -800)]):
            mesh_actor("/Engine/BasicShapes/Cone", (x, y, 150), (1.5, 1.5, 3.0), "Tower_%d" % i)
        ps = spawn(unreal.PlayerStart, (0, -800, 200))
        set_game_mode("/Script/MoMKing.MoMGameMode")
        les.save_current_level()
        log("created L_Battle")


def main():
    for name, fn in (("import", step_import), ("movies", step_movies),
                     ("material", step_material), ("levels", step_levels)):
        try:
            fn()
        except Exception as e:  # keep going, report clearly
            unreal.log_error("[MoM setup] step '%s' failed: %s" % (name, e))
    log("done. Press Play in L_MainMenu.")


main()
