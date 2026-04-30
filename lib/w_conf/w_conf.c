/************************************************************************
Copyright(C) 2015 Suzhou Keda Technology Co., Ltd. All rights reserved. 
*************************************************************************/
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <sys/time.h>
#include <sys/mount.h>

#include "w_conf.h"
#include "w_log.h"
#include "w_nand.h"
#include "w_sys.h"

#include "w_conf_list.h"

#define RESULT_NULL_PTR -1

static pthread_mutex_t g_stPthreadLock = PTHREAD_MUTEX_INITIALIZER;

static int line2StrConf(char *line, OVOStrConfItem *strConf);
static int strConf2Line(OVOStrConfItem *strConf, char *line);
static int modifyFileContent(char *file, const char *seg, List list);
// static void printStrConf(OVOStrConfItem *strConf);

static int isInt(char* str)
{
	if (NULL == str || strlen(str) < 1) {
		return 0;
	}

	int i = 0;
	int len = strlen(str);
	for(i = (str[0] == '-') ? 1 : 0; i < len; i++){
		if (!isdigit(str[i])){
			return 0;
		}
	}
	return 1;
}


static int isFloat(char* str)
{
	int i = 0;
	int dotCnt = 0;
	int len = strlen(str);
	for(i = 0; i < len; i++){
		if (!isdigit(str[i])){
			if (str[i] == '.') {
				if (++dotCnt > 1) {
					return 0;				
				}
			} else {
				return 0;
			}
		}
		
	}
	return 1;
}


/*====================================================================
    函数名      ：OVOConfReadStrFromStr
    功能        ：从字符串中获取对应属性的值
    算法实现    ：
    引用全局变量：
    输入参数说明：
    返回值说明  ：
----------------------------------------------------------------------
    修改记录    ：
    日  期      版本        修改人        修改内容
    2016/1/8,              吴怀勇		 添加注释说明
====================================================================*/
int OVOConfReadStrFromStr(char* str, char split, char equ, const char *key, char *val, int valLen)
{
	char *p1 = str;
	char *p2 = str;
	if (NULL == key)
	{
		W_LOGE("NULL point.\n");
		return RESULT_NULL_PTR;
	}

	if (NULL == str)
	{
		W_LOGE("NULL point. key:%s\n", key);
		return RESULT_NULL_PTR;
	}
	if (NULL == val)
	{
		W_LOGE("NULL point. key:%s\n", key);
		return RESULT_NULL_PTR;
	}
	if (valLen < 1)
	{
		W_LOGE("the length of the value is too short.valLen:%d, key:%s\n", valLen, key);
		return RESULT_NULL_PTR;
	}
	if (strlen(key) > OVO_CONF_MAX_KEY_LEN)
	{
		W_LOGE("the length of the key is out of range .strlen(key):%d, max length:%d, key:%s\n", strlen(key), OVO_CONF_MAX_KEY_LEN, key);
		return RESULT_NULL_PTR;
	}

	do{
		p2 = strstr(p1, key);
		if(p2){
			p2 += strlen(key);
			//去除"key"右边的空格
			while(' ' == *p2){
				p2++;
			}

			//确保"equ" 左边的key值完全匹配我们想要输入的key值
			if(*p2 != equ){
				p1 = (p2 + 1);
				continue;
			}
			
			p1 = (p2 + 1);
			while(' ' == *p1){
				p1++;
			}
			
			/* equ 后面的value为空 */
			if(*p1 == split || *p1 == '\0' || *p1 == '\r' || *p1 == '\n'){
				// p1++;
				// continue;
				memset(val, 0, valLen);
				return OVO_CONF_OK;
			}
			break;
		}
		else{
			return OVO_CONF_ERR_READ;
		}
	}while(1);
	
	p2 = strchr(p1, split);
	if(!p2){
		//去掉末尾的
		p2= str + strlen(str) - 1;
		while(*p2 == '\r' || *p2 == '\n'){
			p2--;
		}
		//这时P2需要指向字符串的末尾'\0'，方便下面计算值的长度
		p2++;
	}

	if(((p2-p1)>0)&&((p2-p1) < valLen)){
		strncpy(val, p1, p2-p1);
		val[p2-p1]='\0';
	}
	else{
		W_LOGE("READ data error, p2:%x, p1:%x, valLen:%d, p2:%s, p1:%s\n", p2, p1, valLen, p2, p1);
		return OVO_CONF_ERR_READ;
	}
	return OVO_CONF_OK;
	
}
int OVOConfReadIntFromStr(char* str,char split, char equ, const char *key, int *val)
{
	char valStr[OVO_CONF_MAX_VAL_LEN + 1];
	int ret = OVO_CONF_OK;
	
	ret = OVOConfReadStrFromStr(str,split,equ, key,valStr,sizeof(valStr));
	if(ret != OVO_CONF_OK){
		return ret;
	}
	if(!isInt(valStr)){
		return OVO_CONF_ERR_READ;
	}
	*val = atoi(valStr);
   	return ret;
}


