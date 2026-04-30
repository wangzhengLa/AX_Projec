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


#if (defined _PLATFORM_rk356x) || (defined _PLATFORM_rk3588) || (defined _PLATFORM_rk3576) || defined(_PLATFORM_bm1688)
extern W_S32 W_EmmcWrtie(const W_S8 *device_name, const W_S8 *file_name, W_S32 file_offset, const W_S32 mtd_offset);
extern W_S32 W_ReadEmmc2Mem(const W_S8 *device_name, W_S32 offset, W_S8 *buf, W_S32 buf_size);

W_S32 W_NandWrtie(const W_S8 *device_name, const W_S8 *file_name, W_S32 file_offset, const W_S32 mtd_offset)
{
    return W_EmmcWrtie(device_name, file_name, file_offset, mtd_offset);
}

W_S32 W_NandErase(const W_S8 *devicename, const W_S32 offset, const W_S32 len)
{
    return 0;
}

W_S32 W_WrtieMem2Nand(const W_S8 *device_name, const W_S8 *buf, const W_S32 mtd_offset, W_S32 buf_size)
{
    return 0;
}

W_S32 W_ReadNand2Mem(const W_S8 *device_name, W_S32 mtd_offset, W_S8 *buf, W_S32 buf_size)
{
    return W_ReadEmmc2Mem(device_name, mtd_offset, buf, buf_size);
}

W_S32 W_NandFmtPtn(const W_S8 *ps8Ptn)
{
    return 0;
}

W_S32 W_NandGetMtdInfo(const W_S8 *devicename, mtd_info_t *mtdinfo)
{
    return 0;
}
#else /* NO _PLATFORM_rk356x */
static W_U32 W_NextGoodEB(W_S32 fd, struct mtd_info_user *meminfo,
        W_U32 block_offset)
{
    while (1) {
        loff_t offs;

        if (block_offset >= meminfo->size) {
            W_LOGE("not enough space in MTD device\n");
            return block_offset; /* let the caller exit */
        }

        offs = block_offset;
        if (ioctl(fd, MEMGETBADBLOCK, &offs) == 0)
            return block_offset;

        /* ioctl returned 1 => "bad block" */
        W_LOGW("Skipping bad block at 0x%08x\n", block_offset);
        block_offset += meminfo->erasesize;
    }
}

W_S32 W_NandErase(const W_S8 *devicename, const W_S32 offset, const W_S32 len)
{  
    W_S32 fd;  
    W_S32 ret = 0;  
    struct stat st;  
    mtd_info_t meminfo;  
    erase_info_t erase;  
  
    //open mtd device  
    fd = open(devicename, O_RDWR);  
    if (fd < 0) {  
        W_LOGE("open %s failed!\n", devicename);  
        return -1;  
    }  
  
    //check is a char device  
    ret = fstat(fd, &st);  
    if (ret < 0) {  
        W_LOGE("fstat %s failed!\n", devicename);  
        close(fd);  
        return -1;  
    }  
  
    if (!S_ISCHR(st.st_mode)) {  
        W_LOGE("%s: not a char device", devicename);  
        close(fd);  
        return -1;  
    }  
  
    //get meminfo  
    ret = ioctl(fd, MEMGETINFO, &meminfo);  
    if (ret < 0) {  
        W_LOGE("get MEMGETINFO failed!\n");  
        close(fd);  
        return -1;  
    }  
  
    erase.length = meminfo.erasesize;  
  
    for (erase.start = offset; erase.start < offset + len; erase.start += meminfo.erasesize) {  
        loff_t bpos = erase.start;  
  
        //check bad block  
        ret = ioctl(fd, MEMGETBADBLOCK, &bpos);  
        if (ret > 0) {  
            W_LOGW("mtd: not erasing bad block at 0x%08llx\n", bpos);  
            continue;  // Don't try to erase known factory-bad blocks.  
        }  
  
        if (ret < 0) {  
            W_LOGE("MEMGETBADBLOCK error");  
            close(fd);  
            return -1;  
        }  
  
        //erase  
        if (ioctl(fd, MEMERASE, &erase) < 0) {  
            W_LOGE("mtd: erase failure at 0x%08llx\n", bpos);  
            close(fd);  
            return -1;  
        }  
    }  
  
    close(fd);  
    return 0;  
}

