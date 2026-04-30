/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef _TEXT_BITMAP_H_
#define _TEXT_BITMAP_H_

#include "ax_base_type.h"
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 文本对齐类型 */
typedef enum {
    TEXT_ALIGN_TYPE_LEFT_TOP,
    TEXT_ALIGN_TYPE_RIGHT_TOP,
    TEXT_ALIGN_TYPE_LEFT_BOTTOM,
    TEXT_ALIGN_TYPE_RIGHT_BOTTOM,
    TEXT_ALIGN_TYPE_MAX
} TEXT_ALIGN_TYPE_E;

/* 字符位图结构 */
typedef struct {
    AX_U16 nWidth;   // 像素宽度，1位1像素
    AX_U16 nHeight;  // 像素高度，1位1像素
    AX_U8* pBuffer;  // 位图数据指针
} TEXT_BITMAP_T;

/* 初始化字体系统 */
AX_BOOL TEXT_BITMAP_Init(AX_VOID);

/* 反初始化字体系统 */
AX_BOOL TEXT_BITMAP_DeInit(AX_VOID);

/* 生成位图 */
AX_VOID* TEXT_BITMAP_GenBitmap(wchar_t *pTextStr, AX_U8 *pBitmapBuffer, 
                               AX_U32 u32OSDWidth, AX_U32 u32OSDHeight, 
                               AX_S16 sX, AX_S16 sY, AX_U16 uFontSize, 
                               TEXT_ALIGN_TYPE_E enAlign);

/* 计算字符串尺寸 */
AX_S32 TEXT_BITMAP_CalcStrSize(wchar_t *pTextStr, AX_U16 uFontSize, 
                               AX_U32 *u32OSDWidth, AX_U32 *u32OSDHeight);

#ifdef __cplusplus
}
#endif

#endif  // _TEXT_BITMAP_H_