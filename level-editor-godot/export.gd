@tool
const OUT_DIR = "res://../assets/levels/"

# Called when the script is executed (using File -> Run in Script Editor).
static func export(root: Node) -> void:
	var level_name = root.scene_file_path.get_file().get_basename()

	var level = {}
	level["objects"] = []
	for item in root.get_children():
		var object_data = {}
		object_data["position"] = {
			"x": round(item.transform.origin.x)/128,
			"y": -round(item.transform.origin.y)/128
		}
		object_data["scale"] = {
			"x": round(item.transform.x.x * 16) / 16,
			"y": round(item.transform.y.y * 16) / 16
		}
		object_data["color"] = {
			"r": item.color.r,
			"g": item.color.g,
			"b": item.color.b,
			"a": item.color.a,
		}
		if "player" in item.get_meta("tags"):
			level["player"] = object_data
		else:
			object_data["tags"] = item.get_meta("tags")
			level["objects"].append(object_data)
	
	if not level.has("player"):
		push_error("Export failed: no player in level '%s'" % level_name)
		return
	
	var path = ProjectSettings.globalize_path("res://").path_join(OUT_DIR.trim_prefix("res://")).simplify_path()
	var binary = FileAccess.open(path.path_join(level_name + ".lvl"), FileAccess.WRITE)
	if binary == null:
		push_error("Export failed: %s" % error_string(FileAccess.get_open_error()))
		return
	
	binary.store_string("SRLV") # Magic
	binary.store_32(1) # Version
	binary.store_float(level['player']['position']['x'])
	binary.store_float(level['player']['position']['y'])
	binary.store_float(level['player']['scale']['x'])
	binary.store_float(level['player']['scale']['y'])
	binary.store_float(level['player']['color']['r'])
	binary.store_float(level['player']['color']['g'])
	binary.store_float(level['player']['color']['b'])
	binary.store_float(level['player']['color']['a'])
	for object in level['objects']:
		binary.store_float(object['position']['x'])
		binary.store_float(object['position']['y'])
		binary.store_float(object['scale']['x'])
		binary.store_float(object['scale']['y'])
		binary.store_float(object['color']['r'])
		binary.store_float(object['color']['g'])
		binary.store_float(object['color']['b'])
		binary.store_float(object['color']['a'])
		var flags = 0
		var tag_map = {'floor': 0, 'end': 1, 'kill': 2, 'no_draw': 3}
		for tag in object['tags']:
			if tag in tag_map:
				flags |= 1 << tag_map[tag]
		binary.store_32(flags)
	print("Successfully exported ", level_name)
