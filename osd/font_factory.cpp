// Copyright 2019 Fuzhou Rockchip Electronics Co., Ltd. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdio.h>
#include <wchar.h>

#include "color_table.h"
#include "font_factory.h"

FontFactory::FontFactory() : face_(NULL), library_(NULL) {
  trans_index_ = PALETTE_TABLE_LEN - 1;
}

FontFactory::~FontFactory() { DestoryFont(); }

int FontFactory::CreateFont(const char *font_path, int font_size) {
  FT_Init_FreeType(&library_);
  FT_New_Face(library_, font_path, 0, &face_);
  if (!face_) {
    return -1;
  }

  FT_Set_Pixel_Sizes(face_, font_size, 0);
  font_size_ = font_size;
  font_path_ = font_path;
  slot_ = face_->glyph;
  return 0;
}

int FontFactory::DestoryFont() {
  if (face_) {
    FT_Done_Face(face_);
    face_ = NULL;
  }
  if (library_) {
    FT_Done_FreeType(library_);
    library_ = NULL;
  }
  return 0;
}

int FontFactory::SetFontSize(int font_size) {
  FT_Set_Pixel_Sizes(face_, font_size, font_size);
  // FT_Set_Char_Size(face_, font_size * 64, font_size * 64, 0, 0);
  font_size_ = font_size;
  return 0;
}

int FontFactory::GetFontSize() { return font_size_; }

uint FontFactory::SetFontColor(uint font_color) {
  font_color_ = font_color;
  unsigned char cR = font_color_ >> 8 & 0xF;
  unsigned char cG = font_color_ >> 4 & 0xF;
  unsigned char cB = font_color_ >> 0 & 0xF;
  color_index_ =
      find_color(argb4444_palette_table, PALETTE_TABLE_LEN, cR, cG, cB);
  return 0;
}

uint FontFactory::GetFontColor() { return font_color_; }

void FontFactory::DrawYuvMapBuffer(uint8_t *buffer, int buf_w, int buf_h) {

  u_int16_t *buffer_u32 = (u_int16_t *)buffer;
  u_int16_t color = 0;

  int i, j, p, q;
  int left = slot_->bitmap_left;
  int top = (face_->size->metrics.ascender >> 6) - slot_->bitmap_top;
  int right = left + slot_->bitmap.width;
  int bottom = top + slot_->bitmap.rows;
  std::vector<std::vector<bool>> should_fill(buf_h, std::vector<bool>(buf_w, false));

  // 第一遍: 遍历字符整个区域, 目标位置填充对应颜色, 并做标记, 其余填充透明色
  for (j = top, q = 0; j < bottom; j++, q++) {
    int offset = j * buf_w;
    int bmp_offset = q * slot_->bitmap.width;
    for (i = left, p = 0; i < right; i++, p++) {
      if (i < 0 || j < 0 || i >= buf_w || j >= buf_h)
        continue;
      if (slot_->bitmap.buffer[bmp_offset + p])
      {
        should_fill[j][i] = true; // 标记需要填充的位置
        buffer_u32[j * buf_w + i] = font_color_; // 填充像素白色
      }
      else
      {
        // 其余填充透明色
        buffer_u32[offset + i] = 0;
      }
    }
  }
  // 第二遍：根据标记扩展填充范围
  for (j = 0; j < buf_h; j++) {
    int offset = j * buf_w;
    for (i = 0; i < buf_w; i++) {
      if (should_fill[j][i]) {
        // 填充当前像素点及其周围 2 个像素点范围内未填充的所有像素点
        for (int dy = -1; dy <= 1; dy++) {
          for (int dx = -1; dx <= 1; dx++) {
            int x = i + dx;
            int y = j + dy;
            int t = y*buf_w+x;
            if (x >= 0 && y >= 0 && x < buf_w && y < buf_h) {
              buffer_u32[t] = buffer_u32[t] == font_color_ ? buffer_u32[t] : 0x8000; // 未填充点填充像素黑色
            }
          }
        }
      }
    }
  }
}

void FontFactory::DrawYuvMapWCharEx(uint8_t *buffer, int buf_w, int buf_h,
                                    const wchar_t wch) {
  FT_Error error;
  error = FT_Load_Char(face_, wch, FT_LOAD_DEFAULT | FT_LOAD_NO_BITMAP);
  FT_Render_Glyph(slot_, FT_RENDER_MODE_NORMAL);
  if (error) {
    return;
  }
  DrawYuvMapBuffer(buffer, buf_w, buf_h);
}

void FontFactory::DrawYuvMapWChar(uint8_t *buffer, int buf_w, int buf_h,
                                  const wchar_t wch) {
  FT_Error error;
  FT_Set_Transform(face_, NULL, &pen_);
  error = FT_Load_Char(face_, wch, FT_LOAD_DEFAULT | FT_LOAD_NO_BITMAP | FT_LOAD_COLOR);
  FT_Render_Glyph(slot_, FT_RENDER_MODE_NORMAL);
  if (error) {
    return;
  }
  DrawYuvMapBuffer(buffer, buf_w, buf_h);
}

void FontFactory::DrawYuvMapText(uint8_t *buffer, int buf_w, int buf_h,
                                 const wchar_t *wstr) {
  int x_offset = 0;
  int len = wcslen(wstr);
  pen_.x = 0 * 64;
  pen_.y = 0 * 64;
  for (int i = 0; i < len; i++) {
    DrawYuvMapWChar(buffer, buf_w, buf_h, wstr[i]);
    pen_.x += slot_->advance.x;
    pen_.y += slot_->advance.y;
  }
}
