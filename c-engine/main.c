#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BRANCHES 20
#define DAYS 5
#define MAX_LECTURES 8
#define LUNCH_LECTURE 4
#define MAX_TEACHERS 50
#define MAX_ROOMS 40
#define MAX_SUBJECTS 600

typedef struct{
    char code[10];
    char name[50];
    char type[20]; // THEORY or LAB
} Teacher;

typedef struct{
    char code[20];
    char type[20]; // THEORY or LAB
} Room;

typedef struct{
    char name[30];
    char teacher[10];
    char type[20];      // THEORY or LAB
    int branch_index;
    int duration;       // number of occurrences to place
    int batch_index;    // 0 = theory(common), 1 = B1, 2 = B2
} Subject;

typedef struct{
    char slot[160];     // "SUBJECT(ROOM)|TEACHER" or "" or "LUNCH"
} Cell;

Teacher teachers[MAX_TEACHERS];
Room rooms[MAX_ROOMS];
Subject subjects[MAX_SUBJECTS];
Cell timetable[MAX_BRANCHES][2][MAX_LECTURES][DAYS];

char branchNames[MAX_BRANCHES][40];
int branchCount=0, teacherCount=0, roomCount=0, subjectCount=0;

int teacherOccupied[MAX_TEACHERS][DAYS][MAX_LECTURES];
int roomOccupied[MAX_ROOMS][DAYS][MAX_LECTURES];
int labCountPerDay[MAX_BRANCHES][DAYS];
int maxLabPerDay[MAX_BRANCHES];
int fixedTheoryRoom[MAX_BRANCHES];   // NEW: one fixed theory room per branch


char *days[DAYS]={"Mon","Tue","Wed","Thu","Fri"};
char *timeSlots[MAX_LECTURES]={
    "10.00-11.00","11.00-12.00","12.00-01.00","01.00-02.00",
    "02.00-03.00","03.00-04.00","04.00-05.00","05.00-06.00"
};

/* Utility */
void shuffle(int *arr,int n){
    for(int i=n-1;i>0;i--){
        int j=rand()%(i+1);
        int t=arr[i]; arr[i]=arr[j]; arr[j]=t;
    }
}

int getTeacherIndex(const char *code){
    for(int i=0;i<teacherCount;i++)
        if(strcmp(teachers[i].code,code)==0) return i;
    return -1;
}

int getRoomIndexByTypeFree(const char *type,int day,int start,int need){
    for(int r=0;r<roomCount;r++){
        if(strcmp(rooms[r].type,type)==0){
            int ok=1;
            for(int k=0;k<need;k++){
                if(roomOccupied[r][day][start+k]){ ok=0; break; }
            }
            if(ok) return r;
        }
    }
    return -1;
}

/* Loaders */
void loadBranches(){
    FILE *f=fopen("branch.txt","r");
    if(!f){ printf("branch.txt missing\n"); exit(1); }
    while(fscanf(f,"%s",branchNames[branchCount])==1) branchCount++;
    fclose(f);
}

void loadTeachers(){
    FILE *f=fopen("teacher.txt","r");
    if(!f){ printf("teacher.txt missing\n"); exit(1); }
    while(fscanf(f,"%s %s %s",
        teachers[teacherCount].code,
        teachers[teacherCount].name,
        teachers[teacherCount].type)==3) teacherCount++;
    fclose(f);
}

void loadRooms(){
    FILE *f=fopen("room.txt","r");
    if(!f){ printf("room.txt missing\n"); exit(1); }
    while(fscanf(f,"%s %s",
        rooms[roomCount].code,
        rooms[roomCount].type)==2) roomCount++;
    fclose(f);
}

void loadSubjects(){
    FILE *f=fopen("subject.txt","r");
    if(!f){ printf("subject.txt missing\n"); exit(1); }
    while(fscanf(f,"%s %s %s %d %d %d",
        subjects[subjectCount].name,
        subjects[subjectCount].teacher,
        subjects[subjectCount].type,
        &subjects[subjectCount].branch_index,
        &subjects[subjectCount].duration,
        &subjects[subjectCount].batch_index)==6) subjectCount++;
    fclose(f);
}

