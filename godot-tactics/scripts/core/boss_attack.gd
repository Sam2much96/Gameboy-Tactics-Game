class_name BossAttack
extends Resource

## One of a boss's attacks. A BossPhase lists the attacks the boss can use in
## that stage, and the boss uses the first one that is in range and not
## recharging. The attacks themselves live in resources/boss_attacks/.

## How the attack looks: a weapon swing from the boss, or the magic burst on
## the player.
enum Effect { SWING, BURST }

## Shown in the announcement, e.g. "DARK BOLT 2 DMG".
@export var title: String = "ATTACK"
## Closest and farthest the player can be (in grid steps) for this attack.
@export var min_range: int = 1
@export var max_range: int = 1
## Added to the boss's ATK for this attack's damage.
@export var power: int = 0
## True when the attack ignores the player's DEF.
@export var pierce: bool = false
## Fraction of the damage dealt that the boss gets back as HP (0 for none).
@export_range(0.0, 1.0) var drain: float = 0.0
## Boss turns to wait after using it before it can be used again (0 = every
## turn).
@export var cooldown: int = 0
@export var effect: Effect = Effect.SWING


func in_range(distance: int) -> bool:
	return distance >= min_range and distance <= max_range


## Damage against a target with `defence`, from the boss's current ATK.
func damage(boss_atk: int, defence: int) -> int:
	return max(1, boss_atk + power - (0 if pierce else defence))
