class_name CustomMap
extends RefCounted

## One custom battle map for Multiplayer: what the map generator makes, the
## editor changes, MapLibrary saves as text and MapCode packs into a password.
##
## A map is only gameplay data: its theme, its size, which cells are rock
## (blocking) and which are ground, where the hero starts, where 1 to
## MAX_MONSTERS monsters start, and an optional treasure chest. Which tile is
## drawn on each cell (a grass tuft, a cactus, a skull...) is picked from the
## theme by the cell's position (tile_for()), so the same map always looks the
## same, whether it was generated, loaded from text or typed in as a code.
##
## Text format (letters only, so everything in it can be typed on the
## WriterUI keyboard). The first line is the theme's name; every line after it
## is one row of the board, one letter per cell:
##
##     GRASS
##     ooooooooXo
##     oHooXooMoo
##     ooooXooooo
##     ooCoooooMo
##
##   o  ground          X  rock (blocks movement)
##   H  hero's start    M  a monster's start    C  the treasure chest
##
## Letters are read case-insensitively. A short row is padded with ground, and
## any other letter is read as ground.

enum MapTheme { GRASS, DESERT, DUNGEON }

## The theme names used on the text format's first line, by MapTheme value.
const THEME_NAMES: Array[String] = ["GRASS", "DESERT", "DUNGEON"]

const GROUND := "o"
const ROCK := "X"
const HERO := "H"
const MONSTER := "M"
const CHEST := "C"

## Board size limits on each axis, in cells. MapCode stores each side in 4
## bits from MIN_SIDE, so MAX_SIDE cannot go past MIN_SIDE + 15.
const MIN_SIDE := 4
const MAX_SIDE := 16

const MAX_MONSTERS := 8

## Tiles each theme paints, from resources/terrain_tileset.tres: the atlas
## source, then [atlas coords, weight] choices for ground and for rock. Every
## ground tile here has no collision and every rock tile has one, so the
## battle's own walkability (TacticsGrid.is_walkable()) matches the map.
const THEME_TILES := {
	MapTheme.GRASS: {
		"source": 0,
		"ground": [[Vector2i(23, 0), 8], [Vector2i(0, 0), 3], [Vector2i(22, 0), 1]],
		"rock": [[Vector2i(4, 0), 3], [Vector2i(7, 0), 1]],
	},
	MapTheme.DESERT: {
		"source": 0,
		"ground": [[Vector2i(6, 0), 14], [Vector2i(20, 0), 1]],
		"rock": [[Vector2i(21, 0), 3], [Vector2i(1, 0), 2], [Vector2i(5, 0), 1]],
	},
	MapTheme.DUNGEON: {
		"source": 2,
		"ground": [[Vector2i(1, 2), 6], [Vector2i(1, 1), 1]],
		"rock": [[Vector2i(2, 1), 1]],
	},
}

## Why the last from_text() call failed ("" when it worked).
static var last_error := ""

var theme: MapTheme = MapTheme.GRASS
var size := Vector2i(10, 9)
## One byte per cell, row by row: 1 for rock, 0 for ground.
var rocks := PackedByteArray()
var hero := Vector2i(-1, -1)
var monsters: Array[Vector2i] = []
## Vector2i(-1, -1) when the map has no chest.
var chest := Vector2i(-1, -1)


## An all-ground map of `board_size` with no units on it.
static func blank(map_theme: MapTheme, board_size: Vector2i) -> CustomMap:
	var map := CustomMap.new()
	map.theme = map_theme
	map.size = board_size.clamp(Vector2i(MIN_SIDE, MIN_SIDE), Vector2i(MAX_SIDE, MAX_SIDE))
	map.rocks.resize(map.size.x * map.size.y)
	map.rocks.fill(0)
	return map


func duplicate_map() -> CustomMap:
	var copy := CustomMap.new()
	copy.theme = theme
	copy.size = size
	copy.rocks = rocks.duplicate()
	copy.hero = hero
	copy.monsters = monsters.duplicate()
	copy.chest = chest
	return copy


func cell_count() -> int:
	return size.x * size.y


func in_bounds(cell: Vector2i) -> bool:
	return cell.x >= 0 and cell.y >= 0 and cell.x < size.x and cell.y < size.y


func index_of(cell: Vector2i) -> int:
	return cell.y * size.x + cell.x


func cell_of(index: int) -> Vector2i:
	return Vector2i(index % size.x, index / size.x)


func is_rock(cell: Vector2i) -> bool:
	return in_bounds(cell) and rocks[index_of(cell)] == 1


func set_rock(cell: Vector2i, rock: bool) -> void:
	if in_bounds(cell):
		rocks[index_of(cell)] = 1 if rock else 0


func has_hero() -> bool:
	return in_bounds(hero)


func has_chest() -> bool:
	return in_bounds(chest)


