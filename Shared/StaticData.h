// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <stdint.h>

#include <Shared/Entity.h>

enum rr_animation_type
{
    rr_animation_type_default = 0,
    rr_animation_type_lightningbolt = 1,
    rr_animation_type_damagenumber = 2,
    rr_animation_type_chat = 3,
    rr_animation_type_area_damage = 4,
};

enum rr_animation_color_type
{
    rr_animation_color_type_damage,
    rr_animation_color_type_heal,
    rr_animation_color_type_uranium,
    rr_animation_color_type_fireball,
    rr_animation_color_type_lightning,
};

enum rr_serverbound_packet_header
{
    rr_serverbound_input,
    rr_serverbound_petal_switch,
    rr_serverbound_squad_join,
    rr_serverbound_squad_ready,
    rr_serverbound_squad_update,
    rr_serverbound_private_update,
    rr_serverbound_expose_code_update,
    rr_serverbound_squad_kick,
    rr_serverbound_squad_transfer_ownership,
    rr_serverbound_petals_craft,
    rr_serverbound_chat,
    rr_serverbound_chat_block,
    rr_serverbound_dev_cheat,
    rr_serverbound_account_request,
    // capture the flag, see Server/Ctf.c
    rr_serverbound_ctf_create,
    rr_serverbound_ctf_start,
    rr_serverbound_ctf_place_flag,
    rr_serverbound_ctf_cancel,
    rr_serverbound_ctf_respawn,
    rr_serverbound_ctf_forfeit,
};

enum rr_clientbound_packet_header
{
    rr_clientbound_update,
    rr_clientbound_animation_update,
    rr_clientbound_squad_dump,
    rr_clientbound_squad_fail,
    rr_clientbound_squad_leave,
    rr_clientbound_account_result,
    rr_clientbound_craft_result,
    rr_clientbound_oauth2_data,
    rr_clientbound_leaderboard_update,
    rr_clientbound_account_reply,
    rr_clientbound_ctf_state,
    rr_clientbound_snail_state,
    // the squads of the other game servers, see Server/Server.c
    rr_clientbound_squad_directory,
    // the players of the server for a developer's panel (answer to rr_dev_cheat_list_players):
    // u8 count, then for each u8 client, string name, u8 flags (1 you, 2 a developer, 4 temporary developer)
    rr_clientbound_dev_players
};

// what a rr_serverbound_account_request asks the master server (through the
// game server) to do, and what a rr_clientbound_account_reply answers
enum rr_account_request_kind
{
    rr_account_request_discord,
    rr_account_request_crazygames,
    rr_account_request_code_create,
    rr_account_request_code_redeem,
    // PDEV builds only: answers a rr_dev_cheat_give_petals. Never a valid
    // rr_serverbound_account_request, the game server answers it itself.
    rr_account_request_dev_petals,
    // PDEV builds only: answers a rr_dev_cheat_unlock, ok if the PIN was right
    rr_account_request_dev_unlock
};

enum rr_dev_cheat_type
{
    rr_dev_cheat_summon_mob,
    rr_dev_cheat_kill_mobs,
    rr_dev_cheat_flags,
    rr_dev_cheat_speed_percent,
    rr_dev_cheat_fov_percent,
    rr_dev_cheat_give_petals,
    // only in a -DCTF_TEST server, which is for tests and never deployed
    rr_dev_cheat_teleport,
    // starts a snail run of the given rarity, Garden only
    rr_dev_cheat_snail_run,
    // PDEV builds only: does nothing but check the PIN every cheat carries, for
    // the dev panel's Unlock button. Answered with a rr_clientbound_account_reply
    rr_dev_cheat_unlock,
    // a developer asks who is on the server: answered with rr_clientbound_dev_players
    rr_dev_cheat_list_players,
    // u8 client (from that list), u8 1 give / 0 take back temporary developer tools. Kept in this
    // server's memory only, until the player leaves; the master is not told
    rr_dev_cheat_temp_dev
};

#define RR_MAX_HEALTH_FROM_LEVEL(biome, level)                                 \
    (200 * pow((biome) != rr_biome_id_pvp && (biome) != rr_biome_id_ctf        \
                   ? 1.0256 : 1.0335, level - 1))
