#pragma once
#include "Aquarium.h"
#include <cstdio>
#include <cstring>

// All geometry comes from real glyphs and primitives; the same function is
// exercised by a host-side pixel renderer to preview the firmware scene.
template<class Canvas>
void drawSymbolText(Canvas &canvas, int x, int y, const char *text,
                    uint16_t color, int scale = 1) {
  while (*text) {
    canvas.drawChar(x, y, static_cast<unsigned char>(*text++), color, 0, scale);
    x += 6 * scale;
  }
}

template<class Canvas>
void drawSymbolReefFloor(Canvas &canvas) {
  struct Pebble { int x, y, width, height; uint16_t color; };
  constexpr Pebble pebbles[] = {
    {13,207,9,3,0x420C}, {49,205,13,4,0x42AC}, {72,209,7,2,0x53AC},
    {109,207,12,3,0x320D}, {143,210,6,2,0x5251},
    {183,208,15,4,0x42CC}, {202,205,7,2,0x39AC}
  };
  for (const auto &rock : pebbles) {
    const int shoulder = rock.x + rock.width / 3;
    const int crest = rock.y - rock.height;
    const int end = rock.x + rock.width;
    canvas.drawLine(rock.x, rock.y, shoulder, crest, rock.color);
    canvas.drawLine(shoulder, crest, end - 2, crest + 1, rock.color);
    canvas.drawLine(end - 2, crest + 1, end, rock.y, rock.color);
    canvas.drawLine(rock.x + 1, rock.y, end - 1, rock.y, 0x2107);
    canvas.drawPixel(shoulder + 1, crest, 0x7410);
  }

  // Small silhouettes frame the open swimming area.
  constexpr uint16_t coral = 0xAB17;
  canvas.drawLine(59,204,58,190,coral);
  canvas.drawLine(58,197,52,192,coral);
  canvas.drawLine(52,192,50,186,coral);
  canvas.drawLine(58,195,63,188,coral);
  canvas.drawLine(63,188,62,184,coral);
  canvas.drawLine(63,188,67,185,coral);
  constexpr uint16_t violet = 0x72F3;
  canvas.drawLine(151,206,154,196,violet);
  canvas.drawLine(154,196,153,190,violet);
  canvas.drawLine(153,200,148,196,violet);
  canvas.drawLine(154,196,159,192,violet);
  for (int i=0; i<7; ++i) {
    const int x=25+i*26+((i*11)%9), y=212-i%3;
    canvas.drawPixel(x,y,0x420C);
    canvas.drawPixel(x+4,y-2,0x31C9);
  }
}

template<class Canvas>
void renderSymbolScene(Canvas &canvas, const Aquarium &world) {
  constexpr uint16_t cyan = 0x47FF;
  constexpr uint16_t pink = 0xFCB7;
  constexpr uint16_t green = 0x5F6D;
  constexpr uint16_t bubbleBlue = 0x34D7;
  canvas.fillScreen(0);
  drawSymbolReefFloor(canvas);

  // Two asymmetrical clusters leave a quiet black center for swimming.
  for (int plant = 0; plant < 4; ++plant) {
    const int baseX = plant < 2 ? 22 + plant*14 : 166 + (plant-2)*15;
    const int height = 18 + plant%3*6;
    int previousX = baseX, previousY = 205;
    for (int segment = 1; segment <= 5; ++segment) {
      const int y = 205 - segment*height/5;
      const int x = baseX + static_cast<int>(std::sin(world.time*1.4f + plant + segment*.65f)*segment);
      canvas.drawLine(previousX, previousY, x, y, green);
      if (segment==2 || segment==4) {
        const int side = (plant+segment)%2 ? 1 : -1;
        canvas.drawLine(x,y,x+side*5,y-5,green);
      }
      previousX=x; previousY=y;
    }
  }
  for (int index=0; index<Aquarium::kBubbleCount; ++index) {
    const auto &bubble=world.bubbles[index];
    // Keep the upper area quiet and avoid clipping newly spawned bubbles.
    if (bubble.y < 35 || bubble.y > 212) continue;
    const int x=static_cast<int>(bubble.x + std::sin(world.time+bubble.y*.04f)*2);
    const int y=static_cast<int>(bubble.y);
    if (index%3==0) {
      canvas.drawPixel(x,y,cyan);
    } else {
      const int radius = std::min(index%4==1 ? 3 : 2, 214-y);
      canvas.drawCircle(x,y,radius,index%4==1 ? 0x4B75 : bubbleBlue);
      canvas.drawPixel(x-1,y-radius,0x7EDF);
    }
  }
  for (const auto &food : world.food) if (food.active && food.y >= 33)
    drawSymbolText(canvas, static_cast<int>(food.x)-2, static_cast<int>(food.y)-3, ".", 0xFFE0);

  for (int index=0; index<world.fishCount(); ++index) {
    const auto &fish=world.fish[index];
    const int scale=index==1 ? 2 : 1;
    const int sway=static_cast<int>(std::sin(world.time*3+fish.phase)*1.5f);
    const bool tailOpen=std::sin(world.time*7+fish.phase)>0;
    constexpr uint16_t colors[] = {pink,cyan,0xFDD1,0xBE1F,pink};
    const char *shape;
    if (index==2) {
      shape=fish.right ? (tailOpen ? "><=o>" : "~<=o>") : (tailOpen ? "<o=><" : "<o=>~");
    } else if (index==3) {
      shape=fish.right ? (tailOpen ? "{~~:o>" : "~--:o>") : (tailOpen ? "<o:~~}" : "<o:--~");
    } else {
      shape=fish.right ? (tailOpen ? "><(((o>" : "--(((o>") : (tailOpen ? "<o)))><" : "<o)))--");
    }
    const int width=static_cast<int>(std::strlen(shape))*6*scale;
    const int x=static_cast<int>(fish.x)-width/2, y=static_cast<int>(fish.y)-4*scale+sway;
    if (index==2) {
      const int finX=x+(fish.right ? 10 : 9);
      drawSymbolText(canvas,finX,y-6,"/\\",0xDBAF);
      drawSymbolText(canvas,finX,y+6,"\\/",0xB329);
    }
    drawSymbolText(canvas,x,y,shape,colors[index],scale);
    if (fish.chew>0) {
      const int mouth=static_cast<int>(fish.x)+(fish.right?1:-1)*(width/2+3);
      canvas.drawCircle(mouth,static_cast<int>(fish.y)+sway,2,0xFFE0);
    }
  }
}
