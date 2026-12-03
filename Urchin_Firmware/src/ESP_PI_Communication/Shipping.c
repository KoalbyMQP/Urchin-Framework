#include <sys/cdefs.h>
//
// Created by gabri on 3/23/2025.
//
#include "Global//GLOBAL.h"
#include "Shipping.h"
#include "Ticketing/Ticket.h"
#include "Ticketing/TicketNum.h"

#include "ESP_PI_Communication/MSGQueue.h"

//rolint: ignore
QueueHandle_t ExchangeQueue;
//rolint: ignore
QueueHandle_t RecationQueue;
//rolint: ignore
QueueHandle_t DebugQueue;


// cppcheck-suppress unusedFunction
_Noreturn void Shipping(void *pvParameters) {
    //(void) printf("started shipping\n"); //remove later as printf is not thread safe
    //gpio_set_direction((gpio_num_t)CherpPin, GPIO_MODE_OUTPUT);





    //rolint: ignore
    printf("<<StartStart>>");


    //running loop
    while (1) {


        vTaskDelay(100 / portTICK_PERIOD_MS);  // Delay for 0.1 second



        //Handle the Outgoing massage Que
        ThreadMessages();

    }
}



void SendQue(QueueHandle_t Queue, char Stream) {
    MSG received_data_from_queue = {0};
    while(uxQueueMessagesWaiting(Queue)>0){
        if (xQueueReceive(Queue, &received_data_from_queue, portMAX_DELAY)) {
            //int length= strlen((const char *)(data));
            (void) SendMessage(received_data_from_queue.VPID ,Stream, (uint8_t*)&received_data_from_queue.data,received_data_from_queue.len); // LATENCY FIX 3



        }
    }
}


int SendMessage(const uint8_t VPID, const char Stream, const uint8_t buff[], const size_t size) {
    if (size>COMS_SIZE) return -1; // run time assertion : size is too large


    if (strchr("REDFS",Stream)==NULL) return -2; // run time assertion : not a valid stream "REDFS" is a list of chars that are valid streams


    // LATENCY FIX 3: send only the bytes used instead of a padded 1027-byte Box
    // '\a' | VPID | Stream | LenLo | LenHi | data[size] | CRC8
    static uint8_t frame[1 + FRAME_HEADER_BYTES + COMS_SIZE + 1]; // only the Shipping task calls this
    frame[0] = '\a';
    frame[1] = VPID;
    frame[2] = (uint8_t)Stream;
    frame[3] = (uint8_t)(size & 0xFF);
    frame[4] = (uint8_t)((size >> 8) & 0xFF);
    (void) memcpy(&frame[1 + FRAME_HEADER_BYTES], buff, size);
    frame[1 + FRAME_HEADER_BYTES + size] = Crc8(&frame[1], FRAME_HEADER_BYTES + size);
    (void) uart_write_bytes(UART_NUM, (const void*)frame, 1 + FRAME_HEADER_BYTES + size + 1);

    return 0;
}



void ThreadMessages() {
    if (uxQueueMessagesWaiting(ExchangeQueue) > 0) {
        //printf("EXCHANGE\n");
        SendQue(ExchangeQueue,'E');
        //printf("\r\n\r\n");
    }

    if (uxQueueMessagesWaiting(RecationQueue) > 0) {
       // printf("RECATION\n");
        SendQue(RecationQueue,'R');
        //printf("\r\n\r\n");
    }


#ifdef DEBUG
    if (uxQueueMessagesWaiting(DebugQueue) > 0) {
        //printf("DEBUG\n");
        SendQue(DebugQueue,'D');
        //printf("\r\n\r\n");
    }
#endif

}