// capture the flag: everyone starts a match at this level with this many Epic
// Basic petals and Epic Azaleas (a slot each at level 30, which has 6), nothing
// about the real account is used or saved
#define RR_CTF_START_LEVEL 30
#define RR_CTF_START_PETALS 5
#define RR_CTF_START_AZALEAS 1
#define RR_SLOT_COUNT_FROM_LEVEL(level)                                        \
    (level < (20 * (RR_MAX_SLOT_COUNT - 5))                                    \
        ? 5 + (level) / 20 : RR_MAX_SLOT_COUNT)
#define RR_PLAYER_SPEED (4.0f)
#define RR_AFK_TIMEOUT (30 * 60 * 25)
#define RR_AFK_WARNING (27 * 60 * 25)

enum rr_biome_id
{
    rr_biome_id_hell_creek,
    rr_biome_id_pvp,
    rr_biome_id_garden,
    rr_biome_id_beehive,
    rr_biome_id_ctf,
    rr_biome_id_ant_hole, // lives inside other arenas, like the beehive
    rr_biome_id_max
};

// biomes whose checkpoint is saved on the account, in the order the game
// server and MasterServer exchange them: hell creek, pvp, garden
#define RR_CLIENT_SAVED_BIOMES 3

enum rr_rarity_id
{
    rr_rarity_id_common,
    rr_rarity_id_unusual,
    rr_rarity_id_rare,
    rr_rarity_id_epic,
    rr_rarity_id_legendary,
    rr_rarity_id_mythic,
    rr_rarity_id_exotic,
    rr_rarity_id_ancient,
    // crafted from Ancient; mobs of it only spawn in the Divine zones of the maps (D in the
    // templates, see RR_MAZE_DIVINE_ZONE) and the dev panel
    rr_rarity_id_divine,
    rr_rarity_id_max
};

// the rarities the mob gallery shows: all of them
#define RR_GALLERY_RARITY_COUNT rr_rarity_id_max

// A Divine zone, D in the map templates. It is an Ancient zone (A) in everything: the
// same color on the map and the minimap, the same spawn rate and the same chances
// for every rarity, Ancient included. On top of that a spawn that would have been
// below Ancient becomes Divine with RR_DIVINE_SPAWN_CHANCE (so the chance of an
// Ancient stays what it is in an A zone). The template value is only a marker:
// rr_init_maze_grid turns it into the difficulty of A and sets `divine`.
#define RR_MAZE_DIVINE_ZONE 61
#define RR_MAZE_DIVINE_ZONE_DIFFICULTY 60 // A
#define RR_DIVINE_SPAWN_CHANCE 0.001     // 1 in 10,000 spawns

enum rr_petal_id
{
    rr_petal_id_none,      // 0
    rr_petal_id_basic,     // 1
    rr_petal_id_pellet,    // 2
    rr_petal_id_fossil,    // 3
    rr_petal_id_stinger,   // 4
    rr_petal_id_berry,     // 5
    rr_petal_id_shell,     // 6
    rr_petal_id_peas,      // 7
    rr_petal_id_leaf,      // 8
    rr_petal_id_egg,       // 9
    rr_petal_id_magnet,    // 10
    rr_petal_id_uranium,   // 11
    rr_petal_id_feather,   // 12
    rr_petal_id_azalea,    // 13
    rr_petal_id_bone,      // 14
    rr_petal_id_web,       // 15
    rr_petal_id_seed,      // 16
    rr_petal_id_gravel,    // 17
    rr_petal_id_club,      // 18
    rr_petal_id_crest,     // 19
    rr_petal_id_droplet,   // 20
    rr_petal_id_beak,      // 21
    rr_petal_id_lightning, // 22
    rr_petal_id_third_eye, // 23
    rr_petal_id_nest,      // 24
    rr_petal_id_fireball,  // 25
    rr_petal_id_meat,      // 26
    rr_petal_id_bubble,    // 27
    rr_petal_id_meteor,    // 28

    rr_petal_id_mandible,  // 29
    rr_petal_id_wax,       // 30
    rr_petal_id_sand,      // 31
    rr_petal_id_mint,      // 32
    rr_petal_id_bee_egg,      // 33
    rr_petal_id_beehive_post, // 34
    rr_petal_id_nazar,        // 35

    rr_petal_id_max,       // 36
};

