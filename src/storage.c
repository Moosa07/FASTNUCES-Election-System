#include "app.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

static void ensure_data_dir(void) {
    if (!CreateDirectoryA("data", NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        return;
    }
}

static FILE *open_file(const char *path, const char *mode) {
    ensure_data_dir();
    return fopen(path, mode);
}

static int has_terminator(const char *field, size_t size) {
    return memchr(field, 0, size) != NULL;
}

static int read_records(const char *path, void *records, size_t recordSize,
                        int capacity, int *count) {
    FILE *file = open_file(path, "rb");
    if (!file) {
        if (errno == ENOENT) {
            *count = 0;
            return 1;
        }
        return 0;
    }

    int storedCount = 0;
    int ok = fread(&storedCount, sizeof(storedCount), 1, file) == 1 &&
             storedCount >= 0 && storedCount <= capacity;
    if (ok && storedCount > 0)
        ok = fread(records, recordSize, (size_t)storedCount, file) == (size_t)storedCount;
    if (ok) ok = fgetc(file) == EOF;
    if (ferror(file)) ok = 0;
    fclose(file);
    if (!ok) return 0;
    *count = storedCount;
    return 1;
}

static int write_file_atomically(const char *path, const void *data, size_t size) {
    char temporaryPath[MAX_PATH];
    if (snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", path) >=
        (int)sizeof(temporaryPath)) return 0;

    FILE *file = open_file(temporaryPath, "wb");
    if (!file) return 0;
    int ok = fwrite(data, 1, size, file) == size;
    if (fclose(file) != 0) ok = 0;
    if (!ok || !MoveFileExA(temporaryPath, path,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(temporaryPath);
        return 0;
    }
    return 1;
}

static int write_records_atomically(const char *path, const void *records,
                                    size_t recordSize, int count) {
    char temporaryPath[MAX_PATH];
    if (snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", path) >=
        (int)sizeof(temporaryPath)) return 0;
    FILE *file = open_file(temporaryPath, "wb");
    if (!file) return 0;

    int ok = fwrite(&count, sizeof(count), 1, file) == 1;
    if (ok)
        ok = fwrite(records, recordSize, (size_t)count, file) == (size_t)count;
    if (fclose(file) != 0) ok = 0;
    if (!ok || !MoveFileExA(temporaryPath, path,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(temporaryPath);
        return 0;
    }
    return 1;
}

int data_load(void) {
    g_userCount = 0;
    g_candidateCount = 0;
    g_voteCount = 0;
    g_electionOpen = false;

    if (!read_records("data/users.dat", g_users, sizeof(g_users[0]),
                      MAX_USERS, &g_userCount) ||
        !read_records("data/candidates.dat", g_candidates, sizeof(g_candidates[0]),
                      MAX_CANDIDATES, &g_candidateCount) ||
        !read_records("data/votes.dat", g_votes, sizeof(g_votes[0]),
                      MAX_VOTES, &g_voteCount)) return 0;

    for (int i = 0; i < g_userCount; ++i) {
        if (!has_terminator(g_users[i].username, sizeof(g_users[i].username)) ||
            !has_terminator(g_users[i].passwordHash, sizeof(g_users[i].passwordHash)) ||
            !has_terminator(g_users[i].fullName, sizeof(g_users[i].fullName))) return 0;
    }
    for (int i = 0; i < g_candidateCount; ++i) {
        if (!has_terminator(g_candidates[i].name, sizeof(g_candidates[i].name)) ||
            !has_terminator(g_candidates[i].party, sizeof(g_candidates[i].party)) ||
            !has_terminator(g_candidates[i].position, sizeof(g_candidates[i].position))) return 0;
    }
    for (int i = 0; i < g_voteCount; ++i)
        if (!has_terminator(g_votes[i].timestamp, sizeof(g_votes[i].timestamp))) return 0;

    FILE *file = open_file("data/election.dat", "rb");
    if (file) {
        unsigned char electionState = 0;
        int ok = fread(&electionState, sizeof(electionState), 1, file) == 1 &&
                 electionState <= 1 && fgetc(file) == EOF && !ferror(file);
        fclose(file);
        if (!ok) return 0;
        g_electionOpen = electionState != 0;
    } else if (errno != ENOENT) {
        return 0;
    }

    if (g_userCount == 0) {
        User admin = { .id = 1, .fullName = "Election Administrator", .isAdmin = true };
        snprintf(admin.username, sizeof(admin.username), "admin");
        sha256_string("admin123", admin.passwordHash);
        g_users[g_userCount++] = admin;

        User voter = { .id = 2, .fullName = "Demo Voter", .isAdmin = false };
        snprintf(voter.username, sizeof(voter.username), "voter");
        sha256_string("voter123", voter.passwordHash);
        g_users[g_userCount++] = voter;
        if (!data_save()) return 0;
    }
    return 1;
}

int data_save(void) {
    if (g_userCount < 0 || g_userCount > MAX_USERS ||
        g_candidateCount < 0 || g_candidateCount > MAX_CANDIDATES ||
        g_voteCount < 0 || g_voteCount > MAX_VOTES) return 0;

    return write_records_atomically("data/users.dat", g_users, sizeof(g_users[0]),
                                    g_userCount) &&
           write_records_atomically("data/candidates.dat", g_candidates,
                                    sizeof(g_candidates[0]), g_candidateCount) &&
           write_records_atomically("data/votes.dat", g_votes, sizeof(g_votes[0]),
                                    g_voteCount) &&
           write_file_atomically("data/election.dat", &g_electionOpen,
                                 sizeof(g_electionOpen));
}

int storage_add_audit(const char *action, const char *detail) {
    FILE *file = open_file("data/audit.log", "a");
    if (!file) return 0;

    char previous[65] = "GENESIS";
    char previousHash[65] = { 0 };
    FILE *readFile = fopen("data/audit.log", "rb");
    if (readFile) {
        char line[1024];
        while (fgets(line, sizeof(line), readFile)) {
            char *newline = strchr(line, '\n');
            if (newline) *newline = 0;
            sha256_string(line, previousHash);
        }
        if (ferror(readFile)) {
            fclose(readFile);
            fclose(file);
            return 0;
        }
        fclose(readFile);
    }
    if (previousHash[0]) snprintf(previous, sizeof(previous), "%s", previousHash);

    char safeDetail[256];
    size_t i = 0;
    if (detail) {
        for (; detail[i] && i + 1 < sizeof(safeDetail); ++i) {
            char ch = detail[i];
            safeDetail[i] = (ch == '|' || ch == '\r' || ch == '\n') ? '_' : ch;
        }
    }
    safeDetail[i] = 0;

    char record[768];
    SYSTEMTIME now;
    GetLocalTime(&now);
    int written = snprintf(record, sizeof(record),
                           "%04u-%02u-%02u %02u:%02u:%02u|%s|%s|%s",
                           (unsigned)now.wYear, (unsigned)now.wMonth, (unsigned)now.wDay,
                           (unsigned)now.wHour, (unsigned)now.wMinute, (unsigned)now.wSecond,
                           action ? action : "UNKNOWN", safeDetail, previous);
    if (written < 0 || written >= (int)sizeof(record)) {
        fclose(file);
        return 0;
    }
    char hash[65];
    sha256_string(record, hash);
    int ok = fprintf(file, "%s|%s\n", record, hash) > 0;
    if (fclose(file) != 0) ok = 0;
    return ok;
}
