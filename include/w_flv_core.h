/**
* @file			w_flv_core.h
* @brief		万店掌flv核心头文件
* @details 	    详细描述
* @author		HuangGang
* @date			2018/04/20
* @version		V1.0
* @par			Copyright (c):
				2014-2018 Suzhou Wandianzhang Network Technology Co., Ltd.
				All rights reserved
* @par 			History:        
*   			版本|作者|日期|描述
				--|--|--|--|
				V1.0|HuangGang|2018/04/25|初始发布
*/


#ifndef _W_FLV_CORE_H_
#define _W_FLV_CORE_H_


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */
#include "w_type.h"

#define LY_LITTLE_ENDIAN
//Current just support H264 and AAC


/*
** Reference:video file format spec V10.1, Annex E: The FLV File Format
** FLV File Format:
**    1. The FLV Header
**    2. The FLV File Body
** 		 3. PreviousTagSize0					// Always 0
**       4. FLV TAG					
**		   	[4.1: SCRIPT DATA TAG(SCRIPTDATAOBJECT)]
* 			4.2: VIDEO TAG / AUDIO TAG
** 		 5. PreviousTagSize1					// Size of previous tag, including its header, in bytes. For FLV version 1, this value is 11 plus the DataSizeof the previous tag.
** 		 6. FLVTAG
**		 ...
** 		 PreviousTagSizeN-1					// Size of second-to-last tag, including its header, in bytes.
*/


typedef enum E_FLV_SCRIPTDATA_TYPE
{
	FLV_SCRIPTDATA_TYPE_NUMBER=0,
	FLV_SCRIPTDATA_TYPE_BOOLEAN=1,
	FLV_SCRIPTDATA_TYPE_STRING=2,
	FLV_SCRIPTDATA_TYPE_ECMAARRAY=8,
}FLV_SCRIPTDATA_TYPE;

typedef enum E_FLV_TAG_TYPE
{
	FLV_TAG_TYPE_AUDIO=8,
	FLV_TAG_TYPE_VIDEO=9,
	FLV_TAG_TYPE_SCRIPT=18,
}FLV_TAG_TYPE;

typedef enum E_FLV_VIDEO_CODEC_ID
{
	FLV_VIDEO_CODEC_ID_AVC=7,
}FLV_VIDEO_CODEC_ID;


typedef enum E_FLV_AUDIO_CODEC_ID
{
	FLV_AUDIO_CODEC_ID_AAC=10,
	FLV_AUDIO_CODEC_ID_ADPCM=1,
	FLV_AUDIO_CODEC_ID_G711A=7,
	FLV_AUDIO_CODEC_ID_G711U=8,
}FLV_AUDIO_CODEC_ID;


typedef enum E_FLV_AUDIO_SOUND_RATE
{
	FLV_AUDIO_SOUND_RATE_5_5KHZ=5500,
	FLV_AUDIO_SOUND_RATE_11KHZ=11000,
	FLV_AUDIO_SOUND_RATE_22KHZ=22000,
	FLV_AUDIO_SOUND_RATE_44KHZ=440000,
}FLV_AUDIO_SOUND_RATE;

typedef enum E_FLV_VIDEO_FRAME_TYPE
{
	FLV_VIDEO_FRAME_TYPE_KEY_FRAME=1,
	FLV_VIDEO_FRAME_TYPE_INTER_FRAME=2,
}FLV_VIDEO_FRAME_TYPE;

typedef enum E_FLV_VIDEO_AVC_PACKET_TYPE
{
	FLV_VIDEO_AVC_PACKET_TYPE_SEQ_HEADER=0,
	FLV_VIDEO_AVC_PACKET_TYPE_NALU=1,
	FLV_VIDEO_AVC_PACKET_TYPE_SEQ_END=2,
}FLV_VIDEO_AVC_PACKET_TYPE;

typedef enum E_FLV_HEADER_SIGNATURE
{
	FLV_HEADER_SIGNATURE_F=0x46,
	FLV_HEADER_SIGNATURE_L=0x4C,
	FLV_HEADER_SIGNATURE_V=0x56,
}FLV_HEADER_SIGNATURE;

#define FLV_METADATA_FIXED_NAME_LEN			10
#define FLV_METADATA_FIXED_NAME				"onMetaData"
#define FLV_METADATA_DURATION				"duration"
#define FLV_METADATA_WIDTH					"width"
#define FLV_METADATA_HEIGHT					"height"
#define FLV_METADATA_FRAMERATE				"framerate"
#define FLV_METADATA_VIDEOCODECID			"videocodecid"
#define FLV_METADATA_VIDEODATARATE			"videodatarate"
#define FLV_METADATA_AUDIOCODECID			"audiocodecid"
#define FLV_METADATA_STEREO					"stereo"
#define FLV_METADATA_AUDIOCODECRATE			"audiodatarate"
#define FLV_METADATA_AUDIODELAY				"audiodelay"
#define FLV_METADATA_AUDIOSAMPLERATE		"audiosamplerate"
#define FLV_METADATA_AUDIOSAMPLESIZE		"audiosamplesize"
#define FLV_METADATA_AUDIOCALL				"audiocall"