enum rr_mob_id
{
    rr_mob_id_triceratops,        // 0
    rr_mob_id_trex,               // 1
    rr_mob_id_fern,               // 2
    rr_mob_id_tree,               // 3
    rr_mob_id_pteranodon,         // 4
    rr_mob_id_dakotaraptor,       // 5
    rr_mob_id_pachycephalosaurus, // 6
    rr_mob_id_ornithomimus,       // 7
    rr_mob_id_ankylosaurus,       // 8
    rr_mob_id_meteor,             // 9
    rr_mob_id_quetzalcoatlus,     // 10
    rr_mob_id_edmontosaurus,      // 11

    rr_mob_id_ant,                // 12
    rr_mob_id_fighter_bee,        // 13
    rr_mob_id_dragonfly,          // 14
    rr_mob_id_honeybee,           // 15
    rr_mob_id_beehive,            // 16
    rr_mob_id_spider,             // 17
    rr_mob_id_house_centipede,    // 18
    rr_mob_id_lanternfly,         // 19
    rr_mob_id_queen_bee,          // 20
    rr_mob_id_beehive_core,       // 21

    rr_mob_id_bush,               // 22
    rr_mob_id_ant_hole,           // 23
    rr_mob_id_queen_ant,          // 24
    rr_mob_id_ant_egg,            // 25
    rr_mob_id_baby_ant,           // 26
    rr_mob_id_snail,              // 27

    // From the picture of the bugs. They go on the end: an id is what the saved mob gallery of
    // every account and the server's messages say, so the ones that exist keep theirs
    rr_mob_id_beetle,             // 28
    rr_mob_id_mantis,             // 29

    rr_mob_id_max,                // 30
};

struct rr_petal_base_stat_scale
{
    float health;
    float damage;
};

struct rr_loot_data
{
    uint8_t id;
    float seed;
};

struct rr_mob_data
{
    uint8_t id;
    uint8_t min_rarity;
    uint8_t max_rarity;
    float health;
    float damage;
    float radius;
    uint8_t ai_passive_rarity;
    uint8_t ai_neutral_rarity;
    uint8_t ai_aggro_rarity;
    struct rr_loot_data loot[4];
};

struct rr_petal_data
{
    uint8_t id;
    uint8_t min_rarity; // minimum rarity petal can spawn at
    struct rr_petal_base_stat_scale const *scale;
    float damage;
    float health;
    float clump_radius;
    uint32_t cooldown;
    uint32_t secondary_cooldown; // for stuff like projectiles
    uint8_t count[rr_rarity_id_max];
};

struct rr_petal_rarity_scale
{
    float heal;
    float seed_cooldown;
    float web_radius;
};

struct rr_mob_rarity_scale
{
    float health;
    float damage;
    float radius;
};

// How many pregenerated burrow sizes a beehive can pick from - each rarity
// maps to one tier via RR_BEEHIVE_RARITY_SCALING below, tiers get
// progressively larger (see RR_BEEHIVE_MAZE_TIERS).
#define RR_BEEHIVE_MAZE_TIER_COUNT 4

// How a beehive's population scales with the rarity of its core.
struct rr_beehive_rarity_scale
{
    uint8_t size_tier; // index into RR_BEEHIVE_MAZE_TIERS
    uint32_t fighter_bee_count;
    uint32_t honeybee_count;
};

extern struct rr_beehive_rarity_scale RR_BEEHIVE_RARITY_SCALING[rr_rarity_id_max];

// When a plant is killed by a player it can leave a hive or a hole behind
#define RR_BEEHIVE_FROM_TREE_CHANCE 0.05
#define RR_ANT_HOLE_FROM_BUSH_CHANCE 0.05
#define RR_ANT_HOLE_FROM_FERN_CHANCE 0.02

// The nazar petal saves you from RR_NAZAR_CHARGES hits that would have killed you
// (98% of such a hit is blocked, and what is left can't kill you); it starts full.
// A used save comes back after RR_NAZAR_RELOAD_TICKS[rarity] ticks, one at a time:
// with none left, all of them are back after that time times the number of saves.
// Hits that would not have killed you are not touched and use nothing. Every extra
// nazar in the loadout adds a charge
#define RR_NAZAR_CHARGES 3
#define RR_NAZAR_BLOCK 0.98f
extern uint16_t RR_NAZAR_RELOAD_TICKS[rr_rarity_id_max];
// The chance in percent that saving you uses up one of the charges. The higher
// the rarity of the nazar (the best one in the loadout counts), the less likely
extern float RR_NAZAR_CONSUME_PERCENT[rr_rarity_id_max];

