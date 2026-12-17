#include "admin.h"

#include <pthread.h>
#include <sodium.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "keys.h"
#include "util.h"

#define SESSION_SECONDS (30 * 60)
#define MAX_FAILS 5
#define LOCK_SECONDS (15 * 60)

// one session: logging in again ends the previous one
static char session[65];
static long long session_until;
static int fails;
static long long locked_until;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static char const PAGE[] =
    "<!doctype html><html lang=en><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Master keys</title><style>"
    "body{font:15px system-ui,sans-serif;max-width:760px;margin:40px auto;padding:0 16px;background:#111;color:#eee}"
    "input,select,button{font:inherit;padding:8px 10px;border-radius:6px;border:1px solid #555;background:#1c1c1c;color:#eee}"
    "button{cursor:pointer;background:#2b4}button.red{background:#a33}table{width:100%;border-collapse:collapse;margin-top:16px}"
    "td,th{border-bottom:1px solid #333;padding:8px;text-align:left}#new{background:#232;padding:12px;border-radius:8px;word-break:break-all;margin-top:12px}"
    ".off{opacity:.45}[hidden]{display:none}</style>"
    "<h1>Master keys</h1>"
    "<form id=login><input id=pass type=password placeholder=Passcode autocomplete=current-password autofocus> "
    "<button>Unlock</button> <span id=err></span></form>"
    "<div id=app hidden><form id=make><input id=name placeholder='Name, e.g. game-vm' maxlength=40 required> "
    "<select id=type><option value=read>Read only</option><option value=write>Read and write</option><option value=test>Test (test sites run by others)</option></select> "
    "<input id=prefix placeholder='Table prefix (test keys), e.g. SEEKER' maxlength=16 size=30> "
    "<button>Make key</button></form><div id=new hidden></div>"
    "<table><thead><tr><th>Name<th>Access<th>Own tables<th>Made<th>Last used<th></tr></thead><tbody id=rows></tbody></table>"
    "<p><button id=out class=red>Lock</button></div>"
    "<script src=/admin.js></script></html>";

// (a file of its own: the page's policy allows no script written into the page)
static char const SCRIPT[] =
    "const $=i=>document.getElementById(i);\n"
    "async function api(path,body){const r=await fetch(path,{method:body?'POST':'GET',"
    "headers:body?{'content-type':'application/json','x-admin':'1'}:{},body:body?JSON.stringify(body):undefined});"
    "let j={};try{j=await r.json()}catch(e){}return[r.status,j]}\n"
    "const when=t=>t?new Date(t*1000).toLocaleString():'never';\n"
    "async function load(){const[s,j]=await api('/admin/keys');if(s!==200){$('login').hidden=false;$('app').hidden=true;return}\n"
    "$('login').hidden=true;$('app').hidden=false;$('rows').replaceChildren(...j.keys.map(k=>{const tr=document.createElement('tr');\n"
    "if(k.revoked)tr.className='off';for(const v of[k.name,k.type==='write'?'Read and write':k.type==='test'?'Test':'Read only',k.prefix?k.prefix+'_':(k.type==='test'?'shared, read only':''),when(k.created),when(k.last_used)])"
    "{const td=document.createElement('td');td.textContent=v;tr.append(td)}\n"
    "const td=document.createElement('td');if(k.revoked)td.textContent='revoked';else{const b=document.createElement('button');b.className='red';b.textContent='Revoke';\n"
    "b.onclick=async()=>{if(confirm('Revoke '+k.name+'? Whatever uses it stops working.')){await api('/admin/revoke',{id:k.id});load()}};td.append(b);\n"
    "if(k.type==='test'){const p=document.createElement('button');p.textContent='Tables';p.onclick=async()=>{const v=prompt('Table prefix for '+k.name+' (letters and digits, empty = none: it shares your data read only)',k.prefix||'');if(v===null)return;"
    "const[s,j]=await api('/admin/prefix',{id:k.id,prefix:v});if(s!==200)alert(j.message||'Failed');load()};td.append(' ',p)}}\n"
    "tr.append(td);return tr}))}\n"
    "$('login').onsubmit=async e=>{e.preventDefault();const[s,j]=await api('/admin/login',{passcode:$('pass').value});$('pass').value='';"
    "$('err').textContent=s===200?'':(j.message||'Wrong passcode');load()};\n"
    "$('make').onsubmit=async e=>{e.preventDefault();const[s,j]=await api('/admin/keys',{name:$('name').value,type:$('type').value,prefix:$('prefix').value});\n"
    "const n=$('new');n.hidden=false;n.textContent=s===200?'Copy this key now, it is not shown again: '+j.key:(j.message||'Failed');$('name').value='';$('prefix').value='';load()};\n"
    "$('out').onclick=async()=>{await api('/admin/logout',{});$('new').textContent='';$('new').hidden=true;load()};\n"
    "load();\n";

