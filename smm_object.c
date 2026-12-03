//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


//노드 유형 이름 (smmNode_e 순서와 동일)
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

//성적 이름 (smmGrade_e 순서와 동일)
static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

//성적별 평점 (4.3 만점 기준)
static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};


//노드, 음식카드, 축제카드, 수강이력을 모두 표현하는 단일 구조체
//구조체 정의는 이 파일 안에서만 보이며, 외부에서는 void* 와 아래 함수들로만 접근
typedef struct smmObject {
    char name[MAX_CHARNAME];    //노드 이름 / 음식 이름 / 축제 미션 / 강의 이름
    smmObjType_e objType;       //객체 종류 (보드노드, 음식, 축제, 성적)
    int type;                   //노드 유형 (보드 노드일 때만 의미)
    int credit;                 //학점 (강의 노드, 수강이력)
    int energy;                 //소요/보충 에너지 (노드, 음식카드)
    smmGrade_e grade;           //성적 (수강이력)
} smmObject_t;



//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}



//member retrieving
char* smmObj_getObjectName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

smmObjType_e smmObj_getObjectKind(void* obj)
{
    return ((smmObject_t*)obj)->objType;
}

int smmObj_getObjectType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getObjectCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}



//element to string
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}



//grade utility
int smmObj_getGradeNum(void)
{
    return MAX_GRADE;
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradeScore[grade];
}