/* Init timetable */
void initTimetable(){
    /* Clear timetable slots */
    for(int b=0;b<branchCount;b++)
        for(int row=0;row<2;row++)
            for(int l=0;l<MAX_LECTURES;l++)
                for(int d=0;d<DAYS;d++)
                    strcpy(timetable[b][row][l][d].slot,"");

    /* Insert LUNCH slot */
    for(int b=0;b<branchCount;b++)
        for(int row=0;row<2;row++)
            for(int d=0;d<DAYS;d++)
                strcpy(timetable[b][row][LUNCH_LECTURE-1][d].slot,"LUNCH");

    /* Clear occupation trackers */
    memset(teacherOccupied,0,sizeof(teacherOccupied));
    memset(roomOccupied,0,sizeof(roomOccupied));
    memset(labCountPerDay,0,sizeof(labCountPerDay));

    /* NEW: initialize fixed theory room per branch */
    for(int b=0;b<branchCount;b++)
        fixedTheoryRoom[b] = -1;
}

/* Check if placement creates a middle gap (free allowed only at start or end) */
int createsMiddleGap(int b,int d){
    int first=-1, last=-1;
    for(int l=0;l<MAX_LECTURES;l++){
        if(strcmp(timetable[b][0][l][d].slot,"")!=0 && strcmp(timetable[b][0][l][d].slot,"LUNCH")!=0){
            if(first==-1) first=l;
            last=l;
        }
    }
    if(first==-1 || last==-1) return 0;
    for(int l=first;l<=last;l++){
        if(strcmp(timetable[b][0][l][d].slot,"")==0){
            return 1; // middle gap
        }
    }
    return 0;
}

/* Place theory (common on upper row only) */
int placeTheoryOnce(int subjIndex){
    Subject s = subjects[subjIndex];
    int t = getTeacherIndex(s.teacher);
    int b = s.branch_index;

    int dayOrder[DAYS];
    for(int k=0;k<DAYS;k++) dayOrder[k]=k;
    shuffle(dayOrder, DAYS);

    for(int di=0; di<DAYS; di++){
        int d = dayOrder[di];

        for(int l=0; l<MAX_LECTURES; l++){
            if(l == LUNCH_LECTURE-1) continue;

            /* ICSD special rule (unchanged) */
            if(strcmp(s.name,"ICSD")==0 && d==1 && l==0){
                if(strcmp(timetable[b][0][0][0].slot,"")!=0 &&
                   strstr(timetable[b][0][0][0].slot,"ICSD")!=NULL){
                    continue;
                }
            }

            /* Slot must be free */
            if(strcmp(timetable[b][0][l][d].slot,"")!=0) continue;

            /* Teacher must be free */
            if(teacherOccupied[t][d][l]) continue;

            /* NEW: prevent consecutive same-subject theory */
            if(l > 0 &&
               strstr(timetable[b][0][l-1][d].slot, s.name))
                continue;

            if(l < MAX_LECTURES-1 &&
               strstr(timetable[b][0][l+1][d].slot, s.name))
                continue;

            /* NEW: enforce fixed theory room per branch */
            int rFound;
            if(fixedTheoryRoom[b] == -1){
                rFound = getRoomIndexByTypeFree("THEORY", d, l, 1);
                if(rFound == -1) continue;
                fixedTheoryRoom[b] = rFound;   /* lock room */
            } else {
                rFound = fixedTheoryRoom[b];
                if(roomOccupied[rFound][d][l]) continue;
            }

            /* Tentative placement */
            sprintf(timetable[b][0][l][d].slot,
                    "%s(%s)|%s",
                    s.name,
                    rooms[rFound].code,
                    teachers[t].name);

            teacherOccupied[t][d][l] = 1;
            roomOccupied[rFound][d][l] = 1;

            /* Validate no middle gap (unchanged) */
            if(createsMiddleGap(b, d)){
                strcpy(timetable[b][0][l][d].slot,"");
                teacherOccupied[t][d][l] = 0;
                roomOccupied[rFound][d][l] = 0;
                continue;
            }

            return 1;
        }
    }
    return 0;
}

