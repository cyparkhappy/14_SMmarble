//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"
#define FESTFILEPATH_ALT "marbleFestConfig.txt"    //문제정의서에 명시된 파일명 (둘 중 있는 파일 사용)


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player information (구조체 정의는 smm_object.c 에서만 허용되므로 배열로 관리)
static int player_nr;
static char player_name[MAX_PLAYER][MAX_CHARNAME];
static int player_pos[MAX_PLAYER];          //현재 위치 (노드 인덱스)
static int player_credit[MAX_PLAYER];       //누적 학점
static int player_energy[MAX_PLAYER];       //현재 에너지
static int player_exp[MAX_PLAYER];          //실험중 상태 (1: 실험중, 0: 아님)
static int player_expThres[MAX_PLAYER];     //실험 성공 기준값
static int player_graduated[MAX_PLAYER];    //졸업 여부



//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
int findLabNode(void); //find the index of the laboratory node



//한 줄 입력 (개행 제거). 입력 스트림이 끝나면(EOF) 프로그램 종료
static void readLine(char* buf, int size)
{
    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n[INFO] input stream closed. exit the game.\n");
        exit(0);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}


int rolldie(int player)
{
    char line[MAX_CHARNAME];
    printf(" Press any key to roll a die (press g to see grade): ");
    readLine(line, sizeof(line));

    if (line[0] == 'g' || line[0] == 'G')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//졸업한 플레이어 번호 반환 (없으면 -1)
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (player_graduated[i] == 1)
            return i;
    }
    return -1;
}


//플레이어 초기화 : 이름 입력, 위치는 집(0), 에너지는 집 노드의 보충 에너지
void generatePlayers(int n, int initEnergy)
{
    int i;
    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name: ", i + 1);
        readLine(player_name[i], MAX_CHARNAME);
        if (player_name[i][0] == '\0')
            sprintf(player_name[i], "player%i", i + 1);

        player_pos[i] = 0;
        player_credit[i] = 0;
        player_energy[i] = initEnergy;
        player_exp[i] = 0;
        player_expThres[i] = 0;
        player_graduated[i] = 0;
    }
}


//턴 시작 시 모든 플레이어 상태 출력 (위치, 실험중 상태, 누적 학점, 현재 에너지)
void printPlayerStatus(void)
{
    int i;
    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, player_pos[i]);
        printf("%-12s : at %-16s (node %2i) | %s | credit %3i | energy %3i\n",
               player_name[i],
               smmObj_getObjectName(nodePtr),
               player_pos[i],
               player_exp[i] ? "experiment" : "          ",
               player_credit[i],
               player_energy[i]);
    }
    printf("===================================================================\n");
}


//수강 이력 출력
void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n  ---- grade history of %s ----\n", player_name[player]);
    if (len == 0)
    {
        printf("  (no lecture taken yet)\n");
        return;
    }
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %-16s  credit : %2i  grade : %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  average grade : %.2f\n", calcAverageGrade(player));
}


//학점 가중 평균 평점
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int creditSum = 0;
    float scoreSum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);
        scoreSum += smmObj_getGradeScore(smmObj_getObjectGrade(gradePtr)) * credit;
        creditSum += credit;
    }

    if (creditSum == 0)
        return 0.0f;
    return scoreSum / creditSum;
}


//수강 이력에서 강의 찾기 (없으면 NULL)
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//강의 수강 : 랜덤 성적을 받아 수강 이력에 저장
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % smmObj_getGradeNum());
    void* gradePtr = smmObj_genObject(lectureName, smmObjType_grade, 0, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    player_credit[player] += credit;

    return grade;
}


//실험실 노드 인덱스 (없으면 -1)
int findLabNode(void)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == smmNode_laboratory)
            return i;
    }
    return -1;
}


