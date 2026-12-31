class_name MapGenerator
extends RefCounted

## Makes a new random CustomMap for Multiplayer: a theme and a size, clumps
## of rock, the hero near the left edge, 2-4 monsters near the right edge and
## a treasure chest in between. Every map it returns passes
## CustomMap.problems() (no unit walled off), and any pocket of ground the
## hero could never reach is filled in with rock so the board reads clearly.

## Board sizes it picks from (columns, rows). All fit a code of about 30
## letters (see MapCode).
const SIZES: Array[Vector2i] = [
	Vector2i(10, 9), Vector2i(10, 9), Vector2i(8, 8), Vector2i(10, 10), Vector2i(12, 10)
]

## Share of the board covered in rock, as a range.
const ROCK_SHARE_MIN := 0.10
const ROCK_SHARE_MAX := 0.18

const ATTEMPTS := 40


## A new map. `theme` is a CustomMap.MapTheme, or -1 for a random one.
static func generate(rng: RandomNumberGenerator, theme := -1) -> CustomMap:
	if theme < 0:
		theme = rng.randi_range(0, CustomMap.THEME_NAMES.size() - 1)
	var board: Vector2i = SIZES[rng.randi_range(0, SIZES.size() - 1)]
	for attempt in ATTEMPTS:
		var map := _try(rng, theme as CustomMap.MapTheme, board)
		if map != null and map.problems().is_empty():
			return map
	# Practically never reached: an open field always works.
	var open := CustomMap.blank(theme as CustomMap.MapTheme, board)
	open.hero = Vector2i(0, board.y / 2)
	open.monsters.append(Vector2i(board.x - 1, board.y / 2))
	return open


static func _try(rng: RandomNumberGenerator, theme: CustomMap.MapTheme, board: Vector2i) -> CustomMap:
	var map := CustomMap.blank(theme, board)
	var target := int(map.cell_count() * rng.randf_range(ROCK_SHARE_MIN, ROCK_SHARE_MAX))
	var placed := 0
	while placed < target:
		# A clump: a short random walk of rock from a random cell.
		var cell := Vector2i(rng.randi_range(0, board.x - 1), rng.randi_range(0, board.y - 1))
		for i in rng.randi_range(1, 4):
			if not map.is_rock(cell):
				map.set_rock(cell, true)
				placed += 1
			var steps: Array[Vector2i] = [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]
			cell = (cell + steps[rng.randi_range(0, 3)]).clamp(Vector2i.ZERO, board - Vector2i.ONE)

	map.hero = _free_cell(rng, map, 0, 1)
	if map.hero == Vector2i(-1, -1):
		return null
	for i in rng.randi_range(2, 4):
		var monster := _free_cell(rng, map, board.x - 2, board.x - 1)
		if monster == Vector2i(-1, -1):
			return null
		map.monsters.append(monster)
	map.chest = _free_cell(rng, map, board.x / 2 - 2, board.x / 2 + 1)

	# Fill ground the hero can never reach, so the board shows only
	# places that matter.
	var reached := map.reachable_from(map.hero)
	for i in map.cell_count():
		var cell := map.cell_of(i)
		if not map.is_rock(cell) and not reached.has(cell):
			map.set_rock(cell, true)
	return map


## A random ground cell in columns `from_x` to `to_x` with nothing on it,
## or (-1, -1) when there is none.
static func _free_cell(rng: RandomNumberGenerator, map: CustomMap, from_x: int, to_x: int) -> Vector2i:
	var options: Array[Vector2i] = []
	for x in range(maxi(from_x, 0), mini(to_x, map.size.x - 1) + 1):
		for y in map.size.y:
			var cell := Vector2i(x, y)
			if not map.is_rock(cell) and map.unit_at(cell).is_empty():
				options.append(cell)
	if options.is_empty():
		return Vector2i(-1, -1)
	return options[rng.randi_range(0, options.size() - 1)]
