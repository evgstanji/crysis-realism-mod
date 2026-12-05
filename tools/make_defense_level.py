"""Build the co-op Defense map from an installed copy of Crysis."""

import argparse
from collections import Counter
from copy import deepcopy
from math import hypot
from pathlib import Path
import shutil
import tempfile
import uuid
import xml.etree.ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile


MISSION = "mission_mission0.xml"
FACE_EAST = "0.70710678,0,0,-0.70710678"
VARIANTS = {
    "tank": ("tank", "coop_defense", "Defense - Onslaught"),
    "school": ("village", "coop_defense_school", "Defense - Recovery"),
}

# Keep the environment and the objects used by the stock navigation data.
# Gameplay entities are supplied by the Defense rules.
ENVIRONMENT_CLASSES = frozenset("""
    AIAnchor AdvancedDoor AmbientVolume AreaShape AreaSphere BasicEntity Cloud
    Constraint DecalPlacer DestroyableObject Door ExplosiveObject Fog GeomEntity
    InteractiveEntity Light ParticleEffect PressurizedObject RandomSoundVolume
    ReverbVolume RigidBodyEx Rope RopeEntity SimpleLight SmartObject
    SoundEventSpot VoxelObject WindArea
""".split())
SUPPLY_CLASSES = {"CustomAmmoPickup", "LAW", "ShiTen", "SCAR", "FY71", "DSG1", "Shotgun", "SOCOM"}
EDITOR_GEOMETRY = {
    "Brush", "Decal", "DistanceCloud", "Road", "River", "WaterShape", "WaterVolume", "Shape",
    "Portal", "VisArea", "OccluderArea", "GeomEntity", "VoxelObject", "Solid", "AINavigationModifier",
    "AIPath", "AIPoint", "AIReinforcementSpot", "AIWaves", "AIForbiddenArea", "AIForbiddenBoundary",
    "AIWalkability", "AIPerceptionModifier", "AISmartObject", "AICoverSurface",
}


def stable_id(name):
    return uuid.uuid5(uuid.NAMESPACE_OID, name)