W_S32 W_NandWrtie(const W_S8 *device_name, const W_S8 *file_name, W_S32 file_offset, const W_S32 mtd_offset)
{

    mtd_info_t meminfo;
    W_U32 blockstart;
    W_U32 limit = 0;
    W_S32 cnt = -1;
    W_S32 size = 0;
    W_S32 ret = 0;
    W_S32 offset = mtd_offset;

    //fopen input file
    FILE *pf = fopen(file_name, "r");
    if (pf==NULL) {
        W_LOGE("fopen %s failed!\n", file_name);
        return -1;
    }

    if (fseek(pf, file_offset, SEEK_SET) != 0) {
        W_LOGE("seek file %s failed!\n", file_name);
        return -1;
    }

    //open mtd device
    W_S32 fd = open(device_name, O_WRONLY);
    if (fd < 0) {
        W_LOGE("open %s failed!\n", device_name);
        fclose(pf);
        return -1;
    }

    //get meminfo
    ret = ioctl(fd, MEMGETINFO, &meminfo);
    if (ret < 0) {
        W_LOGE("get MEMGETINFO failed!\n");
        fclose(pf);
        close(fd);
        return -1;
    }

    limit = meminfo.size;

    // W_LOGD("mtdinfo writesize = %d, erasesize = %d\n", meminfo.writesize, meminfo.erasesize);
    //check offset page aligned
    if (offset & (meminfo.writesize - 1)) {
        W_LOGE("start address is not page aligned");
        fclose(pf);
        close(fd);
        return -1;
    }

    //malloc buffer for read 
    char *tmp = (char *)malloc(meminfo.writesize);
    if (tmp == NULL) {
        W_LOGE("malloc %d size buffer failed!\n", meminfo.writesize);
        fclose(pf);
        close(fd);
        return -1;
    }

    //if offset in a bad block, get next good block
    blockstart = offset & ~(meminfo.erasesize - 1);
    if (offset != blockstart) {
        W_U32 tmp;
        tmp = W_NextGoodEB(fd, &meminfo, blockstart);
        if (tmp != blockstart) {
            offset = tmp;
        }
    }

    while(offset < limit) {
        cnt = fread(tmp, 1, meminfo.writesize, pf);
        if (cnt == 0) {
            // W_LOGD("write ok!\n");
            break;
        }

        if (cnt < meminfo.writesize) {
            /* zero pad to end of write block */
            memset(tmp + cnt, 0, meminfo.writesize - cnt);
        }

        blockstart = offset & ~(meminfo.erasesize - 1);
        if (blockstart == offset) {
            offset = W_NextGoodEB(fd, &meminfo, blockstart);
            // W_LOGD("Writing from file[%#x] to nand[%#x]\n", ftell(pf), offset);

            if (offset >= limit) {
                W_LOGE("offset(%d) over limit(%d)\n", offset, limit);
                fclose(pf);
                close(fd);
                free(tmp);
                return -1;
            }
        }

        lseek(fd, offset, SEEK_SET);

        size = write(fd, tmp, meminfo.writesize);
        if (size != meminfo.writesize) {
            W_LOGE("write err, need :%d, real :%d\n", meminfo.writesize, size );
            fclose(pf);
            close(fd);
            free(tmp);
            return -1;
        }

        offset += meminfo.writesize;

        if (cnt < meminfo.writesize) {
            // W_LOGD("write ok!\n");
            break;
        }
    }

    //free buf
    free(tmp);
    tmp = NULL;
    fclose(pf);
    close(fd);

    return 0;
}

/**
 * @brief   读取nand中的数据到内存
 * @param   device_name         mtd 设备
 * @param   mtd_offset          mtd 偏移
 * @param   buf                 数据(出参)
 * @param   buf_size            数据大小
 * @return  返回结果
 * @retval  <0                  错误
 * @retval  end_addr            读取完数据后的 mtd 偏移
 **/