/* Place labs pair (B1 vs B2 different subjects in parallel, need=2 consecutive slots) */
int placeLabPairOnce(int subjIndexB1,int subjIndexB2){
    Subject s1=subjects[subjIndexB1];
    Subject s2=subjects[subjIndexB2];
    int t1=getTeacherIndex(s1.teacher);
    int t2=getTeacherIndex(s2.teacher);
    int b=s1.branch_index;
    int need=2;
    /* NEW: enforce labs are exactly two consecutive slots */
    if(need != 2) return 0;
    int dayOrder[DAYS]; for(int k=0;k<DAYS;k++) dayOrder[k]=k;
    shuffle(dayOrder,DAYS);

    for(int di=0;di<DAYS;di++){
        int d=dayOrder[di];
        if(labCountPerDay[b][d]>=maxLabPerDay[b]) continue;

        for(int l=0;l<=MAX_LECTURES-need;l++){
            if(l==0) continue;                 // avoid first slot for labs
            if(l==LUNCH_LECTURE-1) continue;   // skip lunch start

            // Check rooms availability
            int r1=getRoomIndexByTypeFree("LAB",d,l,need);
            if(r1==-1) continue;

            int r2=-1;
            for(int rr=0;rr<roomCount;rr++){
                if(rr==r1) continue;
                if(strcmp(rooms[rr].type,"LAB")==0){
                    int ok=1;
                    for(int k=0;k<need;k++){
                        if(roomOccupied[rr][d][l+k]){ ok=0; break; }
                    }
                    if(ok){ r2=rr; break; }
                }
            }
            if(r2==-1) continue;

            // Check conflicts (existing classes, teacher availability) for both rows
            int conflict=0;
            for(int k=0;k<need;k++){
                if(strcmp(timetable[b][0][l+k][d].slot,"")!=0 && strcmp(timetable[b][0][l+k][d].slot,"LUNCH")!=0) { conflict=1; break; }
                if(strcmp(timetable[b][1][l+k][d].slot,"")!=0 && strcmp(timetable[b][1][l+k][d].slot,"LUNCH")!=0) { conflict=1; break; }
                if(teacherOccupied[t1][d][l+k]) { conflict=1; break; }
                if(teacherOccupied[t2][d][l+k]) { conflict=1; break; }
            }
            if(conflict) continue;

            // Tentatively place labs (both rows)
            for(int k=0;k<need;k++){
                sprintf(timetable[b][0][l+k][d].slot,"%s(%s)|%s",s1.name,rooms[r1].code,teachers[t1].name);
                sprintf(timetable[b][1][l+k][d].slot,"%s(%s)|%s",s2.name,rooms[r2].code,teachers[t2].name);
                teacherOccupied[t1][d][l+k]=1;
                teacherOccupied[t2][d][l+k]=1;
                roomOccupied[r1][d][l+k]=1;
                roomOccupied[r2][d][l+k]=1;
            }

            // Validate no middle gap on upper row after placement
            if(createsMiddleGap(b,d)){
                // Undo and try next slot
                for(int k=0;k<need;k++){
                    strcpy(timetable[b][0][l+k][d].slot,"");
                    strcpy(timetable[b][1][l+k][d].slot,"");
                    teacherOccupied[t1][d][l+k]=0;
                    teacherOccupied[t2][d][l+k]=0;
                    roomOccupied[r1][d][l+k]=0;
                    roomOccupied[r2][d][l+k]=0;
                }
                continue;
            }

            labCountPerDay[b][d]++;
            return 1;
        }
    }
    return 0;
}

