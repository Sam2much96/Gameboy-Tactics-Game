class_name BattleCamera
extends Camera2D

## Shows the battlefield up close and follows the action: the zoom is fixed
## (the same on every map, from `view_cells` and the viewport), and the camera
## scrolls to whatever it is told to focus on — the cursor, or a unit while it
## walks — without ever showing more than `margin` past the board's edge. A
## board smaller than the view on one axis is centred on that axis.

## The least number of board cells (columns, rows) to keep on screen. The zoom
## is the largest whole number that still shows this many, so pixel art stays
## crisp; with the default viewport that is 5x, about 14 x 8 cells. Lower it
## to zoom in further, raise it to see more of the board. A map can set its
## own with a "view_cells" metadata entry (see TacticsGrid.map_view_cells).
@export var view_cells := Vector2(10, 8)

## Empty world-space margin the camera may show past each board edge.
@export var margin: float

## The board to frame. Wired to the scene's TileMap in scenes/main.tscn rather than
## looked up by a hardcoded sibling name.
@export var grid: TacticsGrid

var _focus := Vector2.ZERO

func _ready() -> void:
	_fit_zoom()
	get_viewport().size_changed.connect(_on_view_changed)
	if grid != null:
		grid.board_changed.connect(_on_view_changed)
		grid.cursor_moved.connect(focus_on_cell)
		_focus = grid.board_size_px() / 2.0
	position = _clamped(_focus)
	reset_smoothing()

## Scroll so `world_pos` is in view (as near the centre as the board allows).
## `snap` jumps there at once instead of gliding.
func focus_on(world_pos: Vector2, snap: bool = false) -> void:
	_focus = world_pos
	position = _clamped(_focus)
	if snap:
		reset_smoothing()

func focus_on_cell(cell: Vector2i) -> void:
	focus_on(TacticsGrid.grid_to_world(cell))

func _on_view_changed() -> void:
	_fit_zoom()
	focus_on(_focus, true)

func _fit_zoom() -> void:
	var view := get_viewport().get_visible_rect().size
	var cell := float(TacticsGrid.CELL_PX)
	if view.x <= 0.0 or view.y <= 0.0:
		return
	var cells := view_cells
	if grid != null and grid.map_view_cells != Vector2.ZERO:
		cells = grid.map_view_cells
	var fit := minf(view.x / (cells.x * cell), view.y / (cells.y * cell))
	var whole := maxf(floorf(fit), 1.0)
	zoom = Vector2(whole, whole)

## The camera centre that shows `target` while keeping the view inside the
## board (plus margin) on each axis where the board is larger than the view.
func _clamped(target: Vector2) -> Vector2:
	var board := _board_bounds().grow(margin)
	var half_view := get_viewport().get_visible_rect().size / zoom / 2.0
	var result := target
	for axis in 2:
		if board.size[axis] <= half_view[axis] * 2.0:
			result[axis] = board.get_center()[axis]
		else:
			result[axis] = clampf(
				target[axis], board.position[axis] + half_view[axis], board.end[axis] - half_view[axis]
			)
	# Keep the camera on whole world pixels so texels line up with screen
	# pixels instead of straddling them.
	return result.round()

## World-space rectangle of the playable board, from the grid's own size and
## cell size so a tile-size change cannot clip the outer row or column.
func _board_bounds() -> Rect2:
	if grid == null:
		return Rect2()
	return Rect2(grid.to_global(Vector2.ZERO), grid.board_size_px())
