//    操作系统 win 8.1
//    编译环境 Visual Stuido 2017

#include<stdio.h>
#include<malloc.h>
#include<stdlib.h>
#include<string.h>
#include "w_conf_list.h"
#include "w_log.h"
#include <sys/types.h>
#include <unistd.h>

static void printEle(ElementType ele);

static int equalEle(ElementType e1, ElementType e2)
{
    return (!strcmp(e1->key, e2->key) && !strcmp(e1->valStr, e2->valStr)) ? 1 : 0;
}

static int elecpy(PNode node, ElementType src)
{
    if (!src)
        return -1;

    node->Element = (ElementType)malloc(sizeof(OVOStrConfItem));

    ElementType dst = node->Element;

    dst->key = (char *) malloc(strlen(src->key) + 1);
    memcpy(dst->key, src->key, strlen(src->key));
    dst->key[strlen(src->key)] = '\0';

    dst->equ = src->equ;
    dst->split = src->split;
    dst->valType = src->valType;
    dst->valStr = (char *) malloc(strlen(src->valStr) + 1);
    memcpy(dst->valStr, src->valStr, strlen(src->valStr));
    dst->valStr[strlen(src->valStr)] = '\0';
    dst->valLen = src->valLen;

    return 0;
}

static int elefree(PNode node)
{
    if (node->Element->key) {
        free(node->Element->key);
        node->Element->key = NULL;
    }

    if (node->Element->valStr) {
        free(node->Element->valStr);
        node->Element->valStr = NULL;
    }

    if (node->Element) {
        free(node->Element);
        node->Element = NULL;
    }

    return 0;
}

static void printEle(ElementType ele)
{
    W_LOGD("%s=%s\n", ele->key, ele->valStr);
}

//    创建链表函数定义
PNode W_ListCreate(void) {
    PNode PHead = (PNode)malloc(sizeof(Node));    //    创建分配一个头节点内存空间
    if (PHead == NULL)    //    判断是否分配成功
    {
        printf("alloc memory failed!\n");
        exit(-1);
    }

    PNode PTail = PHead;    //    链表的末尾节点，初始指向头节点
    PTail->Next = NULL;    //    最后一个节点指针置为空
   
    return PHead;    //    返回头节点
}

//    定义链表遍历函数
void W_ListTraverse(PNode List) {
    PNode P = List->Next;    //    首节点赋值给临时节点P
    if (P == NULL)
        printf("list is null");
    while (P != NULL)        //当临时节点P不为尾节点时，输出当前节点值 
    {
        printEle(P->Element);
        P = P->Next;
    }
    printf("\n");
}

//    定义链表查询函数
int W_ListFindNodePos(PNode List, ElementType ele) {
    PNode P = List->Next;    //    定义临时指针P指向首节点的地址
    int num = 0;    //    用于记录链表节点位置
    
    while (P != NULL && !equalEle(P->Element, ele)) {
        P = P->Next;
        ++num;
    }
    if (P != NULL) {
        printEle(P->Element);
        printf("ele in No.%d", num + 1);
    }
    else
        printf("ele no found!\n");
    printf("\n");
    return num + 1;
}

//     定义链表插入函数
//    在链表位置第pos节点前插入包含数据val的节点
void W_ListInsert(PNode List, int pos, ElementType ele)
{
    int position = 0;
    PNode P = List;    //    定义节点p指向头节点
                    //    寻找pos节点的前驱结点
    while (P != NULL&&position<pos - 1)
    {
        P = P->Next;
        ++position;
    }
    PNode Tmp = (PNode)malloc(sizeof(Node));    //    分配一个临时节点用来存储要插入的数据
    if (Tmp == NULL)
    {
        printf("alloc memory failed!\n");
        exit(-1);
    }
    //    插入节点
    // Tmp->Element = val;
    elecpy(Tmp, ele);
    Tmp->Next = P->Next;
    P->Next = Tmp;
}

//定义删除整个链表函数
void W_ListRelease(PNode List) {
    PNode P, Tmp;
    P = List->Next;    //定义指针P指向链表要删除的链表List的第一个点节点
    List->Next = NULL;
    while (P != NULL) {
        Tmp = P->Next;        //临时Tmp指向要删除的节点的下个节点
        elefree(P);
        free(P);    //释放指针P指向的节点
        P = Tmp;    //重新赋值
    }
    //printf("release list success!\n");
}

//    定义删除链表元素函数
//    删除链表中的第pos节点
void W_ListDeleteNode(PNode List, int pos) {
    int position = 0;
    PNode P = List;    //    定义一个指针p指向链表头节点
                    //    寻找pos节点位置的前驱节点
    while (P != NULL&&position < pos - 1) {
        P = P->Next;
        ++position;
    }

    //    删除节点
    PNode Tmp = P->Next;    //    定义临时指针Tmp指向要删除的节点
    P->Next = Tmp->Next;    //    使要删除节点的前驱结点指向其后驱节点
    free(Tmp);    //    释放删除节点的内存空间，防止内存泄漏
    Tmp = NULL;    //    使q指向空指针，防止产生野指针
}

void W_ListDeleteEle(PNode List, ElementType ele)
{
    W_ListDeleteNode(List, W_ListFindNodePos(List, ele));
}