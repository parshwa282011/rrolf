// The special abilities of the bosses (mobs with the boss tag: 10x health, 2x damage, 5x size,
// see rr_simulation_make_boss in Server/EntityAllocation.c). Each kind of mob has its own,
// built from a few parts:
//   ring    shells in every direction              fan     shells at the target
//   charge  a run at the target                    slam    a shock wave around it (damage + knock back)
//   summon  minions that fight for it a while
// Below half health a boss is enraged: its abilities come 1.6 times as often.
// Called once per tick for a boss, after its normal behavior (System/Ai.c).

#include <Server/System/System.h>

#include <math.h>
#include <stdlib.h>

#include <Server/EntityAllocation.h>
#include <Server/Simulation.h>
#include <Shared/Entity.h>
#include <Shared/SimulationCommon.h>
#include <Shared/StaticData.h>
#include <Shared/Utilities.h>
#include <Shared/Vector.h>

#define TPS 25

static void boss_shell(struct rr_simulation *simulation, EntityIdx entity,
                       float angle)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_mob_rarity_scale const *scale =
        RR_MOB_RARITY_SCALING + mob->rarity;
    struct rr_vector out;
    rr_vector_from_polar(&out, physical->radius + 20, angle);
    EntityIdx shell = rr_simulation_alloc_petal(
        simulation, physical->arena, physical->x + out.x, physical->y + out.y,
        rr_petal_id_shell, mob->rarity, mob->parent_id);
    struct rr_component_physical *shell_physical =
        rr_simulation_get_physical(simulation, shell);
    struct rr_component_health *shell_health =
        rr_simulation_get_health(simulation, shell);
    rr_component_physical_set_angle(shell_physical, angle);
    rr_component_physical_set_radius(shell_physical, 14 * scale->radius);
    shell_physical->friction = 0.45f;
    shell_physical->mass = 5.0f;
    shell_physical->knockback_scale = 2.5f * (mob->rarity + 1);
    shell_physical->bearing_angle = angle;
    rr_vector_from_polar(&shell_physical->velocity, 100, angle);
    rr_component_petal_set_detached(
        rr_simulation_get_petal(simulation, shell), 1);
    rr_component_health_set_max_health(shell_health, 5 * scale->health);
    rr_component_health_set_health(shell_health, shell_health->max_health);
    // (2x: it is a boss)
    shell_health->damage = 20 * scale->damage;
    rr_simulation_get_petal(simulation, shell)->effect_delay = 50;
}

static void boss_ring(struct rr_simulation *simulation, EntityIdx entity,
                      uint32_t count)
{
    float start = rr_frand() * 2 * M_PI;
    for (uint32_t i = 0; i < count; ++i)
        boss_shell(simulation, entity, start + i * 2 * M_PI / count);
}

static void boss_fan(struct rr_simulation *simulation, EntityIdx entity,
                     float aim, uint32_t count, float spread)
{
    for (uint32_t i = 0; i < count; ++i)
    {
        float t = count == 1 ? 0.5f : (float)i / (count - 1);
        boss_shell(simulation, entity, aim - spread / 2 + spread * t);
    }
}

static void boss_charge(struct rr_simulation *simulation, EntityIdx entity,
                        float aim, float power)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_vector kick;
    rr_vector_from_polar(&kick, power, aim);
    rr_vector_add(&physical->velocity, &kick);
    // (it looks where it runs)
    rr_component_physical_set_angle(physical, aim);
}

struct slam_captures
{
    struct rr_simulation *simulation;
    EntityIdx boss;
    float x, y, reach, damage, knock;
    uint8_t team;
};

static void slam_each(EntityIdx target, void *_captures)
{
    struct slam_captures *c = _captures;
    struct rr_simulation *simulation = c->simulation;
    if (target == c->boss)
        return;
    if (!rr_simulation_has_physical(simulation, target) ||
        !rr_simulation_has_relations(simulation, target))
        return;
    // the flowers of the players and what they summoned, not other mobs, petals or scenery
    if (!rr_simulation_has_flower(simulation, target) &&
        !(rr_simulation_has_mob(simulation, target) &&
          rr_simulation_get_mob(simulation, target)->player_spawned))
        return;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, target);
    if (is_same_team(c->team, relations->team))
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, target);
    struct rr_vector delta = {physical->x - c->x, physical->y - c->y};
    float reach = c->reach + physical->radius;
    if (delta.x * delta.x + delta.y * delta.y > reach * reach)
        return;
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, target);
    rr_component_health_do_damage(simulation, health, c->boss, c->damage,
                                  rr_animation_color_type_damage);
    if (delta.x == 0 && delta.y == 0)
        delta.x = 1;
    rr_vector_set_magnitude(&delta, c->knock);
    rr_vector_add(&physical->velocity, &delta);
}

