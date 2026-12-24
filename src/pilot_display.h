#pragma once
#include <TFT_eSPI.h>
#include "display_tools.h"
#include "pilot_fonts.h"
#include "pilot_canvas.h"
#ifdef MESH_PILOT_ESP32_035
constexpr int PILOT_BACKLIGHT=27;
constexpr const char* PILOT_BOARD="ESP32-035 / ST7796 / 480x320";
#elif defined(MESH_PILOT_FREENOVE_ST7789)
constexpr int PILOT_BACKLIGHT=21;
constexpr const char* PILOT_BOARD="Freenove FNK0103B / ST7789 / 320x240";
#else
constexpr int PILOT_BACKLIGHT=21;
constexpr const char* PILOT_BOARD="E32R28T / ILI9341 / 320x240";
#endif
// The UI retains its tested logical coordinates. The larger board scales
// geometry. Text is rasterised at the panel resolution in bounded bands.
class PilotDisplay:public TFT_eSPI {
  bool outputSuspended=false;
  uint32_t screenClears=0,frameRequests=0;
#ifdef MESH_PILOT_ESP32_035
  display_tools::Coordinates coordinates;
#endif
public:
  void suspendOutput(bool value){outputSuspended=value;}
  bool suspended()const{return outputSuspended;}
  uint32_t clears()const{return screenClears;}
  uint32_t clearRequests()const{return frameRequests;}
  void pushCanvas(PilotCanvas& canvas,int x,int y){
    if(outputSuspended)return;
#ifdef MESH_PILOT_ESP32_035
    display_tools::NativeScope native(coordinates);
#endif
    canvas.native().pushSprite(pilot_fonts::x(x),pilot_fonts::y(y),0,0,pilot_fonts::x(canvas.width()),canvas.nativeHeight());
  }
  void pushLogicalSprite(TFT_eSprite& source,int x,int y){
    if(outputSuspended)return;
#ifdef MESH_PILOT_ESP32_035
    int left=max(0,display_tools::x(x)),right=min(480,display_tools::x(x+source.width()));if(right<=left)return;
    display_tools::NativeScope native(coordinates);
    uint16_t row[480];bool oldSwap=getSwapBytes();setSwapBytes(true);startWrite();
    for(int sy=0;sy<source.height();sy++){
      int top=max(0,display_tools::y(y+sy)),bottom=min(320,display_tools::y(y+sy+1));if(bottom<=top)continue;
      for(int sx=0;sx<source.width();sx++){int a=max(left,display_tools::x(x+sx)),b=min(right,display_tools::x(x+sx+1));if(b<=a)continue;
        uint16_t colour=source.readPixel(sx,sy);for(int px=a;px<b;px++)row[px-left]=colour;}
      for(int py=top;py<bottom;py++)TFT_eSPI::pushImage(left,py,right-left,1,row);
    }
    endWrite();setSwapBytes(oldSwap);
#else
    source.pushSprite(x,y);
#endif
  }
#ifdef MESH_PILOT_ESP32_035
  void fillScreen(uint32_t colour){frameRequests++;if(outputSuspended)return;screenClears++;display_tools::NativeScope native(coordinates);TFT_eSPI::fillScreen(colour);}
  void fillRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour)override{
    if(outputSuspended)return;
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py;
    display_tools::NativeScope native(coordinates);TFT_eSPI::fillRect(px,py,pw,ph,colour);
  }
  void drawRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour){
    if(outputSuspended)return;
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py;
    display_tools::NativeScope native(coordinates);TFT_eSPI::drawRect(px,py,pw,ph,colour);
  }
  void fillRoundRect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t colour){
    if(outputSuspended)return;
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py,pr=coordinates.y(r);
    display_tools::NativeScope native(coordinates);TFT_eSPI::fillRoundRect(px,py,pw,ph,pr,colour);
  }
  void drawFastHLine(int32_t x,int32_t y,int32_t w,uint32_t colour)override{fillRect(x,y,w,1,colour);}
  void drawFastVLine(int32_t x,int32_t y,int32_t h,uint32_t colour)override{fillRect(x,y,1,h,colour);}
  void drawLine(int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t colour){
    if(outputSuspended)return;
    int px0=coordinates.x(x0),py0=coordinates.y(y0),px1=coordinates.x(x1),py1=coordinates.y(y1);
    display_tools::NativeScope native(coordinates);TFT_eSPI::drawLine(px0,py0,px1,py1,colour);
  }
  int16_t textWidth(const String& value,uint8_t font=0){return pilot_fonts::logicalWidth(pilot_fonts::nativeWidth(*this,value,font?font:textfont));}
  int16_t drawString(const String& value,int32_t x,int32_t y,uint8_t font=0){
    if(!font)font=textfont;int width=pilot_fonts::nativeWidth(*this,value,font),height=pilot_fonts::nativeHeight(font);
    if(outputSuspended||width<=0)return pilot_fonts::logicalWidth(width);
    int px=display_tools::x(x),py=display_tools::y(y);uint8_t datum=textdatum;
    if(datum%3==1)px-=width/2;else if(datum%3==2)px-=width;if(datum>=6)py-=height;else if(datum>=3)py-=height/2;
    int padding=getTextPadding();
    TFT_eSprite tile(this);tile.setColorDepth(16);int tileWidth=min(480,max(width,display_tools::x(padding))),band=4;
    while(band>=1&&!tile.createSprite(tileWidth,band))band/=2;
    if(!band)return pilot_fonts::logicalWidth(width); // Next refresh retries allocation.
    display_tools::NativeScope native(coordinates);
    for(int top=0;top<height;top+=band){tile.fillSprite(textbgcolor);pilot_fonts::draw(tile,value,0,-top,font,textcolor,textbgcolor);tile.pushSprite(px,py+top);}
    tile.deleteSprite();return pilot_fonts::logicalWidth(width);
  }
  int16_t drawCentreString(const String& value,int32_t x,int32_t y,uint8_t font){uint8_t saved=textdatum;setTextDatum(TC_DATUM);int16_t width=drawString(value,x,y,font);setTextDatum(saved);return width;}
