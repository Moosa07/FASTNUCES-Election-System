#include "app.h"

User g_users[MAX_USERS]; int g_userCount;
Candidate g_candidates[MAX_CANDIDATES]; int g_candidateCount;
Vote g_votes[MAX_VOTES]; int g_voteCount;
int g_currentUser = -1;
bool g_electionOpen;

void app_init(void) { data_load(); }
void app_shutdown(void) { data_save(); }
void app_refresh(void) { data_load(); }

int app_login(const char *username, const char *password) {
    char hash[65]; sha256_string(password, hash);
    for (int i = 0; i < g_userCount; ++i)
        if (strcmp(g_users[i].username, username) == 0 && strcmp(g_users[i].passwordHash, hash) == 0) { g_currentUser = i; return i; }
    return -1;
}

int app_register_voter(const char *username, const char *password, const char *fullName) {
    if (!username[0] || !password[0] || !fullName[0] || g_userCount >= MAX_USERS) return 0;
    for (int i = 0; i < g_userCount; ++i) if (strcmp(g_users[i].username, username) == 0) return 0;
    User *u = &g_users[g_userCount++]; u->id = g_userCount; strncpy(u->username, username, MAX_USERNAME-1); strncpy(u->fullName, fullName, MAX_NAME-1); u->isAdmin=false; u->voted=false; sha256_string(password, u->passwordHash);
    data_save(); storage_add_audit("REGISTER_VOTER", username); return 1;
}

int app_register_candidate(const char *name, const char *party, const char *position) {
    if (!name[0] || g_candidateCount >= MAX_CANDIDATES) return 0;
    Candidate *c=&g_candidates[g_candidateCount++]; c->id=g_candidateCount; strncpy(c->name,name,MAX_NAME-1); strncpy(c->party,party,MAX_PARTY-1); strncpy(c->position,position,MAX_POSITION-1); c->voteCount=0;
    data_save(); storage_add_audit("REGISTER_CANDIDATE", name); return 1;
}

int app_cast_vote(int voterId, int candidateId) {
    if (!g_electionOpen) return 0;
    if (voterId < 0 || voterId >= g_userCount || g_users[voterId].voted) return 0;
    Candidate *selected=NULL;
    for (int i=0;i<g_candidateCount;++i) if(g_candidates[i].id==candidateId){selected=&g_candidates[i];break;}
    if(!selected) return 0;
    if(g_voteCount>=MAX_VOTES) return 0;
    Vote *v=&g_votes[g_voteCount++]; v->id=g_voteCount; v->voterId=g_users[voterId].id; v->candidateId=candidateId; time_t t=time(NULL); strftime(v->timestamp,sizeof(v->timestamp),"%Y-%m-%d %H:%M:%S",localtime(&t));
    g_users[voterId].voted=true; selected->voteCount++;
    data_save(); storage_add_audit("CAST_VOTE", g_users[voterId].username); return 1;
}

bool election_is_open(void){return g_electionOpen;}
void election_set_open(bool open){g_electionOpen=open; data_save(); storage_add_audit(open?"ELECTION_OPEN":"ELECTION_CLOSE", "election status changed");}

void election_reset(void){for(int i=0;i<g_userCount;++i)g_users[i].voted=false;for(int i=0;i<g_candidateCount;++i)g_candidates[i].voteCount=0;g_voteCount=0;g_electionOpen=false;data_save();storage_add_audit("ELECTION_RESET","all votes cleared");}
