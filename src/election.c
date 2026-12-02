#include "app.h"

bool election_is_open(void) {
    return g_electionOpen;
}

bool election_set_open(bool open) {
    if (!app_current_user_is_admin()) return false;
    bool previous = g_electionOpen;
    g_electionOpen = open;
    if (!data_save()) {
        g_electionOpen = previous;
        return false;
    }
    storage_add_audit(open ? "ELECTION_OPEN" : "ELECTION_CLOSE", "election status changed");
    return true;
}

bool election_reset(void) {
    if (!app_current_user_is_admin()) return false;
    bool previousOpen = g_electionOpen;
    bool previousVoted[MAX_USERS];
    int previousCandidateVotes[MAX_CANDIDATES];
    int previousVoteCount = g_voteCount;
    for (int i = 0; i < g_userCount; ++i) {
        previousVoted[i] = g_users[i].voted;
        g_users[i].voted = false;
    }
    for (int i = 0; i < g_candidateCount; ++i) {
        previousCandidateVotes[i] = g_candidates[i].voteCount;
        g_candidates[i].voteCount = 0;
    }
    g_voteCount = 0;
    g_electionOpen = false;
    if (!data_save()) {
        for (int i = 0; i < g_userCount; ++i) g_users[i].voted = previousVoted[i];
        for (int i = 0; i < g_candidateCount; ++i)
            g_candidates[i].voteCount = previousCandidateVotes[i];
        g_voteCount = previousVoteCount;
        g_electionOpen = previousOpen;
        return false;
    }
    storage_add_audit("ELECTION_RESET", "all votes cleared");
    return true;
}
