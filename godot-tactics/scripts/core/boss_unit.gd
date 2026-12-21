class_name BossUnit
extends EnemyUnit

## A boss enemy with an animated sprite sheet and a fight in stages.
##
## character/Boss_2.png holds two sets of four 16x16 frames, each set ordered
## down, left, up, right. The boss shows the frame for the way it faces and
## switches between the two sets every phase's anim_frame_time, so it moves
## even while standing.
##
## `phases` lists the fight's stages (BossPhase resources, set on
## scenes/enemies/boss_2.tscn). As its HP drops it moves to later phases, which
## raise its stats and give it new attacks (BossAttack resources). EnemyAI
## plays the boss's turn: see EnemyAI._boss_turn().

## Frame inside one set for each facing.
const DIR_FRAME := {
	Dir.DOWN: 0,
	Dir.LEFT: 1,
	Dir.UP: 2,
	Dir.RIGHT: 3,
}

## Frames in one set (one per facing).
const FRAMES_PER_SET := 4

## Flashes played when the boss enters a new phase.
const PHASE_FLASH_COUNT := 4
const PHASE_FLASH_TIME := 0.1

## The fight's stages in order; the first is where the boss starts.
@export var phases: Array[BossPhase] = []

## Index into `phases` of the current stage.
var phase_index: int = 0

## Boss turns left before each attack can be used again.
var _cooldowns: Dictionary[BossAttack, int] = {}

var _anim_set: int = 0
var _anim_time: float = 0.0


func _ready() -> void:
	super._ready()
	_apply_phase_stats()


func _process(delta: float) -> void:
	var set_count := hframes / FRAMES_PER_SET
	if set_count < 2:
		return
	_anim_time += delta
	var frame_time := current_phase().anim_frame_time if current_phase() else 0.4
	if _anim_time >= frame_time:
		_anim_time -= frame_time
		_anim_set = (_anim_set + 1) % set_count
		_apply_frame()


func _apply_frame() -> void:
	frame = DIR_FRAME[facing] + _anim_set * FRAMES_PER_SET


func current_phase() -> BossPhase:
	if phases.is_empty():
		return null
	return phases[phase_index]


## Steps the boss can walk this turn.
func move_range() -> int:
	var phase := current_phase()
	return stats.move_range + (phase.move_bonus if phase else 0)


## Moves to the latest phase the boss's HP has reached. Returns true when the
## phase changed, so the caller can announce it.
func update_phase() -> bool:
	var next := phase_index
	while next + 1 < phases.size() and hp * 100 <= max_hp * phases[next + 1].hp_percent:
		next += 1
	if next == phase_index:
		return false
	phase_index = next
	_apply_phase_stats()
	return true


func _apply_phase_stats() -> void:
	var phase := current_phase()
	atk = stats.atk + (phase.atk_bonus if phase else 0)
	def = stats.def + (phase.def_bonus if phase else 0)


## Counts down every attack's recharge; called once at the start of each boss
## turn.
func tick_cooldowns() -> void:
	for attack in _cooldowns.keys():
		_cooldowns[attack] = max(0, _cooldowns[attack] - 1)


## The current phase's first attack that reaches a target `distance` steps
## away and is not recharging, or null when none can.
func choose_attack(distance: int) -> BossAttack:
	var phase := current_phase()
	if phase == null:
		return null
	for attack in phase.attacks:
		if attack.in_range(distance) and _cooldowns.get(attack, 0) == 0:
			return attack
	return null


## Starts `attack`'s recharge after the boss uses it.
func used_attack(attack: BossAttack) -> void:
	# +1 because tick_cooldowns() runs at the start of the next turn.
	_cooldowns[attack] = attack.cooldown + 1 if attack.cooldown > 0 else 0


## Gets back HP (from a draining attack), never above max HP.
func heal(amount: int) -> void:
	hp = min(hp + amount, max_hp)


## Flickers the sprite to show the boss changing phase, ending visible.
func play_phase_change() -> void:
	for i in PHASE_FLASH_COUNT:
		visible = false
		await get_tree().create_timer(PHASE_FLASH_TIME).timeout
		visible = true
		await get_tree().create_timer(PHASE_FLASH_TIME).timeout
