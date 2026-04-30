// Copyright 2019 Fuzhou Rockchip Electronics Co., Ltd. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef _RK_OSD_SERVER_H_
#define _RK_OSD_SERVER_H_

#include <stdint.h>

#define UPALIGNTO(value, align) ((value + align - 1) & (~(align - 1)))
#define UPALIGNTO16(value) UPALIGNTO(value, 16)
#define MULTI_UPALIGNTO16(grad, value) UPALIGNTO16((int)(grad * value))


#ifdef __cplusplus
extern "C" {
#endif


int GetTextBitmap(uint32_t font_size, int origin_x, int origin_y, int *data_height, int *data_width, uint8_t **data_ptr, uint32_t *data_size, char *osd_str, bool bOnebyte);
int CalcTextWidth(char *osd_str, uint32_t font_size);

#ifdef __cplusplus
}
#endif


#endif // _RK_OSD_SERVER_H_
