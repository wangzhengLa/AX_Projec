#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/vfs.h>
#include <errno.h>

#include "w_type.h"
#include "w_nand.h"
#include "w_log.h"
#include "w_sys.h"

/**
 * @brief   读取nand中的数据到内存
 * @param   device_name         emmc 设备
 * @param   offset          	emmc 偏移
 * @param   buf                 数据(出参)
 * @param   buf_size            数据大小
 * @return  返回结果
 * @retval  <0                  错误
 * @retval  s32Ret            	读取完数据后的 emmc 偏移
 **/
W_S32 W_ReadEmmc2Mem(const W_S8 *device_name, W_S32 offset, W_S8 *buf, W_S32 buf_size)
{
	W_S32 s32Ret = 0;
	W_S32 fd = open(device_name, O_RDONLY);
	if (fd < 0) {
		W_LOGE("open %s failed!\n", device_name);
		return W_FAIL;
	}

	s32Ret = lseek(fd, offset, SEEK_SET);
	if (s32Ret < 0) {
		W_LOGE("seek %s offset %d error: %s\n", device_name, offset, strerror(errno));
		goto EXIT;
	}

	s32Ret = W_SysFullyRead(fd, buf, buf_size);
	if (s32Ret < 0) {
		goto EXIT;
	}
	s32Ret += offset;

EXIT:
	close(fd);
	return s32Ret;
}

W_S32 W_EmmcWrtie(const W_S8 *device_name, const W_S8 *file_name, W_S32 file_offset, const W_S32 mtd_offset)
{
	W_S32 s32Ret = 0;
	W_S32 s32ReadLen = 0;
	W_S32 s32WriteLen = 0;
	W_S32 ifd = 0;
	W_S32 ofd = 0;
	W_S8 as8Buf[4096] = {0};
	W_S32 s32Bufsize = sizeof(as8Buf);
	W_S32 s32TotalLen = 0;

	ifd = open(file_name, O_RDONLY);
    if (ifd < 0) {
        W_LOGE("open %s failed!\n", file_name);
        return W_FAIL;
    }

    s32Ret = lseek(ifd, file_offset, SEEK_SET);
    if (s32Ret < 0) {
		W_LOGE("seek %s offset %d error: %s\n", file_name, file_offset, strerror(errno));
        close(ifd);
        return W_FAIL;
    }

	ofd = open(device_name, O_WRONLY);
	if (ofd < 0) {
		W_LOGE("open %s failed!\n", device_name);
		return W_FAIL;
	}

	s32Ret = lseek(ofd, mtd_offset, SEEK_SET);
	if (s32Ret < 0) {
		W_LOGE("seek %s offset %d error: %s\n", device_name, mtd_offset, strerror(errno));
		goto EXIT;
	}

	while (1) {
		s32ReadLen = W_SysFullyRead(ifd, as8Buf, s32Bufsize);
		if (s32ReadLen == 0) {
			s32Ret = W_SUCC;
			break;
		} else if (s32ReadLen > 0) {
			s32WriteLen = W_SysFullyWrite(ofd, as8Buf, s32ReadLen);
			if (s32WriteLen != s32ReadLen) {
				s32Ret = W_FAIL;
				break;
			}
			s32TotalLen += s32WriteLen;
		} else {
			s32Ret = W_FAIL;
			break;
		}
	}

	W_LOGI("s32TotalLen = %d\n", s32TotalLen);
	
EXIT:
	close(ifd);
	close(ofd);
	return s32Ret;
}
