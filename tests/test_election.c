#include "app.h"
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition, description) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", description); \
        ++failures; \
    } \
} while (0)

static void clear_test_data(void) {
    CreateDirectoryA("data", NULL);
    DeleteFileA("data/users.dat");
    DeleteFileA("data/users.dat.tmp");
    DeleteFileA("data/candidates.dat");
    DeleteFileA("data/candidates.dat.tmp");
    DeleteFileA("data/votes.dat");
    DeleteFileA("data/votes.dat.tmp");
    DeleteFileA("data/election.dat");
    DeleteFileA("data/election.dat.tmp");
    DeleteFileA("data/audit.log");
}

int main(void) {
    clear_test_data();
    CHECK(app_init(), "initialize demo data");
    char digest[65];
    sha256_string("abc", digest);
    CHECK(strcmp(digest,
                 "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0,
          "calculate a standard SHA-256 digest");
    CHECK(g_userCount == 2, "create demo administrator and voter");
    CHECK(app_login("admin", "admin123") == 0, "login as demo administrator");
    CHECK(!app_cast_vote(0, 1), "administrator cannot vote");
    CHECK(!app_register_candidate("", "Party", "President"), "reject empty candidate name");

    CHECK(app_register_voter("test-voter", "secret", "Test Voter"), "register voter");
    CHECK(!app_register_voter("test-voter", "secret", "Duplicate"), "reject duplicate username");
    CHECK(!app_register_voter("blank", "secret", "   "), "reject whitespace-only name");

    CHECK(app_login("voter", "voter123") == 1, "login as demo voter");
    CHECK(!app_register_candidate("Candidate", "Party", "President"),
          "voter cannot register candidates");
    CHECK(!election_set_open(true), "voter cannot open election");
    CHECK(!app_cast_vote(1, 1), "cannot vote before election opens");

    CHECK(app_login("admin", "admin123") == 0, "return to administrator");
    CHECK(app_register_candidate("Candidate One", "Party One", "President"),
          "administrator registers a candidate");
    CHECK(!app_register_candidate("Candidate Two", "", "President"),
          "reject candidate with missing party");
    CHECK(election_set_open(true), "administrator opens election");
    CHECK(!app_cast_vote(0, 1), "administrator still cannot vote");

    CHECK(app_login("voter", "voter123") == 1, "login as eligible voter");
    CHECK(!app_cast_vote(1, 999), "reject unknown candidate");
    CHECK(app_cast_vote(1, 1), "record the voter's first vote");
    CHECK(!app_cast_vote(1, 1), "prevent a second vote");
    CHECK(g_voteCount == 1 && g_candidates[0].voteCount == 1,
          "keep vote total and candidate tally in sync");

    CHECK(app_login("admin", "admin123") == 0, "administrator can inspect results");
    CHECK(app_refresh(), "reload persisted election data");
    CHECK(g_voteCount == 1 && g_candidates[0].voteCount == 1 && g_users[1].voted,
          "persist vote and voter status");
    CHECK(election_reset(), "administrator resets election");
    CHECK(!g_electionOpen && g_voteCount == 0 && g_candidates[0].voteCount == 0 &&
          !g_users[1].voted, "reset clears vote state and closes election");

    CHECK(app_shutdown(), "save election data on shutdown");
    clear_test_data();
    if (failures) return 1;
    puts("Election tests passed.");
    return 0;
}