W_S32 W_ReadNand2Mem(const W_S8 *device_name, W_S32 mtd_offset, W_S8 *buf, W_S32 buf_size)
{
    W_S32 ret;
    mtd_info_t meminfo;
    W_U32 limit = 0;
    W_S32 read_size = 0;
    W_S32 offset = mtd_offset;
    W_S32 start_addr = 0;
    W_S32 end_addr = 0;
    W_S32 buf_offset = 0;

    //open mtd device
    W_S32 fd = open(device_name, O_RDONLY);
    if (fd < 0) {
        W_LOGE("open %s failed!\n", device_name);
        return -1;
    }

    //get meminfo
    ret = ioctl(fd, MEMGETINFO, &meminfo);
    if (ret < 0) {
        W_LOGE("get MEMGETINFO failed!\n");
        close(fd);
        return -1;
    }

    limit = meminfo.size;

    //check offset page aligned
    if (offset & (meminfo.writesize - 1)) {
        W_LOGE("start address is not page aligned\n");
        close(fd);
        return -1;
    }

#ifdef W_NAND_READ_SKIPBAD_EN
    W_U32 blockstart;
    //if offset in a bad block, get next good block
    /* 如果偏移位置不是一个块的起始位置, 判断该位置所属块是否是坏块, 如果是坏块则跳过坏块 */
    blockstart = offset & ~(meminfo.erasesize - 1);
    // off = offset & (meminfo.erasesize - 1);
    if (offset != blockstart) {
        W_U32 tmp;
        tmp = W_NextGoodEB(fd, &meminfo, blockstart);
        if (tmp != blockstart) {
            offset = tmp + (offset & (meminfo.erasesize - 1));
            // W_LOGD("Reading at 0x%08x\n", offset);
        }
    }
#endif

    end_addr = offset + buf_size;
    start_addr = offset;
    if (end_addr > limit) {
        W_LOGE("raed %s from %#x to %#x out of mtdsize %#x\n", device_name, start_addr, end_addr, limit);
        close(fd);
        return -1;
    }

    for(buf_offset = 0, start_addr = offset; start_addr < end_addr; 
        start_addr += meminfo.writesize, buf_offset += meminfo.writesize) {
        
#ifdef W_NAND_READ_SKIPBAD_EN
        blockstart = start_addr & ~(meminfo.erasesize - 1);
        if (blockstart == start_addr) {
            start_addr = W_NextGoodEB(fd, &meminfo, blockstart);
            // W_LOGD("Reading at 0x%08x\n", start_addr);

            if (start_addr >= limit) {
                W_LOGE("start_addr(%d) over limit(%d)\n", start_addr, limit);
                close(fd);
                return -1;
            }
        }
#endif

        lseek(fd, start_addr, SEEK_SET);

        /* 偏移位置大于结束位置, 重新定位结束位置 */
        if (start_addr > end_addr) {
            end_addr = start_addr + buf_size;
        }

        // W_LOGD("start_addr = %#x, end_addr = %#x\n", start_addr, end_addr);
        if (end_addr - start_addr < meminfo.writesize) {
            read_size = read(fd, buf + buf_offset, end_addr - start_addr);
            if (read_size != end_addr - start_addr) {
                W_LOGE("read err, need :%d, real :%d\n", end_addr - start_addr, read_size);
                close(fd);
                return -1;
            }
            break;
        }

        read_size = read(fd, buf + buf_offset, meminfo.writesize);
        if (read_size != meminfo.writesize) {
            W_LOGE("read err, need :%d, real :%d\n", meminfo.writesize, read_size);
            close(fd);
            return -1;
        }
    }
    
    close(fd);

    return end_addr;
}

W_S32 W_WrtieMem2Nand(const W_S8 *device_name, const W_S8 *buf, const W_S32 mtd_offset, W_S32 buf_size)
{
    W_S32 ret = 0;
    mtd_info_t meminfo;
    W_U32 blockstart;
    W_U32 limit = 0;
    W_S32 size = 0;
    W_S32 offset = mtd_offset;

    //open mtd device
    W_S32 fd = open(device_name, O_WRONLY);
    if (fd < 0) {
        W_LOGE("open %s failed!\n", device_name);
        return -1;
    }

    //get meminfo
    ret = ioctl(fd, MEMGETINFO, &meminfo);
    if (ret < 0) {
        W_LOGE("get MEMGETINFO failed!\n");
        close(fd);
        return -1;
    }

    limit = meminfo.size;

    //check offset page aligned
    if (offset & (meminfo.writesize - 1)) {
        W_LOGE("start address is not page aligned");
        close(fd);
        return -1;
    }

    //if offset in a bad block, get next good block
    blockstart = offset & ~(meminfo.erasesize - 1);
    if (offset != blockstart) {
        W_U32 tmp;
        tmp = W_NextGoodEB(fd, &meminfo, blockstart);
        if (tmp != blockstart) {
            offset = tmp;
        }
    }

    // W_LOGD("offset = %#x, limit = %#x, writesize = %#x\n", offset, limit, meminfo.writesize);
    while(offset < limit && offset < buf_size) {
        blockstart = offset & ~(meminfo.erasesize - 1);
        if (blockstart == offset) {
            offset = W_NextGoodEB(fd, &meminfo, blockstart);
            // W_LOGD("Writing at 0x%08x\n", offset);

            if (offset >= limit) {
                W_LOGE("offset(%d) over limit(%d)\n", offset, limit);
                close(fd);
                return -1;
            }
        }

        lseek(fd, offset, SEEK_SET);

        
        if (buf_size - offset >= meminfo.writesize) {
            size = write(fd, buf + offset, meminfo.writesize);    
        } else {
            char *tmp = (char*)malloc(meminfo.writesize);
            memset(tmp, 0, meminfo.writesize);
            memcpy(tmp, buf + offset, buf_size - offset);
            size = write(fd, tmp, meminfo.writesize);
            free(tmp);
            tmp = NULL;
            // W_LOGD("write ok!\n");
            break;
        }

        if (size != meminfo.writesize) {
            W_LOGE("write err, need :%d, real :%d\n", meminfo.writesize, size );
            close(fd);
            return -1;
        }

        offset += meminfo.writesize;
    }
    // W_LOGD("offset = %#x, limit = %#x, writesize = %#x\n", offset, limit, meminfo.writesize);

    close(fd);

    return 0;//test
}