#define FLV_VERSION							1
//Reference the ISO_14996-15 5.2.4.1
typedef struct S_AVCDecoderConfigurationRecord
{
	W_U8		configurationVersion;
	W_U8		AVCProfileIndication;
	W_U8		profile_compatibility;
	W_U8		AVCLevelIndication;
#ifdef LY_LITTLE_ENDIAN
	W_U8 	lengthSizeMinusOne:2;
	W_U8		reserved1:6;
	W_U8  	numOfSequenceParameterSets:5;	// Here should be 1, cause we suppose just one SPS and PPS
	W_U8		reserved2:3;
#else
	W_U8 	reserved1:6;
	W_U8 	lengthSizeMinusOne:2;
	W_U8 	reserved2:3;
	W_U8 	numOfSequenceParameterSets:5;	// Here should be 1, cause we suppose just one SPS and PPS
#endif
	W_U16	sequenceParameterSetLength;
	W_U8*	sequenceParameterSetNALUnit;
	W_U8		numOfPictureParameterSets;		// Here should be 1, cause we suppose just one SPS and PPS		
	W_U16	pictureParameterSetLength;					
	W_U8*	pictureParameterSetNALUnit;			
} __attribute__((packed)) AVCDecoderConfigurationRecord;

typedef struct S_FLV_HEADER
{
	W_U8 	Signature1;						// Signature byte always 'F' (0x46)
	W_U8 	Signature2;						// Signature byte always 'L' (0x4C)
	W_U8 	Signature3;						// Signature byte always 'V' (0x56)
	W_U8 	Version;						// File version (for example, 0x01 for FLV version1)
#ifdef LY_LITTLE_ENDIAN
	W_U8 	TypeFlagsVideo:1;				// 1 = Video tags are present
	W_U8 	TypeFlagsReserved2:1;			// Shall be 0
	W_U8 	TypeFlagsAudio:1;				// 1 = Audio tags are present
	W_U8 	TypeFlagsReserved1:5;			// Shall be 0
#else
	W_U8 	TypeFlagsReserved1:5;			// Shall be 0
	W_U8 	TypeFlagsAudio:1;				// 1 = Audio tags are present
	W_U8 	TypeFlagsReserved2:1;			// Shall be 0
	W_U8 	TypeFlagsVideo:1;				// 1 = Video tags are present
#endif
	W_U32	DataOffset;						// The length of this header in bytes
											// The DataOffset field usually has a value of 9 for FLV version 1. 
											// This field is present to accommodate larger headers in future versions.
} __attribute__((packed)) FLV_HEADER;

typedef struct S_FLV_TAG_GLOBAL
{
#ifdef LY_LITTLE_ENDIAN
	W_U32	DataSize:24;
	W_U32	TagType:5;
	W_U32	Filter:1;
	W_U32	Reserved:2;	
	W_U32	TimestampExtended:8;
	W_U32	Timestamp:24;
#else
	W_U32	Reserved:2;						// Reserved for FMS, should be 0
	W_U32	Filter:1;						// Indicates if packets are filtered.
											// 0 = No pre-processing required.
											// 1 = Pre-processing (such as decryption) of the packet is required before it can be rendered.
											// Shall be 0 in unencrypted files, and 1 for encrypted tags.
	W_U32	TagType:5;						// 8 = audio, 9 = video, 18 = script data
	W_U32	DataSize:24;					// Length of the message. Number of bytes after StreamID to end of tag (Equal to length of the tag –11)										
	W_U32	Timestamp:24;					// Time in milliseconds at which the data in this tag applies. 
											// This value is relative to the first tag in the FLV file, which always has a timestamp of 0. 		
	W_U32	TimestampExtended:8;			// Extension of the Timestamp field to form a SI32 value. 
											// This field represents the upper 8 bits, while the previous Timestamp field represents the lower 24 bits of the time in milliseconds. 
	//W_U32	StreamID:24;						// Always 0, move this item to the specific tag, like script data/video/audio tag
#endif
}__attribute__((packed))FLV_TAG_GLOBAL;

typedef struct S_FLV_METADATA
{
	W_DOUBLE				duration;			// Total duration of the file in seconds
	W_DOUBLE				width;				// Width of the video in pixels
	W_DOUBLE				height;				// Height of the video in pixels
	W_DOUBLE				framerate;			// Number of frames per second;
	W_DOUBLE				videocodecid;  		// Video codec ID used in the file
	W_DOUBLE				videodatarate;		// Video bit rate in kilobits per second
	W_DOUBLE				audiocodecid;		// Audio codec ID used in the file (see E.4.2.1for available SoundFormat values)
	W_U8					stereo;
	W_DOUBLE				audiodatarate;		// Audio bit rate in kilobits per second
	W_DOUBLE				audiodelay;			// Delay introduced by the audio codec in seconds
	W_DOUBLE				audiosamplerate;	// Frequency at which the audio stream is replayed
	W_DOUBLE				audiosamplesize;	// Number Resolution of a single audio sample
	W_U8					audiocall;			// Audio Call Support[ovopark]
}__attribute__((packed))FLV_METADATA;