int OVOConfReadSetFromStr(char* str, OVOStrConfItem *confTable)
{
	OVOStrConfItem* pItem = NULL;
	if(!str || !confTable){
		W_LOGE("NULL point\n");
		return OVO_CONF_ERR_INPUT;
	}

	pItem = confTable;
	while(pItem->key != NULL){
		if(OVO_CONF_VAL_TYPE_STR == pItem->valType){
			if(OVO_CONF_OK != OVOConfReadStrFromStr(str, pItem->split, pItem->equ, pItem->key,pItem->valStr, pItem->valLen)){
				pItem++;
				continue;
			}
		}
		else if(OVO_CONF_VAL_TYPE_INT== pItem->valType){
			if(OVO_CONF_OK != OVOConfReadIntFromStr(str, pItem->split, pItem->equ, pItem->key,pItem->valInt)){
				pItem++;
				continue;
			}
		}
		else{
			goto EXIT;
		}
		pItem++;
	}
	return OVO_CONF_OK;
EXIT:
	return OVO_CONF_ERR_READ;
}

int OVOConfCpy(OVOStrConfItem* dest, int destSize, OVOStrConfItem *confTable, int totalSize)
{
	OVOStrConfItem* pItem = NULL;
	if(!dest || !confTable){
		W_LOGE("NULL point\n");
		return OVO_CONF_ERR_INPUT;
	}

	pItem = confTable;
	while((pItem->key != NULL) && (dest != NULL)){
		memcpy(dest, pItem, sizeof(OVOStrConfItem));
		pItem++;
		dest++;
	}
	return OVO_CONF_OK;
}

static int go2Segment(const char *seg, FILE *fp)
{
	char segStr[OVO_CONF_MAX_SEG_LEN + 1]; //need include "[]"and'\0'
	char line[OVO_CONF_MAX_SEG_LEN + 1];
	int segLen = 0;
	char *p = NULL;

	if('[' == seg[0]){
		strncpy(segStr,seg, sizeof(segStr));
		segStr[sizeof(segStr)-1]='\0';
	}
	else{
		snprintf(segStr, sizeof(segStr), "[%s]", seg);
		segStr[sizeof(segStr)-1]='\0';
	}

	rewind(fp);
	segLen = strlen(segStr);
	while(fgets(line, sizeof(line), fp)){
		p = line;
		while(' ' == *p){
			p++;
		}
		if('[' == *p){
			if(0 == strncmp(p, segStr,segLen)){
				return 0;
			}
		}
		continue;
	}
	return -1;
}

////////////////////////////////
static int bufGoSegment(const char *seg, char *buf, char **new_buf)
{
	char segStr[OVO_CONF_MAX_SEG_LEN + 1]; //need include "[]"and'\0'
	int segLen = 0;
	int i, j, nxt;
	char *p = NULL;

	if('[' == seg[0]){
		strncpy(segStr,seg, sizeof(segStr));
		segStr[sizeof(segStr)-1]='\0';
	}
	else{
		snprintf(segStr, sizeof(segStr), "[%s]", seg);
		segStr[sizeof(segStr)-1]='\0';
	}

	segLen = strlen(segStr);
	for (i = 0; buf[i] != '\0'; i = nxt+1) {
		p = &buf[i];
		for (nxt = i, j = 0; p[j] != '\0'; nxt++, j++) {
			if (nxt >= OVO_CONF_DEVINFO_SEG_SIZE) {
				W_LOGW("No found seg %s\n", segStr);
				return -1;
			}
		}
		if (strncmp(p, segStr, segLen)) {
			continue;
		}
		*new_buf = buf + segLen + 1;
		
		return 0;
	}

	return -1;
}

