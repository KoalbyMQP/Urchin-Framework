//
// Created by gabri on 3/23/2025.
//

#include "Coms.h"
#include "Shipping.h"
#include <hal/uart_types.h>
#include "Global/Errors.h"
#include "Global/GLOBAL.h"
#include "MSGQueue.h"

// LATENCY FIX 3: CRC-8 (poly 0x07, init 0x00) used to check each frame
uint8_t Crc8(const uint8_t *data, size_t len) {
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

// cppcheck-suppress unusedFunction
int PackfToPI(QueueHandle_t MsgQueue, const uint8_t VPID,const char buff[], size_t buff_size){
#ifndef DEBUG
  // LATENCY FIX 2: without DEBUG nothing drains DebugQueue, so drop debug
  // messages here instead of letting them fill the queue and block callers.
  if (MsgQueue == DebugQueue) {return Success;}
#endif
  if (buff_size > COMS_SIZE){return COMS_SIZE - buff_size;} //Check against the size of the message buffer with size of COMS_SIZE
  MSG block = {0};
  block.VPID=VPID;
  block.len=(uint16_t)buff_size; // LATENCY FIX 3
  memcpy(block.data, buff, buff_size);

  if(pdPASS != xQueueSend(MsgQueue,(const void*)&block,portMAX_DELAY)){ //Add message to Que AND check if it was able to fit on the Que
    return QueFull;
  }
  return Success;
}

// cppcheck-suppress unusedFunction
int PrintfToPI(QueueHandle_t MsgQueue, const uint8_t VPID,const char *format, ...){
    if (!format || MsgQueue == NULL ) {
        return URCHIN_ERROR_BadArgs;
    }


    // Whitelist check: limit what format specifiers are allowed
    if (strstr(format, "%n")) {
        // Dangerous specifier! Refuse to process.
        return URCHIN_ERROR_Malicious;
    }


  char buff[COMS_SIZE];
  int ReturnValue=0;

  //rolint: ignore
  va_list args;

  va_start(args, format);

  vsnprintf(buff,COMS_SIZE,format, args);
  ReturnValue = PackfToPI(MsgQueue,VPID,buff,(strlen(buff)+1));

  va_end(args);
  return ReturnValue;
}