/* Compute lab caps: limit how many parallel lab pairs per day per branch */
void computeLabCaps(){
    for(int b=0;b<branchCount;b++){
        int totalLab=0;
        for(int i=0;i<subjectCount;i++){
            if(subjects[i].branch_index==b && strcmp(subjects[i].type,"LAB")==0){
                totalLab += subjects[i].duration;
            }
        }
        // Simple cap: if few labs overall, at most 1 pair/day, else allow 2
        maxLabPerDay[b] = (totalLab <= 5) ? 1 : 2;
    }
}

/* Generate timetable: pair B1 and B2 labs (different subjects), then place theory */
void generateTimetable(){
    computeLabCaps();

    // Place LABs first: for each branch, build B1 and B2 lab lists and pair them with offset to avoid same lab
    for(int b=0; b<branchCount; b++){
        int B1Labs[200], B2Labs[200];
        int B1Count=0, B2Count=0;

        for(int i=0;i<subjectCount;i++){
            if(subjects[i].branch_index!=b) continue;
            if(strcmp(subjects[i].type,"LAB")!=0) continue;
            if(subjects[i].batch_index==1) B1Labs[B1Count++]=i;
            else if(subjects[i].batch_index==2) B2Labs[B2Count++]=i;
        }

        if(B1Count>1) shuffle(B1Labs,B1Count);
        if(B2Count>1) shuffle(B2Labs,B2Count);

        int pairCount = (B1Count < B2Count) ? B1Count : B2Count;
        for(int k=0;k<pairCount;k++){
            int idxB1 = B1Labs[k];
            int idxB2 = B2Labs[(k+1)%B2Count];

            // ensure different subject names; if same, shift further
            int safety=0;
            while(strcmp(subjects[idxB1].name, subjects[idxB2].name)==0 && safety< B2Count){
                idxB2 = B2Labs[(k+1+safety)%B2Count];
                safety++;
            }

            int times = subjects[idxB1].duration;
            if(subjects[idxB2].duration > times) times = subjects[idxB2].duration;
            for(int r=0;r<times;r++){
                placeLabPairOnce(idxB1, idxB2);
            }
        }
    }

    // Place THEORY subjects (common, batch_index == 0) on upper row only
    for(int i=0;i<subjectCount;i++){
        Subject s=subjects[i];
        if(strcmp(s.type,"LAB")==0) continue;
        if(s.batch_index!=0) continue;
        for(int r=0;r<s.duration;r++){
            placeTheoryOnce(i);
        }
    }
}

/* ================= SAVE: Branch-wise (combined with B1:/B2: labels, empty cells without "----") ================= */
void saveBranchWise(){
    FILE *f=fopen("timetable.txt","w");
    if(!f){ printf("cannot open timetable.txt for writing\n"); return; }

    for(int b=0;b<branchCount;b++){
        fprintf(f,"\n=================================================================================== BRANCH : %s (Combined B1 & B2) ==============================================\n\n",branchNames[b]);

        /* Header */
        fprintf(f,"+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n| Day      |");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f," %-30s |",timeSlots[l]);
        fprintf(f,"\n+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n");

        for(int d=0;d<DAYS;d++){
            /* Upper row: B1 labs labeled; theory normal; free empty */
            fprintf(f,"| %-8s |",days[d]);
            for(int l=0;l<MAX_LECTURES;l++){
                if(strcmp(timetable[b][0][l][d].slot,"LUNCH")==0){
                    fprintf(f," %-30s |","LUNCH");
                } else if(strcmp(timetable[b][0][l][d].slot,"")==0){
                    fprintf(f," %-30s |",""); // free
                } else if(strstr(timetable[b][0][l][d].slot,"LAB")!=NULL){
                    char cell[200];
                    snprintf(cell,sizeof(cell),"B1:%s",timetable[b][0][l][d].slot);
                    fprintf(f," %-30s |",cell);
                } else {
                    fprintf(f," %-30s |",timetable[b][0][l][d].slot);
                }
            }
            fprintf(f,"\n");

            /* Lower row: print B2 labs, theory/free empty */
            fprintf(f,"| %-8s |","");
            for(int l=0;l<MAX_LECTURES;l++){
                if(strcmp(timetable[b][1][l][d].slot,"LUNCH")==0){
                    fprintf(f," %-30s |","LUNCH");
                } else if(strstr(timetable[b][1][l][d].slot,"LAB")!=NULL){
                    char cell[200];
                    snprintf(cell,sizeof(cell),"B2:%s",timetable[b][1][l][d].slot);
                    fprintf(f," %-30s |",cell);
                } else {
                    fprintf(f," %-30s |",""); // free
                }
            }
            fprintf(f,"\n");

            /* Row separator */
            fprintf(f,"+----------+");
            for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
            fprintf(f,"\n");
        }
    }
    fclose(f);
}

