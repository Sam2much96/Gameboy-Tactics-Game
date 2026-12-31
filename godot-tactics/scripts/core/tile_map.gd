class_name TacticsGrid
extends TileMap

# Grid system: cursor + pathfinding.
# The playable board is the loaded map's extent (see load_map()); without a
# map it is a GRID_SIZE x GRID_SIZE grass field.

const GRID_SIZE := 10

## The one authored board-cell size. _ready() applies it to this TileMap's
## TileSet, so the scene's TileSet, unit placement and camera framing cannot
## drift apart by carrying their own copy of the value.
const CELL_PX := 16

## Single source of truth for grid geometry: both units and the camera use
## this rather than re-deriving cell size or the board's pixel extent.
static func grid_to_world(cell: Vector2i) -> Vector2:
	return Vector2(cell.x * CELL_PX + CELL_PX / 2.0, cell.y * CELL_PX + CELL_PX / 2.0)

func board_size_px() -> Vector2:
	return Vector2(board_size) * CELL_PX

## Read back the cell size actually painted by this TileMap. After _ready()
## this equals CELL_PX; using the TileSet's own value keeps the framing code
## honest even before the TileMap has synchronised it.
func cell_size_px() -> Vector2:
	if tile_set != null:
		return Vector2(tile_set.tile_size)
	return Vector2(CELL_PX, CELL_PX)

const TILE_GRASS := Vector2i(0, 0)
const TILE_CURSOR := Vector2i(9, 0)
const TILE_PATH := Vector2i(18, 0)  # solid dark tile in 16x16_gameboy_tileset_1.png

## The TileSet's atlas source for the main tileset image, used for the
## grass fill, cursor and path. Source 1 is the animated waterfall strip.
const TILE_SOURCE := 0

## Physics layer of resources/terrain_tileset.tres that marks blocking tiles:
## a tile with a collision polygon on it cannot be walked on or pathed through.
const COLLISION_LAYER := 0

## TileMap layers: 0 is the ground fill, 1 is the cursor/path overlay.
const BASE_LAYER := 0
const OVERLAY_LAYER := 1

const CURSOR_REPEAT_DELAY := 0.16  # mirrors GB's INPUT_DELAY key-repeat feel

#signals emitted to battle_manager.gd for consumption
signal confirm_pressed(cell: Vector2i)
signal cursor_moved(cell: Vector2i)
## Emitted when load_map() replaces the board, so the camera can reframe it.
signal board_changed

## Playable board size in cells, from cell (0, 0). Set by load_map().
var board_size := Vector2i(GRID_SIZE, GRID_SIZE)

## The loaded map's Marker2D children, by node name, as board cells (e.g.
## "ChestSpot" places the treasure chest). Empty when the map has none.
var map_markers: Dictionary[StringName, Vector2i] = {}

## The loaded map's own camera framing: its "view_cells" metadata (columns,
## rows to keep on screen), or Vector2.ZERO to use BattleCamera's default.
## Lower values zoom that map in closer.
var map_view_cells := Vector2.ZERO

## The loaded map's own enemies: EnemyUnit children of the map scene (such as
## the boss in Map/Dungeon_Map.tscn), with the board cell each stands on.
## load_map() takes them out of the map; BattleManager adds them to the battle
## in place of the battle scene's default enemies. Empty when the map has none.
var map_enemies: Dictionary[EnemyUnit, Vector2i] = {}

## The loaded map's own drawn children (anything but its Marker2D markers),
## moved onto this grid by load_map() so they show in the battle.
var _map_decor: Array[CanvasItem] = []

## Set to false while a menu/UI panel has focus, to suppress grid input —
## mirrors GB's main() only reading d-pad/A for the grid when ui_visible == 0.
var input_enabled: bool = true

var cursor_cell: Vector2i = Vector2i.ZERO
var path_cells: Array[Vector2i] = []

var _astar := AStarGrid2D.new()
var _repeat_timer := 0.0

func _ready() -> void:
	# Keep the TileSet's own authored cell size aligned with the single
	# CELL_PX source instead of duplicating 16 in scenes/main.tscn.
	if tile_set != null:
		tile_set.tile_size = Vector2i(CELL_PX, CELL_PX)

	for x in board_size.x:
		for y in board_size.y:
			set_cell(BASE_LAYER, Vector2i(x, y), TILE_SOURCE, TILE_GRASS, 0)

	_astar.cell_shape = AStarGrid2D.CELL_SHAPE_SQUARE
	_astar.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_NEVER
	_rebuild_astar()

	_redraw_overlay()

