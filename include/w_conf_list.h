#ifndef _W_CONF_LIST_
#define _W_CONF_LIST_

#ifdef __cplusplus
extern "C" {
#endif

#include "w_conf.h"

typedef OVOStrConfItem* ElementType;        //    定义数据类型,可根据需要进行其他类型定义


//    链表节点的定义                                
typedef struct ListNode {
    ElementType  Element;        //    数据域，存放数据
    struct ListNode* Next;        //    指向下一个链表节点
} Node, *PNode;

typedef PNode List;

//    函数声明
PNode W_ListCreate(void);    //    声明创建链表函数
void W_ListTraverse(PNode List);    //    声明遍历链表函数
void W_ListInsert(PNode List, int pos, ElementType ele);        //    声明链表插入函数
void W_ListRelease(PNode List);    //    声明删除整个链表函数
void W_ListDeleteNode(PNode List, int pos);    //    声明删除链表元素函数
void W_ListDeleteEle(PNode List, ElementType ele);    //    声明删除链表元素函数
int W_ListFindNodePos(PNode List, ElementType ele);    //    声明链表查询函数

#ifdef __cplusplus
}
#endif

#endif