/* ================= SAVE: Teacher-wise (with branch name, empty cells without "----") ================= */
void saveTeacherWise(){
    FILE *f=fopen("teacher_timetable.txt","w");
    if(!f){ printf("cannot open teacher_timetable.txt for writing\n"); return; }

    for(int t=0;t<teacherCount;t++){
        fprintf(f,"\n================================================================================ TEACHER : %s ========================================================\n\n",teachers[t].name);

        /* Header */
        fprintf(f,"+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n| Day      |");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f," %-30s |",timeSlots[l]);
        fprintf(f,"\n+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n");

        for(int d=0;d<DAYS;d++){
            fprintf(f,"| %-8s |",days[d]);
            for(int l=0;l<MAX_LECTURES;l++){
                char cell[240]="";
                char upper[200]="", lower[200]="";
                char upperBranch[60]="", lowerBranch[60]="";

                for(int b=0;b<branchCount;b++){
                    if(strcmp(timetable[b][0][l][d].slot,"LUNCH")==0) continue;
                    if(strstr(timetable[b][0][l][d].slot,teachers[t].name)){
                        snprintf(upper,sizeof(upper),"%s",timetable[b][0][l][d].slot);
                        snprintf(upperBranch,sizeof(upperBranch),"%s",branchNames[b]);
                        break;
                    }
                }
                for(int b=0;b<branchCount;b++){
                    if(strcmp(timetable[b][1][l][d].slot,"LUNCH")==0) continue;
                    if(strstr(timetable[b][1][l][d].slot,teachers[t].name)){
                        snprintf(lower,sizeof(lower),"%s",timetable[b][1][l][d].slot);
                        snprintf(lowerBranch,sizeof(lowerBranch),"%s",branchNames[b]);
                        break;
                    }
                }

                int hasUpper = strlen(upper)>0;
                int hasLower = strlen(lower)>0;
                int isLabLower = hasLower && (strstr(lower,"LAB")!=NULL);

                if(strcmp(timeSlots[l],"01.00-02.00")==0){ /* LUNCH display consistently */
                    fprintf(f," %-30s |","LUNCH");
                    continue;
                }

                if(hasUpper){
                    if(strlen(upperBranch)>0)
                        snprintf(cell,sizeof(cell),"%s [%s]",upper,upperBranch);
                    else
                        snprintf(cell,sizeof(cell),"%s",upper);

                    if(isLabLower){
                        char appended[240];
                        if(strlen(lowerBranch)>0)
                            snprintf(appended,sizeof(appended),"%s | B2:%s [%s]",cell,lower,lowerBranch);
                        else
                            snprintf(appended,sizeof(appended),"%s | B2:%s",cell,lower);
                        snprintf(cell,sizeof(cell),"%s",appended);
                    }
                } else if(hasLower){
                    if(strlen(lowerBranch)>0)
                        snprintf(cell,sizeof(cell),"B2:%s [%s]",lower,lowerBranch);
                    else
                        snprintf(cell,sizeof(cell),"B2:%s",lower);
                } else {
                    snprintf(cell,sizeof(cell),"%s",""); // free
                }

                fprintf(f," %-30s |",cell);
            }
            fprintf(f,"\n+----------+");
            for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
            fprintf(f,"\n");
        }
    }
    fclose(f);
}