int OVOConfReadMtd(char* mtddev, char *buffer, int buffer_size)
{
	int ret = 0;
	if(!mtddev || !buffer){
		return -1;
	}

	pthread_mutex_lock(&g_stPthreadLock);
	ret = W_ReadNand2Mem(mtddev, 0, buffer, buffer_size);
	if (ret < 0) {
		pthread_mutex_unlock(&g_stPthreadLock);
		return -1;
	}
	pthread_mutex_unlock(&g_stPthreadLock);

	return 0;
}

int OVOConfParseDevinfo(char* buffer, unsigned int offset, const char *seg, const char *key, char *val, int valLen)
{
	int ret = OVO_CONF_ERR_READ;
	char *p = NULL;
	int i, j, nxt;
	OVODevInfoSegItem *pSegItem;
	char line[OVO_CONF_MAX_LINE_LEN + 1] = {0};
	pSegItem = (OVODevInfoSegItem *) ((char *)buffer + offset);

	/* crc check */
	if (W_SysCrc32(0, pSegItem->data, OVO_CONF_DEVINFO_SEG_SIZE) != pSegItem->crc) {
		W_LOGE("check seg crc error, offset: %u, crc: %x, data: %s\n", offset, pSegItem->crc, pSegItem->data);
		ret = -1;
		goto EXIT;
	}

	char **pp = (char **)&pSegItem->data;
	if(seg){
		if (bufGoSegment(seg, (char *)pSegItem->data, pp) != 0){// segment not found
			goto EXIT;
		}
	}

	char *tmp = *pp;
	for (i = 0; tmp[i] != '\0'; i = nxt+1) {
		p = (char *)&tmp[i];
		for (nxt = i, j = 0; p[j] != '\0'; nxt++, j++) {
			if (nxt >= OVO_CONF_DEVINFO_SEG_SIZE) {
				W_LOGW("buffer large than %d\n", OVO_CONF_DEVINFO_SEG_SIZE);
				return -1;
			}
		}
		strncpy(line, p, j);
		line[j] = '\0';

		p = line;
		while(' ' == *p){
			p++;
		}
		if('[' == *p){
			break; // end of segment
		}
		ret = OVOConfReadStrFromStr(line,OVO_CONF_DEF_SPLIT,OVO_CONF_DEF_EQU, key,val,valLen);
		if(OVO_CONF_OK == ret){
			break;
		}
	}
EXIT:
	return ret;
}

int OVOConfReadStrFromMtd(char* mtddev, unsigned int offset, const char *seg, const char *key, char *val, int valLen)
{
	int ret = OVO_CONF_ERR_READ;
	char line[OVO_CONF_MAX_LINE_LEN + 1] = {0};
	char buffer[OVO_MTD_WRSZ_4K] = {0};
	int buffer_size = sizeof(buffer);
	OVODevInfoSegItem *pSegItem;
	char *p = NULL;
	int i, j, nxt;
	unsigned int mtd_offset = 0;
	unsigned int buffer_offset = 0;

	pthread_mutex_lock(&g_stPthreadLock);
	if(!mtddev || !val || !key || valLen < 1 || strlen(key) > OVO_CONF_MAX_KEY_LEN){
		ret = OVO_CONF_ERR_INPUT;
		goto EXIT;
	}

	if (offset & (OVO_MTD_WRSZ_4K - 1)) {
		mtd_offset = offset & OVO_MTD_WRSZ_4K;
		buffer_offset = offset & (OVO_MTD_WRSZ_4K - 1);
	}

	memset(buffer, 0, buffer_size);
	ret = W_ReadNand2Mem(mtddev, mtd_offset, buffer, buffer_size);
	if (ret < 0) {
		W_LOGE("%s read nand to mem error\n", mtddev);
		goto EXIT;
	}
	
	pSegItem = (OVODevInfoSegItem *) ((char *)buffer + buffer_offset);

	/* crc check */
	if (W_SysCrc32(0, pSegItem->data, OVO_CONF_DEVINFO_SEG_SIZE) != pSegItem->crc) {
		W_LOGE("%s check seg crc error\n", mtddev);
		ret = -1;
		goto EXIT;
	}

	char **pp = (char **)&pSegItem->data;
	if(seg){
		if (bufGoSegment(seg, (char *)pSegItem->data, pp) != 0){// segment not found
			ret = -1;
			goto EXIT;
		}
	}

	char *tmp = *pp;
	for (i = 0; tmp[i] != '\0'; i = nxt+1) {
		p = (char *)&tmp[i];
		for (nxt = i, j = 0; p[j] != '\0'; nxt++, j++) {
			if (nxt >= OVO_CONF_DEVINFO_SEG_SIZE) {
				W_LOGW("buffer large than %d\n", OVO_CONF_DEVINFO_SEG_SIZE);
				return -1;
			}
		}
		strncpy(line, p, j);
		line[j] = '\0';
		
		p = line;
		while(' ' == *p){
			p++;
		}
		if('[' == *p){
			break; // end of segment
		}
		ret = OVOConfReadStrFromStr(line,OVO_CONF_DEF_SPLIT,OVO_CONF_DEF_EQU, key,val,valLen);
		if(OVO_CONF_OK == ret){
			break;
		}
	}

EXIT:
	return ret;

}