W_S32 W_NandFmtPtn(const W_S8 *ps8Ptn)
{
    struct statfs sfs;
    long total = 0;
    W_S8 as8Mtdblock[32] = {0};
    W_S8 as8Mtd[32] = {0};
    W_S32 s32MtdNo;
    W_S32 ret;
    W_S8 as8Cmd[128];
    W_S8 as8Buf[128];
    W_S8 *p = NULL;
    W_S32 s32Pid;
    W_S32 s32SelfPid = getpid();

    memset(&sfs, 0, sizeof(struct statfs));

    if (0 != statfs(ps8Ptn, &sfs)) {
        W_LOGE("%s statfs error!\n", ps8Ptn); 
        return -1;
    }

    total = (long)(sfs.f_bsize * sfs.f_blocks);
        
    if (W_SUCC == W_SysFindMtdByMntPoint(ps8Ptn, as8Mtdblock, sizeof(as8Mtdblock))) {
        s32MtdNo = -1;
        if (1 == sscanf(as8Mtdblock, "/dev/mtdblock%d", &s32MtdNo)) {
            if (s32MtdNo < 0) {
                return -1;
            }
            snprintf(as8Mtd, sizeof(as8Mtd) - 1, "/dev/mtd%d", s32MtdNo);
            W_LOGI("%s on %s total [%ld] Bytes \n", as8Mtd, ps8Ptn, total);
            memset(as8Cmd, 0, sizeof(as8Cmd));
            snprintf(as8Cmd, sizeof(as8Cmd) - 1, "umount -rf %s", ps8Ptn);
            W_LOGD("cmd: %s\n", as8Cmd);
            system(as8Cmd);
            W_S32 tryCnt = 3;
            while (tryCnt-- && W_SysIsPtnMount(ps8Ptn)) {
                sleep(1);

                memset(as8Cmd, 0, sizeof(as8Cmd));
                snprintf(as8Cmd, sizeof(as8Cmd) - 1, "fuser -m %s", ps8Ptn);

                W_SysPipeCall(as8Cmd, as8Buf, sizeof(as8Buf));
                W_LOGI("as8Buf: %s\n", as8Buf);
                p = as8Buf;
                
                while (p != NULL) {
                    s32Pid = atoi(p);
                    if (s32Pid > 0 && s32Pid != s32SelfPid) {
                        memset(as8Cmd, 0, sizeof(as8Cmd));
                        snprintf(as8Cmd, sizeof(as8Cmd), "kill -9 %d", s32Pid);
                        W_LOGI("cmd: %s\n", as8Cmd);
                        system(as8Cmd);
                    }
                    p = strchr(p, ' ');
                    if (p == NULL) {
                        break;
                    }
                    p++;
                }
                memset(as8Cmd, 0, sizeof(as8Cmd));
                snprintf(as8Cmd, sizeof(as8Cmd) - 1, "umount -rf %s", ps8Ptn);

                W_LOGD("cmd: %s\n", as8Cmd);
                system(as8Cmd);
            }
            ret = W_NandErase(as8Mtd, 0, total);
            if (ret < 0) {
                W_LOGD("nand erase %s failed\n", as8Mtd);
                return ret;
            }
            W_LOGD("erase %s success!\n", as8Mtd);
        }
    } else {
        W_LOGE("find mtd (%s) error!\n", ps8Ptn);
        return -1;
    }
    
    return 0;
}

W_S32 W_NandGetMtdInfo(const W_S8 *devicename, mtd_info_t *mtdinfo)
{
	int ret = 0;
	int fd = 0;
	struct stat st;

	if (!devicename || !mtdinfo) {
		W_LOGE("input is null\n");
		return W_FAIL;
	}

	fd = open(devicename, O_RDWR);
	if (fd < 0) {
		W_LOGE("open %s failed!\n", devicename);
		return W_FAIL;
	}

	//check is a char device
	ret = fstat(fd, &st);
	if (ret < 0) {
		W_LOGE("fstat %s failed!\n", devicename);
		ret = W_FAIL;
		goto EXIT;
	}

	if (!S_ISCHR(st.st_mode)) {
		W_LOGE("%s: not a char device", devicename);
		ret = W_FAIL;
		goto EXIT;
	}

	//get meminfo
	ret = ioctl(fd, MEMGETINFO, mtdinfo);
	if (ret < 0) {
		W_LOGE("get MEMGETINFO failed!\n");
		ret = W_FAIL;
		goto EXIT;
	}

	ret = W_SUCC;

EXIT:
	close(fd);

	return ret;
}
#endif /* _PLATFORM_rk356x */