## Resizes pathfinding to the board and makes its unpainted cells solid.
func _rebuild_astar() -> void:
	_astar.region = Rect2i(Vector2i.ZERO, board_size)
	_astar.update()
	for x in board_size.x:
		for y in board_size.y:
			var cell := Vector2i(x, y)
			_astar.set_point_solid(cell, not is_walkable(cell))

## Paints a map scene (a TileMap cut from the same tileset, as in Map/) onto
## the ground layer in place of the plain grass fill, and makes the map's
## extent the playable board. The map is moved so its top-left painted cell is
## (0, 0), wherever it was drawn in its own scene; cells it leaves empty
## inside that rectangle are not walkable. A Marker2D child of the map marks a
## spot by name (see map_markers), an EnemyUnit child is an enemy for that map
## (see map_enemies), and any other drawn child (a backdrop
## ColorRect, a sprite) is kept and shown with the map. A tile the map uses that this
## TileSet has not registered yet is registered on the fly, so new tiles
## painted in a map need no change here. Animated tiles (the waterfall and lake
## water) keep animating, as their frames live in the shared TileSet.
func load_map(map_scene: PackedScene) -> void:
	var map := map_scene.instantiate() as TileMap
	if map == null:
		push_error("%s is not a TileMap scene" % map_scene.resource_path)
		return
	var used := map.get_used_rect()
	clear_layer(BASE_LAYER)
	for cell in map.get_used_cells(0):
		# Each tile keeps its own image (source): 0 is the main tileset,
		# 1 the animated waterfall strip, 2 the dungeon tiles.
		var source_id := map.get_cell_source_id(0, cell)
		var atlas := tile_set.get_source(source_id) as TileSetAtlasSource
		if atlas == null:
			continue
		# A coordinate inside an animated tile (one of its later frames) maps
		# to that tile, so the animation plays rather than failing.
		var coords := atlas.get_tile_at_coords(map.get_cell_atlas_coords(0, cell))
		if coords == Vector2i(-1, -1):
			coords = map.get_cell_atlas_coords(0, cell)
			atlas.create_tile(coords)
		set_cell(BASE_LAYER, cell - used.position, source_id, coords, 0)
	map_view_cells = map.get_meta(&"view_cells", Vector2.ZERO)
	map_markers.clear()
	for node in _map_decor:
		node.queue_free()
	_map_decor.clear()
	var shift := Vector2(-used.position * tile_set.tile_size)
	map_enemies.clear()
	for child in map.get_children():
		if child is EnemyUnit:
			var enemy := child as EnemyUnit
			map_enemies[enemy] = map.local_to_map(enemy.position) - used.position
			child.owner = null
			map.remove_child(child)
		elif child is Marker2D:
			map_markers[child.name] = map.local_to_map(child.position) - used.position
		elif child is CanvasItem:
			# Anything else the map draws (a backdrop ColorRect, decoration
			# sprites, ...) moves onto the grid with the same shift as the
			# tiles; its own z_index decides whether it is behind or in front.
			# (Node2D and Control both have a `position`.)
			child.owner = null
			child.reparent(self, false)
			child.set(&"position", child.get(&"position") + shift)
			# Decoration must not catch the mouse: a Control (such as
			# Water_Map's backdrop ColorRect) stops mouse events by default,
			# which would keep the cursor from following the mouse and
			# clicks from reaching the board.
			if child is Control:
				(child as Control).mouse_filter = Control.MOUSE_FILTER_IGNORE
			_map_decor.append(child)
	map.free()

	board_size = used.size
	_rebuild_astar()
	cursor_cell = Vector2i.ZERO
	path_cells = []
	_redraw_overlay()
	board_changed.emit()