int OVOConfReadJsonFromFile(char* file, const char *tag, char *jsonstr, int jsonLen)
{
	int ret = OVO_CONF_OK;
	FILE *fp = NULL;
	char line[OVO_CONF_MAX_LINE_LEN + 1];
	char tagHeader[OVO_CONF_MAX_TAG_LEN + 3] = {0}; // include <> \0
	char tagTail[OVO_CONF_MAX_TAG_LEN + 4] = {0};	// include </> \0
	char *p = NULL;

	pthread_mutex_lock(&g_stPthreadLock);
	if(!file || !tag || !jsonstr || jsonLen < 1){
		ret = OVO_CONF_ERR_INPUT;
		goto EXIT;
	}
	
	fp = fopen(file, "r");
	if(!fp){
		goto EXIT;
	}

	int hasTag = 0;
	snprintf(tagHeader, sizeof(tagHeader), "<%s>", tag);
	snprintf(tagTail, sizeof(tagTail), "</%s>", tag);
	W_LOGD("tagHeader = %s\n", tagHeader);
	W_LOGD("tagTail = %s\n", tagTail);
	/* find json head */
	while (fgets(line, sizeof(line), fp)) {
		p = line;
		while(' ' == *p){
			p++;
		}

		char *cr = NULL;
        cr = strchr(p, '\r');
        if (cr)
            *cr = '\0';

        char *lf = NULL;
        lf = strchr(p, '\n');
        if (lf)
            *lf = '\0';


		if('<' == *p){
			if(0 == strcmp(p, tagHeader)){
				hasTag = 1;
				break;
			}
		}
		continue;
	}
	
	int len = 0;
	if (hasTag) {
		while (fgets(line, sizeof(line), fp)) {
			p = line;

			while(' ' == *p || '\t' == *p){
				p++;
			}

			char *cr = NULL;
	        cr = strchr(p, '\r');
	        if (cr)
	            *cr = '\0';

	        char *lf = NULL;
	        lf = strchr(p, '\n');
	        if (lf)
	            *lf = '\0';

			if('<' == *p){
				if(0 == strcmp(p, tagTail)){
					break;
				}
			}
			len += snprintf(jsonstr + len, jsonLen - len, "%s", p);
			if (len >= jsonLen) {
				ret = OVO_CONF_ERR_READ;
				goto EXIT;
			}
		}
	} else {
		ret = OVO_CONF_ERR_READ;
		W_LOGE("not found tag: %s\n", tag);
	}
		
EXIT:
	if(fp >= 0){
		fclose(fp);
	}

	pthread_mutex_unlock(&g_stPthreadLock);
	return ret;
}

//////////////////////////////

