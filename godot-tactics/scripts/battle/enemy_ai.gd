class_name EnemyAI
extends RefCounted

## Enemy-turn behavior: each living enemy paths toward the player and attacks
## when adjacent. A boss (BossUnit) plays its own turn instead: it changes
## stage as its HP drops and picks one of its stage's attacks (see
## _boss_turn()). Kept separate from BattleManager so the turn loop only has
## to decide whose turn it is.

## Pause after the player's turn ends, so the enemy phase reads as a distinct
## beat (BattleManager shows "ENEMY TURN" meanwhile) rather than starting on
## the same frame as the last player action.
const ENEMY_TURN_DELAY := 0.8

## Pause after a boss's stage change and after each boss attack, so its
## announcement can be read before play goes on.
const BOSS_PAUSE := 0.8

var _enemies: Array[EnemyUnit]
var _player: PlayerUnit
var _grid: TacticsGrid
var _weapon_fx: WeaponFx
var _magic_fx: MagicFx
var _dialogue: DialogueUI


func _init(
	enemies: Array[EnemyUnit],
	player: PlayerUnit,
	grid: TacticsGrid,
	weapon_fx: WeaponFx,
	magic_fx: MagicFx,
	dialogue: DialogueUI
) -> void:
	_enemies = enemies
	_player = player
	_grid = grid
	_weapon_fx = weapon_fx
	_magic_fx = magic_fx
	_dialogue = dialogue


## Each living enemy acts once, in array order (the order they were discovered
## under the scene root). Blockers are recomputed per enemy so earlier enemies
## already occupy their new cells when a later one paths, and two enemies
## cannot walk into the same cell on the same turn.
func run_turn() -> void:
	await _player.get_tree().create_timer(ENEMY_TURN_DELAY).timeout

	for enemy in _enemies:
		if not enemy.is_alive():
			continue
		if not _player.is_alive():
			break
		if enemy is BossUnit:
			await _boss_turn(enemy as BossUnit)
			continue

		var walked := 0
		if Combat.distance(enemy.grid_pos, _player.grid_pos) > enemy.stats.attack_range:
			walked = await _walk_toward_player(enemy, enemy.stats.move_range)

		if Combat.distance(enemy.grid_pos, _player.grid_pos) <= enemy.stats.attack_range:
			enemy.face_towards(_player.grid_pos)
			_weapon_fx.play_swing(enemy.position, enemy.facing)
			# Like the player's, an enemy's hit is weaker after walking.
			var damage := Combat.physical_damage(enemy.atk, _player.def)
			_player.take_damage(Combat.scaled_damage(damage, _potency(enemy, walked)))


## Percent of full damage `enemy` deals after walking `walked` tiles this
## turn, by the same rule as the player (UnitStats.move_attack_penalty and
## min_attack_potency).
func _potency(enemy: EnemyUnit, walked: int) -> int:
	return Combat.attack_potency(
		walked, enemy.stats.move_attack_penalty, enemy.stats.min_attack_potency
	)


## Walks `enemy` up to `steps` cells toward a free cell next to the player,
## and returns the tiles it walked.
func _walk_toward_player(enemy: EnemyUnit, steps: int) -> int:
	var blockers := Combat.living_enemy_cells(_enemies, enemy)
	blockers.append(_player.grid_pos)
	var target := _grid.adjacent_cell_near(_player.grid_pos, enemy.grid_pos, blockers)
	var path: Array[Vector2i] = _grid.compute_path_for(enemy.grid_pos, target, blockers, steps)
	if path.size() < 2:
		return 0
	await enemy.move_along(path)
	return path.size() - 1


## A boss's turn. First it moves to the stage its HP has reached, announcing
## a new stage (stronger stats, new attacks). Then it uses the best attack of
## its stage that reaches the player; when none does, it walks toward the
## player and tries again from where it stops.
func _boss_turn(boss: BossUnit) -> void:
	if boss.update_phase():
		_dialogue.announce(boss.current_phase().title)
		await boss.play_phase_change()
		await boss.get_tree().create_timer(BOSS_PAUSE).timeout
	boss.tick_cooldowns()

	var walked := 0
	var attack := boss.choose_attack(Combat.distance(boss.grid_pos, _player.grid_pos))
	if attack == null:
		walked = await _walk_toward_player(boss, boss.move_range())
		attack = boss.choose_attack(Combat.distance(boss.grid_pos, _player.grid_pos))
	if attack != null:
		await _boss_attack(boss, attack, _potency(boss, walked))


## Plays one boss attack on the player: its effect, the damage (`potency`
## percent of full, less after walking), any HP the boss drains back, and an
## announcement naming the attack.
func _boss_attack(boss: BossUnit, attack: BossAttack, potency: int) -> void:
	boss.face_towards(_player.grid_pos)
	match attack.effect:
		BossAttack.Effect.BURST:
			_magic_fx.play_at(_player.position)
		_:
			_weapon_fx.play_swing(boss.position, boss.facing)

	var damage := Combat.scaled_damage(attack.damage(boss.atk, _player.def), potency)
	_player.take_damage(damage)
	var healed := int(damage * attack.drain)
	boss.heal(healed)
	boss.used_attack(attack)

	if healed > 0:
		_dialogue.announce("%s %d DMG +%d HP" % [attack.title, damage, healed])
	else:
		_dialogue.announce("%s %d DMG" % [attack.title, damage])
	await boss.get_tree().create_timer(BOSS_PAUSE).timeout
