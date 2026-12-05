@tool
extends EditorScript

const Exporter = preload("res://export.gd")

# Called when the script is executed (using File -> Run in Script Editor).
func _run() -> void:
	Exporter.export(EditorInterface.get_edited_scene_root())