int OVOConfReadStrFromFile(char* file, const char *seg, const char *key, char *val, int valLen)
{
	int ret = OVO_CONF_ERR_READ;
	FILE *fp = NULL;
	char line[OVO_CONF_MAX_LINE_LEN + 1];
	char *p = NULL;

	pthread_mutex_lock(&g_stPthreadLock);
	if(!file || !val || !key || valLen < 1 || strlen(key) > OVO_CONF_MAX_KEY_LEN){
		ret = OVO_CONF_ERR_INPUT;
		goto EXIT;
	}
	
	fp = fopen(file, "r");
	if(!fp){
		goto EXIT;
	}
	
	if(seg){
		if (go2Segment(seg,fp) != 0){// segment not found
			goto EXIT;
		}
	}

	while(fgets(line,sizeof(line),fp)){
		p = line;
		while(' ' == *p){
			p++;
		}
		if('[' == *p){
			break; // end of segment
		}

		ret = OVOConfReadStrFromStr(line,OVO_CONF_DEF_SPLIT,OVO_CONF_DEF_EQU, key,val,valLen);
		if(OVO_CONF_OK == ret){
			break;
		}
	}
EXIT:
	if(fp){
		fclose(fp);
	}
	pthread_mutex_unlock(&g_stPthreadLock);
	return ret;
}

int OVOConfReadIntFromFile(char* file, const char *seg, const char *key, int *val)
{
	char valStr[OVO_CONF_MAX_VAL_LEN + 1];
	int ret = OVO_CONF_OK;
	
	ret = OVOConfReadStrFromFile(file,seg,key,valStr,sizeof(valStr));
	if(ret != OVO_CONF_OK){
		return ret;
	}
	if(!isInt(valStr)){
		return OVO_CONF_ERR_READ;
	}
	*val = atoi(valStr);
   	return ret;
}

int OVOConfReadFloatFromFile(char* file, const char *seg, const char *key, float *val)
{
	char valStr[OVO_CONF_MAX_VAL_LEN + 1];
	int ret = OVO_CONF_OK;
	
	ret = OVOConfReadStrFromFile(file,seg,key,valStr,sizeof(valStr));
	if(ret != OVO_CONF_OK){
		return ret;
	}
	if(!isFloat(valStr)){
		return OVO_CONF_ERR_READ;
	}
	*val = atof(valStr);
   	return ret;
}

int OVOConfReadSetFromFile(char* file, OVOConfItem *confTable, int itemSize)
{
	OVOConfItem* pItem = NULL;
	if(!file || !confTable){
		return OVO_CONF_ERR_INPUT;
	}

	int i;
	for (i = 0; i < itemSize; i++) {
		pItem = &confTable[i];

		if(OVO_CONF_VAL_TYPE_STR == pItem->valType){
			if(OVO_CONF_OK != OVOConfReadStrFromFile(file, pItem->seg, pItem->key, pItem->valStr,pItem->valLen)){
				if(pItem->hasDefault){
					strncpy(pItem->valStr, pItem->defaultStr, pItem->valLen);
					pItem->valStr[pItem->valLen-1] = '\0';
				}
			}
		}
		else if(OVO_CONF_VAL_TYPE_INT== pItem->valType){
			if(OVO_CONF_OK != OVOConfReadIntFromFile(file, pItem->seg, pItem->key, pItem->valInt)){
				if(pItem->hasDefault){
					*(pItem->valInt) = pItem->defaultInt;
				}
			}
		}
		else{
			goto EXIT;
		}
	}

#if 0
	pItem = confTable;
	while(pItem->key != NULL){
		if(OVO_CONF_VAL_TYPE_STR == pItem->valType){
			if(OVO_CONF_OK != OVOConfReadStrFromFile(file, pItem->seg, pItem->key, pItem->valStr,pItem->valLen)){
				if(pItem->hasDefault){
					strncpy(pItem->valStr, pItem->defaultStr, pItem->valLen);
					pItem->valStr[pItem->valLen-1] = '\0';
				}
			}
		}
		else if(OVO_CONF_VAL_TYPE_INT== pItem->valType){
			if(OVO_CONF_OK != OVOConfReadIntFromFile(file, pItem->seg, pItem->key, pItem->valInt)){
				if(pItem->hasDefault){
					*(pItem->valInt) = pItem->defaultInt;
				}
			}
		}
		else{
			goto EXIT;
		}
		pItem++;
	}
#endif
	return OVO_CONF_OK;
EXIT:
	return OVO_CONF_ERR_READ;
}