static void boss_slam(struct rr_simulation *simulation, EntityIdx entity,
                      float extra_reach, float knock)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    struct slam_captures captures = {
        simulation,
        entity,
        physical->x,
        physical->y,
        physical->radius + extra_reach,
        // (the contact damage of the boss, which is already 2x)
        health->damage * 1.2f,
        knock,
        rr_simulation_get_relations(simulation, entity)->team};
    rr_simulation_for_each_health(simulation, &captures, slam_each);
}

static void boss_summon(struct rr_simulation *simulation, EntityIdx entity,
                        enum rr_mob_id id, uint32_t count)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);
    // the minions are a rarity lower, pay nothing and go after a while
    uint8_t rarity = mob->rarity > 0 ? mob->rarity - 1 : 0;
    for (uint32_t i = 0; i < count; ++i)
    {
        struct rr_vector spot;
        rr_vector_from_polar(&spot, physical->radius * (0.5f + rr_frand()),
                             rr_frand() * 2 * M_PI);
        EntityIdx minion = rr_simulation_alloc_mob(
            simulation, physical->arena, physical->x + spot.x,
            physical->y + spot.y, id, rarity, relations->team);
        struct rr_component_mob *minion_mob =
            rr_simulation_get_mob(simulation, minion);
        minion_mob->no_drop = 1;
        minion_mob->ticks_to_despawn = 12 * TPS;
        struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
        rr_simulation_get_ai(simulation, minion)->target_entity =
            ai->target_entity;
    }
}

void rr_boss_tick(struct rr_simulation *simulation, EntityIdx entity)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    ++mob->boss_ticks;
    uint8_t const enraged = health->health < health->max_health * 0.5f;
    float const pace = enraged ? 0.625f : 1.0f;
    float aim = physical->angle;
    float dist = 0;
    uint8_t has_target = ai->target_entity != RR_NULL_ENTITY &&
                         rr_simulation_entity_alive(simulation, ai->target_entity);
    if (has_target)
    {
        struct rr_component_physical *target =
            rr_simulation_get_physical(simulation, ai->target_entity);
        float dx = target->x - physical->x, dy = target->y - physical->y;
        aim = atan2f(dy, dx);
        dist = sqrtf(dx * dx + dy * dy);
    }
