//
// Created by gabri on 7/13/2025.
//

#include "Receving.h"

#include "Ticketing//TicketNum.h"
#include "Coms.h"
#include "Errors.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "Herkulex/Herkulex.h"
#include "Adaptability/UnPacker.h"
#include "Global/Binder.h"


#define HX_UART_NUM UART_NUM_2

[[noreturn]] void receiving(void *pvParameters){



    RollINIT(&TicketTape);

    TicketTapeMutex = xSemaphoreCreateMutex();


    //setup massage buffer
    //uint8_t data[COMS_SIZE];


    (void)BinderInit();
    (void)UnpackerInit();



//setting up conversation
    // static Context Basic[]={//has max size see Receving.h
    //         /*{"ReqTicket",9,ReqTicket,NULL,0},*/
    //         {"FormatTicket",12,FormatTicket,NULL,0},
    //         {"LoadTicket",10,LoadTicket,NULL,0},
    //         {"PunchTicket",11,PunchTicket,NULL,0},
    //         {"CloseTicket",11,CloseTicket,NULL,0},
    //         {"TicketInfo",10,TicketInfo,NULL,0},
    //         {"GetHealth",9,GetHealth,NULL,0},
    //         {"Bridge",6,Bridge,NULL,0},
    //         {"Validate",8,Validate,NULL,0}
    // };



    // Context *CurrentConext[PIDNUM];
    // CurrentConext[0]=Basic;

    //receiving buffer to hold partial messages - 256 as works well with seral
    uint8_t rx_buffer[256];

    // LATENCY FIX 3: variable-length frames
    // '\a' | VPID | Stream | LenLo | LenHi | data[Len] | CRC8
    static uint8_t frame[FRAME_HEADER_BYTES + COMS_SIZE]; // VPID, Stream, Len(2), data
    static uint8_t payload[COMS_SIZE];                    // zero-padded data handed to handlers
    size_t frame_pos = 0;
    size_t data_len = 0;

    //if we are looking for the delimiter
    bool syncing = true;



    while (true) {
        int len = uart_read_bytes(UART_NUM, rx_buffer, sizeof(rx_buffer), pdMS_TO_TICKS(20));
        if (len > 0) { //Check if there was something to receive

            for (int i = 0; i < len; i++) { //Check each byte in message for delimiter
                uint8_t byte = rx_buffer[i];


                // Look for delimiter
                if (syncing) {
                    if (byte == '\a') {
                        frame_pos = 0;
                        data_len = 0;
                        syncing = false;
                    }
                    continue;
                }

                // Header: VPID, Stream, LenLo, LenHi
                if (frame_pos < FRAME_HEADER_BYTES) {
                    frame[frame_pos++] = byte;
                    if (frame_pos == FRAME_HEADER_BYTES) {
                        data_len = (size_t)frame[2] | ((size_t)frame[3] << 8);
                        if (data_len > COMS_SIZE) {
                            syncing = true; // bad length: drop and resync
                        }
                    }
                    continue;
                }

                // Data
                if (frame_pos < FRAME_HEADER_BYTES + data_len) {
                    frame[frame_pos++] = byte;
                    continue;
                }

                // This byte is the CRC: only run the command if the frame checks out
                if (byte == Crc8(frame, frame_pos)) {
                    (void) memset(payload, 0, sizeof(payload));
                    (void) memcpy(payload, &frame[FRAME_HEADER_BYTES], data_len);
                    ProcessRequest(frame[0],*Conversation[frame[0]],payload);
                }
                syncing = true; // look for next frame
            }
        }

        esp_task_wdt_reset();
        //taskYIELD();
    }


}

//Helppers
//------------------------------------------------------------------------



int ProcessRequest(unsigned char VPID ,Context Commands[],const uint8_t buffer[]) {
    int i=0;
    int found=0;
    int error=0;

    //(void) PrintfToPI(DebugQueue,0,"ProcessRequest:%s",buffer);
    while (i < ConversationLength && !found){
        if (0==strncmp((char*)buffer,Commands[i].Name,Commands[i].depth)) {
            error=Commands[i].function(VPID,SkipFoward((char*)buffer,Commands[i].depth));
            found=1;
        }else{
        //    PrintfToPI(DebugQueue, VPID,"Command |%.*s| not found",ContextWordSize,buffer);
        }
        i++;
    }
    if (!found) {return URCHIN_ERROR_CommandNotFound;}
    return error;

}


const char* SkipFoward(const char buffer[],unsigned int distance) {
    return &buffer[distance];
}