def defense_mission(source, variant):
    mission = ET.fromstring(source)
    objects = mission.find("Objects")
    by_name = {entity.get("Name"): entity for entity in objects}
    next_id = max(int(entity.get("EntityId", "0")) for entity in objects) + 1
    if variant == "school":
        # The authored position of Nomad at the end of the hostage scene, upstairs.
        room = by_name["cine_2_endPoint_Nomad"]
        outpost, heading = room.get("Pos"), room.get("Rotate")
    else:
        tank = by_name["Stricklands_tank"]
        outpost, heading = tank.get("Pos"), FACE_EAST
    center_x, center_y, _ = map(float, outpost.split(","))
    for entity in list(objects):
        cls = entity.get("EntityClass")
        ambient = cls in ENVIRONMENT_CLASSES or entity.get("Type") in {
            "Decal", "DistanceCloud", "Portal", "VisArea", "OccluderArea",
        }
        if variant == "school" and (entity.get("Name") or "").lower().startswith("cine_"):
            # The hostage cutscene normally kicks the classroom door open.
            ambient = False
        stock_supply = False
        if variant == "school" and cls in SUPPLY_CLASSES and entity.get("Pos"):
            x, y, _ = map(float, entity.get("Pos").split(","))
            stock_supply = hypot(x - center_x, y - center_y) <= 175
        if not (ambient or stock_supply):
            objects.remove(entity)
            continue
        for tag in ("FlowGraph", "EventTargets", "Events"):
            for script in entity.findall(tag):
                entity.remove(script)

    def add_entity(name, entity_class, position, archetype=None, rotate=FACE_EAST):
        nonlocal next_id
        entity = ET.SubElement(objects, "Entity", Name=name, EntityClass=entity_class,
                               Pos=position, Rotate=rotate, EntityId=str(next_id),
                               EntityGuid=stable_id(name).hex[:16].upper(),
                               Layer="z_Main")
        next_id += 1
        if archetype:
            entity.set("Archetype", archetype)
        return entity

    spawn = add_entity("DefenseSchoolOutpost" if variant == "school" else "DefenseTankOutpost",
                       "SpawnPoint", outpost, rotate=heading)
    ET.SubElement(spawn, "Properties", bEnabled="1", teamName="")

    def add_points(prefix, positions):
        for i, position in enumerate(positions, 1):
            if position in by_name:
                position = by_name[position].get("Pos")
            add_entity(f"{prefix}{i}", "TagPoint", position)

    if variant == "school":
        add_points("DefenseApproach", ("1246.2,1538.6,104.85", "1249.5,1565.1,104.95",
                                       "1250.1,1564.8,104.95", "1244.6,1540.3,104.78",
                                       "1248.6,1564.8,104.95"))
        # Coordinates of the authored Village navigation nodes at the doors and stairs.
        south = ("1245.76,1541.3599,104.92109", "1245.67,1544.4702,105.281", "1244.9,1548.0298,105.281")
        north = ("1248.61,1562.8701,105.02014", "1247.1899,1561.2998,105.281", "1246.24,1558.2051,105.281",
                 "1246.13,1554.1401,105.281")
        stairs = ("1247.09,1550.5801,105.281", "1248.88,1550.5098,106.045", "1250.5482,1550.4017,106.84166",
                  "1250.5482,1551.6375,106.84166", "1248.91,1551.8999,107.633", "1247.27,1553.21,108.182")
        upstairs = ("1243.61,1557.27,108.225", "1243.42,1558.5801,108.218", "1242.29,1558.48,108.25",
                    "1240.77,1559.8999,108.225", "1236.85,1562.6499,108.225")
        for i, entrance in enumerate((south, north, north, south, north), 1):
            add_points(f"DefenseApproach{i}_", entrance + stairs + upstairs)
        add_points("DefenseSniper", ("School_Ambush_Shoot_12", "School_Ambush_Shoot_5"))
        scientist = by_name["cine_2_scientist_aniObj"]
        objective = add_entity("DefenseScientist", "AnimObject", scientist.get("Pos"), rotate=scientist.get("Rotate"))
        properties = deepcopy(scientist.find("Properties"))
        properties.find("Physics").set("bPhysicalize", "0")
        properties.set("bFreezable", "0")
        objective.append(properties)
        add_entity("DefenseSchoolTarget", "TagPoint", upstairs[-1])
        add_points("DefenseRoute_jeep_", ("1331.98,1628.30,105.7", "1322,1627,105.6", "1280,1568,105.1"))
        add_points("DefenseRoute_truck_", ("1236.34,1660.76,105.7", "1235,1645,105.7", "1235,1595,105.7"))
        add_entity("DefenseDrop_jeep", "TagPoint", by_name["Reinforcement_One_School_3"].get("Pos"))
        add_entity("DefenseDrop_truck", "TagPoint", by_name["School_Inside_P5"].get("Pos"))
        return ET.tostring(mission, encoding="utf-8")

    # The eastern flank is beyond the original red barrels on the reverse slope.
    add_points("DefenseApproach", ("LAW_nest_1_1", "RPG_dudes_shoot_at_3", "911,2361,235",
                                   "Stricklands_tank_shootat_7", "Stricklands_tank_shootat_5"))
    add_points("DefenseApproach1_", ("Stricklands_tank_shootat_6", "RPG_shoot_at_4", "Tank_idle_4"))
    add_points("DefenseApproach2_", ("Stricklands_tank_shootat_2", "RPG_dudes_shoot_at_1"))
    add_points("DefenseApproach3_", ("RPG_shoot_at_4", "Tank_idle_4"))
    add_points("DefenseApproach4_", ("Stricklands_tank_shootat_2", "RPG_dudes_shoot_at_1"))
    add_points("DefenseApproach5_", ("RPG_shoot_at_4", "Tank_idle_4"))
    add_points("DefenseSniper", ("AIAnchor3279", "AIAnchor1125", "AIAnchor1124"))
    add_points("DefenseRoute_jeep_", ("1190,2441,247", "1008,2343,245", "Tank_idle_5", "Tank_idle_4"))
    add_points("DefenseRoute_truck_", ("1214,2330,247", "1024,2344,245", "Tank_idle_5", "Tank_idle_4"))
    add_entity("DefenseDrop_jeep", "TagPoint", by_name["RPG_dudes_shoot_at_2"].get("Pos"))
    add_entity("DefenseDrop_truck", "TagPoint", by_name["RPG_dudes_shoot_at_2"].get("Pos"))

    # Terrain heights measured at the pickup positions inside the sandbag cover.
    frag_ground = (236.82, 236.90, 236.99, 237.06,
                   236.87, 236.97, 237.05, 237.09,
                   236.93, 237.02, 237.07, 237.11)
    for i, floor in enumerate(frag_ground):
        row, column = divmod(i, 4)
        x, y, z = 805.8 + column * 0.8, 2423.9 + row * 0.8, floor + 0.08
        add_entity(f"Defense_Frag_{i + 1:02d}", "CustomAmmoPickup", f"{x:.2f},{y:.2f},{z:.2f}",
                   r"Pickups.Weapons\Explosives.explosivegrenade")
    for i, floor in enumerate((236.87, 236.90, 236.86, 236.82, 236.70)):
        x = 808.7 + i * 1.1
        add_entity(f"Defense_LAW_{i + 1:02d}", "LAW", f"{x:.2f},2421.8,{floor + 0.12:.2f}", r"Pickups.Weapons\Heavy.LAW")

    gun = add_entity("DefenseGun", "ShiTen", "819.9,2423.3,236.5")
    mount = by_name["ShiTen9"].find("Properties")
    mount.find("MountedLimits").set("yaw", "90")
    gun.append(mount)
    return ET.tostring(mission, encoding="utf-8")


