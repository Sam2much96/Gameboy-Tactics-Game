class_name Unit
extends Sprite2D

# Shared grid-bound character state — mirrors GB's `struct GameCharacter`
# (src/characters/player_character.c) but carries real battle stats, since
# Godot's Sprite2D already renders a 16x16 sprite directly (no need to
# reassemble one from four 8x8 OAM tiles the way the GB build does).

enum Faction { PLAYER, ENEMY }
enum Dir { DOWN, LEFT, RIGHT, UP }

const STEP_TIME := 0.2  # ~ GB's MOVE_DELAY (12 frames @ ~60fps)

const DEFEAT_FLASH_COUNT := 5
const DEFEAT_FLASH_TIME := 0.08

var faction: Faction = Faction.PLAYER

var max_hp: int = 10
var atk: int = 5
var def: int = 2
var max_mp: int = 0

var hp: int
var mp: int

var facing: Dir = Dir.DOWN

## Emitted as the unit starts each step of move_along(), with the cell it is
## stepping into, so the camera can follow a walking unit.
signal stepped(cell: Vector2i)

## Runtime cell. Subclasses copy their UnitStats.start_cell into this during
## _ready(), before battle_manager.gd lays out the battlefield, so start
## positions live in .tres data rather than scene/code literals.
var grid_pos: Vector2i = Vector2i.ZERO

func _ready() -> void:
	hp = max_hp
	mp = max_mp
	position = grid_to_world(grid_pos)
	_apply_frame()

## Cell → pixel centre. Delegates to TacticsGrid so units and the grid never
## drift apart if the cell size changes.
func grid_to_world(cell: Vector2i) -> Vector2:
	return TacticsGrid.grid_to_world(cell)

func is_alive() -> bool:
	return hp > 0

func take_damage(amount: int) -> void:
	hp = max(hp - amount, 0)

## Walks one tile at a time along `path` (path[0] must be the unit's current
## cell), updating facing from each step's direction — mirrors main.c's
## move_path_step loop. Subclasses only customise how `facing` is rendered.
func move_along(path: Array[Vector2i]) -> void:
	if path.size() < 2:
		return
	for i in range(1, path.size()):
		var step: Vector2i = path[i]
		facing = _direction_from_delta(step - path[i - 1])
		_apply_frame()
		grid_pos = step
		stepped.emit(step)
		var tween := create_tween()
		tween.tween_property(self, "position", grid_to_world(step), STEP_TIME)
		await tween.finished

func face_towards(target: Vector2i) -> void:
	facing = _direction_from_delta(target - grid_pos)
	_apply_frame()

func _direction_from_delta(delta: Vector2i) -> Dir:
	if abs(delta.x) >= abs(delta.y):
		return Dir.RIGHT if delta.x >= 0 else Dir.LEFT
	return Dir.DOWN if delta.y >= 0 else Dir.UP

func _apply_frame() -> void:
	frame = facing

## Battle-ending "you defeated this unit" feedback — flickers the sprite a
## few times, then leaves it hidden. Shared by both PlayerUnit and
## EnemyUnit (whichever side lost), so it lives on the base class rather
## than either subclass.
func play_defeat() -> void:
	for i in DEFEAT_FLASH_COUNT:
		visible = false
		await get_tree().create_timer(DEFEAT_FLASH_TIME).timeout
		visible = true
		await get_tree().create_timer(DEFEAT_FLASH_TIME).timeout
	visible = false
