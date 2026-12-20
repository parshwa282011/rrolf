// Copyright (C) 2024  Paul Johnson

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

#include "api.h"

// The leaderboard page (rrolf/Client/public/leaderboard.html) and the numbers
// behind it.
//
// Looking through every save to rank players would be slow, so the numbers are
// kept next to the saves, in the leaderboards section: one row per player and
// board (board, uuid, score, {"name"}). A row is written when the player's own
// data is: when they join, and when a game server or gardn saves them (a player
// who is offline changes nothing). Counters that no save holds (how often the
// player tried to craft an Ancient, kills in gardn) are added to from the
// changes the servers send. When the master starts it walks through every
// account once and puts right whatever the saves can prove.
//
// Parteria boards:  rr_level  rr_pvp_kills  rr_pvp_best  rr_ancient_attempts
//                   rr_ancients  rr_ancient_kills  rr_kills
// Gardn boards:     gardn_kills (players killed)  gardn_best_death  gardn_mythics
//                   gardn_top_scores (3 a player, deaths and saves)
// Minigame boards:  mg_ctf_wins mg_tdm_wins mg_has_wins (on the Parteria page),
//                   mg_*_played (only in the profile)

#define MS_LB_PARTERIA_BOARDS 7

// What the game server counted since its last save and no save holds. Each is
// added to its board.
struct ms_lb_counters
{
    uint64_t pvp_kills; // players killed in the PvP zone
    uint64_t attempts;  // Ancient craft attempts
};

// The values of the Parteria boards that follow from a save (see
// ms_lb_parteria_values): [0] level with the way to the next one as a fraction,
// [1] unused (PvP kills are counted, not derived), [2] pvp points now, [3]
// unused (attempts are counted), [4] Ancient petals owned, [5] Ancients killed,
// [6] kills.
void ms_lb_parteria_values(struct ms_db_parteria const *rys,
                           double out[MS_LB_PARTERIA_BOARDS]);

// Board changes that are written together with ONE request to the database.
struct ms_lb_batch
{
    struct ms_db_lb_op *ops;
    int count;
    int capacity;
};
void ms_lb_batch_free(struct ms_lb_batch *);
// Writes everything in the batch with one request (nothing to do for an empty
// one). 0 = it went through. All or nothing. Any thread.
int ms_lb_batch_write(struct ms_lb_batch *);
// Adds what ms_lb_push_parteria writes for the player (same arguments) to the
// batch. `now` receives what the boards hold once the batch is written.
void ms_lb_collect_parteria(struct ms_lb_batch *, char const *uuid,
                            char const *username,
                            struct ms_db_parteria const *rys, int64_t pvp_best,
                            struct ms_lb_counters const *counts,
                            double const *prev,
                            double now[MS_LB_PARTERIA_BOARDS]);

// Writes a player's Parteria numbers. `prev` holds what was written last (-1 =
// not known) and only what changed is written; NULL writes everything. `now`
// receives what is on the boards afterwards. `pvp_best` is the highest score the
// game server saw, `counts` what it counted since the last save (NULL for
// none). Returns 0 when everything went through. Any thread.
int ms_lb_push_parteria(char const *uuid, char const *username,
                        struct ms_db_parteria const *rys, int64_t pvp_best,
                        struct ms_lb_counters const *counts, double const *prev,
                        double now[MS_LB_PARTERIA_BOARDS]);

// gardn's numbers: kills since its last report, and (when `have_stats`) the
// Mythic petals in the player's saves. Any thread.
int ms_lb_push_gardn(char const *uuid, uint64_t kills, int have_stats,
                     uint64_t mythics);

// Scores of a gardn player: `death` = scores their flowers died with (the
// "Highest score" board keeps the best, saved or not), else scores of saves
// (new saves, crash backups that became saves). Both go to "Top scores", which
// keeps the 3 best of every player with what each came from. Any thread.
int ms_lb_gardn_scores(char const *uuid, uint64_t const *scores, int count,
                       int death);

// walks through every account on a worker thread and corrects the boards
void ms_lb_verify_start();

void ms_h_leaderboard(struct ms_req *, struct ms_res *);
// GET /profile?uuid=|name= and GET /profile/search?q=: the public stats page of
// an account, and finding it by the start of the username
void ms_h_profile(struct ms_req *, struct ms_res *);
void ms_h_profile_search(struct ms_req *, struct ms_res *);

// The end of a minigame match (CTF, TDM or HaS). Counts a played match for every
// uuid and a win where won[i] is set, but only with the right PIN. Returns 0
// when it counted. Any thread.
int ms_lb_minigame_result(char const *mode, char const *pin, int count,
                          char const (*uuids)[MS_UUID_SIZE],
                          uint8_t const *won);
// GET /stats/gardn: how often each petal is in the saves of gardn, for the stats
// page. Reads all the saves, at most once every ten minutes
void ms_h_gardn_stats(struct ms_req *, struct ms_res *);