//step 칸 이동 : 지나는 노드 이름을 모두 출력, 집을 지나면 에너지 보충,
//졸업 학점을 채운 상태로 집에 도착하면 즉시 졸업 처리
void goForward(int player, int step)
{
    int i;
    void* homePtr = smmdb_getData(LISTNO_NODE, 0);

    printf(" %s moves : %s", player_name[player],
           smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_pos[player])));

    for (i = 0; i < step; i++)
    {
        player_pos[player] = (player_pos[player] + 1) % board_nr;
        printf(" -> %s", smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_pos[player])));

        if (player_pos[player] == 0)
        {
            if (player_credit[player] >= GRADUATE_CREDIT)
            {
                player_graduated[player] = 1;
                printf("\n -> %s arrived home with %i credits!\n",
                       player_name[player], player_credit[player]);
                return;
            }

            player_energy[player] += smmObj_getObjectEnergy(homePtr);
            printf(" (passed home, energy +%i -> %i)",
                   smmObj_getObjectEnergy(homePtr), player_energy[player]);
        }
    }
    printf("\n");
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, player_pos[player]);
    int type = smmObj_getObjectType(nodePtr);
    char* name = smmObj_getObjectName(nodePtr);
    int credit = smmObj_getObjectCredit(nodePtr);
    int energy = smmObj_getObjectEnergy(nodePtr);
    char line[MAX_CHARNAME];

    printf(" [%s] arrived at %s (%s)\n", player_name[player], name, smmObj_getTypeName(type));

    switch(type)
    {
        case smmNode_lecture:
            if (findGrade(player, name) != NULL)
            {
                printf(" -> %s already took %s. Nothing happens.\n", player_name[player], name);
            }
            else if (player_energy[player] < energy)
            {
                printf(" -> not enough energy to take %s (need %i, have %i).\n",
                       name, energy, player_energy[player]);
            }
            else
            {
                while (1)
                {
                    printf(" -> Lecture %s (credit %i, energy %i). Take it? (t: take / d: drop): ",
                           name, credit, energy);
                    readLine(line, sizeof(line));
                    if (line[0] == 't' || line[0] == 'T' || line[0] == 'd' || line[0] == 'D')
                        break;
                    printf("    invalid input. please type t or d.\n");
                }

                if (line[0] == 't' || line[0] == 'T')
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    player_energy[player] -= energy;
                    printf(" -> %s took %s : grade %s (total credit %i, energy %i left)\n",
                           player_name[player], name, smmObj_getGradeName(grade),
                           player_credit[player], player_energy[player]);
                }
                else
                {
                    printf(" -> %s dropped %s.\n", player_name[player], name);
                }
            }
            break;

        case smmNode_restaurant:
            player_energy[player] += energy;
            printf(" -> %s ate at %s. energy +%i -> %i\n",
                   player_name[player], name, energy, player_energy[player]);
            break;

        case smmNode_laboratory:
            //실험중 상태가 아니면 아무 일도 없음 (실험은 매 턴 시작 시 main 에서 처리)
            printf(" -> just visiting the laboratory.\n");
            break;

        case smmNode_home:
            //집 보충 에너지는 goForward 에서 지나갈 때 이미 더해짐
            break;

        case smmNode_experiment:
        {
            int lab = findLabNode();
            if (lab < 0)
            {
                printf(" -> there is no laboratory on the board. Nothing happens.\n");
                break;
            }
            player_exp[player] = 1;
            player_expThres[player] = rand() % MAX_DIE + 1;
            player_pos[player] = lab;
            printf(" -> %s goes to %s for an experiment! (success if die >= %i)\n",
                   player_name[player], smmObj_getObjectName(smmdb_getData(LISTNO_NODE, lab)),
                   player_expThres[player]);
            break;
        }

        case smmNode_foodChance:
            if (food_nr > 0)
            {
                void* foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
                printf(" -> Press enter to pick a food card: ");
                readLine(line, sizeof(line));
                player_energy[player] += smmObj_getObjectEnergy(foodPtr);
                printf(" -> %s picked %s! energy %+i -> %i\n",
                       player_name[player], smmObj_getObjectName(foodPtr),
                       smmObj_getObjectEnergy(foodPtr), player_energy[player]);
            }
            break;

        case smmNode_festival:
            if (festival_nr > 0)
            {
                void* festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
                printf(" -> Press enter to pick a festival card: ");
                readLine(line, sizeof(line));
                printf(" -> MISSION : %s\n", smmObj_getObjectName(festPtr));
                printf(" -> Press enter when the mission is done: ");
                readLine(line, sizeof(line));
            }
            break;

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int graduate;
    char line[MAX_CHARNAME];

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* boardObj = smmObj_genObject(name, smmObjType_board, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, boardObj);
        printf("  => %2i. %-16s %-11s credit:%2i energy:%2i\n",
               board_nr, name, smmObj_getTypeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0 || smmObj_getObjectType(smmdb_getData(LISTNO_NODE, 0)) != smmNode_home)
    {
        printf("[ERROR] the first node of the board should be home.\n");
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* foodObj = smmObj_genObject(name, smmObjType_food, 0, 0, energy, 0);
        smmdb_addTail(LISTNO_FOODCARD, foodObj);
        printf("  => %2i. %-16s energy:%2i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL && (fp = fopen(FESTFILEPATH_ALT,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void* festObj = smmObj_genObject(name, smmObjType_festival, 0, 0, 0, 0);
        smmdb_addTail(LISTNO_FESTCARD, festObj);
        printf("  => %2i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\n\nInput the number of players (1 ~ %i): ", MAX_PLAYER);
        readLine(line, sizeof(line));
        player_nr = atoi(line);
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n>> %s's turn\n", player_name[turn]);

        //4-2. die rolling (if not in experiment)
        die_result = rolldie(turn);
        printf(" -> die result : %i\n", die_result);

        if (player_exp[turn])
        {
            //실험중 : 시도마다 실험실 소요 에너지를 쓰고, 기준값 이상이면 실험 종료 후 이동
            void* labPtr = smmdb_getData(LISTNO_NODE, player_pos[turn]);
            player_energy[turn] -= smmObj_getObjectEnergy(labPtr);
            printf(" -> experiment try (need >= %i), energy -%i -> %i\n",
                   player_expThres[turn], smmObj_getObjectEnergy(labPtr), player_energy[turn]);

            if (die_result >= player_expThres[turn])
            {
                player_exp[turn] = 0;
                printf(" -> experiment succeeded! %s can move now.\n", player_name[turn]);
            }
            else
            {
                printf(" -> experiment failed. %s stays in the laboratory.\n", player_name[turn]);
                turn = (turn + 1) % player_nr;
                continue;
            }
        }

        //4-3. go forward
        goForward(turn, die_result);
        if (player_graduated[turn])
            break;

		//4-4. take action at the destination node of the board
        actionNode(turn);

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end : 졸업한 플레이어의 수강 이력 출력 ------------------------------------------------------------
    graduate = isGraduated();
    printf("\n\n*******************************************************************\n");
    printf("  GAME OVER!  %s graduated with %i credits!\n", player_name[graduate], player_credit[graduate]);
    printf("*******************************************************************\n");
    printGrades(graduate);

    printf("\nPress enter to exit.");
    readLine(line, sizeof(line));

    return 0;
}
