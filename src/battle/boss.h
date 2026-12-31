#ifndef BATTLE_BOSS_H
#define BATTLE_BOSS_H

#include <gb/gb.h>

/* ── The dungeon's boss: a fight in stages ───────────────────────────────────
   Godot's boss_unit.gd (BossUnit), boss_phase.gd (BossPhase) and
   boss_attack.gd (BossAttack), with the numbers from scenes/enemies/
   boss_2.tscn and the resources/boss_attacks .tres files.  As its HP drops the boss
   moves to later phases, which raise its stats and give it new attacks; each
   turn it uses its phase's first attack that is in range and not
   recharging.  battle.c plays the turn (boss_turn(), Godot's
   EnemyAI._boss_turn()); this file holds the rules and the data.

   In ROM bank 3 (bank 1 is full); the functions are BANKED.  Text comes back
   copied into the caller's buffer, which must be in RAM. */

#define BOSS_MOVE_RANGE  3u      /* boss2_stats.tres move_range */
#define BOSS_NO_ATTACK   0xFFu
#define BOSS_TITLE_MAX   24u     /* buffer size for a title, with its 0 */

/* The current phase: its stat bonuses, how fast the boss animates, and
   (when it starts, except the first) its title. */
typedef struct {
    uint8_t atk_bonus, def_bonus, move_bonus;
    uint8_t anim_frames;         /* frames per animation set */
    char    title[BOSS_TITLE_MAX];
} BossPhaseInfo;

typedef struct {
    int8_t  power;               /* added to the boss's ATK */
    uint8_t pierce;              /* 1: ignores the target's DEF */
    uint8_t drain_pct;           /* percent of the damage healed back */
    uint8_t burst;               /* 1: the magic burst on the target;
                                    0: a weapon swing from the boss */
    char    title[BOSS_TITLE_MAX];
} BossAttackInfo;

/* A new fight: the first phase, nothing recharging. */
void    boss_init(void) BANKED;
void    boss_phase_info(BossPhaseInfo *out) BANKED;
/* Move to the latest phase hp has reached; 1 when the phase changed. */
uint8_t boss_update_phase(uint8_t hp, uint8_t max_hp) BANKED;
/* At the start of each boss turn: every attack's recharge counts down. */
void    boss_tick_cooldowns(void) BANKED;
/* The current phase's first attack that reaches `distance` and isn't
   recharging, or BOSS_NO_ATTACK. */
uint8_t boss_choose_attack(uint8_t distance) BANKED;
void    boss_attack_info(uint8_t attack, BossAttackInfo *out) BANKED;
/* Start `attack`'s recharge after the boss uses it. */
void    boss_used_attack(uint8_t attack) BANKED;

#endif /* BATTLE_BOSS_H */
