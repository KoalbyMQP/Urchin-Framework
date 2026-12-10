//
// Created by gabri on 3/23/2025.
//

#include "Coms.h"
#include "Shipping.h"
#include <hal/uart_types.h>
#include "Global/Errors.h"
#include "Global/GLOBAL.h"
#include "MSGQueue.h"

// cppcheck-suppress unusedFunction
int PackfToPI(QueueHandle_t MsgQueue, const uint8_t VPID,const char buff[], size_t buff_size){
#ifndef DEBUG
  // Without DEBUG nothing drains DebugQueue (see Shipping.c), so drop debug
  // messages here instead of letting them fill the queue and block callers.
  if (MsgQueue == DebugQueue) {return Success;}
#endif
  if (buff_size > COMS_SIZE){return COMS_SIZE - buff_size;} //Check against the size of the message buffer with size of COMS_SIZE
  MSG block = {0};
  block.VPID=VPID;
  block.size =(uint16_t)buff_size;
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