## Paints a Multiplayer CustomMap onto the ground layer in place of the
## current board, like load_map() does for a map scene. Each cell gets the
## tile CustomMap.tile_for() picks for its theme; rock tiles carry collision
## in the TileSet, so is_walkable() and the pathfinding follow the map's rock.
## Units and the chest are placed by the caller (BattleManager, or the
## Multiplayer screen's preview).
func load_custom_map(map: CustomMap) -> void:
	clear_layer(BASE_LAYER)
	for y in map.size.y:
		for x in map.size.x:
			var cell := Vector2i(x, y)
			var tile := map.tile_for(cell)
			set_cell(BASE_LAYER, cell, tile[0], tile[1], 0)
	map_view_cells = Vector2.ZERO
	map_markers.clear()
	map_enemies.clear()
	for node in _map_decor:
		node.queue_free()
	_map_decor.clear()

	board_size = map.size
	_rebuild_astar()
	cursor_cell = Vector2i.ZERO
	path_cells = []
	_redraw_overlay()
	board_changed.emit()

func is_within_grid(cell: Vector2i) -> bool:
	return Rect2i(Vector2i.ZERO, board_size).has_point(cell)

## A board cell is walkable when the map painted a tile there and that tile
## has no collision shape in the TileSet (water, cliffs, crystals, ...). Which
## tiles block is data: paint or erase their collision in
## resources/terrain_tileset.tres (TileSet editor, Paint > Physics Layer 0).
## Mirrors GB's is_walkable().
func is_walkable(cell: Vector2i) -> bool:
	if not is_within_grid(cell):
		return false
	var data := get_cell_tile_data(BASE_LAYER, cell)
	return data != null and data.get_collision_polygons_count(COLLISION_LAYER) == 0

## 4-directional A* from `from` to `to`. `blockers` (other units' occupied
## cells) are temporarily treated as solid so units can't path through each
## other — mirrors GB's is_walkable() callback plus its own occupancy checks.
## `max_steps` caps the returned path to that many moves from `from` (path[0]),
## which is how both sides share the same per-turn movement rule; -1 means no
## cap. Callers that care whether the destination was reached compare the last
## cell with `to`.
func compute_path_for(
	from: Vector2i, to: Vector2i, blockers: Array[Vector2i], max_steps: int = -1
) -> Array[Vector2i]:
	if not is_within_grid(from) or not is_within_grid(to):
		return []
	for b in blockers:
		if is_within_grid(b):
			_astar.set_point_solid(b, true)

	var path: Array[Vector2i] = []
	if not _astar.is_point_solid(to):
		path = _astar.get_id_path(from, to)

	for b in blockers:
		if is_within_grid(b):
			_astar.set_point_solid(b, false)

	if max_steps >= 0 and path.size() - 1 > max_steps:
		path = path.slice(0, max_steps + 1)
	return path

## Picks whichever in-bounds cell orthogonally adjacent to `target` is
## closest to `from`, so a unit takes the shortest trip to get next to its
## target instead of walking around the far side. `blocked` cells (other
## units) are skipped so an enemy doesn't target a neighbour that an ally is
## already standing on and then fail to move. Returns `from` if none of the
## four neighbours are usable.
func adjacent_cell_near(
	target: Vector2i, from: Vector2i, blocked: Array[Vector2i] = []
) -> Vector2i:
	var candidates: Array[Vector2i] = [
		target + Vector2i(1, 0), target + Vector2i(-1, 0),
		target + Vector2i(0, 1), target + Vector2i(0, -1),
	]
	candidates.sort_custom(func(a, b): return Combat.distance(a, from) < Combat.distance(b, from))
	for cell in candidates:
		if is_walkable(cell) and cell != target and cell not in blocked:
			return cell
	return from


## Square-ring search outward from `near` for the closest cell not already
## in `occupied`. Used once in BattleSetup.resolve_start_positions() to
## un-stack a freshly duplicated enemy that still shares its original's
## exact start_cell. Falls back to `near` itself if the grid is somehow
## completely full (never happens on a map with a handful of units).
func find_free_cell(near: Vector2i, occupied: Array[Vector2i]) -> Vector2i:
	if is_walkable(near) and near not in occupied:
		return near
	for radius in range(1, maxi(board_size.x, board_size.y) * 2):
		for dx in range(-radius, radius + 1):
			for dy in range(-radius, radius + 1):
				if max(abs(dx), abs(dy)) != radius:
					continue
				var cell := near + Vector2i(dx, dy)
				if is_walkable(cell) and cell not in occupied:
					return cell
	return near

