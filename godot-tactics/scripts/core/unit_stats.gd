class_name UnitStats
extends Resource

## All per-unit tunable data — base combat stats, the ranges/costs of the
## unit's actions and its starting cell — in standalone .tres files
## (resources/player_stats.tres, resources/enemy_stats.tres,
## resources/enemy2_stats.tres) instead of hardcoded numeric literals in the
## scripts. Editable directly in the Inspector, a text editor, or any other
## process that can touch a .tres file, without needing to open or edit
## GDScript at all.

@export var max_hp: int = 10
@export var atk: int = 5
@export var def: int = 2
@export var max_mp: int = 0

## Tiles the unit may move in one turn. The player can split them over
## several moves in the same turn; an enemy walks them in one go.
@export var move_range: int = 4

## Percent of the unit's attack damage lost for each tile it walked earlier
## in the same turn, so standing still hits hardest. Applies to the player's
## ATTACK/MAGIC and to every enemy's and the boss's attacks.
@export_range(0, 100) var move_attack_penalty: int = 10
## The least potency (percent of full damage) an attack keeps however far
## the unit walked first.
@export_range(0, 100) var min_attack_potency: int = 50

## Grid distance at which the unit's physical and magic attacks connect.
@export var attack_range: int = 1
@export var magic_range: int = 2

## MP spent and damage dealt by one magic attack.
@export var magic_cost: int = 3
@export var magic_damage: int = 8

## Cell the unit is placed on when the battle scene loads.
@export var start_cell: Vector2i = Vector2i.ZERO
