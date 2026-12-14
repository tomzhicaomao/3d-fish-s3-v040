#pragma once
#include <Adafruit_GFX.h>
#include <esp_heap_caps.h>

// Large malloc() requests may otherwise go to PSRAM on S3. This single, hot
// drawing surface is explicitly internal; PSRAM remains available for future art.
class InternalFrame : public GFXcanvas16 {
 public:
  InternalFrame(uint16_t width,uint16_t height):GFXcanvas16(width,height,false){}
  bool begin(uint32_t pixelCapacity){
    if(buffer)return true;
    if(pixelCapacity<uint32_t(WIDTH)*HEIGHT)return false;
    buffer=static_cast<uint16_t *>(heap_caps_calloc(pixelCapacity,sizeof(uint16_t),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    buffer_owned=true;
    return buffer!=nullptr;
  }
};
