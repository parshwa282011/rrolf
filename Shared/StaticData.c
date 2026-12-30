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

#include <Shared/StaticData.h>
#include <Shared/Ctf.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Shared/Utilities.h>

// clang-format off
struct rr_petal_base_stat_scale const offensive[rr_rarity_id_max] = {
    {1.0, 1.0},
    {1.7, 2.0},
    {2.9, 4.0},
    {5.0, 8.0},
    {8.5,  16},
    {14.5, 48},
    {24.6,144},
    {42.0,432},
    {71.7,1296}
};

struct rr_petal_base_stat_scale const defensive[rr_rarity_id_max] = {
    {1.0, 1.0},
    {2.0, 1.7},
    {4.0, 2.9},
    {8.0, 5.0},
    {16,  8.5},
    {48, 14.5},
    {144,24.6},
    {432,42.0},
    {1296,71.7}
};

struct rr_petal_data RR_PETAL_DATA[rr_petal_id_max] = {
//   id                     min_rarity              scale        dmg      hp   clump   cd 2cd  count
    {rr_petal_id_none,      rr_rarity_id_common,    offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0}},
    {rr_petal_id_basic,     rr_rarity_id_common,    offensive, 10.0f,  15.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_pellet,    rr_rarity_id_common,    offensive,  8.0f,   5.0f,   0.0f,  13,  0, {1,2,2,3,3,5,6,6}},
    {rr_petal_id_fossil,    rr_rarity_id_common,    offensive,  5.0f, 150.0f,   0.0f, 100,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_stinger,   rr_rarity_id_common,    offensive, 70.0f,   3.0f,  10.0f, 150,  0, {1,1,1,1,1,3,5,5}},
    {rr_petal_id_berry,     rr_rarity_id_rare,      offensive,  5.0f,   5.0f,  12.0f,  13,  0, {1,1,1,1,1,2,3,3}},
    {rr_petal_id_shell,     rr_rarity_id_rare,      offensive, 10.0f,  16.0f,   0.0f,  50, 13, {1,1,1,1,1,2,3,3}},
    {rr_petal_id_peas,      rr_rarity_id_rare,      offensive, 22.0f,  12.0f,   8.0f,  13, 12, {4,4,4,4,4,4,5,5}},
    {rr_petal_id_leaf,      rr_rarity_id_unusual,   offensive,  9.0f,   8.0f,   8.0f,  38,  0, {1,1,1,1,1,2,2,2}},
    {rr_petal_id_egg,       rr_rarity_id_unusual,   defensive,  1.0f,  75.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1}},
    {rr_petal_id_magnet,    rr_rarity_id_unusual,   defensive,  2.0f,  25.0f,   0.0f,  38,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_uranium,   rr_rarity_id_rare,      offensive,  3.0f,  40.0f,   0.0f,  25, 25, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_feather,   rr_rarity_id_common,    defensive,  1.0f,   3.0f,   0.0f,  25,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_azalea,    rr_rarity_id_common,    defensive,  5.0f,  15.0f,  10.0f,  25, 50, {1,1,1,1,1,1,3,3}},
    {rr_petal_id_bone,      rr_rarity_id_common,    defensive,  2.5f,  25.0f,   0.0f,  68,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_web,       rr_rarity_id_rare,      defensive,  5.0f,   5.0f,   0.0f,  50, 13, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_seed,      rr_rarity_id_legendary, defensive,  1.0f,  75.0f,   0.0f,  63, 13, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_gravel,    rr_rarity_id_unusual,   offensive,  9.0f,  20.0f,   0.0f,  20, 10, {1,2,2,2,3,3,4,4}},
    {rr_petal_id_club,      rr_rarity_id_common,    offensive,  2.0f,1200.0f,   0.0f, 200,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_crest,     rr_rarity_id_rare,      offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0}},
    {rr_petal_id_droplet,   rr_rarity_id_common,    offensive, 15.0f,   5.0f,   0.0f,  37,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_beak,      rr_rarity_id_unusual,   defensive,  5.0f,   5.0f,   0.0f,  55,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_lightning, rr_rarity_id_unusual,   offensive,  7.0f,   1.0f,   0.0f,  63,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_third_eye, rr_rarity_id_legendary, offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0}},
    {rr_petal_id_nest,      rr_rarity_id_legendary, defensive,  5.0f,  25.0f,   0.0f, 250, 13, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_fireball,  rr_rarity_id_unusual,   offensive,260.0f,   1.0f,   0.0f, 600,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_meat,      rr_rarity_id_common,    offensive,  0.0f,1600.0f,   0.0f, 188, 13, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_bubble,    rr_rarity_id_common,    defensive,  1.0f,  25.0f,   0.0f, 150,  3, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_meteor,    rr_rarity_id_unusual,   defensive,  0.0f,   0.0f,   0.0f,  75,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_mandible,  rr_rarity_id_common,    offensive,  5.0f,  10.0f,   0.0f,  75,  0, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_wax,       rr_rarity_id_unusual,   offensive, 10.0f,  10.0f,  10.0f,  38,  0, {2,2,2,2,2,2,2,2}},
    {rr_petal_id_sand,      rr_rarity_id_common,    offensive, 15.0f,  10.0f,  10.0f,  37,  0, {4,4,4,4,4,4,4,4}},
    {rr_petal_id_mint,      rr_rarity_id_unusual,   offensive,  5.0f,  10.0f,  10.0f,  50, 25, {1,1,1,1,1,1,1,1}},
    {rr_petal_id_bee_egg,      rr_rarity_id_unusual,   defensive,  1.0f,  75.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1}},
    {rr_petal_id_beehive_post, rr_rarity_id_legendary, defensive,  5.0f,  25.0f,   0.0f, 250, 13, {1,1,1,1,1,1,1,1}},
    // a passive petal like the crest: no entity, see petal_modifiers
    {rr_petal_id_nazar,        rr_rarity_id_common,    offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0}},
};

char const *RR_PETAL_NAMES[rr_petal_id_max] = {
    "Secret",   "Petal",     "Pellet",    "Fossil", "Stinger",  "Berry",   "Shell",
    "Peas",     "Leaf",      "Egg",       "Magnet", "Uranium",  "Feather", "Azalea",
    "Bone",     "Web",       "Seed",      "Gravel", "Club",     "Crest",   "Droplet",
    "Beak",     "Lightning", "Third Eye", "Nest",   "Fireball", "Meat",    "Bubble",
    "Meteor",   "Mandible",  "Wax",       "Sand",   "Mint",
    "Bee Egg",  "Beehive Post", "Nazar",
};
    
char const *RR_PETAL_DESCRIPTIONS[rr_petal_id_max] = {
    0,
    "It's just a petal",
    "Low damage, but there's lots",
    "It came from a dino",
    "Ow that hurts",
    "Gives your other petals more energy",
    "Poor snail",
    "Splits in 4. Or maybe 5 if you're a pro",
    "Heals you gradually",
    "Spawns a pet dinosaur to protect you",
    "Increases loot pickup radius. Stacks diminishingly",
    "Does damage to the owner and enemies in a large range",
    "It's so light it increases your movement speed. Stacks diminishingly",
    "It heals you",
    "Gives the player armor. Stacks diminishingly",
    "It slows everything down",
    "What does this one do",
    "Tiny rocks that stay on the ground and trip dinos",
    "Heavy and sturdy",
    "Increases your maximum vision range. Stacks diminishingly",
    "This mysterious petal reverses your petal rotation",
    "Stuns mobs and prevents them from moving",
    "A stunning display",
    "Your petals hate it and want to move further away. Stacks diminishingly",
    "Home sweet home",
    "Nice ball bro",
    "Meat meta",
    "Pop and you're gone. Does not stack",
    "Spawns a pet meteor to protect you",
    "Does more damage if target hp is below 50%",
    "Made by the bees",
    "Very fine",
    "Remember to feed your pets",
    "Spawns a friendly fighter bee to protect you",
    "Place it down. Attracts nearby mobs and speeds up bee egg hatching",
    "Keeps the evil eye away. Saves you from a hit that would have killed you, then needs a while to recharge"
};