int OVOConfWriteSetToFile(char* file, const char *seg, OVOStrConfItem *confTable, int itemSize)
{
	int ret = OVO_CONF_ERR_READ;
	FILE *fp = NULL;
	char line[OVO_CONF_MAX_LINE_LEN + 1];
	char *p = NULL;
	OVOStrConfItem strConf;

	OVOStrConfItem* pItem = NULL;
	List list = NULL;

	pthread_mutex_lock(&g_stPthreadLock);
	if(!file || !seg || !confTable){
		ret = OVO_CONF_ERR_INPUT;
		goto EXIT;
	}

	list = W_ListCreate();

	if (!list) {
		ret = OVO_CONF_ERR_INPUT;
		goto EXIT;
	}
	
	fp = fopen(file, "r");
	if(!fp){
		goto EXIT;
	}
	
	if(seg){
		if (go2Segment(seg, fp) != 0){// segment not found
			W_LOGD("not fount segment: %s\n", seg);
			// goto EXIT;
		}
	}

	int i = 0;
	/* 将配置文件中的目标segment中所有的line读出来转换成OVOStrConfItem类型, 并插入到链表中 */
	while((fgets(line,sizeof(line),fp))) {
		p = line;
		while(' ' == *p){
			p++;
		}

		if('[' == *p){
			break; // end of segment
		}

		ret = line2StrConf(line, &strConf);
		if (ret != 0) {
			continue;
		}
		// printStrConf(&strConf);
		i++;
		W_ListInsert(list, i, &strConf);
	}

	// W_ListTraverse(list);

	int j;
	int keyIsExist = 0;
	/* 将新的配置(confTable)与list中的值做对比, 如果值有变化则替换, 如果是新的key则直接插入 */
	for (j = 0; j < itemSize; j++) {
		pItem = &confTable[j];
		PNode P = list->Next;
		i = 1;
		while (P != NULL) {
			keyIsExist = 0;
			OVOStrConfItem *psc = (OVOStrConfItem *)P->Element;
			if (!strcmp(psc->key, pItem->key)) {
				keyIsExist = 1;
				if (strcmp(psc->valStr, pItem->valStr)) {
					W_ListDeleteNode(list, i);
					W_ListInsert(list, i, pItem);
				}
				break;
			}
			P = P->Next;
			i++;
		}
		if (!keyIsExist) {
			W_ListInsert(list, i, pItem);
		}
	}

	// W_ListTraverse(list);

	fclose(fp);
	fp = NULL;

	ret = modifyFileContent(file, seg, list);
EXIT:
	if(fp){
		fclose(fp);
	}

	if (list)
		W_ListRelease(list);

	pthread_mutex_unlock(&g_stPthreadLock);
	return ret;
}

