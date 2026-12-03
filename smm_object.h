//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum smmNode {
    smmNode_lecture = 0,
    smmNode_restaurant,
    smmNode_laboratory,
    smmNode_home,
    smmNode_experiment,
    smmNode_foodChance,
    smmNode_festival
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    smmGrade_Ap = 0,
    smmGrade_A0,
    smmGrade_Am,
    smmGrade_Bp,
    smmGrade_B0,
    smmGrade_Bm,
    smmGrade_Cp,
    smmGrade_C0,
    smmGrade_Cm
} smmGrade_e;


/* object kind : 하나의 구조체로 노드/음식카드/축제카드/수강이력을 모두 표현 */
typedef enum smmObjType {
    smmObjType_board = 0,
    smmObjType_food,
    smmObjType_festival,
    smmObjType_grade
} smmObjType_e;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
smmObjType_e smmObj_getObjectKind(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);

//grade utility
int smmObj_getGradeNum(void);                   //number of grade kinds
float smmObj_getGradeScore(smmGrade_e grade);   //grade -> score (4.3 scale)


#endif /* smm_object_h */
