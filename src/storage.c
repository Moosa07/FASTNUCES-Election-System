#include "app.h"

static void ensure_data_dir(void){CreateDirectoryA("data",NULL);}
static FILE *open_file(const char *path,const char *mode){ensure_data_dir();return fopen(path,mode);}

int data_load(void){
    ensure_data_dir(); g_userCount=0;g_candidateCount=0;g_voteCount=0;g_electionOpen=false;
    FILE *f=open_file("data/users.dat","rb"); if(f){fread(&g_userCount,sizeof(int),1,f); if(g_userCount<0||g_userCount>MAX_USERS)g_userCount=0;else fread(g_users,sizeof(User),g_userCount,f);fclose(f);} 
    f=open_file("data/candidates.dat","rb");if(f){fread(&g_candidateCount,sizeof(int),1,f);if(g_candidateCount<0||g_candidateCount>MAX_CANDIDATES)g_candidateCount=0;else fread(g_candidates,sizeof(Candidate),g_candidateCount,f);fclose(f);}
    f=open_file("data/votes.dat","rb");if(f){fread(&g_voteCount,sizeof(int),1,f);if(g_voteCount<0||g_voteCount>MAX_VOTES)g_voteCount=0;else fread(g_votes,sizeof(Vote),g_voteCount,f);fclose(f);}
    f=open_file("data/election.dat","rb");if(f){fread(&g_electionOpen,sizeof(bool),1,f);fclose(f);}
    if(g_userCount==0){
        User admin={.id=1,.fullName="Election Administrator",.isAdmin=true,.voted=false};strncpy(admin.username,"admin",MAX_USERNAME-1);sha256_string("admin123",admin.passwordHash);g_users[g_userCount++]=admin;
        User voter={.id=2,.fullName="Demo Voter",.isAdmin=false,.voted=false};strncpy(voter.username,"voter",MAX_USERNAME-1);sha256_string("voter123",voter.passwordHash);g_users[g_userCount++]=voter;
        data_save();
    }
    return 1;
}

int data_save(void){
    ensure_data_dir();FILE *f=open_file("data/users.dat","wb");if(!f)return 0;fwrite(&g_userCount,sizeof(int),1,f);fwrite(g_users,sizeof(User),g_userCount,f);fclose(f);
    f=open_file("data/candidates.dat","wb");if(!f)return 0;fwrite(&g_candidateCount,sizeof(int),1,f);fwrite(g_candidates,sizeof(Candidate),g_candidateCount,f);fclose(f);
    f=open_file("data/votes.dat","wb");if(!f)return 0;fwrite(&g_voteCount,sizeof(int),1,f);fwrite(g_votes,sizeof(Vote),g_voteCount,f);fclose(f);
    f=open_file("data/election.dat","wb");if(!f)return 0;fwrite(&g_electionOpen,sizeof(bool),1,f);fclose(f);return 1;
}

int storage_add_audit(const char *action,const char *detail){
    FILE *f=open_file("data/audit.log","a");if(!f)return 0;
    char prev[65]={"GENESIS"};char previousPath[65]={0};FILE *rf=fopen("data/audit.log","rb");if(rf){char line[512];while(fgets(line,sizeof(line),rf)){char *p=strchr(line,'\n');if(p)*p=0;sha256_string(line,previousPath);}fclose(rf);}
    if(previousPath[0])strncpy(prev,previousPath,sizeof(prev)-1);
    char line[1024];time_t t=time(NULL);struct tm *tmv=localtime(&t);char stamp[32];strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S",tmv);
    snprintf(line,sizeof(line),"%s|%s|%s|%s",stamp,action,detail,prev);char hash[65];sha256_string(line,hash);fprintf(f,"%s|%s\n",line,hash);fclose(f);return 1;
}