struct rr_mob_data RR_MOB_DATA[rr_mob_id_max] = {
//   id                                     min_rarity  max_rarity              hp dmg    rad  ai_passive_rarity    ai_neutral_rarity    ai_aggro_rarity       loot
    {rr_mob_id_triceratops,        rr_rarity_id_common, rr_rarity_id_divine,   45, 15, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_leaf,    0.15},{rr_petal_id_fossil,    0.05}}},
    {rr_mob_id_trex,               rr_rarity_id_common, rr_rarity_id_divine,   40, 25, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, 0.03},{rr_petal_id_egg,       0.05},{rr_petal_id_meat,      0.01}}},
    {rr_mob_id_fern,               rr_rarity_id_common, rr_rarity_id_divine,   10,  5, 24.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,     0.1},{rr_petal_id_azalea,    0.25}}},
    {rr_mob_id_tree,               rr_rarity_id_common, rr_rarity_id_divine,  100,  5, 64.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,     2.5},{rr_petal_id_peas,       2.5},{rr_petal_id_seed,      0.05}}},
    {rr_mob_id_pteranodon,         rr_rarity_id_common, rr_rarity_id_divine,   40, 15, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_rare,    {{rr_petal_id_shell,   0.05},{rr_petal_id_beak,      0.15},{rr_petal_id_nest,      0.01}}},
    {rr_mob_id_dakotaraptor,       rr_rarity_id_common, rr_rarity_id_divine,   35, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_epic,    {{rr_petal_id_crest,    0.1},{rr_petal_id_feather,    0.1},{rr_petal_id_pellet,    0.05}}},
    {rr_mob_id_pachycephalosaurus, rr_rarity_id_common, rr_rarity_id_divine,   35, 20, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_fossil,   0.1},{rr_petal_id_berry,      0.1},{rr_petal_id_web,       0.05}}},
    {rr_mob_id_ornithomimus,       rr_rarity_id_common, rr_rarity_id_divine,   25, 10, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_feather,  0.1},{rr_petal_id_droplet,   0.05},{rr_petal_id_pellet,     0.1}}},
    {rr_mob_id_ankylosaurus,       rr_rarity_id_common, rr_rarity_id_divine,   50, 10, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_club,    0.15},{rr_petal_id_gravel,    0.05},{rr_petal_id_bubble,     0.1}}},
    {rr_mob_id_meteor,             rr_rarity_id_common, rr_rarity_id_divine,  100, 10, 32.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_magnet,   0.5},{rr_petal_id_uranium,   0.05},{rr_petal_id_fireball,   1.0},{rr_petal_id_meteor, 2.0}}},
    {rr_mob_id_quetzalcoatlus,     rr_rarity_id_common, rr_rarity_id_divine,   65, 20, 28.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_beak,    0.05},{rr_petal_id_fossil,     0.1},{rr_petal_id_lightning, 0.01}}},
    {rr_mob_id_edmontosaurus,      rr_rarity_id_common, rr_rarity_id_divine,   50, 15, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_bone,    0.01},{rr_petal_id_fossil,     0.1},{rr_petal_id_third_eye, 0.05}}},
    {rr_mob_id_ant,                rr_rarity_id_common, rr_rarity_id_divine,   10, 10, 20.0f, rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare,        {{rr_petal_id_pellet,   0.1},{rr_petal_id_leaf,       0.1},{rr_petal_id_mandible,  0.05}}},
    {rr_mob_id_fighter_bee,        rr_rarity_id_common, rr_rarity_id_divine,   28, 25, 25.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_stinger,  0.1},{rr_petal_id_crest,     0.05}}},
    {rr_mob_id_dragonfly,          rr_rarity_id_common, rr_rarity_id_divine,   20, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_rare,    rr_rarity_id_epic,        {{rr_petal_id_pellet,   0.1},{rr_petal_id_magnet,    0.05}}},
    {rr_mob_id_honeybee,           rr_rarity_id_common, rr_rarity_id_divine,   12, 25, 22.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_wax,     0.05},{rr_petal_id_stinger,   0.05}}},
    {rr_mob_id_beehive,            rr_rarity_id_common, rr_rarity_id_divine,    0,  0, 45.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_wax,     0.05},{rr_petal_id_azalea,    0.05}}},
    {rr_mob_id_spider,             rr_rarity_id_common, rr_rarity_id_divine,   20, 25, 25.0f, rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_epic,        {{rr_petal_id_web,      0.1},{rr_petal_id_third_eye, 0.01}}},
    {rr_mob_id_house_centipede,    rr_rarity_id_common, rr_rarity_id_divine,   25, 10, 23.0f, rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_epic,        {{rr_petal_id_peas,     0.1},{rr_petal_id_sand,      0.05}}},
    {rr_mob_id_lanternfly,         rr_rarity_id_common, rr_rarity_id_divine,   20, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_rare,    rr_rarity_id_legendary,     {{rr_petal_id_mint,     0.1},{rr_petal_id_sand,      0.05}}},
    {rr_mob_id_queen_bee,          rr_rarity_id_common, rr_rarity_id_divine,  100, 50, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_wax, 0.1},{rr_petal_id_mandible, 0.02},{rr_petal_id_bee_egg, 0.02}}},
    {rr_mob_id_beehive_core,       rr_rarity_id_common, rr_rarity_id_divine,  500,  0, 45.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_wax, 0.05},{rr_petal_id_azalea, 0.05},{rr_petal_id_beehive_post, 0.0005}}},
    // the garden update
    {rr_mob_id_bush,               rr_rarity_id_common, rr_rarity_id_divine,   15,  5, 30.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,    0.15},{rr_petal_id_azalea,    0.15},{rr_petal_id_berry,     0.1}}},
    {rr_mob_id_ant_hole,           rr_rarity_id_common, rr_rarity_id_divine,    0,  0, 45.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_pellet,  0.05},{rr_petal_id_mandible,  0.05}}},
    {rr_mob_id_queen_ant,          rr_rarity_id_common, rr_rarity_id_divine,  120, 40, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_mandible, 0.1},{rr_petal_id_pellet,     0.1},{rr_petal_id_sand,      0.03},{rr_petal_id_egg, 0.03}}},
    {rr_mob_id_ant_egg,            rr_rarity_id_common, rr_rarity_id_divine,    8,  0, 14.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_pellet,  0.02}}},
    {rr_mob_id_baby_ant,           rr_rarity_id_common, rr_rarity_id_divine,    4,  5, 12.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_pellet,  0.03}}},
    // the snail comes from the snail run (Server/Snail.c), it never drops anything
    {rr_mob_id_snail,              rr_rarity_id_common, rr_rarity_id_ancient,  60,  0, 30.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{0, 0}}},
    // the bugs of the picture: a hard one that bites
    {rr_mob_id_beetle,             rr_rarity_id_common, rr_rarity_id_divine,   45, 20, 34.0f, rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare,        {{rr_petal_id_shell,    0.05},{rr_petal_id_mandible,  0.05}}},
    // long and thin, and it waits for what comes near
    {rr_mob_id_mantis,             rr_rarity_id_common, rr_rarity_id_divine,   25, 18, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual,     {{rr_petal_id_peas,     0.1},{rr_petal_id_mandible,   0.05}}},
};

char const *RR_MOB_NAMES[rr_mob_id_max] = {
"Triceratops","T-Rex","Fern","Tree","Pteranodon","Dakotaraptor",
"Pachycephalosaurus","Ornithomimus","Ankylosaurus","Meteor",
"Quetzalcoatlus","Edmontosaurus","Ant","Fighter Bee","Dragonfly",
"Honeybee","Beehive","Spider","House Centipede","Lanternfly","Queen Bee",
"Beehive Core","Bush","Ant Hole","Queen Ant","Ant Egg","Baby Ant",
"Snail","Beetle","Mantis"
};