#display the highlighted path as the player walks on it
func show_path(path: Array[Vector2i]) -> void:
	path_cells = path
	_redraw_overlay()

func clear_path() -> void:
	path_cells = []
	_redraw_overlay()


## Pointer input: bails early when input is suppressed, maps the mouse to a
## cell, moves the cursor there, and treats a click as a confirm.
func _unhandled_input(event: InputEvent) -> void:
	if not input_enabled:
		return
	if event is InputEventMouseMotion:
		var tile := _event_cell(event)
		if is_within_grid(tile):
			_set_cursor(tile)
	elif event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		# Clicking a tile both moves the cursor there and confirms it in one
		# action, so a click always does something even if no prior
		# mouse-motion event set the cursor on this tile yet. On a touch
		# screen a tap arrives here as this same click.
		var tile := _event_cell(event)
		if is_within_grid(tile):
			_set_cursor(tile)
			confirm_pressed.emit(cursor_cell)


## The cell under a pointer event, taken from the event's own position rather
## than the last known mouse position, so a tap on a touch screen (which has
## no hover before it) lands on the cell that was tapped.
func _event_cell(event: InputEventMouse) -> Vector2i:
	var local := make_input_local(event) as InputEventMouse
	return local_to_map(local.position)


## Confirm is handled in _input() rather than _unhandled_input() so a focused
## (possibly hidden) Control cannot consume it before the grid sees it, the
## same reasoning ui_panel.gd uses for menu_toggle.
func _input(event: InputEvent) -> void:
	if not input_enabled:
		return
	if event.is_action_pressed(InputActions.CONFIRM):
		get_viewport().set_input_as_handled()
		confirm_pressed.emit(cursor_cell)

# Loop driven event for cursor movements with keypads & joysticks
func _process(delta: float) -> void:
	if not input_enabled:
		_repeat_timer = 0.0
		return

	var dir := Vector2i.ZERO
	if Input.is_action_pressed(InputActions.CURSOR_LEFT):
		dir = Vector2i(-1, 0)
	elif Input.is_action_pressed(InputActions.CURSOR_RIGHT):
		dir = Vector2i(1, 0)
	elif Input.is_action_pressed(InputActions.CURSOR_UP):
		dir = Vector2i(0, -1)
	elif Input.is_action_pressed(InputActions.CURSOR_DOWN):
		dir = Vector2i(0, 1)

	if dir == Vector2i.ZERO:
		_repeat_timer = 0.0
		return

	var just_pressed := Input.is_action_just_pressed(InputActions.CURSOR_LEFT) \
		or Input.is_action_just_pressed(InputActions.CURSOR_RIGHT) \
		or Input.is_action_just_pressed(InputActions.CURSOR_UP) \
		or Input.is_action_just_pressed(InputActions.CURSOR_DOWN)

	if just_pressed:
		_repeat_timer = 0.0
		_try_move_cursor(dir)
		return

	_repeat_timer += delta
	if _repeat_timer >= CURSOR_REPEAT_DELAY:
		_repeat_timer = 0.0
		_try_move_cursor(dir)

# moves the cursor on the tilemap
func _try_move_cursor(dir: Vector2i) -> void:
	var target := cursor_cell + dir
	if is_within_grid(target):
		_set_cursor(target)


## Puts the cursor on `cell` (the battle starts it on the player's cell).
func place_cursor(cell: Vector2i) -> void:
	if is_within_grid(cell):
		_set_cursor(cell)


func _set_cursor(cell: Vector2i) -> void:
	if cell == cursor_cell:
		return
	cursor_cell = cell
	cursor_moved.emit(cursor_cell)
	_redraw_overlay()


## Redraws both the cursor tile and the movement-path highlight tiles on the
## overlay layer in one pass: clear everything, then restamp path + cursor.
## Not cursor-only — it is "whatever should currently be highlighted".
func _redraw_overlay() -> void:
	clear_layer(OVERLAY_LAYER)
	for i in range(1, path_cells.size()):
		set_cell(OVERLAY_LAYER, path_cells[i], TILE_SOURCE, TILE_PATH, 0)
	set_cell(OVERLAY_LAYER, cursor_cell, TILE_SOURCE, TILE_CURSOR, 0)