## The text-format letter of whatever starts on `cell` (HERO, MONSTER,
## CHEST), or "" when nothing does.
func unit_at(cell: Vector2i) -> String:
	if cell == hero:
		return HERO
	if cell in monsters:
		return MONSTER
	if cell == chest:
		return CHEST
	return ""


## Why this map cannot be played or shared yet, as a short line for the
## screen, or "" when it is fine: it needs a hero and a monster, nothing may
## start on rock, and every monster and the chest must be reachable from the
## hero (so neither side can be walled off).
func problems() -> String:
	if not has_hero():
		return "PLACE THE HERO"
	if monsters.is_empty():
		return "PLACE A MONSTER"
	if is_rock(hero):
		return "HERO IS ON ROCK"
	for monster in monsters:
		if not in_bounds(monster) or is_rock(monster):
			return "A MONSTER IS ON ROCK"
	if has_chest() and is_rock(chest):
		return "CHEST IS ON ROCK"
	var reached := reachable_from(hero)
	for monster in monsters:
		if not reached.has(monster):
			return "A MONSTER IS WALLED OFF"
	if has_chest() and not reached.has(chest):
		return "CHEST IS WALLED OFF"
	return ""


## Every ground cell connected to `start` by ground (4 directions), as a
## set (Dictionary of Vector2i -> true). Units do not block here.
func reachable_from(start: Vector2i) -> Dictionary:
	var seen := {}
	if not in_bounds(start) or is_rock(start):
		return seen
	var queue: Array[Vector2i] = [start]
	seen[start] = true
	while not queue.is_empty():
		var cell: Vector2i = queue.pop_back()
		for step in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
			var next: Vector2i = cell + step
			if in_bounds(next) and not is_rock(next) and not seen.has(next):
				seen[next] = true
				queue.append(next)
	return seen


## [atlas source id, atlas coords] of the tile drawn on `cell`.
func tile_for(cell: Vector2i) -> Array:
	var tiles: Dictionary = THEME_TILES[theme]
	var choices: Array = tiles["rock"] if is_rock(cell) else tiles["ground"]
	var total := 0
	for choice in choices:
		total += choice[1]
	var roll := _cell_hash(cell) % total
	for choice in choices:
		roll -= choice[1]
		if roll < 0:
			return [tiles["source"], choice[0]]
	return [tiles["source"], choices[0][0]]


## The same number for the same cell and theme every time, so a cell's tile
## never changes between saves, codes and devices.
func _cell_hash(cell: Vector2i) -> int:
	var h: int = (cell.x * 73856093) ^ (cell.y * 19349663) ^ ((int(theme) + 1) * 83492791)
	h = (h ^ (h >> 13)) * 1274126177
	return (h ^ (h >> 16)) & 0x7fffffff


## The map in the text format (see the top of this file), one row per line.
func to_text() -> String:
	var lines: PackedStringArray = [THEME_NAMES[theme]]
	for y in size.y:
		var row := ""
		for x in size.x:
			var cell := Vector2i(x, y)
			var unit := unit_at(cell)
			if not unit.is_empty():
				row += unit
			else:
				row += ROCK if is_rock(cell) else GROUND
		lines.append(row)
	return "\n".join(lines) + "\n"


## Reads the text format. Returns null and sets last_error when the text is
## not a map (unknown theme, a size out of range, two heroes...).
static func from_text(text: String) -> CustomMap:
	last_error = ""
	var lines := PackedStringArray()
	for line in text.split("\n"):
		var clean := line.strip_edges()
		if not clean.is_empty():
			lines.append(clean)
	if lines.is_empty():
		last_error = "EMPTY MAP"
		return null
	var map_theme := THEME_NAMES.find(lines[0].to_upper())
	if map_theme < 0:
		last_error = "UNKNOWN THEME %s" % lines[0].to_upper()
		return null
	var rows := lines.slice(1)
	var width := 0
	for row in rows:
		width = maxi(width, row.length())
	var board := Vector2i(width, rows.size())
	if board.x < MIN_SIDE or board.y < MIN_SIDE or board.x > MAX_SIDE or board.y > MAX_SIDE:
		last_error = "MAP MUST BE %d TO %d CELLS A SIDE" % [MIN_SIDE, MAX_SIDE]
		return null

	var map := blank(map_theme as MapTheme, board)
	for y in rows.size():
		var row: String = rows[y].to_upper()
		for x in row.length():
			var cell := Vector2i(x, y)
			match row[x]:
				ROCK:
					map.set_rock(cell, true)
				HERO:
					if map.has_hero():
						last_error = "MORE THAN ONE HERO"
						return null
					map.hero = cell
				MONSTER:
					if map.monsters.size() >= MAX_MONSTERS:
						last_error = "MORE THAN %d MONSTERS" % MAX_MONSTERS
						return null
					map.monsters.append(cell)
				CHEST:
					if map.has_chest():
						last_error = "MORE THAN ONE CHEST"
						return null
					map.chest = cell
	return map
