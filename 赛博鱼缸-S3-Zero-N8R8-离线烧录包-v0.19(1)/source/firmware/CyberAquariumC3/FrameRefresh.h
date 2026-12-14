#pragma once
// No second framebuffer: static art stays on the LCD until explicitly invalidated.
class FrameRefresh {
 public:
  void invalidate(){dirty=true;}
  bool needed(bool animated)const{return animated||dirty;}
  void rendered(){dirty=false;}
 private:
  bool dirty=true;
};
