class_name TreasureChest
extends Sprite2D

## The treasure chest on the board (weapons/treasure_chest.png: frame 0 shut,
## frame 1 open). When the player walks onto or across its cell,
## BattleManager calls try_open():
##   - MP not full: the chest opens, refills the player's MP and stays open
##     (empty) for the rest of the battle.
##   - MP already full: it stays shut, so it is still there for later.

const CLOSED_FRAME := 0
const OPEN_FRAME := 1

const REFILL_TEXT := "MP REFILLED"
const FULL_TEXT := "CANNOT OPEN"

var is_open := false


func _ready() -> void:
	frame = CLOSED_FRAME


## The board cell the chest stands on.
func cell() -> Vector2i:
	return Vector2i((position / TacticsGrid.CELL_PX).floor())


## Tries to open the chest for `unit`. Returns the line to announce, or ""
## when there is nothing to say (the chest was already emptied).
func try_open(unit: Unit) -> String:
	if is_open:
		return ""
	if unit.mp >= unit.max_mp:
		return FULL_TEXT
	unit.mp = unit.max_mp
	is_open = true
	frame = OPEN_FRAME
	return REFILL_TEXT
