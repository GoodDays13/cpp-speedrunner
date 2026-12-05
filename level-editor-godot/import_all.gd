@tool
extends EditorScript

const INPUT_DIR = "res://../assets/levels/"
const OUTPUT_DIR = "res://levels/"  # same folder export_all reads
# adjust these paths to your prefabs
const PLAYER_PREFAB = preload("res://prefabs/player.tscn")
const FLOOR_PREFAB = preload("res://prefabs/floor.tscn")
const END_PREFAB = preload("res://prefabs/end.tscn")
const DEATH_PREFAB = preload("res://prefabs/death.tscn")
const DEATH_PLANE_PREFAB = preload("res://prefabs/death_plane.tscn")
const TAG_NAMES = ["floor", "end", "kill", "no_draw"]  # bit order
const PIXELS_PER_BLOCK = 128

func _run() -> void:
	var input_path = ProjectSettings.globalize_path("res://").path_join(INPUT_DIR.trim_prefix("res://")).simplify_path()
	DirAccess.make_dir_recursive_absolute(OUTPUT_DIR)
	for file_name in DirAccess.get_files_at(input_path):
		if file_name.get_extension() != "lvl":
			continue
		var scene_path = OUTPUT_DIR + file_name.get_basename() + ".tscn"
		if FileAccess.file_exists(scene_path):
			print("Skipped existing ", scene_path)
			continue
		import_level(input_path.path_join(file_name), scene_path)

func import_level(level_path: String, scene_path: String) -> void:
	var file = FileAccess.open(level_path, FileAccess.READ)
	if file == null:
		push_error("Could not open %s" % level_path)
		return

	if file.get_buffer(4) == "SRLV".to_ascii_buffer():
		file.get_32()  # version
	else:
		file.seek(0)  # old file, no header

	var root = Node2D.new()
	root.name = scene_path.get_file().get_basename()
	add_object(root, file, true)
	while file.get_position() < file.get_length():
		add_object(root, file, false)

	var scene = PackedScene.new()
	scene.pack(root)
	var error = ResourceSaver.save(scene, scene_path)
	print("Imported " if error == OK else "FAILED ", scene_path)
	root.free()

func add_object(root: Node, file: FileAccess, is_player: bool) -> void:
	# read in the same order the exporter writes
	var object_data = {}
	object_data["position"] = Vector2(file.get_float(), file.get_float())
	object_data["scale"] = Vector2(file.get_float(), file.get_float())
	object_data["color"] = Color(file.get_float(), file.get_float(), file.get_float(), file.get_float())
	var flags = 0 if is_player else file.get_32()

	var tags = ["player"] if is_player else []
	for bit in TAG_NAMES.size():
		if flags & (1 << bit):
			tags.append(TAG_NAMES[bit])

	var prefab = FLOOR_PREFAB
	if is_player:
		prefab = PLAYER_PREFAB
	elif "end" in tags:
		prefab = END_PREFAB
	elif "kill" in tags and "no_draw" in tags:
		prefab = DEATH_PLANE_PREFAB
	elif "kill" in tags:
		prefab = DEATH_PREFAB
	
	var node = prefab.instantiate(PackedScene.GEN_EDIT_STATE_INSTANCE)
	root.add_child(node, true)
	node.owner = root  # needed so it gets saved
	var position = object_data["position"]
	node.position = Vector2(position.x, -position.y) * PIXELS_PER_BLOCK
	node.scale = object_data["scale"]
	node.color = object_data["color"]
	node.set_meta("tags", tags)