static void text_response(struct ms_res *res, char const *type,
                          char const *text)
{
    res->status = 200;
    res->body = strdup(text);
    res->body_len = strlen(text);
    ms_strlcpy(res->content_type, type, sizeof res->content_type);
}

static int logged_in(struct ms_req const *req)
{
    char const *c = strstr(req->cookie, "ms_admin=");
    if (c == NULL || strlen(c + 9) < 64)
        return 0;
    char value[65];
    memcpy(value, c + 9, 64);
    value[64] = 0;
    pthread_mutex_lock(&lock);
    int ok = session[0] != 0 && (long long)ms_now() < session_until &&
             ms_ct_str_equal(value, session);
    pthread_mutex_unlock(&lock);
    return ok;
}

static void login(struct ms_req *req, struct ms_res *res, cJSON *body)
{
    char const *pass =
        cJSON_GetStringValue(cJSON_GetObjectItem(body, "passcode"));
    pthread_mutex_lock(&lock);
    if ((long long)ms_now() < locked_until)
    {
        pthread_mutex_unlock(&lock);
        ms_res_error(res, 429, "locked",
                     "Too many wrong passcodes. Try again in 15 minutes.");
        return;
    }
    int ok = pass != NULL && MS_CONFIG.admin_passcode_hash[0] &&
             ms_auth_verify_password(MS_CONFIG.admin_passcode_hash, pass);
    if (!ok)
    {
        if (++fails >= MAX_FAILS)
        {
            fails = 0;
            locked_until = (long long)ms_now() + LOCK_SECONDS;
        }
        pthread_mutex_unlock(&lock);
        ms_log("admin", "wrong passcode");
        ms_res_error(res, 401, "wrong_passcode", "Wrong passcode");
        return;
    }
    fails = 0;
    unsigned char raw[32];
    randombytes_buf(raw, sizeof raw);
    sodium_bin2hex(session, sizeof session, raw, sizeof raw);
    session_until = (long long)ms_now() + SESSION_SECONDS;
    snprintf(res->set_cookie, sizeof res->set_cookie,
             "ms_admin=%s; HttpOnly; SameSite=Strict; Path=/; Max-Age=%d",
             session, SESSION_SECONDS);
    pthread_mutex_unlock(&lock);
    ms_log("admin", "logged in");
    cJSON *o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "ok", 1);
    ms_res_json(res, 200, o);
}

