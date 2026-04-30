#include "w_flv_core.h"
#include "w_sys.h"

#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

int flv_build_header(int has_video, int has_audio, unsigned char* p_out)
{
	FLV_HEADER* p_flv_header = (FLV_HEADER*)p_out;
	if(NULL == p_flv_header){
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
	
	memset(p_flv_header, 0, sizeof(FLV_HEADER));
	p_flv_header->Signature1 = FLV_HEADER_SIGNATURE_F;
	p_flv_header->Signature2 = FLV_HEADER_SIGNATURE_L;
	p_flv_header->Signature3 = FLV_HEADER_SIGNATURE_V;
	p_flv_header->Version = FLV_VERSION;
	p_flv_header->TypeFlagsVideo = has_video ? 1 : 0;
	p_flv_header->TypeFlagsAudio = has_audio ? 1 : 0;
	p_flv_header->DataOffset = sizeof(FLV_HEADER);

#ifdef LY_LITTLE_ENDIAN
	LittleToBig32((W_U8*)&p_flv_header->DataOffset);
#endif	
	return sizeof(FLV_HEADER);
}
int flv_build_previous_tag_size(W_U32* p_previous_tag_size)
{
	if(NULL == p_previous_tag_size){
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
#ifdef LY_LITTLE_ENDIAN
	LittleToBig32((W_U8*)p_previous_tag_size);
#endif
	return 0;
}

static int Create_ScriptDataObject(W_U8 *data, const char *name, int type, void *value)
{
	int len = 0;
	W_U16 str_len = 0;
	
	if (NULL == data || NULL == name || NULL == value)
	{
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
	
	str_len = strlen(name);
	
	// Big Endian
	data[0] = (str_len >> 8);
	data[1] = (str_len & 0x00FF);
	len += 2;
	
	memcpy(data+len, name, str_len);
	len += str_len;
	
	// set script data type,
	if (FLV_SCRIPTDATA_TYPE_NUMBER == type)
	{
		double double_value = *((double *)value);
		data[len] = FLV_SCRIPTDATA_TYPE_NUMBER;
		len += 1;
		// set script data value
#ifdef LY_LITTLE_ENDIAN
		LittleToBig64((W_U8 *)(&double_value));
#endif
		memcpy(data+len, &double_value, sizeof(double));
		len += sizeof(double);
	}
	else if (FLV_SCRIPTDATA_TYPE_BOOLEAN == type)
	{
		W_U8 bool_value = *((W_U8 *)value);
		data[len] = FLV_SCRIPTDATA_TYPE_BOOLEAN;
		len += 1;
		
		data[len] = bool_value;
		len += sizeof(W_U8);
	}
	else if (FLV_SCRIPTDATA_TYPE_STRING == type)
	{
		char *string_value = (char *)value;
		str_len = strlen(string_value);
		
		data[len] = FLV_SCRIPTDATA_TYPE_STRING;
		len += 1;
		
		data[len] = (str_len>>8);
		data[len+1] = (str_len & 0x00FF);
		len += 2;
		
		memcpy(data+len, string_value, str_len);
		len += str_len;
	}
	
	return len;
}
#define CT_SDB(n, t, v)						{len += Create_ScriptDataObject(p_out+len, n, t, v); scriptdata_meta_tag.ECMAArrayLength++;}
int flv_build_meta_tag(FLV_METADATA meta_data, unsigned int has_audio, unsigned char* p_out)
{
	FLV_SCRIPTDATA_META_TAG scriptdata_meta_tag;
	int len = 0;
	if(NULL == p_out){
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
	memset(&scriptdata_meta_tag, 0, sizeof(FLV_SCRIPTDATA_META_TAG));
	scriptdata_meta_tag.Global.TagType = FLV_TAG_TYPE_SCRIPT;
	scriptdata_meta_tag.Type = FLV_SCRIPTDATA_TYPE_STRING;
	scriptdata_meta_tag.StringLength = FLV_METADATA_FIXED_NAME_LEN;
	memcpy(scriptdata_meta_tag.StringData, FLV_METADATA_FIXED_NAME, FLV_METADATA_FIXED_NAME_LEN);
	scriptdata_meta_tag.DataType = FLV_SCRIPTDATA_TYPE_ECMAARRAY;
	
	len = sizeof(FLV_SCRIPTDATA_META_TAG);
	CT_SDB(FLV_METADATA_DURATION, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.duration);
	CT_SDB(FLV_METADATA_WIDTH, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.width);
	CT_SDB(FLV_METADATA_HEIGHT, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.height);
	CT_SDB(FLV_METADATA_FRAMERATE, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.framerate);
	CT_SDB(FLV_METADATA_VIDEOCODECID, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.videocodecid);
	CT_SDB(FLV_METADATA_VIDEODATARATE, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.videodatarate);
	if(has_audio){
		CT_SDB(FLV_METADATA_AUDIOCODECID, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.audiocodecid);
		CT_SDB(FLV_METADATA_STEREO, FLV_SCRIPTDATA_TYPE_BOOLEAN, &meta_data.stereo);
		//CT_SDB(FLV_METADATA_AUDIOCODECRATE, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.audiodatarate);
		//CT_SDB(FLV_METADATA_AUDIODELAY, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.audiodelay);
		CT_SDB(FLV_METADATA_AUDIOSAMPLERATE, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.audiosamplerate);
		CT_SDB(FLV_METADATA_AUDIOSAMPLESIZE, FLV_SCRIPTDATA_TYPE_NUMBER, &meta_data.audiosamplesize);
		CT_SDB(FLV_METADATA_AUDIOCALL, FLV_SCRIPTDATA_TYPE_BOOLEAN, &meta_data.audiocall);
	}
	
	// add Data Tag End
	p_out[len] = 0x00;
	p_out[len+1] = 0x00;
	p_out[len+2] = 0x09;
	len += 3;
	
	scriptdata_meta_tag.Global.DataSize = len-11;

#ifdef LY_LITTLE_ENDIAN
		LittleToBig32((W_U8 *)(&scriptdata_meta_tag));
		LittleToBig32((W_U8 *)(&scriptdata_meta_tag)+4);
		LittleToBig32((W_U8 *)(&scriptdata_meta_tag)+8);
		//For StringLength
		LittleToBig16((W_U8 *)(&scriptdata_meta_tag.StringLength));
		//For ECMAArrayLength
		LittleToBig32((W_U8 *)(&scriptdata_meta_tag.ECMAArrayLength));
#endif
	memcpy(p_out, &scriptdata_meta_tag, sizeof(scriptdata_meta_tag));
	return len;
}

int flv_build_avc_decoder_cfg(unsigned char* p_sps, int sps_len, unsigned char* p_pps, int pps_len, unsigned char *p_out)
{
	AVCDecoderConfigurationRecord avc_conf;
	int len = 0;
	
	if (NULL == p_out || NULL == p_sps || NULL == p_pps)
	{
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
	
	memset(&avc_conf, 0, sizeof(AVCDecoderConfigurationRecord));
	avc_conf.configurationVersion = 0x01;
	avc_conf.AVCProfileIndication = p_sps[1];
	avc_conf.profile_compatibility = p_sps[2];
	avc_conf.AVCLevelIndication = p_sps[3];
	
	avc_conf.reserved1 = 0x3F;
	avc_conf.lengthSizeMinusOne = 0x03;
	avc_conf.reserved2 = 0x07;
	
	avc_conf.numOfSequenceParameterSets = 0x01;
	avc_conf.sequenceParameterSetLength = sps_len;
	avc_conf.sequenceParameterSetNALUnit = (W_U8*)p_sps;
	
	avc_conf.numOfPictureParameterSets = 0x01;
	avc_conf.pictureParameterSetLength = pps_len;
	avc_conf.pictureParameterSetNALUnit = (W_U8*)p_pps;

#ifdef LY_LITTLE_ENDIAN
	LittleToBig16((W_U8 *)&avc_conf.sequenceParameterSetLength);
	LittleToBig16((W_U8 *)&avc_conf.pictureParameterSetLength);
#endif

	memcpy(p_out, &avc_conf, 8);
	len += 8;
	
	memcpy(p_out+len, avc_conf.sequenceParameterSetNALUnit, sps_len);
	len += sps_len;
	
	
	memcpy(p_out+len, &avc_conf.numOfPictureParameterSets, sizeof(avc_conf.numOfPictureParameterSets));
	len += sizeof(avc_conf.numOfPictureParameterSets);
	
	memcpy(p_out+len, &avc_conf.pictureParameterSetLength, sizeof(avc_conf.pictureParameterSetLength));
	len += sizeof(avc_conf.pictureParameterSetLength);
	
	memcpy(p_out+len, avc_conf.pictureParameterSetNALUnit, pps_len);
	len += pps_len;
	
	return len;
}

int flv_build_video_tag(int AVCPacketType, unsigned int length, unsigned long timestamp, int is_iframe, unsigned int no_nalu_length,unsigned char* p_out)
{
	FLV_VIDEO_TAG* p_video_tag = (FLV_VIDEO_TAG*)p_out;
	if (NULL == p_video_tag)
	{
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}
	
	memset(p_video_tag, 0, sizeof(FLV_VIDEO_TAG));
	
	p_video_tag->Global.TagType = FLV_TAG_TYPE_VIDEO;
	p_video_tag->CodecID = FLV_VIDEO_CODEC_ID_AVC;	//AVC
	p_video_tag->AVCPacketType = AVCPacketType;
	
	if (FLV_VIDEO_AVC_PACKET_TYPE_SEQ_HEADER == AVCPacketType){
		p_video_tag->Global.DataSize = length + sizeof(FLV_VIDEO_TAG) -11 - sizeof(p_video_tag->NALUnitLength);
		p_video_tag->FrameType = FLV_VIDEO_FRAME_TYPE_KEY_FRAME;
		p_video_tag->Global.Timestamp = timestamp;
		p_video_tag->Global.TimestampExtended = timestamp>>24;
	}
	else{
		p_video_tag->Global.DataSize = length + sizeof(FLV_VIDEO_TAG) -11;
		if(no_nalu_length){
			p_video_tag->Global.DataSize -= sizeof(p_video_tag->NALUnitLength);
		}	
		p_video_tag->Global.Timestamp = timestamp;
		p_video_tag->Global.TimestampExtended = timestamp>>24;
		if (is_iframe){
			p_video_tag->FrameType = FLV_VIDEO_FRAME_TYPE_KEY_FRAME;
		}
		else{
			p_video_tag->FrameType = FLV_VIDEO_FRAME_TYPE_INTER_FRAME;
		}
		p_video_tag->NALUnitLength = length;
	}

#ifdef LY_LITTLE_ENDIAN
	//For DataSize, TagType
	LittleToBig32((W_U8 *)p_video_tag);
	//For Timestamp
	LittleToBig32(((W_U8 *)p_video_tag) + 4);
	//For StreamID, FrameType and CodecID 
	LittleToBig32(((W_U8 *)p_video_tag) + 8);
	//For CompositionTime
	LittleToBig32(((W_U8 *)p_video_tag) + 12);
	//For NALUnitLength
	LittleToBig32(((W_U8 *)p_video_tag) + 16);
#endif
	if (FLV_VIDEO_AVC_PACKET_TYPE_SEQ_HEADER == AVCPacketType){
		return (sizeof(FLV_VIDEO_TAG) - sizeof(p_video_tag->NALUnitLength));
	}
	else{
		if(no_nalu_length){
			return (sizeof(FLV_VIDEO_TAG) - sizeof(p_video_tag->NALUnitLength));
		}
		else{
			return sizeof(FLV_VIDEO_TAG);
		}
	}
}


int flv_build_audio_tag(unsigned int length, unsigned long timestamp, int AACPacketType, unsigned char audio_codec_id, unsigned int sound_rate, unsigned char* p_out)
{
	FLV_AUDIO_TAG* p_audio_tag = (FLV_AUDIO_TAG*)p_out;
	if (NULL == p_audio_tag){
		//FLV_DBG("(%s)%d:wrong parameters\n", __FUNCTION__, __LINE__);
		return -1;
	}

	p_audio_tag->Global.TagType = 0x08;
	p_audio_tag->Global.DataSize = length+1;
	p_audio_tag->Global.Timestamp = timestamp;
	p_audio_tag->Global.TimestampExtended = timestamp>>24;
	p_audio_tag->StreamID = 0x00;
	p_audio_tag->SoundFormat = audio_codec_id;
	if(audio_codec_id == FLV_AUDIO_CODEC_ID_AAC){
		p_audio_tag->Global.DataSize += 1;
		p_audio_tag->AACPacketType = AACPacketType;
		p_audio_tag->SoundType = 0x01;
		p_audio_tag->SoundRate = 0x03;
	}
	else{
		p_audio_tag->SoundType = 0x00;
		switch(sound_rate){
			case FLV_AUDIO_SOUND_RATE_5_5KHZ:
				p_audio_tag->SoundRate = 0x00;
			break;
			case FLV_AUDIO_SOUND_RATE_11KHZ:
				p_audio_tag->SoundRate = 0x01;
			break;
			case FLV_AUDIO_SOUND_RATE_22KHZ:
				p_audio_tag->SoundRate = 0x02;
			break;
			case FLV_AUDIO_SOUND_RATE_44KHZ:
				p_audio_tag->SoundRate = 0x03;
			break;
			default:
				p_audio_tag->SoundRate = 0x03;
			break;
		}
	}
	
	p_audio_tag->SoundSize = 0x01;
#ifdef LY_LITTLE_ENDIAN
	// Change Byte sequence to network sequence
	LittleToBig32((W_U8 *)p_audio_tag);
	LittleToBig32(((W_U8 *)p_audio_tag) + 4);
	LittleToBig32(((W_U8 *)p_audio_tag) + 8);
#endif

	if(audio_codec_id != FLV_AUDIO_CODEC_ID_AAC){
		return (sizeof(FLV_AUDIO_TAG) - 1);
	}

	//dump_hex("FLV VIDEO TAG", (uint8_t *)p_video_tag, video_tag_len);
	return sizeof(FLV_AUDIO_TAG);
	
}

