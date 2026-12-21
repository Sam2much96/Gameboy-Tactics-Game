class_name BossPhase
extends Resource

## One stage of a boss fight. A BossUnit starts in its first phase and moves
## on to the next once its HP falls to that phase's hp_percent, getting the
## phase's stat bonuses and attacks.

## The phase begins once the boss's HP is at or below this percent of its
## max HP. The first phase uses 100.
@export_range(0, 100) var hp_percent: int = 100
## Announced when the boss enters this phase (not for the first phase).
@export var title: String = ""
## Added to the boss's base stats while this phase lasts.
@export var atk_bonus: int = 0
@export var def_bonus: int = 0
@export var move_bonus: int = 0
## Seconds per animation set; lower makes the boss move faster on screen.
@export var anim_frame_time: float = 0.4
## The attacks this phase can use, best first: each boss turn uses the first
## one that is in range and not recharging.
@export var attacks: Array[BossAttack] = []