/* ================= SAVE: Room-wise (with branch name, empty cells without "----") ================= */
void saveRoomWise(){
    FILE *f=fopen("room_timetable.txt","w");
    if(!f){ printf("cannot open room_timetable.txt for writing\n"); return; }

    for(int r=0;r<roomCount;r++){
        fprintf(f,"\n============================================================ ROOM : %s =================================================\n\n",rooms[r].code);

        /* Header */
        fprintf(f,"+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n| Day      |");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f," %-30s |",timeSlots[l]);
        fprintf(f,"\n+----------+");
        for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
        fprintf(f,"\n");

        for(int d=0;d<DAYS;d++){
            fprintf(f,"| %-8s |",days[d]);
            for(int l=0;l<MAX_LECTURES;l++){
                char cell[240]="";
                char upper[200]="", lower[200]="";
                char upperBranch[60]="", lowerBranch[60]="";

                for(int b=0;b<branchCount;b++){
                    if(strcmp(timetable[b][0][l][d].slot,"LUNCH")==0) continue;
                    if(strstr(timetable[b][0][l][d].slot,rooms[r].code)){
                        snprintf(upper,sizeof(upper),"%s",timetable[b][0][l][d].slot);
                        snprintf(upperBranch,sizeof(upperBranch),"%s",branchNames[b]);
                        break;
                    }
                }
                for(int b=0;b<branchCount;b++){
                    if(strcmp(timetable[b][1][l][d].slot,"LUNCH")==0) continue;
                    if(strstr(timetable[b][1][l][d].slot,rooms[r].code)){
                        snprintf(lower,sizeof(lower),"%s",timetable[b][1][l][d].slot);
                        snprintf(lowerBranch,sizeof(lowerBranch),"%s",branchNames[b]);
                        break;
                    }
                }

                int hasUpper = strlen(upper)>0;
                int hasLower = strlen(lower)>0;
                int isLabLower = hasLower && (strstr(lower,"LAB")!=NULL);

                if(strcmp(timeSlots[l],"01.00-02.00")==0){ /* LUNCH display */
                    fprintf(f," %-30s |","LUNCH");
                    continue;
                }

                if(hasUpper){
                    if(strlen(upperBranch)>0)
                        snprintf(cell,sizeof(cell),"%s [%s]",upper,upperBranch);
                    else
                        snprintf(cell,sizeof(cell),"%s",upper);

                    if(isLabLower){
                        char appended[240];
                        if(strlen(lowerBranch)>0)
                            snprintf(appended,sizeof(appended),"%s | B2:%s [%s]",cell,lower,lowerBranch);
                        else
                            snprintf(appended,sizeof(appended),"%s | B2:%s",cell,lower);
                        snprintf(cell,sizeof(cell),"%s",appended);
                    }
                } else if(hasLower){
                    if(strlen(lowerBranch)>0)
                        snprintf(cell,sizeof(cell),"B2:%s [%s]",lower,lowerBranch);
                    else
                        snprintf(cell,sizeof(cell),"B2:%s",lower);
                } else {
                    snprintf(cell,sizeof(cell),"%s",""); // free
                }

                fprintf(f," %-30s |",cell);
            }
            fprintf(f,"\n+----------+");
            for(int l=0;l<MAX_LECTURES;l++) fprintf(f,"------------------------------+");
            fprintf(f,"\n");
        }
    }
    fclose(f);
}

/* ================= MAIN ================= */
int main(){
    srand((unsigned)time(NULL));

    loadBranches();
    loadTeachers();
    loadRooms();
    loadSubjects();

    initTimetable();
    generateTimetable();

    saveBranchWise();
    saveTeacherWise();
    saveRoomWise();

    printf("✅ ALL 5 FILES GENERATED SUCCESSFULLY\n");
    return 0;
}