// Snail run rewards. Players near the snail when it arrives each get, for every
// reward petal, exactly one, and the rarity is rolled with
// RR_SNAIL_REWARD_TIER_CHANCE[snail rarity][tiers below the snail]: percent for
// the snail's own rarity, one below, two below and three below (never below
// common). RR_SNAIL_NAZAR_CHANCE[snail rarity][nazar rarity] is the chance in
// percent of a nazar of that rarity, rolled on its own.
// Every snail below ancient has twice the health of the mob data.
extern float RR_SNAIL_REWARD_TIER_CHANCE[rr_rarity_id_max][4];
// A snail is at least epic and starts in the part of the map one rarity below its
// own, which is closer to the hole: an epic one in r/R, a legendary in e/E, a
// mythic in l/L, an exotic in m/M and an ancient in x/X (template difficulty
// 8 * rarity to 8 * rarity + 4 of that lower rarity), so it is easy to lead home
// and what it meets on its way is not too much for it. While it sleeps the server
// keeps every mob RR_SNAIL_KEEP_OUT_RADIUS away from it and none goes for it, and once
// it is on its way they leave it alone while a player is within RR_SNAIL_WAKE_RADIUS of
// it (they go for the players), and go for it once nobody is. It waits there, hurt by
// nothing, until a player is right next to it (RR_SNAIL_START_RADIUS). Only once it sets off does it
// keep the area around it loaded, and then the mobs that spawn around it are as
// rare as it is wherever it walks (snail_difficulty in struct rr_maze_grid), so
// its way home stays a challenge in the easier parts as well.
#define RR_SNAIL_MIN_RARITY rr_rarity_id_epic
#define RR_SNAIL_ZONE_MIN(rarity) (8 * (rarity))
#define RR_SNAIL_ZONE_MAX(rarity) (8 * (rarity) + 4)
// the rarity of the map zone a snail of a rarity starts in
#define RR_SNAIL_START_RARITY(rarity) ((rarity) - 1)
#define RR_SNAIL_HUNT_DIFFICULTY(rarity) (8 * (rarity))
// a snail only wakes (the run starts) when a player is right next to it
#define RR_SNAIL_START_RADIUS 350
// until then the server keeps every mob this far from it, and none goes for it
#define RR_SNAIL_KEEP_OUT_RADIUS 500
// once it is on its way the mobs go for the players, not for it, while one is
// this near it
#define RR_SNAIL_WAKE_RADIUS 2500
// How hard a template cell is for the snail's way home. Its way is the cheapest one,
// not the shortest: a cell costs 1 + difficulty^2 / 4, so it walks round the hard
// parts of the map even when that is a long way
#define RR_SNAIL_CELL_COST(difficulty) (1 + (uint32_t)(difficulty-1) * (difficulty-1) / 4)
extern float RR_SNAIL_NAZAR_CHANCE[rr_rarity_id_max][rr_rarity_id_max];
// how likely each rarity is when a snail run starts, relative to each other
extern float RR_SNAIL_RARITY_WEIGHTS[rr_rarity_id_max];

// How an ant hole's population scales with the rarity of the hole. It uses the
// same pregenerated burrow sizes as the beehive (RR_BEEHIVE_MAZE_TIERS).
struct rr_ant_hole_rarity_scale
{
    uint8_t size_tier; // index into RR_BEEHIVE_MAZE_TIERS
    uint32_t worker_count;
    uint32_t baby_ant_count;
    uint32_t egg_count; // also how many eggs the queen keeps alive
};

extern struct rr_ant_hole_rarity_scale RR_ANT_HOLE_RARITY_SCALING[rr_rarity_id_max];

extern struct rr_petal_data RR_PETAL_DATA[rr_petal_id_max];
extern char const *RR_PETAL_NAMES[rr_petal_id_max];
extern char const *RR_PETAL_DESCRIPTIONS[rr_petal_id_max];
extern struct rr_mob_data RR_MOB_DATA[rr_mob_id_max];
extern char const *RR_MOB_NAMES[rr_mob_id_max];
extern struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max];
// how big a mob of a rarity is: its radius times the scale of the rarity, except the ant
// hole, which is the size of a common one at every rarity (a bigger hole only has more
// ants in it, see RR_ANT_HOLE_RARITY_SCALING)
float rr_mob_radius(uint8_t mob_id, uint8_t rarity);
extern struct rr_petal_rarity_scale RR_PETAL_RARITY_SCALE[rr_rarity_id_max];
extern double RR_MOB_LOOT_RARITY_COEFFICIENTS[rr_rarity_id_max];
extern double RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max];
// A Divine mob can drop an Ancient petal: of a loot entry with drop seed `seed`,
// RR_DIVINE_ANCIENT_DROP_FACTOR times the chance an Ancient mob has of an Exotic one.
// It is rolled after the usual roll, and wins over it
#define RR_DIVINE_ANCIENT_DROP_FACTOR 0.8
double rr_divine_ancient_drop_chance(float seed);
extern double RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max + 1];

