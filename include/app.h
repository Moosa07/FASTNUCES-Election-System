#pragma once
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>

#define MAX_NAME 64
#define MAX_USERNAME 32
#define MAX_PASSWORD 64
#define MAX_PARTY 64
#define MAX_POSITION 64
#define MAX_USERS 500
#define MAX_CANDIDATES 200
#define MAX_VOTES 5000

typedef struct { int id; char username[MAX_USERNAME]; char passwordHash[65]; char fullName[MAX_NAME]; bool isAdmin; bool voted; } User;
typedef struct { int id; char name[MAX_NAME]; char party[MAX_PARTY]; char position[MAX_POSITION]; int voteCount; } Candidate;
typedef struct { int id; int voterId; int candidateId; char timestamp[32]; } Vote;

int app_init(void);
int app_shutdown(void);
int app_login(const char *username, const char *password);
int app_register_voter(const char *username, const char *password, const char *fullName);
int app_register_candidate(const char *name, const char *party, const char *position);
int app_cast_vote(int voterId, int candidateId);
int app_refresh(void);
bool app_current_user_is_admin(void);

bool election_is_open(void);
bool election_set_open(bool open);
bool election_reset(void);

int data_load(void);
int data_save(void);
int storage_add_audit(const char *action, const char *detail);

void sha256_string(const char *text, char output[65]);
void sha256_file(const char *path, char output[65]);

extern User g_users[MAX_USERS]; extern int g_userCount;
extern Candidate g_candidates[MAX_CANDIDATES]; extern int g_candidateCount;
extern Vote g_votes[MAX_VOTES]; extern int g_voteCount;
extern int g_currentUser;
extern bool g_electionOpen;
