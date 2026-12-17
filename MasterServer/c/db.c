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

#include "db.h"

#include <ctype.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "config.h"

struct ms_db *MS_DB_MAIN;
__thread struct ms_db *ms_db_tls;

#define MAX_VIEWS 8
static struct
{
    char prefix[17];
    struct ms_db *db;
} views[MAX_VIEWS];
static pthread_mutex_t views_lock = PTHREAD_MUTEX_INITIALIZER;

// the tablespace the tables of a prefix are made in: PREFIX_TABLESPACES="SEEKER:seeker_data,OTHER:x"
static void tablespace_of(char const *prefix, char *out, size_t size)
{
    out[0] = 0;
    char const *p = MS_CONFIG.prefix_tablespaces;
    size_t n = strlen(prefix);
    while (*p)
    {
        while (*p == ' ' || *p == ',')
            ++p;
        char const *colon = strchr(p, ':');
        char const *end = p + strcspn(p, ", ");
        if (colon != NULL && colon < end && (size_t)(colon - p) == n &&
            strncasecmp(p, prefix, n) == 0)
        {
            size_t len = (size_t)(end - colon - 1);
            // (a tablespace name is used in SQL: only the plain ones)
            for (size_t i = 0; i < len; ++i)
                if (!isalnum((unsigned char)colon[1 + i]) && colon[1 + i] != '_')
                    return;
            if (len < size)
            {
                memcpy(out, colon + 1, len);
                out[len] = 0;
            }
            return;
        }
        p = end;
    }
}

struct ms_db *ms_db_view(char const *prefix)
{
    if (prefix == NULL || prefix[0] == 0)
        return MS_DB_MAIN;
    struct ms_db *found = NULL;
    pthread_mutex_lock(&views_lock);
    for (int i = 0; i < MAX_VIEWS && found == NULL; ++i)
        if (views[i].db != NULL && strcmp(views[i].prefix, prefix) == 0)
            found = views[i].db;
    if (found == NULL)
    {
        int at = -1;
        for (int i = 0; i < MAX_VIEWS && at < 0; ++i)
            if (views[i].db == NULL)
                at = i;
        if (at < 0)
            ms_log("db", "too many table prefixes in use (%d)", MAX_VIEWS);
        else if (MS_CONFIG.db_type != ms_db_type_postgres)
            ms_log("db", "a table prefix needs PostgreSQL");
        else
        {
#ifdef MS_WITH_POSTGRES
            char tablespace[64];
            tablespace_of(prefix, tablespace, sizeof tablespace);
            found = ms_db_postgres_view(prefix, tablespace);
#endif
            if (found != NULL)
            {
                ms_strlcpy(views[at].prefix, prefix, sizeof views[at].prefix);
                views[at].db = found;
            }
        }
    }
    pthread_mutex_unlock(&views_lock);
    return found;
}

char const *ms_db_view_prefix(struct ms_db const *db)
{
    return db == NULL ? "" : db->prefix;
}

void ms_db_views_close()
{
    pthread_mutex_lock(&views_lock);
    for (int i = 0; i < MAX_VIEWS; ++i)
        if (views[i].db != NULL)
        {
            views[i].db->close(views[i].db);
            views[i].db = NULL;
        }
    pthread_mutex_unlock(&views_lock);
}

struct ms_db *ms_db_open()
{
    switch (MS_CONFIG.db_type)
    {
    case ms_db_type_postgres:
#ifdef MS_WITH_POSTGRES
        return ms_db_postgres_open();
#else
        ms_log("db", "this build has no PostgreSQL support");
        return NULL;
#endif
    case ms_db_type_mongo:
#ifdef MS_WITH_MONGO
        return ms_db_mongo_open();
#else
        ms_log("db", "this build has no MongoDB support");
        return NULL;
#endif
    default:
        ms_log("db", "unknown DB_TYPE");
        return NULL;
    }
}

void ms_db_close(struct ms_db *db)
{
    if (db == NULL)
        return;
    db->close(db);
}

void ms_db_parteria_init(struct ms_db_parteria *r)
{
    memset(r, 0, sizeof *r);
    r->petals = strdup("{}");
    r->failed_crafts = strdup("{}");
    r->mob_kills = strdup("{}");
    r->loadout = strdup("{}");
}

void ms_db_parteria_free(struct ms_db_parteria *r)
{
    free(r->petals);
    free(r->failed_crafts);
    free(r->mob_kills);
    free(r->loadout);
    r->petals = r->failed_crafts = r->mob_kills = r->loadout = NULL;
}

void ms_db_gsave_free(struct ms_db_gsave *saves, int count)
{
    for (int i = 0; i < count; ++i)
    {
        free(saves[i].loadout);
        saves[i].loadout = NULL;
    }
}

void ms_db_lb_free(struct ms_db_lb_entry *entries, int count)
{
    for (int i = 0; i < count; ++i)
    {
        free(entries[i].extra);
        entries[i].extra = NULL;
    }
}