uint32_t RR_MOB_DIFFICULTY_COEFFICIENTS[rr_mob_id_max] = {
    3, //tric
    4, //trex
    1, //fern
    2, //tree
    5, //pter
    5, //dako
    3, //pachy
    2, //ornith
    4, //anky
    1, //meteor
    5, //quetz
    3, //edmo
    1, //ant
    3, //fighter bee
    2, //dragonfly
    2, //honeybee
    0, //beehive
    3, //spider
    3, //house centipede
    2, //lanternfly
    0, //queen bee
    0, //beehive core
    1, //bush
    0, //ant hole
    0, //queen ant
    0, //ant egg
    0, //baby ant
    0, //snail
    3, //beetle
    3, //mantis
};

double RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    50,   //tric
    100,  //trex
    15,   //fern
    0.25, //tree
    75,   //pter
    50,   //dako
    25,   //pachy
    40,   //ornith
    25,   //anky
    1,    //meteor
    75,   //quetz
    25,   //edmo
};

// Relative weights: fern and tree ~1 (rare), ant/fighter bee/honeybee 30, lanternfly/bush 40,
// spider/dragonfly/house centipede 50, beetle/mantis in between. Beehives and ant holes are not
// here on purpose: they only appear where a tree, bush or fern dies
// (Shared/Component/Mob.c)
double RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    0,    //tric
    0,    //trex
    10,   //fern
    5,   //tree
    0,    //pter
    0,    //dako
    0,    //pachy
    0,    //ornith
    0,    //anky
    0,    //meteor
    0,    //quetz
    0,    //edmo
    30,   //ant
    30,   //fighter bee
    50,   //dragonfly
    30,   //honeybee
    0,    //beehive
    50,   //spider
    50,   //house centipede
    40,   //lanternfly
    0,    //queen bee
    0,    //beehive core
    20,   //bush
    0,    //ant hole
    0,    //queen ant
    0,    //ant egg
    0,    //baby ant
    0,    //snail
    30,   //beetle
    30,   //mantis
};

struct rr_petal_rarity_scale RR_PETAL_RARITY_SCALE[rr_rarity_id_max] = {
    {1,    240, 45 },
    {1.8,  120, 60 },
    {3.5,  60,  75 },
    {6.8,  30,  100},
    {12.5, 15,  125},
    {24.5, 7.5, 150},
    {60,   2.5, 200},
    {180,  0.5, 250},
    {540,  0.1, 300},
};

struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max] = {
    {1,      1,    1  },
    {2.4,    1.7,  1.2},
    {6,      2.9,  1.5}, 
    {14.4,   5,    2  },
    {40,     8.5,  2.8},
    {192,    14.5, 4  },
    {2560,   24.6, 5.5},
    {38400,  42,   7  },
    {576000, 71.7, 9  },
};

struct rr_beehive_rarity_scale RR_BEEHIVE_RARITY_SCALING[rr_rarity_id_max] = {
//   size_tier  fighter_bee_count  honeybee_count
    {0,          4,                 8 }, // common
    {0,          6,                 10}, // unusual
    {1,          8,                 14}, // rare
    {1,          12,                18}, // epic
    {2,          16,                24}, // legendary
    {2,          20,                30}, // mythic
    {3,          26,                36}, // exotic
    {3,          32,                44}, // ancient
    {3,          38,                52}, // divine
};

// percent, nothing below RR_SNAIL_MIN_RARITY: epic 65, legendary 25, mythic 9,
// exotic 0.75, ancient 0.25
float RR_SNAIL_RARITY_WEIGHTS[rr_rarity_id_max] = {0, 0, 0, 65, 25, 9, 0.75f, 0.25f, 0};

// 100% for a common nazar down to 60% for an ancient one, in even steps
float RR_NAZAR_CONSUME_PERCENT[rr_rarity_id_max] = {
    100.0f, 94.3f, 88.6f, 82.9f, 77.1f, 71.4f, 65.7f, 60.0f, 54.3f};

uint16_t RR_NAZAR_RELOAD_TICKS[rr_rarity_id_max] = {
    20 * 25, 17 * 25, 14 * 25, 11 * 25, 8 * 25, 6 * 25, 112 /* 4.5 s */,
    3 * 25, 62};

// percent. Rows are the snail's rarity, columns the nazar's. A snail never drops
// a nazar of its own rarity from exotic up, ancient nazars are only crafted
float RR_SNAIL_NAZAR_CHANCE[rr_rarity_id_max][rr_rarity_id_max] = {
//    C     U     R     E      L       M      X      A    D
    { 1,    0,    0,    0,     0,      0,     0,     0,   0}, // common
    { 1.5f, 0.3f, 0,    0,     0,      0,     0,     0,   0}, // unusual
    {10,    2,    0.3f, 0,     0,      0,     0,     0,   0}, // rare
    {25,    8,    2,    0.15f, 0,      0,     0,     0,   0}, // epic
    {40,    15,   5,    1,     0.03f,  0,     0,     0,   0}, // legendary
    {55,    25,   10,   2.5f,  0.4f,   0.015f, 0,    0,   0}, // mythic
    {70,    35,   16,   5,     1,      0.15f, 0,     0,   0}, // exotic: up to mythic
    {85,    50,   25,   10,    2.5f,   0.5f,  0.1f,  0,   0}, // ancient: up to exotic
    {90,    55,   30,   12,    3,      0.7f,  0.2f,  0.05f, 0}, // divine: up to ancient
};

// percent. Columns: the snail's own rarity, one below, two below, three below.
// A roll that lands below common (or the petal's lowest rarity) is common
float RR_SNAIL_REWARD_TIER_CHANCE[rr_rarity_id_max][4] = {
    {10, 70, 20, 0},    // common (a snail is at least epic)
    {10, 70, 20, 0},    // unusual
    {10, 70, 20, 0},    // rare
    {10, 70, 20, 0},    // epic
    {10, 70, 20, 0},    // legendary
    {10, 70, 20, 0},    // mythic
    {0.5f, 14.5f, 70, 15}, // exotic
    {0.5f, 14.5f, 70, 15}, // ancient
    {0.5f, 14.5f, 70, 15}, // divine
};

struct rr_ant_hole_rarity_scale RR_ANT_HOLE_RARITY_SCALING[rr_rarity_id_max] = {
//   size_tier  workers  baby_ants  eggs
    {0,          6,       6,         4}, // common
    {0,          8,       8,         4}, // unusual
    {1,          10,      10,        5}, // rare
    {1,          14,      14,        6}, // epic
    {2,          18,      18,        6}, // legendary
    {2,          22,      22,        7}, // mythic
    {3,          28,      28,        8}, // exotic
    {3,          34,      34,        8}, // ancient
    {3,          40,      40,        8}, // divine
};
// clang-format on

uint32_t RR_RARITY_COLORS[rr_rarity_id_max] = {
    0xff7eef6d, 0xffffe65d, 0xff4d52e3, 0xff861fde,
    0xffde1f1f, 0xff1fdbde, 0xffff2b75, 0xff2bffa3, 0xffffd23f};

char const *RR_RARITY_NAMES[rr_rarity_id_max] = {
    "Common",    "Unusual", "Rare",   "Epic",
    "Legendary", "Mythic",  "Exotic", "Ancient", "Divine"};

#ifdef PVP
uint64_t RR_PVP_POINTS_PER_RARITY[rr_rarity_id_max] = {
    20, 100, 1000, 10000, 150000, 2250000, 45000000, 900000000, 18000000000};
#endif

double RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max + 1] = {
    0, 1, 6, 10, 15, 25, 160, 1200, 250, 0};

double RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max] = {
    0, 1, 8, 15, 40, 150, 500, 2500, 0};
double RR_MOB_LOOT_RARITY_COEFFICIENTS[rr_rarity_id_max] = {2.5, 4,  6,   15,
                                                            35,  50, 125, 150, 175};

double rr_divine_ancient_drop_chance(float seed)
{
    // the Exotic part of an Ancient mob's roll (the last part of it, see
    // Shared/Component/Mob.c)
    double exotic = 1 - pow(1 - (1 - RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_exotic]) * seed,
                            RR_MOB_LOOT_RARITY_COEFFICIENTS[rr_rarity_id_ancient]);
    return RR_DIVINE_ANCIENT_DROP_FACTOR * exotic;
}

