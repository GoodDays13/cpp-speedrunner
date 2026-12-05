@tool
extends EditorScript

const Exporter = preload("res://export.gd")
const LEVEL_DIR = "res://levels/"  # wherever your level scenes live

func _run() -> void:
	for file in DirAccess.get_files_at(LEVEL_DIR):
		if file.get_extension() == "tscn":
			var root = load(LEVEL_DIR + file).instantiate()
			Exporter.export(root)
			root.free()