void ms_admin_route(struct ms_req *req, struct ms_res *res)
{
    // a page of another site that resolves its own name to 127.0.0.1 sends its
    // own name here: refused
    char expected[2][32];
    snprintf(expected[0], sizeof expected[0], "127.0.0.1:%u",
             (unsigned)MS_CONFIG.admin_port);
    snprintf(expected[1], sizeof expected[1], "localhost:%u",
             (unsigned)MS_CONFIG.admin_port);
    if (strcmp(req->host, expected[0]) != 0 &&
        strcmp(req->host, expected[1]) != 0)
    {
        ms_res_error(res, 403, "forbidden", NULL);
        return;
    }
    int get = strcmp(req->method, "GET") == 0;
    if (get && strcmp(req->path, "/") == 0)
    {
        text_response(res, "text/html; charset=utf-8", PAGE);
        return;
    }
    if (get && strcmp(req->path, "/admin.js") == 0)
    {
        text_response(res, "text/javascript; charset=utf-8", SCRIPT);
        return;
    }
    // a change needs this header, which another site's form or script cannot
    // send without being asked first (and is never allowed to)
    if (!get && !req->has_admin_header)
    {
        ms_res_error(res, 403, "forbidden", NULL);
        return;
    }
    cJSON *body = req->body ? cJSON_Parse(req->body) : NULL;
    if (!get && strcmp(req->path, "/admin/login") == 0)
        login(req, res, body);
    else if (!logged_in(req))
        ms_res_error(res, 401, "not_logged_in", NULL);
    else if (get && strcmp(req->path, "/admin/keys") == 0)
    {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddItemToObject(o, "keys", ms_keys_list());
        ms_res_json(res, 200, o);
    }
    else if (!get && strcmp(req->path, "/admin/keys") == 0)
    {
        char const *name =
            cJSON_GetStringValue(cJSON_GetObjectItem(body, "name"));
        char const *type =
            cJSON_GetStringValue(cJSON_GetObjectItem(body, "type"));
        char const *prefix_in =
            cJSON_GetStringValue(cJSON_GetObjectItem(body, "prefix"));
        char prefix[MS_KEY_PREFIX_SIZE] = "";
        int prefix_ok = prefix_in == NULL || prefix_in[0] == 0 ||
                        ms_prefix_normalize(prefix_in, prefix);
        char secret[MS_KEY_SECRET_SIZE];
        if (name == NULL || name[0] == 0 || strlen(name) > 40 || type == NULL ||
            (strcmp(type, "read") != 0 && strcmp(type, "write") != 0 &&
             strcmp(type, "test") != 0))
            ms_res_error(res, 400, "bad_request",
                         "A name (up to 40 characters) and a type are needed");
        else if (!prefix_ok || (prefix[0] && strcmp(type, "test") != 0))
            ms_res_error(res, 400, "bad_prefix",
                         "A table prefix is 1-16 letters and digits, starting with a letter, and only for test keys");
        else if (prefix[0] && ms_db_view(prefix) == NULL)
            // (the tables are made now, so a key never exists without them)
            ms_res_error(res, 500, "server_error", "Could not make the tables of that prefix");
        else if (ms_keys_create(name,
                                strcmp(type, "write") == 0  ? ms_scope_write
                                : strcmp(type, "test") == 0 ? ms_scope_test
                                                            : ms_scope_read,
                                prefix, secret) != 0)
            ms_res_error(res, 500, "server_error", "Could not save the key");
        else
        {
            ms_log("admin", "made a %s key \"%s\"%s%s", type, name,
                   prefix[0] ? " with table prefix " : "", prefix);
            cJSON *o = cJSON_CreateObject();
            cJSON_AddStringToObject(o, "key", secret);
            ms_res_json(res, 200, o);
            sodium_memzero(secret, sizeof secret);
        }
    }
    else if (!get && strcmp(req->path, "/admin/prefix") == 0)
    {
        char const *id = cJSON_GetStringValue(cJSON_GetObjectItem(body, "id"));
        char const *prefix_in =
            cJSON_GetStringValue(cJSON_GetObjectItem(body, "prefix"));
        char prefix[MS_KEY_PREFIX_SIZE] = "";
        if (id == NULL || prefix_in == NULL ||
            (prefix_in[0] && !ms_prefix_normalize(prefix_in, prefix)))
            ms_res_error(res, 400, "bad_prefix",
                         "A table prefix is 1-16 letters and digits, starting with a letter");
        else if (prefix[0] && ms_db_view(prefix) == NULL)
            ms_res_error(res, 500, "server_error", "Could not make the tables of that prefix");
        else if (ms_keys_set_prefix(id, prefix) != 0)
            ms_res_error(res, 404, "not_found", "No such test key");
        else
        {
            ms_log("admin", "key %s now has table prefix \"%s\"", id, prefix);
            cJSON *o = cJSON_CreateObject();
            cJSON_AddBoolToObject(o, "ok", 1);
            ms_res_json(res, 200, o);
        }
    }
    else if (!get && strcmp(req->path, "/admin/revoke") == 0)
    {
        char const *id = cJSON_GetStringValue(cJSON_GetObjectItem(body, "id"));
        if (id != NULL && ms_keys_revoke(id) == 0)
        {
            ms_log("admin", "revoked key %s", id);
            cJSON *o = cJSON_CreateObject();
            cJSON_AddBoolToObject(o, "ok", 1);
            ms_res_json(res, 200, o);
        }
        else
            ms_res_error(res, 404, "not_found", NULL);
    }
    else if (!get && strcmp(req->path, "/admin/logout") == 0)
    {
        pthread_mutex_lock(&lock);
        session[0] = 0;
        pthread_mutex_unlock(&lock);
        cJSON *o = cJSON_CreateObject();
        cJSON_AddBoolToObject(o, "ok", 1);
        ms_res_json(res, 200, o);
    }
    else
        ms_res_error(res, 404, "not_found", NULL);
    cJSON_Delete(body);
}

int ms_admin_hash_passcode()
{
    char pass[256];
    if (fgets(pass, sizeof pass, stdin) == NULL)
        return 1;
    pass[strcspn(pass, "\r\n")] = 0;
    char hash[crypto_pwhash_STRBYTES];
    if (pass[0] == 0 || ms_auth_hash_password(hash, pass) != 0)
        return 1;
    puts(hash);
    sodium_memzero(pass, sizeof pass);
    return 0;
}