def editor_level(source, destination, game_mission, pickup_ids):
    game_objects = ET.fromstring(game_mission).find("Objects")
    runtime_names = Counter(obj.get("Name") for obj in game_objects)
    new_layer = "Defense"
    with ZipFile(source) as original, ZipFile(destination, "w", ZIP_DEFLATED) as cry:
        for entry in original.infolist():
            data = original.read(entry)
            if entry.filename.lower() == "level.editor_xml":
                level = ET.fromstring(data)
                mission = level.find("Missions/Mission")
                layers = mission.find("ObjectLayers")
                objects = mission.find("Objects")
                for layer in layers:
                    if layer.get("External") != "1":
                        continue
                    layer_file = source.parent / "Layers" / f"{layer.get('Name')}.lyr"
                    if layer_file.is_file():
                        objects.extend(ET.parse(layer_file).findall("Layer/LayerObjects/Object"))
                    layer.set("External", "0")
                for obj in list(objects):
                    name = obj.get("Name")
                    if runtime_names[name]:
                        runtime_names[name] -= 1
                    elif obj.get("Type") not in EDITOR_GEOMETRY:
                        objects.remove(obj)
                        continue
                    for child in list(obj):
                        if child.tag in {"FlowGraph", "EventTargets", "Events"}:
                            obj.remove(child)

                ET.SubElement(layers, "Layer", Name=new_layer, GUID="{" + str(stable_id(new_layer)).upper() + "}",
                              Hidden="0", Frozen="0", External="0", Exportable="1")
                for obj in game_objects:
                    name = obj.get("Name", "")
                    if not name.startswith("Defense") or obj.get("Layer") != "z_Main":
                        continue
                    cls = obj.get("EntityClass")
                    attributes = {key: obj.get(key) for key in ("Name", "EntityClass", "Pos", "Rotate")}
                    attributes.update(Type="TagPoint" if cls == "TagPoint" else "Entity", Layer=new_layer,
                                      Id="{" + str(stable_id(name)).upper() + "}")
                    if obj.get("Archetype"):
                        attributes.update(Type="EntityArchetype", Prototype=pickup_ids[obj.get("Archetype")])
                    editor_object = ET.SubElement(objects, "Object", attributes)
                    editor_object.extend(deepcopy(list(obj)))
                data = ET.tostring(level, encoding="utf-8")
            cry.writestr(entry.filename, data)


def build(game, mod, variant, with_editor=False):
    source_name, level, title = VARIANTS[variant]
    source = game / "Game" / "Levels" / source_name
    levels = mod / "Game" / "Levels" / "Multiplayer" / "TIA"
    levels.mkdir(parents=True, exist_ok=True)
    dest = levels / level
    pickup_ids = {}
    if with_editor and variant == "tank":
        with ZipFile(game / "Game" / "GameData.pak") as pak:
            entries = ET.fromstring(pak.read("Libs/EntityArchetypes/Pickups.xml"))
            pickup_ids = {"Pickups." + p.get("Name"): p.get("Id") for p in entries.iter("EntityPrototype")}
    with tempfile.TemporaryDirectory(dir=levels, prefix="defense-") as work:
        work = Path(work)
        with ZipFile(source / "level.pak") as original, ZipFile(work / "level.pak", "w", ZIP_DEFLATED) as pak:
            for entry in original.infolist():
                name = entry.filename.lower()
                if name == "moviedata.xml" or name.startswith("gametokens/"):
                    continue
                data = original.read(entry)
                if name == MISSION:
                    data = defense_mission(data, variant)
                    if with_editor:
                        editor_level(source / f"{source_name}.cry", work / f"{level}.cry", data, pickup_ids)
                elif name == "levelinfo.xml":
                    info = ET.fromstring(data)
                    info.set("Name", rf"Game\Levels\Multiplayer\TIA\{level}")
                    data = ET.tostring(info, encoding="utf-8")
                pak.writestr(entry.filename, data)

        meta = ET.parse(source / f"{source_name}.xml")
        rules = meta.find("Gamerules")
        rules.attrib.clear()
        rules.set("MP1", "TeamInstantAction")
        meta.find("HeaderText").set("text", title)
        ET.SubElement(meta.getroot(), "Display", Name=title)
        meta.write(work / f"{level}.xml", encoding="utf-8")
        for name in ("terraintexture.pak", meta.find("LoadingScreens").get("screen1"), meta.find("MiniMap").get("Filename")):
            if (source / name).is_file():
                shutil.copyfile(source / name, work / name)

        dest.mkdir(exist_ok=True)
        for file in work.iterdir():
            file.replace(dest / file.name)
    return dest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="Crysis installation directory")
    parser.add_argument("--variant", choices=VARIANTS, default="tank")
    parser.add_argument("--mod", type=Path, help="destination mod directory (defaults to Mods/CXPCoop)")
    parser.add_argument("--with-editor", action="store_true", help="also build the editable Sandbox 2 .cry file")
    args = parser.parse_args()
    print(build(args.game, args.mod or args.game / "Mods" / "CXPCoop", args.variant, args.with_editor))
