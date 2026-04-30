// Copyright 2019 Fuzhou Rockchip Electronics Co., Ltd. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <algorithm>
#include <codecvt>
#include <memory>
#include <locale>
#include <sys/prctl.h>
#include "bmp_reader.h"
#include "color_table.h"
#include "osd_common.h"
#include "osd_producer.h"
#include "osd_server.h"

#ifdef _SAVE_OSD_YUV_DATA_
#include <iostream>
#endif

#define OSD_FONT_TTC_PATH  "/system/font/wqy-microhei-3500.ttf"

std::shared_ptr<OSDProducer> osd_producer_ = std::make_shared<OSDProducer>();

static int CalcWcharLen(std::wstring wstr)
{
  int len = 0;
  for (auto &iter : wstr)
  {
    (iter > 0x7F) ? (len += 2) : (len++);
  }
  return len;
}

static std::wstring String2Wstring(const std::string &str)
{
  static std::wstring_convert<std::codecvt_utf8<wchar_t>> strCnv;
  return strCnv.from_bytes(str);
}

int CalcTextWidth(char *osd_str, uint32_t font_size)
{
  std::string s = osd_str;
  std::wstring wstr = String2Wstring(s);
  return CalcWcharLen(wstr) * font_size;
}

static int _GetTextBitmap(uint32_t font_size, int origin_x, int origin_y, int*data_height, int *data_width, uint8_t **data_ptr, uint32_t *data_size, std::string osd_str, bool bOneByte)
{
  /* 初始化字幕 */
  osd_data_s draw_data;
  draw_data.enable = 1;
  draw_data.origin_x = MULTI_UPALIGNTO16(1, origin_x);
  draw_data.origin_y = MULTI_UPALIGNTO16(1, origin_y);

  std::wstring wstr = String2Wstring(osd_str);
  memset(draw_data.text.wch, 0, sizeof(draw_data.text.wch));
  memcpy(draw_data.text.wch, wstr.c_str(), CalcWcharLen(wstr) * sizeof(wchar_t));
  draw_data.type = OSD_TYPE_TEXT;
  draw_data.text.font_size = font_size;
  draw_data.text.font_path = OSD_FONT_TTC_PATH;
  draw_data.text.font_color = 0xFFFF;

  draw_data.width = wcslen(draw_data.text.wch) * draw_data.text.font_size;
  draw_data.height = draw_data.text.font_size+16;
  draw_data.width = MULTI_UPALIGNTO16(1, draw_data.width);
  draw_data.height = MULTI_UPALIGNTO16(1, draw_data.height);
  if(bOneByte)
  {
    draw_data.width = draw_data.height*5/12;
    if( osd_str==":" || osd_str==" " || osd_str == "-")
      draw_data.width = draw_data.height/3;
  }
  draw_data.size = draw_data.width * draw_data.height * 2;
  draw_data.buffer = static_cast<uint8_t *>(malloc(draw_data.size));
  memset(draw_data.buffer, 0x00, draw_data.size);
  osd_producer_->FillYuvMap(&draw_data);

  *data_ptr = draw_data.buffer;
  *data_size = draw_data.size;
  *data_height = draw_data.height;
  *data_width  = draw_data.width;
  if(draw_data.buffer)
  {
#ifdef _SAVE_OSD_YUV_DATA_
    char fileName[128]={0};
    snprintf(fileName, sizeof(fileName), "./out/yuv/%lu.yuv", time(NULL));
    FILE *fp = fopen(fileName, "wb+");
    if(fp)
    {
        printf("filename:%s, size:%d, width:%d, height:%d\n", fileName, fwrite(draw_data.buffer, draw_data.size, 1, fp), draw_data.width, draw_data.height);
        std::cout <<"content:" << osd_str <<std::endl;
        fclose(fp);
    }
    else
    {
      printf("open filename:%s failed\n", fileName);
    }
#endif
    return 0;
  }
  return -1;
}

int GetTextBitmap(uint32_t font_size, int origin_x, int origin_y, int *data_height, int *data_width, uint8_t **data_ptr, uint32_t *data_size, char *osd_str, bool bOneByte)
{
  std::string stringOsd = osd_str;
  return _GetTextBitmap(font_size, origin_x, origin_y, data_height, data_width, data_ptr, data_size, stringOsd, bOneByte);
}
