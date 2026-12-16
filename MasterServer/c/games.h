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

#include <libwebsockets.h>

// rrolf game server link (binary websocket protocol "g"). Everything here
// runs on the event loop thread except ms_games_kick_uuid() and ms_games_drop_uuid().
//
// Opcodes, game server -> master (first byte):
//   0   join   uuid\0 token\0 (the player's PL-P) code\0 (unused) nonce:varuint
//              pos:u8
//   1   leave  uuid\0
//   2   save   uuid\0 xp:f64 pvp_points:varuint checkpoint:u8 x3 (hell creek,
//              pvp, garden) petals..0 failed_crafts..0 mob_gallery..0
//              [loadout..0 nickname\0]
//   3   build log (accepted and ignored)
//   4   CrazyGames score (ignored)
//   5   account request pos:u8 nonce:varuint kind:u8 crazygames:u8 payload\0
//       (answered with "not available", accounts live on the login screen)
//   6   chat    name\0 message\0 (shown to the players of every other server)
//   7   squads  count:u8 then per squad code\0 members:u8 private:u8 leader\0
//               (sent every couple of seconds; code is "(private)" if hidden)
//   8   shutting down on purpose (the master does not restart it)
//   102 the host agent of a game machine: it is sent op 6 to start servers
//   101 server id: the name the server was started with (RR_SERVER_NAME), or
//       the rivet lobby id. The master restarts a server by this name
// master -> game server (first byte MS_API_SUCCESS=45, then opcode):
//   0 alias\0
//   1 pos nonce:varuint uuid\0 token\0 username\0 id\0 cg_id\0 is_dev:u8 xp:f64
//     pvp_points:varuint checkpoint:u8 x3 petals..0 failed_crafts..0
//     mob_gallery..0 loadout..0 nickname\0
//   2 pos nonce:varuint  (kick that slot: denied join or session taken over)
//   3 pos nonce ok kind message\0 uuid\0 token\0 code\0  (answer to op 5)
//   4 server\0 name\0 message\0  (chat from a player on another server)
//   6 name\0  (to a host agent: start this game server)
//   5 count:u8 then per squad server\0 code\0 members:u8 private:u8 leader\0
//     (the squads of all the other game servers)
// counts are (id:u8, rarity:u8, count:varuint) terminated by id 0; mob gallery
// ids are the mob id + 1; loadout is (slot:u8 1-based, id:u8, rarity:u8)
// terminated by slot 0.

void ms_games_set_context(struct lws_context *);
void ms_games_init();
// protocol callback for protocol name "g"
int ms_games_ws_callback(struct lws *wsi, enum lws_callback_reasons reason,
                         void *user, void *in, size_t len);
// event loop: flush timers, join timeouts, queued kicks
void ms_games_tick();
size_t ms_games_session_size();
// writes every unsaved player to the database; call with no jobs running
void ms_games_shutdown();
int ms_games_online_count();

// Game servers on demand (ON_DEMAND_MAX). A client asks for a server by the name in its
// address ("default", "pvp", "garden", "mini") before connecting to it. Any thread.
enum ms_play_state
{
    ms_play_unknown,  // no such server
    ms_play_ready,    // connect
    ms_play_starting, // ask again in a moment
    ms_play_full      // as many as allowed are running: `on` lists them, "pvp,mini"
};
enum ms_play_state ms_games_play(char const *key, char *on, size_t size);