static int modifyFileContent(char *file, const char *seg, List list)
{
	char segStr[OVO_CONF_MAX_SEG_LEN + 1]; //need include "[]"and'\0'
	char line[OVO_CONF_MAX_LINE_LEN + 1];
	int segLen = 0;
	char *p = NULL;
	FILE *fp = NULL;
	FILE *tmpFp = NULL;
	struct timeval nnn;

	char tmpFile[128];
	W_S8 as8Mtdblock[32];
	
	char *p1 = file;
	while (NULL != (p = strstr(p1, "/"))) {
		p1 = p+1;
	}

	gettimeofday(&nnn, NULL);
	snprintf(tmpFile, sizeof(tmpFile) - 1, "/tmp/%s%lu%lu.wr", p1, nnn.tv_sec, nnn.tv_usec);

	fp = fopen(file, "r");
	tmpFp = fopen(tmpFile, "w");

	if (!fp || !tmpFp) {
		goto ERR;
	}

	if('[' == seg[0]){
		strncpy(segStr,seg, sizeof(segStr));
		segStr[sizeof(segStr)-1]='\0';
	}
	else{
		snprintf(segStr, sizeof(segStr), "[%s]", seg);
		segStr[sizeof(segStr)-1]='\0';
	}

	// rewind(fp);
	segLen = strlen(segStr);
	while(fgets(line, sizeof(line), fp)){
		p = line;
		while(' ' == *p){
			p++;
		}
		if('[' == *p){
			if(0 == strncmp(p, segStr,segLen)) {
				/* 找到seg, 将seg中的内容删除 */
				while(fgets(line, sizeof(line), fp)) {
					p = line;
					while(' ' == *p){
						p++;
					}

					if('[' == *p){
						fputs(line, tmpFp);
						break; // new segment
					}
				}
			} else {
				fputs(line, tmpFp);
			}
		} else {
			fputs(line, tmpFp);
		}
		continue;
	}

	PNode P = list->Next;    //    首节点赋值给临时节点P
    if (P == NULL) {
        printf("list is null");
        goto ERR;
    }
    /* 写入seg字段 */
    fputs(segStr, tmpFp);
    fputs("\n", tmpFp);
    while (P != NULL)        //当临时节点P不为尾节点时，输出当前节点值 
    {
        // printEle(P->Element);
        memset(line, 0, sizeof(line));
    	if (0 == strConf2Line(P->Element, line)) {
    		/* 写入新的行 */
    		fputs(line, tmpFp);
    	}
        P = P->Next;
    }
    //printf("\n");

    fclose(fp);
    fp = NULL;
    fclose(tmpFp);
   	tmpFp = NULL;

   	/* mount -o rw,remount -t yaffs2 /dev/mtdblock6 /conf */
    if (0 == strncmp(file, OVO_CONF_ROOT_PATH, strlen(OVO_CONF_ROOT_PATH))) {
    	if (!W_SysIsPtnRW(OVO_CONF_ROOT_PATH)) {
    		if (W_SUCC == W_SysFindMtdByMntPoint(OVO_CONF_ROOT_PATH, as8Mtdblock, sizeof(as8Mtdblock))) {
    			mount(as8Mtdblock, OVO_CONF_ROOT_PATH, "yaffs2", MS_REMOUNT, NULL);
    		}
    	} else
    		W_LOGD("\n");
    }

    memset(line, 0, sizeof(line));
    snprintf(line, OVO_CONF_MAX_LINE_LEN, "cp %s %s -arf", tmpFile, file);
    system(line);

    /* mount -o ro,remount -t yaffs2 /dev/mtdblock6 /conf */
    if (0 == strncmp(file, OVO_CONF_ROOT_PATH, strlen(OVO_CONF_ROOT_PATH))) {
    	if (W_SysIsPtnRW(OVO_CONF_ROOT_PATH)) {
    		if (W_SUCC == W_SysFindMtdByMntPoint(OVO_CONF_ROOT_PATH, as8Mtdblock, sizeof(as8Mtdblock))) {
    			mount(as8Mtdblock, OVO_CONF_ROOT_PATH, "yaffs2", MS_REMOUNT | MS_RDONLY, NULL);
    		}
    	} else 
    		W_LOGD("\n");
    }

    unlink(tmpFile);

    return 0;

ERR:
	if (fp) {
		fclose(fp);
		fp = NULL;
	}
	if (tmpFp) {
		fclose(tmpFp);
		tmpFp = NULL;
		unlink(tmpFile);
	}

	return -1;
}

int Conf2StrConf(OVOConfItem *pItem, OVOStrConfItem *strConf)
{
	memset(strConf, 0, sizeof(OVOStrConfItem));
	strConf->equ = OVO_CONF_DEF_EQU;
	strConf->split = OVO_CONF_DEF_SPLIT;
	strConf->valType = pItem->valType;
	strConf->valLen = pItem->valLen;

	int keyLen = strlen(pItem->key);
	strConf->key = (char *) malloc(keyLen + 1);
	memcpy(strConf->key, pItem->key, keyLen);
	strConf->key[keyLen] = '\0';
	if (strConf->valType == OVO_CONF_VAL_TYPE_STR) {
		strConf->valStr = (char *) malloc(strConf->valLen + 1);
		memcpy(strConf->valStr, pItem->valStr, strConf->valLen);
		strConf->valStr[strConf->valLen] = '\0';
	} else if (strConf->valType == OVO_CONF_VAL_TYPE_INT) {
		*(strConf->valInt) = *(pItem->valInt);
	}

	return 0;
}

static int strConf2Line(OVOStrConfItem *strConf, char *line)
{
	if (!strConf || !line) {
		return -1;
	}

	if (strConf->valType == OVO_CONF_VAL_TYPE_INT)
		snprintf(line, OVO_CONF_MAX_LINE_LEN, "%s%c%d\n", strConf->key, strConf->equ, *strConf->valInt);
	else if (strConf->valType == OVO_CONF_VAL_TYPE_STR) {
		snprintf(line, OVO_CONF_MAX_LINE_LEN, "%s%c%s\n", strConf->key, strConf->equ, strConf->valStr);
	} else {
		return -1;
	}

	return 0;
}