static void init_game_coefficients()
{
    double sum = 1;
    double sum2 = 1;
    for (uint64_t a = 1; a < rr_rarity_id_max; ++a)
        RR_MOB_LOOT_RARITY_COEFFICIENTS[a] *=
            RR_MOB_LOOT_RARITY_COEFFICIENTS[a - 1];
    for (uint64_t a = 1; a <= rr_rarity_id_exotic; ++a)
    {
        sum += (RR_DROP_RARITY_COEFFICIENTS[a + 1] =
                    RR_DROP_RARITY_COEFFICIENTS[a] /
                    RR_DROP_RARITY_COEFFICIENTS[a + 1]);
    }
    for (uint64_t a = 1; a <= rr_rarity_id_exotic + 1; ++a)
    {
        RR_DROP_RARITY_COEFFICIENTS[a] = RR_DROP_RARITY_COEFFICIENTS[a] / sum +
                                         RR_DROP_RARITY_COEFFICIENTS[a - 1];
    }
    RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_exotic + 1] = 1;
    RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max - 1] = 1;
    for (uint64_t a = 1; a <= rr_rarity_id_ancient; ++a)
    {
        sum2 += (RR_MOB_WAVE_RARITY_COEFFICIENTS[a + 1] =
                     RR_MOB_WAVE_RARITY_COEFFICIENTS[a] /
                     RR_MOB_WAVE_RARITY_COEFFICIENTS[a + 1]);
    }
    for (uint64_t a = 1; a <= rr_rarity_id_ancient + 1; ++a)
    {
        RR_MOB_WAVE_RARITY_COEFFICIENTS[a] =
            RR_MOB_WAVE_RARITY_COEFFICIENTS[a] / sum2 +
            RR_MOB_WAVE_RARITY_COEFFICIENTS[a - 1];
    }
    RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_ancient + 1] = 1;
    // (Divine is never rolled: its slice of the chances has no width)
    RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max] = 1;
    for (uint64_t mob = 1; mob < rr_mob_id_max; ++mob)
    {
        RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
    }
    for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
    {
        RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob] /=
            RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
        RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob] /=
            RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
    }
}

#define offset(a, b)                                                           \
    ((x + a < 0 || y + b < 0 || x + a >= size / 2 || y + b >= size / 2)        \
         ? 0                                                                   \
         : template[(y + b) * size / 2 + x + a])
#define maze_grid(x, y) maze[(y)*size + (x)]