#define EVERY(SECONDS, OFFSET)                                                 \
    (mob->boss_ticks %                                                         \
         (uint32_t)fmaxf(2, (SECONDS) * pace * TPS) ==                         \
     (uint32_t)(OFFSET) % (uint32_t)fmaxf(2, (SECONDS) * pace * TPS))
    float const stomp = 260;

    switch (mob->id)
    {
    // dinosaurs: they run you over and stomp
    case rr_mob_id_triceratops:
        if (has_target && EVERY(5, 0))
            boss_charge(simulation, entity, aim, 70);
        if (EVERY(6, 60))
            boss_slam(simulation, entity, stomp, 60);
        break;
    case rr_mob_id_trex:
        // the roar: a shock wave, and a charge after it
        if (EVERY(7, 0))
            boss_slam(simulation, entity, stomp + 80, 70);
        if (has_target && EVERY(5, 40))
            boss_charge(simulation, entity, aim, 80);
        break;
    case rr_mob_id_pachycephalosaurus:
        if (has_target && EVERY(3.5, 0))
            boss_charge(simulation, entity, aim, 90);
        if (EVERY(6, 70))
            boss_slam(simulation, entity, stomp, 50);
        break;
    case rr_mob_id_ankylosaurus:
        // its spiked tail: a ring of shells, and a stomp
        if (EVERY(4, 0))
            boss_ring(simulation, entity, enraged ? 16 : 10);
        if (EVERY(8, 80))
            boss_slam(simulation, entity, stomp, 50);
        break;
    case rr_mob_id_edmontosaurus:
        // the herd comes to help
        if (EVERY(6, 0))
            boss_summon(simulation, entity, rr_mob_id_edmontosaurus,
                        enraged ? 4 : 3);
        if (EVERY(8, 80))
            boss_slam(simulation, entity, stomp, 50);
        break;
    case rr_mob_id_dakotaraptor:
        // pounces
        if (has_target && EVERY(2.5, 0))
            boss_charge(simulation, entity, aim, 85);
        if (EVERY(7, 60))
            boss_summon(simulation, entity, rr_mob_id_dakotaraptor, 2);
        break;
    case rr_mob_id_ornithomimus:
        if (has_target && EVERY(2, 0))
            boss_charge(simulation, entity, aim, 95);
        if (EVERY(5, 40))
            boss_ring(simulation, entity, 8);
        break;
    // the flyers: shells from above
    case rr_mob_id_pteranodon:
        if (has_target && dist < 1800 && EVERY(1.8, 0))
            boss_fan(simulation, entity, aim, 5, 0.9f);
        if (EVERY(7, 60))
            boss_ring(simulation, entity, enraged ? 18 : 12);
        break;
    case rr_mob_id_quetzalcoatlus:
        if (has_target && dist < 2000 && EVERY(2.2, 0))
            boss_fan(simulation, entity, aim, 7, 1.3f);
        if (has_target && EVERY(6, 70))
            boss_charge(simulation, entity, aim, 90);
        break;
    // insects
    case rr_mob_id_ant:
    case rr_mob_id_baby_ant:
        if (EVERY(4, 0))
            boss_summon(simulation, entity, rr_mob_id_baby_ant, enraged ? 7 : 5);
        if (has_target && EVERY(7, 50))
            boss_charge(simulation, entity, aim, 60);
        break;
    case rr_mob_id_queen_ant:
        // the queen: her children, and a ring of eggs
        if (EVERY(4, 0))
            boss_summon(simulation, entity, rr_mob_id_baby_ant, enraged ? 8 : 5);
        if (EVERY(7, 70))
            boss_ring(simulation, entity, enraged ? 16 : 10);
        break;
    case rr_mob_id_fighter_bee:
    case rr_mob_id_honeybee:
        // stingers
        if (has_target && EVERY(2.5, 0))
            boss_fan(simulation, entity, aim, enraged ? 11 : 7, 1.4f);
        if (has_target && EVERY(6, 30))
            boss_charge(simulation, entity, aim, 70);
        break;
    case rr_mob_id_queen_bee:
        // the hive defends her
        if (EVERY(5, 0))
            boss_summon(simulation, entity, rr_mob_id_fighter_bee,
                        enraged ? 6 : 4);
        if (EVERY(7, 60))
            boss_ring(simulation, entity, 14);
        break;
    case rr_mob_id_dragonfly:
        if (has_target && EVERY(3, 0))
            boss_charge(simulation, entity, aim, 100);
        if (EVERY(4, 40))
            boss_ring(simulation, entity, enraged ? 14 : 8);
        break;
    case rr_mob_id_lanternfly:
        // light: a ring that keeps spinning
        if (EVERY(2.5, 0))
            boss_ring(simulation, entity, enraged ? 20 : 14);
        if (EVERY(9, 80))
            boss_slam(simulation, entity, stomp, 40);
        break;
    case rr_mob_id_spider:
        if (has_target && EVERY(1.6, 0))
            boss_fan(simulation, entity, aim, 3, 0.5f);
        if (has_target && EVERY(5, 50))
            boss_charge(simulation, entity, aim, 75);
        break;
    case rr_mob_id_house_centipede:
        if (has_target && EVERY(4, 0))
            boss_charge(simulation, entity, aim, 70);
        if (EVERY(5, 50))
            boss_ring(simulation, entity, enraged ? 12 : 8);
        break;
    case rr_mob_id_beetle:
        if (has_target && EVERY(5, 0))
            boss_charge(simulation, entity, aim, 80);
        if (EVERY(5, 60))
            boss_slam(simulation, entity, stomp + 60, 60);
        break;
    case rr_mob_id_mantis:
        // two scythes: a close fan, and a dash
        if (has_target && dist < 900 && EVERY(1.6, 0))
            boss_fan(simulation, entity, aim, 5, 1.2f);
        if (has_target && EVERY(4, 40))
            boss_charge(simulation, entity, aim, 95);
        break;
    default:
        break;
    }
#undef EVERY
}
