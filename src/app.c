#include "app.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

User g_users[MAX_USERS]; int g_userCount;
Candidate g_candidates[MAX_CANDIDATES]; int g_candidateCount;
Vote g_votes[MAX_VOTES]; int g_voteCount;
int g_currentUser = -1;
bool g_electionOpen;

int app_init(void) { return data_load(); }
int app_shutdown(void) { return data_save(); }
int app_refresh(void) { return data_load(); }

static bool has_text(const char *text, size_t capacity) {
    if (!text || !text[0]) return false;
    size_t length = 0;
    while (length < capacity && text[length]) ++length;
    if (length == 0 || length == capacity) return false;
    for (size_t i = 0; i < length; ++i)
        if (text[i] != ' ' && text[i] != '\t' && text[i] != '\r' && text[i] != '\n')
            return true;
    return false;
}

bool app_current_user_is_admin(void) {
    return g_currentUser >= 0 && g_currentUser < g_userCount &&
           g_users[g_currentUser].isAdmin;
}

int app_login(const char *username, const char *password) {
    g_currentUser = -1;
    if (!username || !password) return -1;
    char hash[65]; sha256_string(password, hash);
    for (int i = 0; i < g_userCount; ++i)
        if (strcmp(g_users[i].username, username) == 0 && strcmp(g_users[i].passwordHash, hash) == 0) { g_currentUser = i; return i; }
    return -1;
}

int app_register_voter(const char *username, const char *password, const char *fullName) {
    if (!has_text(username, MAX_USERNAME) || !has_text(password, MAX_PASSWORD) ||
        !has_text(fullName, MAX_NAME) || g_userCount >= MAX_USERS) return 0;
    for (int i = 0; i < g_userCount; ++i) if (strcmp(g_users[i].username, username) == 0) return 0;
    User *u = &g_users[g_userCount];
    memset(u, 0, sizeof(*u));
    u->id = g_userCount + 1;
    snprintf(u->username, sizeof(u->username), "%s", username);
    snprintf(u->fullName, sizeof(u->fullName), "%s", fullName);
    u->isAdmin = false;
    u->voted = false;
    sha256_string(password, u->passwordHash);
    ++g_userCount;
    if (!data_save()) {
        --g_userCount;
        memset(u, 0, sizeof(*u));
        return 0;
    }
    storage_add_audit("REGISTER_VOTER", username);
    return 1;
}

int app_register_candidate(const char *name, const char *party, const char *position) {
    if (!app_current_user_is_admin() || !has_text(name, MAX_NAME) ||
        !has_text(party, MAX_PARTY) || !has_text(position, MAX_POSITION) ||
        g_candidateCount >= MAX_CANDIDATES) return 0;
    Candidate *c = &g_candidates[g_candidateCount];
    memset(c, 0, sizeof(*c));
    c->id = g_candidateCount + 1;
    snprintf(c->name, sizeof(c->name), "%s", name);
    snprintf(c->party, sizeof(c->party), "%s", party);
    snprintf(c->position, sizeof(c->position), "%s", position);
    ++g_candidateCount;
    if (!data_save()) {
        --g_candidateCount;
        memset(c, 0, sizeof(*c));
        return 0;
    }
    storage_add_audit("REGISTER_CANDIDATE", name);
    return 1;
}

int app_cast_vote(int voterId, int candidateId) {
    if (!g_electionOpen) return 0;
    if (voterId < 0 || voterId >= g_userCount || g_currentUser != voterId ||
        g_users[voterId].isAdmin || g_users[voterId].voted) return 0;
    Candidate *selected=NULL;
    for (int i=0;i<g_candidateCount;++i) if(g_candidates[i].id==candidateId){selected=&g_candidates[i];break;}
    if(!selected) return 0;
    if(g_voteCount>=MAX_VOTES) return 0;
    Vote *v = &g_votes[g_voteCount];
    memset(v, 0, sizeof(*v));
    v->id = g_voteCount + 1;
    v->voterId = g_users[voterId].id;
    v->candidateId = candidateId;
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    if (!now || !strftime(v->timestamp, sizeof(v->timestamp), "%Y-%m-%d %H:%M:%S", now))
        snprintf(v->timestamp, sizeof(v->timestamp), "unknown");
    ++g_voteCount;
    g_users[voterId].voted=true; selected->voteCount++;
    if (!data_save()) {
        --g_voteCount;
        g_users[voterId].voted = false;
        --selected->voteCount;
        memset(v, 0, sizeof(*v));
        return 0;
    }
    storage_add_audit("CAST_VOTE", g_users[voterId].username);
    return 1;
}