typedef struct S_FLV_SCRIPTDATA_META_TAG
{
	FLV_TAG_GLOBAL		Global;
#ifdef LY_LITTLE_ENDIAN
	W_U32				Type:8;
	W_U32				StreamID:24;
#else

	W_U32				StreamID:24;
	W_U32				Type:8;				// Here always be 2, "string" for the name "onMetadata"
#endif
	W_U16				StringLength;		// Here always be 10 for "onMetadata"
	W_U8					StringData[FLV_METADATA_FIXED_NAME_LEN]; // Here always be "onMetadata"
	W_U8					DataType;			// Here always be 8, ECMA array
	W_U32				ECMAArrayLength;
}__attribute__((packed))FLV_SCRIPTDATA_META_TAG;

typedef struct S_FLV_VIDEO_TAG
{
	FLV_TAG_GLOBAL	Global;
#ifdef LY_LITTLE_ENDIAN
	W_U32				CodecID:4;
	W_U32				FrameType:4;
	W_U32				StreamID:24;
	W_U32				CompositionTime:24;
	W_U32				AVCPacketType:8;
#else
	W_U32				StreamID:24;
	W_U32				FrameType:4;		// Type of video frame. The following values are defined:
											// 1 = key frame (for AVC, a seekable frame)
											// 2 = inter frame (for AVC, a non-seekable frame)
											// 3 = disposable inter frame (H.263 only)
											// 4 = generated key frame (reserved for server use only)
											// 5 = video info/command frame 
	W_U32				CodecID:4;			// Codec Identifier. The following values are defined:
											// 2 = Sorenson H.263
											// 3 = Screen video
											// 4 = On2 VP6
											// 5 = On2 VP6 with alpha channel
											// 6 = Screen video version 2
											// 7 = AVC
	W_U32				AVCPacketType:8;	// The following values are defined:
											// 0 = AVC sequence header
											// 1 = AVC NALU
											// 2 = AVC end of sequence (lower level NALU sequence ender is not required or supported)
	W_U32				CompositionTime:24; // IF AVCPacketType == 1 Composition time offset ELSE 0
											// See ISO 14496-12, 8.15.3 for an explanation of composition times. The offset in an FLV file is always in milliseconds.
#endif
	W_U32				NALUnitLength;		
}__attribute__((packed))FLV_VIDEO_TAG;


typedef struct S_FLV_AUDIO_TAG
{
	FLV_TAG_GLOBAL	Global;
#ifdef LY_LITTLE_ENDIAN	
	W_U32 SoundType:1;						// 0 = sndMono, 1 = sndStereo
	W_U32 SoundSize:1;						// 0 = snd8Bit, 1 = snd16Bit
	W_U32 SoundRate:2;						// 0 = 5.5-kHz, 1 = 11-kHz, 2 = 22-kHz, 3 = 44-kHz
	W_U32 SoundFormat:4; 					// 3 = Linear PCM, little endian, 10 = AAC, ..
	W_U32 StreamID:24;						// Always 0
#else

	W_U32 StreamID:24;
	W_U32 SoundFormat:4; 
	W_U32 SoundRate:2;
	W_U32 SoundSize:1;
	W_U32 SoundType:1;
#endif
		/* 
	**   Audio data
	** 1. for AAC: format is 1Byte(AAC Data Type) + AAC framedata
	**      1.1: AAC_Data_type=0, AAC data should be AudioSpecificConfig(ISO/IEC 14496-3)
	**      1.2: AAC_Data_type=0, sound data
	** 2. for other: audio raw data.
	*/
	W_U8 AACPacketType;	// 0-AAC sequence header, 1-AAC raw
	
}__attribute__((packed)) FLV_AUDIO_TAG;


int flv_build_header(int has_video, int has_audio, unsigned char* p_out);
int flv_build_previous_tag_size(W_U32* p_previous_tag_size);
int flv_build_meta_tag(FLV_METADATA meta_data, unsigned int has_audio, unsigned char* p_out);
int flv_build_avc_decoder_cfg(unsigned char* p_sps, int sps_len, unsigned char* p_pps, int pps_len, unsigned char *p_out);
int flv_build_video_tag(int AVCPacketType, unsigned int length, unsigned long timestamp, int is_iframe, unsigned int no_nalu_length,unsigned char* p_out);
int flv_build_audio_tag(unsigned int length, unsigned long timestamp, int AACPacketType, unsigned char audio_codec_id, unsigned int sound_rate, unsigned char* p_out);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_FLV_H_ */

