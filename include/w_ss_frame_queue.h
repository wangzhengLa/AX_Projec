#ifndef __W_SS_FRAME_QUEUE_H__
#define __W_SS_FRAME_QUEUE_H__

#include <memory>

struct w_frame_packet
{
    char *data;
    unsigned int size;
    struct timeval stamp;
    AX_BOOL bIFrame;
    W_S32 chn;
};
using FramePacketPtr = std::shared_ptr<w_frame_packet>;

#endif /*__W_SS_FRAME_QUEUE_H__*/