static int line2StrConf(char *line, OVOStrConfItem *strConf)
{
	char *p1 = line;
	char *p2 = line;
	char *tmp = NULL;

	memset(strConf, 0, sizeof(OVOStrConfItem));
	strConf->equ = OVO_CONF_DEF_EQU;
	strConf->split = OVO_CONF_DEF_SPLIT;
	strConf->valType = OVO_CONF_VAL_TYPE_STR;

	if (!strstr(p1, "="))
		return -1;

	// 去掉key开头的空格
	while (*p1 == ' ') 
		p1++;

	// 记下key的起始地址p2
	p2 = p1;		

	while (*p1 != OVO_CONF_DEF_EQU)
		p1++;
	
	// 记下 '=' 地址
	tmp = p1;
	// 去掉key尾部的空格
	while (*--p1 == ' ') ;

	++p1;
	int keyLen = p1 - p2;
	strConf->key = (char *) malloc(keyLen + 1);
	memcpy(strConf->key, p2, keyLen);
	strConf->key[keyLen] = '\0';
	// W_LOGD("keyLen = %d, key = %s\n", keyLen, strConf->key);

	p1 = tmp;
	++p1;
	// 去掉val开头的空格
	while (*p1 == ' ')
		p1++;

	// 记下val的起始地址p2
	p2 = p1;

	/* val结束标志: 分隔符&, \n, \r */
	while (*p1 != OVO_CONF_DEF_SPLIT && *p1 != '\n' && *p1 != '\r')
		p1++;

	// 记下结束标志位的地址
	tmp = p1;
	// 去掉val尾部的空格
	while (*--p1 == ' ') ;

	++p1;
	int valLen = p1 - p2;
	strConf->valStr = (char *) malloc(valLen + 1);
	memcpy(strConf->valStr, p2, valLen);
	strConf->valStr[valLen] = '\0';
	strConf->valLen = valLen;

	// W_LOGD("valLen = %d, valStr = %s\n", strConf->valLen, strConf->valStr);

	return 0;
}

// static void printStrConf(OVOStrConfItem *strConf)
// {
// 	W_LOGD("key: %s\n", strConf->key);
// 	W_LOGD("split: %c\n", strConf->split);
// 	W_LOGD("equ: %c\n", strConf->equ);
// 	W_LOGD("valType: %d\n", strConf->valType);
// 	W_LOGD("valStr: %s\n", strConf->valStr);
// 	W_LOGD("valLen: %d\n", strConf->valLen);
// }

W_S32 OVOConfCpFile2ConfMTD(const W_S8 *ps8DstFile, const W_S8 *ps8SrcFile)
{
    W_S32 s32Ret = 0;
    W_S8 as8Mtdblock[32];

    if (!ps8DstFile || !ps8SrcFile) {
        return -1;
    }

    if (!W_SysIsFileExist(ps8SrcFile)) {
        return -1;
    }

    /* 判断文件是否一样 */
    if (W_SysFileEqual(ps8DstFile, ps8SrcFile)) {
        return 0;
    }

    /* mount -o rw,remount -t yaffs2 /dev/mtdblock6 /conf */
    if (!W_SysIsPtnRW(OVO_CONF_ROOT_PATH)) {
		if (W_SUCC == W_SysFindMtdByMntPoint(OVO_CONF_ROOT_PATH, as8Mtdblock, sizeof(as8Mtdblock))) {
			mount(as8Mtdblock, OVO_CONF_ROOT_PATH, "yaffs2", MS_REMOUNT, NULL);
		}
	}

    W_LOGD("cp file: %s -> %s\n", ps8SrcFile, ps8DstFile);
    s32Ret = W_SysFileCopy(ps8SrcFile, ps8DstFile);

     /* mount -o ro,remount -t yaffs2 /dev/mtdblock6 /conf */
    if (W_SysIsPtnRW(OVO_CONF_ROOT_PATH)) {
		if (W_SUCC == W_SysFindMtdByMntPoint(OVO_CONF_ROOT_PATH, as8Mtdblock, sizeof(as8Mtdblock))) {
			mount(as8Mtdblock, OVO_CONF_ROOT_PATH, "yaffs2", MS_REMOUNT | MS_RDONLY, NULL);
		}
	}

    return s32Ret;
}