#else
  void fillScreen(uint32_t colour){frameRequests++;if(!outputSuspended){screenClears++;TFT_eSPI::fillScreen(colour);}}
  void drawFastHLine(int32_t x,int32_t y,int32_t w,uint32_t colour)override{if(!outputSuspended)TFT_eSPI::drawFastHLine(x,y,w,colour);}
  void drawFastVLine(int32_t x,int32_t y,int32_t h,uint32_t colour)override{if(!outputSuspended)TFT_eSPI::drawFastVLine(x,y,h,colour);}
  void fillRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour)override{if(!outputSuspended)TFT_eSPI::fillRect(x,y,w,h,colour);}
  void drawRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour){if(!outputSuspended)TFT_eSPI::drawRect(x,y,w,h,colour);}
  void fillRoundRect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t colour){if(!outputSuspended)TFT_eSPI::fillRoundRect(x,y,w,h,r,colour);}
  void drawLine(int32_t a,int32_t b,int32_t c,int32_t d,uint32_t colour){if(!outputSuspended)TFT_eSPI::drawLine(a,b,c,d,colour);}
  int16_t textWidth(const String& v,uint8_t f=0){return pilot_fonts::nativeWidth(*this,v,f?f:textfont);}
  int16_t drawString(const String& v,int32_t x,int32_t y,uint8_t f=0){
    if(!f)f=textfont;int w=textWidth(v,f),h=pilot_fonts::height(f);if(outputSuspended||w<=0)return w;
    uint8_t datum=textdatum;if(datum%3==1)x-=w/2;else if(datum%3==2)x-=w;if(datum>=6)y-=h;else if(datum>=3)y-=h/2;
    TFT_eSprite tile(this);tile.setColorDepth(16);int band=4;while(band>=1&&!tile.createSprite(min(320,max(w,int(getTextPadding()))),band))band/=2;
    if(!band)return w;for(int top=0;top<h;top+=band){tile.fillSprite(textbgcolor);pilot_fonts::draw(tile,v,0,-top,f,textcolor,textbgcolor);tile.pushSprite(x,y+top);}tile.deleteSprite();return w;
  }
  int16_t drawCentreString(const String& v,int32_t x,int32_t y,uint8_t f){uint8_t saved=textdatum;setTextDatum(TC_DATUM);int16_t w=drawString(v,x,y,f);setTextDatum(saved);return w;}
#endif
};