void rr_init_maze_grid(uint32_t size, uint8_t *template,
                      struct rr_maze_grid *maze)
{
    for (int32_t y = 0; y < size / 2; ++y)
    {
        for (int32_t x = 0; x < size / 2; ++x)
        {
            uint8_t this_tile = offset(0, 0);
            // a Divine zone is an Ancient one with a flag (RR_MAZE_DIVINE_ZONE)
            uint8_t const divine = this_tile == RR_MAZE_DIVINE_ZONE;
            if (divine)
                this_tile = RR_MAZE_DIVINE_ZONE_DIFFICULTY;
            maze_grid(x * 2, y * 2).difficulty = this_tile;
            maze_grid(x * 2 + 1, y * 2).difficulty = this_tile;
            maze_grid(x * 2, y * 2 + 1).difficulty = this_tile;
            maze_grid(x * 2 + 1, y * 2 + 1).difficulty = this_tile;
            maze_grid(x * 2, y * 2).divine = divine;
            maze_grid(x * 2 + 1, y * 2).divine = divine;
            maze_grid(x * 2, y * 2 + 1).divine = divine;
            maze_grid(x * 2 + 1, y * 2 + 1).divine = divine;
            this_tile = this_tile != 0;
            // top left
            uint8_t top = offset(0, -1);
            uint8_t bottom = offset(0, 1);
            if (this_tile)
            {
                if (top == 0)
                {
                    if (offset(-1, 0) == 0)
                        maze_grid(x * 2, y * 2).value = 7;
                    else
                        maze_grid(x * 2, y * 2).value = this_tile;
                    if (offset(1, 0) == 0)
                        maze_grid(x * 2 + 1, y * 2).value = 5;
                    else
                        maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                if (bottom == 0)
                {
                    if (offset(-1, 0) == 0)
                        maze_grid(x * 2, y * 2 + 1).value = 6;
                    else
                        maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    if (offset(1, 0) == 0)
                        maze_grid(x * 2 + 1, y * 2 + 1).value = 4;
                    else
                        maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
            }
            else
            {
                if (top)
                {
                    if (offset(-1, 0) && offset(-1, -1))
                        maze_grid(x * 2, y * 2).value = 15;
                    else
                        maze_grid(x * 2, y * 2).value = this_tile;
                    if (offset(1, 0) && offset(1, -1))
                        maze_grid(x * 2 + 1, y * 2).value = 13;
                    else
                        maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                if (bottom)
                {
                    if (offset(-1, 0) && offset(-1, 1))
                        maze_grid(x * 2, y * 2 + 1).value = 14;
                    else
                        maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    if (offset(1, 0) && offset(1, 1))
                        maze_grid(x * 2 + 1, y * 2 + 1).value = 12;
                    else
                        maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
            }
        }
    }
}

static void print_chances(float difficulty)
{
    printf("-----Chances for %.0f-----\n", difficulty);
    uint32_t rarity_cap = rr_rarity_id_common + (difficulty + 7) / 8;
    if (rarity_cap > rr_rarity_id_ancient)
        rarity_cap = rr_rarity_id_ancient;
    uint32_t rarity = rarity_cap >= 2 ? rarity_cap - 2 : 0;
    for (; rarity <= rarity_cap; ++rarity)
    {
        float start =
            rarity == 0
                ? 0
                : pow(1 - (1 - RR_MOB_WAVE_RARITY_COEFFICIENTS[rarity]) * 0.3,
                      pow(1.5, difficulty));
        float end =
            rarity == rarity_cap
                ? 1
                : pow(1 - (1 - RR_MOB_WAVE_RARITY_COEFFICIENTS[rarity + 1]) *
                              0.3,
                      pow(1.5, difficulty));
        printf("%s: %.9f (1 per %.4f)\n", RR_RARITY_NAMES[rarity], end - start,
               1 / (end - start));
    }
}

// (the last is Ancient to Divine: far harder than anything below it)
double RR_BASE_CRAFT_CHANCES[rr_rarity_id_max - 1] = {0.5,  0.3,  0.15, 0.05,
                                                      0.03, 0.02, 0.015, 0.005};
double RR_CRAFT_CHANCES[rr_rarity_id_max - 1];

static double from_prd_base(double C)
{
    double pProcOnN = 0;
    double pProcByN = 0;
    double sumNpProcOnN = 0;

    double maxFails = ceil(1 / C);
    for (uint32_t N = 1; N <= maxFails; ++N)
    {
        pProcOnN = fmin(1, N * C) * (1 - pProcByN);
        pProcByN += pProcOnN;
        sumNpProcOnN += N * pProcOnN;
    }
    return (1 / sumNpProcOnN);
}

static double get_prd_base(double p)
{
    if (p == 0)
        return 0;
    double Cupper = p;
    double Clower = 0;
    double Cmid = p / 2;
    double p1 = 0;
    double p2 = 1;
    while (1)
    {
        Cmid = (Cupper + Clower) / 2;
        p1 = from_prd_base(Cmid);
        if (fabs(p1 - p2) <= 0)
            break;

        if (p1 > p)
            Cupper = Cmid;
        else
            Clower = Cmid;
        p2 = p1;
    }
    return Cmid;
}

#define init(MAZE)                                                             \
    rr_init_maze_grid(sizeof(RR_MAZE_##MAZE[0]) / sizeof(struct rr_maze_grid), \
              &RR_MAZE_TEMPLATE_##MAZE[0][0], &RR_MAZE_##MAZE[0][0]);

void rr_static_data_init()
{
    for (uint32_t r = 0; r < rr_rarity_id_max - 1; ++r)
        RR_CRAFT_CHANCES[r] = get_prd_base(RR_BASE_CRAFT_CHANCES[r]);
    // (a Divine petal comes in the same numbers per slot as an Ancient one)
    for (uint32_t p = 0; p < rr_petal_id_max; ++p)
        RR_PETAL_DATA[p].count[rr_rarity_id_divine] =
            RR_PETAL_DATA[p].count[rr_rarity_id_ancient];
    init_game_coefficients();
    init(HELL_CREEK);
    init(BURROW);
    init(PVP);
    init(GARDEN);
    init(CTF);
    init(BURROW_SMALL);
    init(BURROW_MEDIUM);
    init(BURROW_LARGE);
    init(BURROW_HUGE);
#ifdef RR_SERVER
    print_chances(1);  // c
    print_chances(4);  // C
    print_chances(8);  // u
    print_chances(12); // U
    print_chances(16); // r
    print_chances(20); // R
    print_chances(24); // e
    print_chances(28); // E
    print_chances(32); // l
    print_chances(36); // L
    print_chances(40); // m
    print_chances(44); // M
    print_chances(48); // x
    print_chances(52); // X
    print_chances(56); // a
    print_chances(60); // A
#endif
}

double xp_to_reach_level(uint32_t level)
{
    if (level <= 60)
        return (level + 5) * pow(1.175, level);
    double base = (level + 5) * pow(1.175, 60);
    for (uint32_t i = 60; i < level; ++i)
        base *= rr_fclamp(1.18 - 0.0075 * (i - 60), 1.1, 1.18);
    return base;
}

uint32_t level_from_xp(double xp)
{
    uint32_t level = 1;
    while (xp >= xp_to_reach_level(level + 1))
        xp -= xp_to_reach_level(++level);
    return level;
}

#define _ 0
#define c 1
#define C 4
#define u 8
#define U 12
#define r 16
#define R 20
#define e 24
#define E 28
#define l 32
#define L 36
#define m 40
#define M 44
#define x 48
#define X 52
#define a 56
#define A 60
#define D RR_MAZE_DIVINE_ZONE

#define RR_DEFINE_MAZE(name, size)                                             \
    struct rr_maze_grid RR_MAZE_##name[size][size];                            \
    uint8_t RR_MAZE_TEMPLATE_##name[size / 2][size / 2]
// clang-format off
RR_DEFINE_MAZE(HELL_CREEK, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,D,D,A,A,A,_,_,X,X,X,X,x,x,x,x,x,x,x,x,x,x,x,M,M,M,M,M,M,M,M,M,M,M,M,M,M,x,x,_}, // 1
{_,D,A,A,_,_,_,X,X,X,X,_,_,x,x,x,_,_,_,x,_,x,x,_,_,_,_,_,_,M,_,_,M,M,M,x,_,_,x,_}, // 2
{_,A,A,a,a,_,_,X,X,X,_,_,X,X,x,_,_,x,x,x,x,x,_,_,M,M,M,M,_,M,M,_,_,_,x,x,x,_,_,_}, // 3
{_,A,_,a,a,a,_,_,X,_,_,X,X,X,_,_,x,x,x,x,_,x,_,M,M,M,_,M,M,M,M,M,_,x,x,x,x,x,_,_}, // 4
{_,A,_,_,a,a,a,_,_,_,X,X,X,_,_,X,x,x,_,x,x,x,_,M,M,_,_,_,_,M,M,_,_,x,x,x,x,x,_,_}, // 5
{_,_,_,_,_,a,a,_,_,X,X,X,_,_,X,X,X,_,_,x,_,x,_,M,M,_,M,M,_,_,m,_,_,_,x,x,x,_,_,_}, // 6
{_,_,_,_,a,a,_,_,X,X,X,_,_,X,X,X,_,_,x,x,x,x,_,M,M,M,M,M,M,_,m,_,m,_,_,x,_,_,m,_}, // 7
{_,_,_,a,a,_,_,a,X,X,_,_,_,_,X,X,X,_,_,_,x,x,_,M,M,_,M,M,M,_,m,_,m,m,_,_,_,m,m,_}, // 8
{_,_,X,X,_,_,a,a,a,_,_,x,_,_,X,X,X,X,X,_,x,x,_,_,M,_,_,M,M,_,m,_,m,m,m,m,_,_,L,_}, // 9
{_,X,X,_,_,a,a,a,_,_,x,x,_,X,X,_,_,_,X,_,x,X,X,_,M,M,_,_,_,_,m,_,_,m,m,m,m,_,L,_}, // 10
{_,X,X,_,a,a,a,_,_,x,x,x,_,X,X,_,a,X,X,_,X,X,X,_,_,m,m,m,m,m,m,m,m,m,m,m,L,L,L,_}, // 11
{_,X,X,_,_,a,a,_,x,x,x,x,_,X,X,_,_,_,X,_,X,_,_,_,_,_,m,m,m,m,_,_,_,_,_,_,L,L,L,_}, // 12
{_,_,X,X,_,_,_,_,x,x,_,x,_,X,X,_,a,_,a,_,X,_,A,A,a,_,_,_,_,_,_,A,A,A,A,_,_,_,L,_}, // 13
{_,_,_,X,X,_,_,x,x,_,_,M,_,_,X,a,a,a,a,_,X,_,_,a,a,a,a,a,a,a,a,a,A,A,A,A,_,_,L,_}, // 14
{_,m,_,_,X,X,x,x,_,_,M,M,_,_,_,a,a,a,_,_,X,X,_,_,a,_,_,a,_,_,_,_,A,A,A,A,A,_,L,_}, // 15
{_,m,m,_,_,X,X,_,_,M,M,M,_,a,_,_,_,_,_,X,X,X,X,_,_,_,a,a,_,_,E,_,_,_,_,_,_,_,L,_}, // 16
{_,m,m,m,_,_,_,_,_,_,_,M,_,a,a,a,a,X,X,X,X,X,X,X,a,a,a,_,_,E,E,l,_,_,l,l,l,_,L,_}, // 17
{_,m,m,m,_,M,M,M,_,M,M,M,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,E,E,_,l,l,_,l,_,l,_,L,_}, // 18
{_,m,_,m,m,m,_,M,M,M,M,M,_,e,e,e,e,e,e,e,e,_,E,E,E,E,E,E,E,_,_,_,l,l,l,_,l,L,L,_}, // 19
{_,m,_,_,_,_,_,_,_,_,_,_,_,e,e,e,e,e,_,_,e,E,E,_,_,_,_,_,E,E,_,l,l,_,_,_,_,_,_,_}, // 20
{_,m,m,m,L,L,L,_,m,m,m,m,_,_,_,_,e,e,e,_,_,_,_,_,R,R,R,_,_,E,E,l,_,_,U,U,U,U,U,_}, // 21
{_,_,_,_,_,_,L,_,m,m,m,m,m,m,L,_,_,e,e,e,e,e,R,R,R,R,R,R,_,_,E,_,_,_,U,U,_,_,U,_}, // 22
{_,L,L,_,L,L,L,_,_,_,_,m,m,_,L,L,_,_,_,e,_,_,_,_,_,R,R,R,R,_,_,_,r,_,_,r,r,_,U,_}, // 23
{_,_,L,_,_,L,_,_,l,l,_,_,L,L,L,L,L,_,e,e,e,_,c,c,_,_,R,R,R,R,R,R,r,r,_,r,r,_,U,_}, // 24
{_,_,L,L,L,L,_,l,l,l,l,_,l,_,l,_,l,_,e,e,e,_,c,c,c,_,_,_,_,_,_,_,r,r,_,_,r,_,U,_}, // 25
{_,l,L,_,_,_,_,l,l,l,l,_,l,l,l,l,l,_,_,e,_,_,_,c,_,_,C,_,C,C,u,_,_,r,r,r,r,_,U,_}, // 26
{_,l,_,_,l,l,_,_,_,l,_,_,l,_,l,l,_,_,e,e,_,_,_,C,C,_,C,C,C,_,u,u,_,_,_,_,_,_,U,_}, // 27
{_,l,_,_,l,l,l,l,l,l,l,l,l,l,l,_,_,e,e,_,_,M,_,_,C,C,C,_,C,u,u,u,u,u,u,u,u,u,u,_}, // 28
{_,l,l,_,_,_,_,_,_,l,_,E,l,l,_,_,E,e,_,_,M,M,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 29
{_,_,l,l,l,l,l,l,l,l,E,E,E,_,_,E,E,_,_,M,M,_,x,x,_,_,D,A,_,_,a,a,a,a,a,a,a,a,a,_}, // 30
{_,l,l,_,_,_,_,_,_,l,_,E,_,_,E,E,_,_,M,M,_,_,_,x,x,_,_,D,A,A,a,a,_,_,_,_,_,_,a,_}, // 31
{_,l,_,_,l,l,l,_,_,l,_,E,E,E,E,_,_,M,M,_,_,_,_,_,x,x,_,_,D,A,A,_,_,a,a,a,a,a,a,_}, // 32
{_,l,_,l,l,_,l,l,_,l,_,_,_,_,_,_,M,M,_,_,M,_,M,_,_,x,x,_,_,D,A,_,_,a,_,_,_,_,X,_}, // 33
{_,l,_,l,_,_,_,l,l,l,l,l,l,_,_,m,M,_,_,M,M,M,M,M,_,_,x,x,_,_,D,A,_,a,_,D,A,_,X,_}, // 34
{_,L,_,l,l,_,l,l,_,_,_,l,_,_,m,m,M,M,M,M,_,M,_,M,M,M,M,x,x,_,_,D,_,a,_,_,A,_,X,_}, // 35
{_,L,_,_,l,l,l,_,_,m,_,_,_,m,m,_,M,M,_,M,M,M,M,M,_,M,M,_,x,x,_,_,_,a,a,a,A,_,X,_}, // 36
{_,L,L,_,_,_,_,_,L,m,m,_,m,m,_,_,M,M,M,M,_,M,_,M,M,M,M,_,_,x,x,_,_,_,_,_,_,_,X,_}, // 37
{_,L,L,L,L,L,L,L,L,_,m,m,m,_,_,_,M,_,_,M,M,M,M,M,_,_,M,_,_,_,x,x,x,x,X,X,X,X,X,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
RR_DEFINE_MAZE(PVP, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,_,_,_,_,R,R,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 1
{_,_,_,R,R,R,R,R,_,_,R,R,R,_,_,_,_,_,r,r,r,_,_,_,_,_,r,_,_,_,_,U,U,U,U,U,U,_,_,_}, // 2
{_,_,R,R,R,R,R,R,_,R,R,R,R,R,R,_,_,_,r,r,r,r,r,_,_,r,r,r,r,U,U,U,U,U,U,U,U,U,U,_}, // 3
{_,_,_,R,R,R,R,R,_,_,R,R,R,R,R,R,_,r,r,r,r,r,_,_,r,r,r,_,_,U,U,U,_,U,U,U,U,U,U,_}, // 4
{_,R,_,R,R,R,R,R,R,_,_,R,R,R,R,R,_,r,r,r,r,_,_,r,r,r,_,_,_,_,U,U,_,_,_,_,U,U,U,_}, // 5
{_,R,_,_,R,R,R,R,R,R,_,R,R,R,R,R,_,_,r,r,_,_,r,r,r,_,_,r,r,_,_,U,U,U,U,_,_,_,_,_}, // 6
{_,R,R,_,_,_,R,_,_,_,_,_,_,R,r,_,_,_,r,r,r,r,r,r,_,_,r,r,r,r,_,U,U,U,U,U,U,_,_,_}, // 7
{_,R,R,R,R,R,R,R,R,R,R,R,R,r,r,r,r,r,r,r,r,r,r,_,_,r,r,r,r,r,_,_,U,U,U,U,U,U,_,_}, // 8
{_,R,R,R,R,R,R,R,_,_,_,_,_,_,_,_,_,_,_,_,_,r,r,r,r,r,r,r,r,r,r,_,U,U,U,U,U,U,_,_}, // 9
{_,R,R,R,R,R,R,R,R,R,R,R,R,R,_,_,_,u,u,u,_,_,_,_,_,_,_,_,_,r,r,_,U,U,U,U,U,U,_,_}, // 10
{_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,_,_,u,u,u,u,u,U,U,U,U,U,U,_,_,_,_,U,U,U,U,U,U,_,_}, // 11
{_,_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,_,u,u,u,u,_,_,_,U,U,U,U,U,U,U,U,U,U,U,U,U,U,_,_}, // 12
{_,_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,_,u,u,_,_,_,u,_,_,_,U,U,_,_,_,_,U,U,U,U,U,U,_,_}, // 13
{_,_,_,R,R,R,R,R,R,R,R,R,R,R,R,_,_,u,_,_,u,u,u,u,u,_,U,_,_,c,c,_,_,U,U,U,U,_,_,_}, // 14
{_,R,_,_,R,R,R,R,R,R,R,R,R,_,_,_,_,u,u,u,u,u,u,u,u,_,U,_,c,c,c,c,_,_,U,U,U,_,L,_}, // 15
{_,R,R,_,_,R,R,R,R,R,R,_,_,_,R,R,_,u,_,u,u,u,u,u,u,_,_,_,c,c,c,c,c,_,_,_,_,_,L,_}, // 16
{_,R,R,R,_,_,R,R,R,R,_,_,R,R,R,R,_,u,_,u,u,u,u,u,_,_,_,C,C,c,c,c,_,_,L,L,L,L,L,_}, // 17
{_,R,R,R,R,_,_,R,R,_,_,R,R,R,R,R,_,u,_,u,u,u,_,_,_,C,C,C,_,_,_,_,_,L,L,L,L,L,L,_}, // 18
{_,R,R,R,R,R,_,R,R,_,R,R,R,R,R,R,_,u,_,u,_,_,_,C,C,C,C,_,_,L,L,L,L,L,L,L,L,L,L,_}, // 19
{_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,_,u,_,_,_,C,C,C,C,C,_,_,L,L,_,_,L,L,L,L,L,L,L,_}, // 20
{_,e,R,R,R,R,R,R,R,R,R,R,R,R,R,R,_,u,C,C,C,C,C,C,_,_,_,L,L,L,L,_,L,L,L,L,L,L,L,_}, // 21
{_,e,e,R,R,R,R,R,R,R,R,R,R,e,e,e,_,u,_,_,_,_,_,D,_,m,_,L,L,L,L,_,_,L,L,L,L,L,L,_}, // 22
{_,e,e,e,R,R,R,R,R,R,R,R,e,e,e,e,_,u,_,_,_,_,_,D,D,m,L,L,L,L,L,L,_,L,L,L,L,L,L,_}, // 23
{_,e,e,e,e,R,R,R,R,R,R,e,e,e,e,e,_,u,_,_,u,u,_,_,_,m,_,L,L,L,L,L,_,L,L,L,L,L,L,_}, // 24
{_,_,e,e,e,e,R,R,R,R,e,e,e,e,e,e,_,u,_,u,u,u,u,u,_,_,_,L,L,L,L,L,_,_,_,l,_,_,L,_}, // 25
{_,_,_,e,e,e,e,e,e,e,e,e,e,e,e,e,_,u,u,u,u,u,u,u,u,u,_,L,L,L,_,_,_,l,l,l,l,_,L,_}, // 26
{_,_,_,_,e,e,e,e,e,e,e,e,e,e,e,e,_,u,_,_,_,u,u,u,u,u,_,_,_,_,_,l,l,l,l,l,l,_,_,_}, // 27
{_,_,_,_,_,e,e,e,e,e,e,e,e,e,e,_,_,u,u,u,_,_,u,u,u,_,_,E,E,_,_,l,l,l,l,l,l,l,l,_}, // 28
{_,_,_,_,_,_,e,e,e,e,e,e,e,_,_,_,u,u,u,u,u,_,_,_,_,_,E,E,E,E,_,_,_,l,l,l,l,l,l,_}, // 29
{_,_,_,e,e,_,_,_,_,e,e,e,_,_,_,u,u,u,u,u,u,u,_,E,E,E,E,E,E,E,E,E,_,_,l,l,l,l,l,_}, // 30
{_,_,e,e,e,e,e,e,_,_,e,e,_,e,_,u,u,u,u,u,u,_,_,E,E,E,E,E,E,E,E,E,_,_,l,_,_,_,l,_}, // 31
{_,e,e,e,e,e,e,e,e,e,e,e,e,e,_,_,u,u,u,u,u,_,E,E,E,E,E,E,E,E,E,_,_,l,l,l,l,_,_,_}, // 32
{_,e,e,e,e,e,e,e,e,e,_,e,e,e,e,_,_,u,u,_,_,_,E,E,E,E,E,E,E,E,_,_,l,l,l,l,l,l,_,_}, // 33
{_,e,e,e,e,e,e,e,e,_,_,e,e,e,e,e,_,_,_,_,E,_,_,_,E,E,E,E,E,E,_,l,l,l,l,l,l,l,_,_}, // 34
{_,_,e,e,e,e,e,e,e,_,e,e,e,e,e,e,_,_,E,E,E,E,E,_,_,_,E,E,_,_,_,E,l,l,l,l,l,l,l,_}, // 35
{_,_,_,e,e,e,e,e,_,_,e,e,e,e,e,e,E,_,_,E,E,E,E,E,E,_,E,E,_,E,E,E,E,l,l,l,l,l,l,_}, // 36
{_,_,_,_,e,e,_,_,_,e,e,e,e,e,e,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,l,l,l,l,l,_}, // 37
{_,_,_,_,_,_,_,e,e,e,e,e,e,e,e,_,_,_,_,E,E,E,E,E,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
// the Garden: a bug filled backyard, laid out by tools/garden/gen-map.py and
// edited by hand since. tools/garden/check-map.py checks it.
RR_DEFINE_MAZE(GARDEN, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 1
{_,_,a,a,X,_,x,x,x,_,m,m,L,m,m,M,M,x,x,x,X,x,x,x,M,M,M,m,m,m,m,M,M,M,x,x,A,A,_,_}, // 2
{_,_,_,_,X,_,x,_,_,_,m,_,L,_,_,_,_,_,_,_,X,_,_,_,_,_,_,L,m,m,m,m,M,M,M,x,x,A,_,_}, // 3
{_,_,x,X,X,_,M,M,M,M,m,_,L,_,_,_,_,_,_,D,D,D,_,_,_,_,_,L,L,_,m,m,_,M,M,_,x,x,_,_}, // 4
{_,_,x,_,_,_,x,_,_,_,_,_,L,_,_,_,_,_,_,D,D,D,_,_,_,_,_,L,L,L,m,m,m,m,M,M,M,x,_,_}, // 5
{_,_,x,_,X,_,x,_,A,_,L,L,l,_,_,_,_,_,_,D,D,D,_,_,_,_,_,L,L,L,L,m,m,m,m,M,M,M,_,_}, // 6
{_,_,x,_,X,_,x,_,A,_,L,_,l,_,_,_,_,_,_,_,_,_,_,_,_,_,_,l,L,_,L,L,_,m,m,_,M,M,_,_}, // 7
{_,_,M,_,X,X,x,_,A,_,L,_,l,_,_,_,_,_,_,_,_,_,_,_,_,_,_,l,l,L,L,L,L,m,m,m,m,M,_,_}, // 8
{_,_,M,_,X,_,_,_,A,_,m,_,l,_,_,_,_,_,_,_,_,_,_,_,_,_,_,l,l,l,L,L,L,L,m,m,m,m,_,_}, // 9
{_,_,M,_,X,a,a,a,a,_,m,_,l,_,_,_,_,_,_,e,e,_,_,_,_,_,_,l,l,_,l,L,_,L,L,_,m,m,_,_}, // 10
{_,_,M,_,_,_,_,_,_,_,m,_,E,E,E,E,e,e,e,e,e,e,e,E,E,E,E,l,l,l,l,l,L,L,L,L,m,m,_,_}, // 11
{_,_,m,m,m,_,m,M,M,M,m,_,E,E,E,e,e,e,e,R,e,e,e,e,E,E,E,E,l,l,l,l,l,L,L,L,L,m,_,_}, // 12
{_,_,_,_,m,_,m,_,_,_,_,_,E,E,e,e,e,e,R,R,R,e,e,e,e,E,E,E,E,_,l,l,_,l,L,_,L,L,_,_}, // 13
{_,_,L,L,L,_,m,_,l,E,E,_,E,e,e,e,e,_,_,R,R,_,_,e,e,e,E,E,E,E,l,l,l,l,l,L,L,L,_,_}, // 14
{_,_,L,_,_,_,m,_,l,_,E,_,e,e,e,e,R,_,_,R,R,_,_,e,e,e,e,E,E,E,E,l,l,l,l,l,L,L,_,_}, // 15
{_,_,l,L,L,L,L,_,l,_,E,e,e,e,e,R,R,_,_,r,R,_,_,R,e,e,e,e,E,_,E,E,_,l,l,_,l,L,_,_}, // 16
{_,_,l,_,_,_,_,_,_,_,_,_,_,_,R,R,R,_,_,r,r,_,_,R,R,e,e,e,e,E,E,E,E,l,l,l,l,l,_,_}, // 17
{_,_,l,_,_,_,_,_,_,_,_,_,_,R,R,R,R,r,r,r,r,r,R,R,R,R,e,e,e,e,E,E,E,E,l,l,l,l,_,_}, // 18
{_,_,l,_,_,_,_,_,_,_,_,_,_,R,R,R,r,r,r,r,r,r,r,R,R,R,R,_,_,_,_,_,_,l,_,_,_,_,_,_}, // 19
{_,_,l,E,_,_,_,_,_,_,_,_,_,R,R,r,r,r,r,U,r,r,r,r,R,R,R,_,_,_,_,_,_,l,_,_,_,_,_,_}, // 20
{_,_,E,E,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,U,U,_,_,_,_,_,_,_,_,_,_,_,_,l,_,_,_,_,_,_}, // 21
{_,_,E,E,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,U,U,_,_,_,_,_,_,_,_,_,_,_,_,l,_,_,_,_,_,_}, // 22
{_,_,E,E,e,_,e,e,R,_,R,R,R,_,_,_,_,_,_,U,U,_,_,_,_,_,_,m,m,L,L,L,L,l,L,L,L,L,_,_}, // 23
{_,_,E,e,e,e,e,R,R,R,R,r,R,_,_,_,_,_,_,u,U,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,m,_,_}, // 24
{_,_,e,e,e,_,R,R,R,_,r,r,r,_,_,_,_,_,_,u,u,_,_,_,_,_,_,x,x,x,x,M,M,M,M,m,m,m,_,_}, // 25
{_,_,_,e,_,_,_,R,_,_,_,r,_,_,_,_,_,_,_,u,u,_,_,_,_,_,_,X,_,_,_,_,_,_,_,_,_,_,_,_}, // 26
{_,_,e,e,R,_,R,R,r,_,r,r,r,_,_,_,_,_,_,u,u,_,_,_,_,_,_,X,X,X,X,x,x,x,x,M,M,M,_,_}, // 27
{_,_,e,R,R,R,R,r,r,r,r,U,r,_,_,_,_,_,_,C,u,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,M,_,_}, // 28
{_,_,R,R,R,_,r,r,r,_,U,U,U,_,_,_,_,_,_,C,C,_,_,_,_,_,_,l,l,l,L,L,L,L,m,m,m,m,_,_}, // 29
{_,_,_,R,_,_,_,r,_,_,_,U,_,_,_,_,_,_,_,C,C,_,_,_,_,_,_,l,_,_,_,_,_,_,_,_,_,_,_,_}, // 30
{_,_,R,R,r,_,r,r,U,_,U,U,u,_,_,_,_,_,_,C,C,_,_,_,_,_,_,l,E,E,E,E,e,e,e,e,R,R,_,_}, // 31
{_,_,R,r,r,r,r,U,U,U,U,u,u,_,_,_,_,_,_,c,C,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,R,_,_}, // 32
{_,_,R,R,r,_,r,r,U,_,u,u,u,_,C,C,C,C,c,c,c,C,C,C,C,u,_,u,u,U,U,U,U,r,r,r,r,R,_,_}, // 33
{_,_,_,R,_,_,_,r,_,_,_,u,u,C,C,C,C,c,c,c,c,c,C,C,C,C,_,u,u,_,_,_,_,_,_,_,_,_,_,_}, // 34
{_,_,R,R,r,_,r,r,U,_,u,u,u,_,C,C,c,_,c,c,c,c,_,C,C,C,C,u,u,u,u,U,U,U,U,r,r,r,_,_}, // 35
{_,_,R,r,r,r,r,U,U,U,U,u,u,_,C,c,c,c,c,c,c,c,c,c,C,C,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 36
{_,_,R,R,r,_,r,r,U,_,U,U,u,_,C,C,c,_,c,c,c,c,_,C,C,C,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 37
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,C,C,C,c,c,c,c,c,C,C,C,C,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
// the capture the flag map, made by tools/ctf/gen-map.js. It uses the tile
// letters above, so it has to stay in this stretch of the file
#include <Shared/CtfMap.inc>
// clang-format on
RR_DEFINE_MAZE(BURROW, 4) = {{1, 1}, {0, 1}};

// A handful of pregenerated beehive interior sizes, progressively larger -
// picked per spawn by rarity (RR_BEEHIVE_RARITY_SCALING[rarity].size_tier),
// not procedurally generated.
// hand-authored in the map editor and pasted in here as walls-inverted
// (editor exports 1=wall; these templates use 1=open floor), same workflow
// as the pvp map
RR_DEFINE_MAZE(BURROW_SMALL, 24) = {
    {0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,1,1,0,1,1,0,0,1,1,0},
    {0,0,1,0,0,1,1,1,0,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,0,1,0,1,1,0},
    {0,0,0,1,0,0,0,1,0,0,0,0},
    {0,1,0,0,0,1,1,1,1,1,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0}
};
RR_DEFINE_MAZE(BURROW_MEDIUM, 32) = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,0,0,1,0,0,1,0,0},
    {0,0,1,1,1,1,1,0,0,1,1,1,0,0,0,0},
    {0,0,0,0,1,1,0,0,1,1,1,1,1,1,0,0},
    {0,1,1,0,0,0,0,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,0,0,1,1,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,0,0,1,1,1,1,0,0,0},
    {0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0},
    {0,1,0,0,0,0,1,1,1,0,0,1,1,1,1,0},
    {0,1,1,1,0,1,1,1,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,0,0,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
RR_DEFINE_MAZE(BURROW_LARGE, 40) = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,0,0},
    {0,1,1,1,1,1,1,1,0,1,1,1,0,0,1,1,1,1,1,0},
    {0,0,1,1,1,1,1,0,0,1,1,1,1,0,0,1,1,1,1,0},
    {0,0,0,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0,1,0,0},
    {0,0,1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,0,1,1,1,0,0,0,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,0,1,1,1,1,1,0,0,1,1,1,1,0},
    {0,1,1,1,1,1,1,0,1,1,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,0,1,1,0},
    {0,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,0},
    {0,1,0,0,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,0},
    {0,1,0,0,0,0,1,1,1,0,0,0,0,0,1,1,1,1,1,0},
    {0,1,1,1,1,0,0,1,1,1,1,1,1,0,0,1,1,1,1,0},
    {0,1,1,1,1,1,0,0,1,1,1,1,1,1,0,0,0,0,1,0},
    {0,1,1,1,1,1,1,0,0,1,1,1,1,0,0,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
RR_DEFINE_MAZE(BURROW_HUGE, 48) = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,1,1,1,1,1,1,1,0,0,1,1,0,0,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,0,1,1,1,1,0,0,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,0,0,1,1,1,1,0,0},
    {0,0,0,1,1,1,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
    {0,1,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,0,1,1,1,0,0,0,1,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,1,1,0,1,0,0,0,1,0,0,1,1,1,1,0,1,1,1,1,0},
    {0,1,1,1,1,1,0,1,0,1,1,1,1,0,1,1,1,0,0,1,1,1,0,0},
    {0,1,1,1,1,1,0,0,0,1,1,1,1,0,1,1,0,0,1,1,1,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,0,1,1,1,0,0,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,0,0,1,1,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,0},
    {0,0,0,1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,1,1,1,1,0},
    {0,1,0,0,0,0,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,1,0},
    {0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

#define MAZE_ENTRY(MAZE, GRID_SIZE)                                            \
    (sizeof(RR_MAZE_##MAZE[0]) / sizeof(struct rr_maze_grid)), GRID_SIZE,      \
        &RR_MAZE_##MAZE[0][0]

struct rr_maze_declaration RR_MAZES[rr_biome_id_max] = {
    {MAZE_ENTRY(HELL_CREEK, 1024), 9, {
        {22, 24, 3, 3, 23, 25, 1},   // 0
        {34, 28, 3, 1, 35, 28, 20},  // 1
        {34, 25, 3, 2, 35, 26, 40},  // 2
        {18, 21, 3, 3, 19, 22, 60},  // 3
        {26, 18, 3, 3, 27, 19, 80},  // 4
        {9,  28, 4, 4, 11, 30, 80},  // 5
        {38, 13, 1, 3, 38, 14, 100}, // 6
        {1,  37, 2, 2, 1,  38, 100}, // 7
        {4,  24, 2, 2, 5,  25, 100}, // 8
    }},
    {MAZE_ENTRY(PVP, 512), 6, {
        {28, 15, 3, 3, 29, 16,  1},  // 0
        {17, 10, 3, 3, 18, 11, 20},  // 1
        {25,  2, 3, 3, 26,  3, 40},  // 2
        { 5,  8, 3, 3,  6,  9, 60},  // 3
        { 9, 30, 3, 3, 10, 31, 80},  // 4
        {31, 35, 3, 3, 32, 36, 100}, // 5
    }},
    {MAZE_ENTRY(GARDEN, 1024), 7, {
        {18, 34, 3, 3, 19, 35,   1}, // 0 gate lawn (start)
        {18, 19, 4, 2, 20, 20,  20}, // 1 pond bank, next to the snail hole
        { 6, 27, 3, 3,  7, 28,  40}, // 2 flower bed
        {29, 31, 4, 1, 30, 31,  60}, // 3 vegetable patch, middle row
        {30, 14, 2, 2, 31, 15,  80}, // 4 compost heap, south
        {33,  2, 3, 2, 34,  3, 100}, // 5 compost heap, north
        { 2,  2, 2, 1,  3,  2, 120}, // 6 hedge maze, deepest corner
    }},
    {MAZE_ENTRY(BURROW, 256), 0},
    {MAZE_ENTRY(CTF, 256), 0},
    {MAZE_ENTRY(BURROW, 256), 0}, // ant hole, the real maze is picked per hole
};

struct rr_maze_declaration RR_BEEHIVE_MAZE_TIERS[RR_BEEHIVE_MAZE_TIER_COUNT] = {
    {MAZE_ENTRY(BURROW_SMALL, 256), 0},
    {MAZE_ENTRY(BURROW_MEDIUM, 256), 0},
    {MAZE_ENTRY(BURROW_LARGE, 256), 0},
    {MAZE_ENTRY(BURROW_HUGE, 256), 0},
};

struct rr_biome_server RR_BIOME_SERVERS[rr_biome_id_max] = {
    {"default",   1234,           "hc"}, // hell creek
    {"pvp",       1235,          "pvp"}, // pvp
    {"garden",    1236,           "ga"}, // garden
    {NULL,           0,           NULL}, // beehive, lives inside other arenas
    {"mini", 1237,         "mini"}, // minigames: capture the flag, team deathmatch, hide and seek
    {NULL,           0,           NULL}, // ant hole, lives inside other arenas
};

uint8_t RR_GLOBAL_BIOME = rr_biome_id_hell_creek;

#undef _
#undef c
#undef C
#undef u
#undef U
#undef r
#undef R
#undef e
#undef E
#undef l
#undef L
#undef m
#undef M
#undef x
#undef X
#undef a
#undef A
#undef D

float rr_mob_radius(uint8_t mob_id, uint8_t rarity)
{
    if (mob_id == rr_mob_id_ant_hole)
        return RR_MOB_DATA[mob_id].radius;
    return RR_MOB_DATA[mob_id].radius * RR_MOB_RARITY_SCALING[rarity].radius;
}
