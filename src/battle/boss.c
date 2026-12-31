#pragma bank 3   /* bank 1 is full; see boss.h */

/* The dungeon boss's rules and data; see boss.h. */

#include "boss.h"

/* the .tres files in resources/boss_attacks */
enum { CLAW, DARK_BOLT, DRAIN, QUAKE, ATTACK_COUNT };

typedef struct {
    const char *title;
    uint8_t min_range, max_range;
    int8_t  power;
    uint8_t pierce;
    uint8_t drain_pct;           /* Godot's drain 0.5 = 50 */
    uint8_t cooldown;            /* boss turns to wait after using it */
    uint8_t burst;               /* effect: 1 = BURST, 0 = SWING */
} BossAttack;

static const BossAttack ATTACKS[ATTACK_COUNT] = {
    /* title        range  power pierce drain cd burst */
    { "CLAW",       1u, 1u,  0,  0u,  0u, 0u, 0u },
    { "DARK BOLT",  2u, 4u, -3,  1u,  0u, 1u, 1u },
    { "DRAIN",      1u, 3u, -1,  0u, 50u, 1u, 1u },
    { "QUAKE",      1u, 2u, -2,  1u,  0u, 2u, 1u },
};

/* scenes/enemies/boss_2.tscn's phases.  anim_frames is anim_frame_time
   in frames (0.4 s = 24, 0.25 s = 15, 0.15 s = 9). */
#define MAX_PHASE_ATTACKS 4u
typedef struct {
    uint8_t hp_percent;          /* starts at or below this % of max HP */
    const char *title;
    uint8_t atk_bonus, def_bonus, move_bonus;
    uint8_t anim_frames;
    uint8_t attack_count;
    uint8_t attacks[MAX_PHASE_ATTACKS];   /* best first */
} BossPhase;

static const BossPhase PHASES[] = {
    { 100u, "",                    0u, 0u, 0u, 24u, 1u, { CLAW } },
    {  66u, "STAGE 2: ENRAGED",    1u, 0u, 0u, 15u, 2u, { DARK_BOLT, CLAW } },
    {  33u, "STAGE 3: FINAL FORM", 2u, 0u, 1u,  9u, 4u,
      { QUAKE, DRAIN, DARK_BOLT, CLAW } },
};
#define PHASE_COUNT ((uint8_t)(sizeof(PHASES) / sizeof(PHASES[0])))

static uint8_t phase;
static uint8_t cooldown[ATTACK_COUNT];

static void copy_title(char *out, const char *s)
{
    uint8_t n = 0u;
    while (*s && n + 1u < BOSS_TITLE_MAX) out[n++] = *s++;
    out[n] = 0;
}

void boss_init(void) BANKED
{
    uint8_t i;
    phase = 0u;
    for (i = 0u; i < ATTACK_COUNT; i++) cooldown[i] = 0u;
}

void boss_phase_info(BossPhaseInfo *out) BANKED
{
    const BossPhase *p = &PHASES[phase];
    out->atk_bonus   = p->atk_bonus;
    out->def_bonus   = p->def_bonus;
    out->move_bonus  = p->move_bonus;
    out->anim_frames = p->anim_frames;
    copy_title(out->title, p->title);
}

uint8_t boss_update_phase(uint8_t hp, uint8_t max_hp) BANKED
{
    uint8_t next = phase;
    while (next + 1u < PHASE_COUNT &&
           (uint16_t)hp * 100u <= (uint16_t)max_hp * PHASES[next + 1u].hp_percent)
        next++;
    if (next == phase) return 0u;
    phase = next;
    return 1u;
}

void boss_tick_cooldowns(void) BANKED
{
    uint8_t i;
    for (i = 0u; i < ATTACK_COUNT; i++)
        if (cooldown[i]) cooldown[i]--;
}

uint8_t boss_choose_attack(uint8_t distance) BANKED
{
    const BossPhase *p = &PHASES[phase];
    uint8_t i, a;
    for (i = 0u; i < p->attack_count; i++) {
        a = p->attacks[i];
        if (distance >= ATTACKS[a].min_range && distance <= ATTACKS[a].max_range &&
            cooldown[a] == 0u)
            return a;
    }
    return BOSS_NO_ATTACK;
}

void boss_attack_info(uint8_t attack, BossAttackInfo *out) BANKED
{
    const BossAttack *a = &ATTACKS[attack];
    out->power     = a->power;
    out->pierce    = a->pierce;
    out->drain_pct = a->drain_pct;
    out->burst     = a->burst;
    copy_title(out->title, a->title);
}

void boss_used_attack(uint8_t attack) BANKED
{
    /* +1 because boss_tick_cooldowns() runs at the start of the next turn */
    cooldown[attack] = ATTACKS[attack].cooldown ? ATTACKS[attack].cooldown + 1u : 0u;
}
