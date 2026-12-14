#pragma once
#include <cstring>
#include "BotanicalArt.h"

template<class Canvas>
bool renderBotanicalScene(Canvas &canvas, int index) {
  if (index<0 || index>=botanical::kCount) {
    std::memset(canvas.getBuffer(),0,botanical::kWidth*botanical::kHeight*sizeof(uint16_t));
    return false;
  }
  std::memcpy(canvas.getBuffer(),botanical::kImages[index],
              botanical::kWidth*botanical::kHeight*sizeof(uint16_t));
  return true;
}