extern uint32_t RR_MOB_DIFFICULTY_COEFFICIENTS[rr_mob_id_max];
extern double RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];
extern double RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];

extern uint32_t RR_RARITY_COLORS[rr_rarity_id_max];
extern char const *RR_RARITY_NAMES[rr_rarity_id_max];

#ifdef PVP
extern uint64_t RR_PVP_POINTS_PER_RARITY[rr_rarity_id_max];
#endif

struct rr_maze_grid
{
#ifdef RR_SERVER
    uint8_t (*spawn_function)();
    uint32_t spawn_timer;
    uint32_t player_count;
    uint32_t grid_points;
    float local_difficulty;
    float overload_factor;
    float snail_difficulty; // see RR_SNAIL_HUNT_DIFFICULTY, 0 with no snail near
#endif
    uint8_t value;
    uint8_t divine; // a Divine zone (D), see RR_MAZE_DIVINE_ZONE
    float difficulty;
};

struct rr_spawn_zone
{
    float x;
    float y;
};

struct rr_checkpoint
{
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
    uint32_t spawn_x;
    uint32_t spawn_y;
    uint32_t min_level;
};

struct rr_maze_declaration
{
    uint32_t maze_dim;
    float grid_size;
    struct rr_maze_grid *maze;
    uint8_t checkpoint_count;
    struct rr_checkpoint checkpoints[9];
};

#define RR_DECLARE_MAZE(name, size)                                            \
    extern uint8_t RR_MAZE_TEMPLATE_##name[size / 2][size / 2];                \
    extern struct rr_maze_grid RR_MAZE_##name[size][size];

// RR_DECLARE_MAZE(HELL_CREEK, 54)
RR_DECLARE_MAZE(HELL_CREEK, 80)
RR_DECLARE_MAZE(BURROW, 4)
RR_DECLARE_MAZE(PVP, 80)
RR_DECLARE_MAZE(GARDEN, 80)
RR_DECLARE_MAZE(CTF, 158)
RR_DECLARE_MAZE(BURROW_SMALL, 24)
RR_DECLARE_MAZE(BURROW_MEDIUM, 32)
RR_DECLARE_MAZE(BURROW_LARGE, 40)
RR_DECLARE_MAZE(BURROW_HUGE, 48)

extern struct rr_maze_declaration RR_MAZES[rr_biome_id_max];

// Pregenerated beehive interior sizes, progressively larger, picked per
// spawn via RR_BEEHIVE_RARITY_SCALING[rarity].size_tier - not procedurally
// generated, just a handful of fixed hand-authored layouts like RR_MAZES.
extern struct rr_maze_declaration RR_BEEHIVE_MAZE_TIERS[RR_BEEHIVE_MAZE_TIER_COUNT];

// Runs the marching-squares wall-shape generator against caller-provided
// buffers: `template` is a (size/2)*(size/2) array of 0/1 open-cell flags,
// `maze` is a size*size output array.
void rr_init_maze_grid(uint32_t size, uint8_t *template,
                       struct rr_maze_grid *maze);

// where each biome's game server lives. one server process runs one biome, the
// main menu's biome buttons connect the client to the matching entry. this is
// the one place to change when a server moves
struct rr_biome_server
{
    char const *ws_path;
    uint16_t port;
    char const *squad_prefix;
};

extern struct rr_biome_server RR_BIOME_SERVERS[rr_biome_id_max];

extern uint8_t RR_GLOBAL_BIOME;

extern double RR_BASE_CRAFT_CHANCES[rr_rarity_id_max - 1];
extern double RR_CRAFT_CHANCES[rr_rarity_id_max - 1];

void rr_static_data_init();

double xp_to_reach_level(uint32_t);
uint32_t level_from_xp(double);