#include "w_aaclc.h"
#include <string.h>

int build_acc_specific_config(AACAudioSpecificConfig *cfg, unsigned int object_type, unsigned int samplerate_index, unsigned int channels)
{
	memset(cfg, 0, sizeof(AACAudioSpecificConfig));

	cfg->object_type = object_type;
	cfg->samplerate_index = samplerate_index;
	cfg->channels = channels;
#ifdef LY_LITTLE_ENDIAN	
	LittleToBig16((W_U8 *)cfg);
#endif
	return sizeof(AACAudioSpecificConfig);
}


int build_aac_adts_hdr(ADTS_HDR *hdr, unsigned int frame_length, unsigned int profile, unsigned int rate_idx, unsigned int channels)
{
	unsigned int h_frame_length = frame_length+ADTS_HEADER_SIZE;
	unsigned int num_data_block = frame_length/1024;
	memset(hdr, 0, sizeof(ADTS_HDR));
	/* Sync point over a full byte */
	hdr->data[0] = 0xFF;
	/* Sync point continued over first 4 bits + static 4 bits  (ID, layer, protection)*/
	hdr->data[1] = 0xF1;			//Version 4
    /* Object type over first 2 bits */     
    hdr->data[2] = ((profile & 0xFF) << 6); 
    /* rate index over next 4 bits */     
    hdr->data[2] |= ((rate_idx & 0xFF)<< 2);
    /* channels over last 2 bits */
    hdr->data[2] |= (channels & 0x4) >> 2;    
    /* channels continued over next 2 bits + 4 bits at zero */
    hdr->data[3] = (channels & 0x3) << 6;  

	//hdr->data[3] |= 0x20; 
    /* frame size over last 2 bits */     
    hdr->data[3] |= (h_frame_length & 0x1FFF) >> 11;     
	/* frame size continued over full byte */     
    hdr->data[4] = (h_frame_length & 0x07F8) >> 3;     
    /* frame size continued first 3 bits */     
    hdr->data[5] = (h_frame_length & 0x0007) << 5;     
    /* buffer fullness (0x7FF for VBR) over 5 last bits*/     
    hdr->data[5] |= 0x1F;     
    /* buffer fullness (0x7FF for VBR) continued over 6 first bits + 2 zeros 
       * number of raw data blocks */ 
    hdr->data[6] = 0xFC;// one raw data blocks . 
    hdr->data[6] |= num_data_block & 0x03; //Set raw Data blocks. 

	return 0;
}

