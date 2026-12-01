class_name ScenePaths
extends Resource

## Scene transition targets, kept in resources/scene_paths.tres so the
## battle/title scenes are data rather than path literals in scripts or
## hardcoded on individual nodes.

@export_file("*.tscn") var title_scene: String
@export_file("*.tscn") var battle_scene: String
@export_file("*.tscn") var settings_scene: String
