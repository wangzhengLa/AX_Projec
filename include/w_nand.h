#ifndef _W_NAND_H_
#define _W_NAND_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <mtd/mtd-user.h>
#include "w_type.h"

W_S32 W_NandErase(const W_S8 *devicename, const W_S32 offset, const W_S32 len);
W_S32 W_NandWrtie(const W_S8 *device_name, const W_S8 *file_name, W_S32 file_offset, const W_S32 mtd_offset);
W_S32 W_WrtieMem2Nand(const W_S8 *device_name, const W_S8 *buf, const W_S32 mtd_offset, W_S32 buf_size);
W_S32 W_ReadNand2Mem(const W_S8 *device_name, W_S32 mtd_offset, W_S8 *buf, W_S32 buf_size);
W_S32 W_NandFmtPtn(const W_S8 *ps8Ptn);
W_S32 W_NandGetMtdInfo(const W_S8 *devicename, mtd_info_t *mtdinfo);

#ifdef __cplusplus
}
#endif

#endif