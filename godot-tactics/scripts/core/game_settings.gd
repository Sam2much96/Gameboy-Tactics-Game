extends Node

## Persistent player preferences, kept in an autoload so they survive scene
## changes. The music toggle controls the existing Music autoload's player and
## the game-speed value is applied through Engine.time_scale, which scales the
## battle's timers and tweens without every battle script needing to know
## about the setting. Values are saved to user:// so they also survive a
## restart.

const CONFIG_PATH := "user://settings.cfg"
const MUSIC_PLAYER_PATH := "/root/Music/AudioStreamPlayer"

const MIN_GAME_SPEED := 0.5
const MAX_GAME_SPEED := 2.0
const GAME_SPEED_STEP := 0.1
const DEFAULT_GAME_SPEED := 1.0

signal music_enabled_changed(enabled: bool)
signal game_speed_changed(speed: float)

var music_enabled: bool = true
var game_speed: float = DEFAULT_GAME_SPEED

func _ready() -> void:
	_load()
	_apply_music()
	_apply_game_speed()

func set_music_enabled(enabled: bool) -> void:
	if music_enabled == enabled:
		return
	music_enabled = enabled
	_apply_music()
	_save()
	music_enabled_changed.emit(music_enabled)

func toggle_music() -> void:
	set_music_enabled(not music_enabled)

func set_game_speed(speed: float) -> void:
	var snapped := clampf(
		snappedf(speed, GAME_SPEED_STEP), MIN_GAME_SPEED, MAX_GAME_SPEED
	)
	if is_equal_approx(game_speed, snapped):
		return
	game_speed = snapped
	_apply_game_speed()
	_save()
	game_speed_changed.emit(game_speed)

func _apply_music() -> void:
	var player := get_node_or_null(MUSIC_PLAYER_PATH) as AudioStreamPlayer
	if player != null:
		player.stream_paused = not music_enabled

func _apply_game_speed() -> void:
	Engine.time_scale = game_speed

func _load() -> void:
	var config := ConfigFile.new()
	if config.load(CONFIG_PATH) != OK:
		return
	music_enabled = bool(config.get_value("audio", "music_enabled", music_enabled))
	game_speed = clampf(
		snappedf(
			float(config.get_value("gameplay", "game_speed", game_speed)),
			GAME_SPEED_STEP
		),
		MIN_GAME_SPEED,
		MAX_GAME_SPEED
	)

func _save() -> void:
	var config := ConfigFile.new()
	config.set_value("audio", "music_enabled", music_enabled)
	config.set_value("gameplay", "game_speed", game_speed)
	config.save(CONFIG_PATH)
