#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include <ctype.h>
#include "Config.h"

// Explicit Arduino entry points prevent incorrect auto-generated prototypes.
void setup();
void loop();

TFT_eSPI tft;
TFT_eSprite clockSprite(&tft);
WebSocketsClient ws;
Preferences prefs;
constexpr int W=480,H=320, ART=148, AX=310, AY=29, CW=278, CH=86;
constexpr size_t ART_BYTES=ART*ART*2;
constexpr uint16_t GRAY=0x8410, DARK=0x3186;
uint16_t *art=nullptr;
bool artReady=false, expectArt=false, haveArtId=false, linkUp=false, playing=false, hasMedia=false;
uint32_t coverId=0, anchorMs=0, lastPacket=0;
size_t artReceived=0;
uint32_t positionMs=0,durationMs=0;
String song,artist,album;
String oldClock="--:--",newClock="--:--";
uint32_t fadeStart=0,lastFadeFrame=0,lastClockCheck=0,lastProgress=0;
bool fading=false,spriteOK=false;
int lastBar=-1;String lastElapsed,lastTotal;
uint16_t cal[5];
enum Page { MUSIC,MENU,CALC,CLOCK,TIMER,STOPWATCH,SETTINGS };
Page page=MUSIC;
String calcText="0"; double operand=0; char calcOp=0; bool fresh=true;
uint32_t timerSeconds=300,timerAnchor=0;bool timerRunning=false;
uint32_t watchAnchor=0,watchAccum=0;bool watchRunning=false;
int brightness=100;


void drawPage(Page p); void drawMusicInfo();void drawArt();void drawControls();void drawProgress(bool force=false);
String timeText(uint32_t ms){char b[16];snprintf(b,sizeof(b),"%02lu:%02lu",(unsigned long)(ms/60000),(unsigned long)((ms/1000)%60));return String(b);}
uint32_t progressNow(){uint64_t p=positionMs+(playing?(uint32_t)(millis()-anchorMs):0);return durationMs?min(p,(uint64_t)durationMs):0;}
String clipText(String s,int maxWidth,int font){ // TFT built-in fonts are ASCII; preserve simple Latin replacements.
  String out; for(unsigned i=0;i<s.length();i++){uint8_t c=s[i];if(c>=32&&c<127)out+=(char)c;else if((c&0xC0)!=0x80)out+='?';}
  if(tft.textWidth(out,font)<=maxWidth)return out;
  while(out.length()&&tft.textWidth(out+"...",font)>maxWidth)out.remove(out.length()-1);return out+"...";
}
void textAt(const String& s,int x,int y,int font,uint16_t color=TFT_WHITE){tft.setTextDatum(TL_DATUM);tft.setTextColor(color,TFT_BLACK);tft.drawString(s,x,y,font);}
void centered(const String& s,int x,int y,int font,uint16_t color=TFT_WHITE){tft.setTextDatum(MC_DATUM);tft.setTextColor(color,TFT_BLACK);tft.drawString(s,x,y,font);tft.setTextDatum(TL_DATUM);}
String currentClock(){time_t t=time(nullptr);if(t<1700000000)return "--:--";struct tm local;localtime_r(&t,&local);char b[6];strftime(b,sizeof(b),"%H:%M",&local);return String(b);}
void drawDate(){if(page!=MUSIC)return;time_t t=time(nullptr);if(t<1700000000)return;struct tm local;localtime_r(&t,&local);char b[50];strftime(b,sizeof(b),"%A, %d %B",&local);String s(b);s.toUpperCase();tft.fillRect(23,109,273,18,TFT_BLACK);textAt(s,23,109,2,GRAY);}
uint16_t gray(uint8_t v){return tft.color565(v,v,v);}
void renderClock(float f=1.0f){if(page!=MUSIC&&page!=CLOCK)return;int x=page==MUSIC?22:101,y=page==MUSIC?20:100;
  if(!spriteOK){tft.fillRect(x,y,CW,CH,TFT_BLACK);textAt(newClock,x,y,8);return;}
  clockSprite.fillSprite(TFT_BLACK);clockSprite.setTextDatum(MC_DATUM);
  // Use a fixed cell per digit, so unchanged digits do not move or fade.
  const int center[5]={29,83,137,191,245};
  for(int i=0;i<5;i++){char a=oldClock[i],b=newClock[i];uint8_t alpha=255;char c=b;if(a!=b&&f<1){if(f<0.5f){c=a;alpha=(uint8_t)(255*(1-2*f));}else alpha=(uint8_t)(255*(2*f-1));}
    clockSprite.setTextColor(gray(alpha),TFT_BLACK);clockSprite.drawString(String(c),center[i],CH/2,c=='-'?4:8);
  }clockSprite.pushSprite(x,y);
}
void updateClock(){if(millis()-lastClockCheck>=200){lastClockCheck=millis();String s=currentClock();if(s!=newClock){oldClock=newClock;newClock=s;fadeStart=millis();fading=true;drawDate();}}
  if(fading&&millis()-lastFadeFrame>=25){lastFadeFrame=millis();float f=min(1.0f,(millis()-fadeStart)/600.0f);renderClock(f);if(f>=1){fading=false;oldClock=newClock;}}
}
void drawArt(){if(page!=MUSIC)return;if(artReady&&art){tft.setSwapBytes(true);tft.pushImage(AX,AY,ART,ART,art);tft.setSwapBytes(false);}else{tft.fillRect(AX,AY,ART,ART,0x1082);tft.drawRect(AX,AY,ART,ART,DARK);tft.drawCircle(AX+74,AY+74,43,GRAY);tft.drawCircle(AX+74,AY+74,12,GRAY);}}
void drawMusicInfo(){if(page!=MUSIC)return;tft.fillRect(22,139,280,79,TFT_BLACK);textAt("NOW PLAYING",23,140,2,GRAY);textAt(clipText(hasMedia?song:(linkUp?"Open Spotify":"Waiting for PC"),276,4),22,160,4);textAt(clipText(hasMedia?artist:"",276,2),23,192,2,GRAY);}
void triangle(int x,int y,bool right,uint16_t c){if(right)tft.fillTriangle(x-7,y-12,x-7,y+12,x+10,y,c);else tft.fillTriangle(x+7,y-12,x+7,y+12,x-10,y,c);}
void drawControls(){if(page!=MUSIC)return;tft.fillRect(109,259,262,59,TFT_BLACK);tft.fillRect(145,274,3,24,TFT_WHITE);triangle(160,286,false,TFT_WHITE);tft.fillCircle(240,286,24,TFT_WHITE);if(playing){tft.fillRect(232,275,6,22,TFT_BLACK);tft.fillRect(242,275,6,22,TFT_BLACK);}else triangle(240,286,true,TFT_BLACK);triangle(320,286,true,TFT_WHITE);tft.fillRect(332,274,3,24,TFT_WHITE);}
void drawProgress(bool force){if(page!=MUSIC)return;uint32_t pos=progressNow();int width=durationMs?(int)(436ULL*pos/durationMs):0;if(force||width!=lastBar){if(force){tft.fillRect(22,232,436,3,DARK);tft.fillRect(22,232,width,3,TFT_WHITE);}else if(width>lastBar)tft.fillRect(22+lastBar,232,width-lastBar,3,TFT_WHITE);else tft.fillRect(22+width,232,lastBar-width,3,DARK);lastBar=width;}
  String a=durationMs?timeText(pos):"--:--",b=durationMs?timeText(durationMs):"--:--";if(force||a!=lastElapsed){tft.fillRect(22,242,80,18,TFT_BLACK);textAt(a,22,242,2,GRAY);lastElapsed=a;}if(force||b!=lastTotal){tft.fillRect(378,242,80,18,TFT_BLACK);tft.setTextDatum(TR_DATUM);tft.setTextColor(GRAY,TFT_BLACK);tft.drawString(b,458,242,2);tft.setTextDatum(TL_DATUM);lastTotal=b;}}
void clearMedia(){hasMedia=false;playing=false;durationMs=positionMs=0;artReady=false;haveArtId=false;expectArt=false;drawMusicInfo();drawArt();drawControls();drawProgress(true);}
void socketEvent(WStype_t type,uint8_t* payload,size_t length){
  if(type==WStype_CONNECTED){linkUp=true;lastPacket=millis();haveArtId=false;drawMusicInfo();return;}
  if(type==WStype_DISCONNECTED){linkUp=false;clearMedia();return;}
  if(type==WStype_TEXT){JsonDocument doc;if(deserializeJson(doc,payload,length))return;if(strcmp(doc["type"]|"","status"))return;lastPacket=millis();JsonObject m=doc["media"];bool conn=m["connected"]|false;String ns=m["title"]|"",na=m["artist"]|"",nal=m["album"]|"";bool np=m["playing"]|false;
    bool info=conn!=hasMedia||ns!=song||na!=artist;bool controls=np!=playing;hasMedia=conn;song=ns;artist=na;album=nal;playing=np;positionMs=m["position_ms"]|0UL;durationMs=m["duration_ms"]|0UL;anchorMs=millis();
    uint32_t id=m["cover_id"]|0UL;bool available=m["has_cover"]|false;if(!haveArtId||id!=coverId){haveArtId=true;coverId=id;expectArt=available&&art;artReceived=0;artReady=false;drawArt();}if(!available&&artReady){artReady=false;drawArt();}
    time_t ep=doc["epoch"]|0UL;time_t now=time(nullptr);if(ep>1700000000&&llabs((long long)now-ep)>2){timeval tv={ep,0};settimeofday(&tv,nullptr);}
    if(info)drawMusicInfo();if(controls)drawControls();drawProgress();return;
  }
  if(type==WStype_BIN&&expectArt&&length>=4){uint32_t off=payload[0]|(uint32_t(payload[1])<<8)|(uint32_t(payload[2])<<16)|(uint32_t(payload[3])<<24);size_t len=length-4;if(off!=artReceived||off>ART_BYTES||len>ART_BYTES-off){expectArt=false;return;}memcpy((uint8_t*)art+off,payload+4,len);artReceived+=len;if(artReceived==ART_BYTES){artReady=true;expectArt=false;drawArt();}}
}
void header(const char* label){textAt("<",18,14,4);textAt(label,58,14,4);tft.drawFastHLine(20,47,440,DARK);}
const char* appNames[]={"Music","Calculator","Clock","Timer","Stopwatch","Settings"};
const Page appPages[]={MUSIC,CALC,CLOCK,TIMER,STOPWATCH,SETTINGS};
void drawCalc(){tft.fillRect(18,52,444,52,TFT_BLACK);tft.setTextDatum(TR_DATUM);tft.setTextColor(TFT_WHITE,TFT_BLACK);tft.drawString(calcText,454,64,4);tft.setTextDatum(TL_DATUM);const char* keys[]={"7","8","9","/","4","5","6","*","1","2","3","-","C","0",".","+","=","DEL"};for(int i=0;i<18;i++){int x=20+(i%4)*110,y=108+(i/4)*41;int ww=i>=16?105:105;tft.drawRect(x,y,ww,38,DARK);centered(keys[i],x+ww/2,y+19,4);}}
void drawTimer(){uint32_t rem=timerSeconds;if(timerRunning){uint32_t d=(millis()-timerAnchor)/1000;rem=d>=timerSeconds?0:timerSeconds-d;}tft.fillRect(90,70,300,90,TFT_BLACK);centered(timeText(rem*1000),240,115,8);tft.drawRect(30,190,120,48,DARK);centered("- 1 min",90,214,2);tft.drawRect(180,190,120,48,DARK);centered(timerRunning?"PAUSE":"START",240,214,2);tft.drawRect(330,190,120,48,DARK);centered("+ 1 min",390,214,2);centered("RESET",240,280,4);}
uint32_t watchElapsed(){return watchAccum+(watchRunning?millis()-watchAnchor:0);}
void drawStopwatch(){tft.fillRect(60,65,360,100,TFT_BLACK);centered(timeText(watchElapsed()),240,115,8);tft.fillRect(30,190,420,55,TFT_BLACK);tft.drawRect(30,190,200,48,DARK);centered(watchRunning?"PAUSE":"START",130,214,4);tft.drawRect(250,190,200,48,DARK);centered("RESET",350,214,4);}
void drawPage(Page p){page=p;tft.fillScreen(TFT_BLACK);if(p==MUSIC){renderClock();drawDate();drawMusicInfo();drawArt();drawProgress(true);drawControls();return;}if(p==CLOCK){renderClock();return;}header(p==MENU?"Applications":p==CALC?"Calculator":p==TIMER?"Timer":p==STOPWATCH?"Stopwatch":"Settings");if(p==MENU){for(int i=0;i<6;i++){int x=20+(i%3)*150,y=65+(i/3)*120;tft.drawRoundRect(x,y,140,105,5,DARK);centered(appNames[i],x+70,y+52,4);}}else if(p==CALC)drawCalc();else if(p==TIMER)drawTimer();else if(p==STOPWATCH)drawStopwatch();else{centered("Brightness",240,95,4);centered(String(brightness)+"%",240,153,4);centered("-",100,153,4);centered("+",380,153,4);centered("Recalibrate touch",240,245,4);}}
void calcKey(int i){if(i<0||i>=18)return;const char keys[]="789/456*123-C0.+=D";char k=keys[i];if(k=='C'){calcText="0";operand=0;calcOp=0;fresh=true;}else if(k=='D'){if(!fresh&&calcText.length()>1)calcText.remove(calcText.length()-1);else calcText="0";}else if(isdigit(k)||k=='.'){if(fresh||calcText=="Error"){calcText="0";fresh=false;}if(k=='.'){if(calcText.indexOf('.')<0)calcText+='.';}else if(calcText.length()<14){if(calcText=="0")calcText=String(k);else calcText+=k;}}else{double val=calcText.toDouble();if(calcOp&&!fresh){if(calcOp=='+')operand+=val;else if(calcOp=='-')operand-=val;else if(calcOp=='*')operand*=val;else if(calcOp=='/')operand=val==0?NAN:operand/val;}else if(!calcOp)operand=val;calcText=isfinite(operand)?String(operand,5):"Error";if(isfinite(operand)){while(calcText.endsWith("0"))calcText.remove(calcText.length()-1);if(calcText.endsWith("."))calcText.remove(calcText.length()-1);}else operand=0;calcOp=k=='='?0:k;fresh=true;}drawCalc();}
void applyBrightness(){analogWrite(27,(brightness*255)/100);}
void tap(uint16_t x,uint16_t y){if(page==MUSIC){if(!linkUp||!hasMedia||y<259)return;if(x>=110&&x<200)ws.sendTXT("previous");else if(x>=200&&x<280)ws.sendTXT("toggle");else if(x>=280&&x<370)ws.sendTXT("next");return;}if(page==CLOCK){return;}if(y<48&&x<55){drawPage(page==MENU?MUSIC:MENU);return;}if(page==MENU&&x>=20&&x<470&&y>=65&&y<295){int col=(x-20)/150,row=(y-65)/120;if(row<2&&col<3)drawPage(appPages[row*3+col]);}else if(page==CALC&&x>=20&&x<460&&y>=108&&y<313){calcKey(((y-108)/41)*4+(x-20)/110);}else if(page==TIMER){if(y>=190&&y<240){if(timerRunning){uint32_t d=(millis()-timerAnchor)/1000;timerSeconds=d>=timerSeconds?0:timerSeconds-d;timerRunning=false;if(x>=180&&x<300){drawTimer();return;}}if(x<150)timerSeconds=timerSeconds>=60?timerSeconds-60:0;else if(x>=330)timerSeconds=min(3599UL,(unsigned long)timerSeconds+60);else if(x>=180&&x<300&&timerSeconds){timerAnchor=millis();timerRunning=true;}drawTimer();}else if(y>=260){timerSeconds=300;timerRunning=false;drawTimer();}}else if(page==STOPWATCH){if(y>=190&&y<240){if(x>=30&&x<230){if(watchRunning){watchAccum=watchElapsed();watchRunning=false;}else{watchAnchor=millis();watchRunning=true;}}else if(x>=250&&x<450){watchAccum=0;watchAnchor=millis();}drawStopwatch();}}else if(page==SETTINGS){if(y>=110&&y<190){brightness=constrain(brightness+(x<200?-10:x>280?10:0),10,100);applyBrightness();prefs.putInt("brightness",brightness);drawPage(SETTINGS);}else if(y>210&&y<280){prefs.remove("touch_v2");ESP.restart();}}}
// Swipe up to open Applications, swipe down to return to Music.
void touchLoop() {
  constexpr uint16_t TOUCH_THRESHOLD = 200;
  constexpr int SWIPE_DISTANCE = 60;
  constexpr int TAP_TOLERANCE = 30;
  constexpr uint32_t RELEASE_MS = 100;
  static bool touching = false, releasing = false, moved = false;
  static int startX = 0, startY = 0;
  static uint32_t releaseAt = 0;
  static int gesture = 0;
  uint16_t x, y;

  if (tft.getTouch(&x, &y, TOUCH_THRESHOLD)) {
    releasing = false;
    if (!touching) {
      touching = true;
      moved = false;
      gesture = 0;
      startX = x;
      startY = y;
    }
    const int dx = (int)x - startX;
    const int dy = (int)y - startY;
    if (abs(dx) >= TAP_TOLERANCE || abs(dy) >= TAP_TOLERANCE) moved = true;
    if (gesture == 0 && abs(dy) >= SWIPE_DISTANCE && abs(dy) > abs(dx)) {
      gesture = dy < 0 ? -1 : 1;
    }
    return;
  }

  if (!touching) return;
  // Allow brief interruptions in resistive touch contact.
  if (!releasing) {
    releasing = true;
    releaseAt = millis();
    return;
  }
  if (millis() - releaseAt < RELEASE_MS) return;

  touching = false;
  releasing = false;
  if (gesture == -1) {
    Serial.println("Touch: swipe up");
    if (page != MENU) drawPage(MENU);
  } else if (gesture == 1) {
    Serial.println("Touch: swipe down");
    if (page != MUSIC) drawPage(MUSIC);
  } else if (!moved) {
    Serial.printf("Touch: tap %d, %d\n", startX, startY);
    tap((uint16_t)startX, (uint16_t)startY);
  }
}

void setup(){Serial.begin(115200);pinMode(27,OUTPUT);digitalWrite(27,HIGH);tft.init();tft.setRotation(1);tft.fillScreen(TFT_BLACK);prefs.begin("vynpanel",false);brightness=prefs.getInt("brightness",100);applyBrightness();if(FORCE_TOUCH_CALIBRATION||prefs.getBytesLength("touch_v2")!=sizeof(cal)){textAt("Touch the calibration points",20,140,2);tft.calibrateTouch(cal,TFT_WHITE,TFT_BLACK,15);prefs.putBytes("touch_v2",cal,sizeof(cal));}tft.setTouch(cal);
  clockSprite.setColorDepth(16);spriteOK=clockSprite.createSprite(CW,CH)!=nullptr;art=(uint16_t*)malloc(ART_BYTES);Serial.printf("Clock sprite: %d, cover: %d, heap: %u\n",spriteOK,art!=nullptr,ESP.getFreeHeap());
  setenv("TZ",TIME_ZONE,1);tzset();configTzTime(TIME_ZONE,"pool.ntp.org","time.cloudflare.com");WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);String path=String("/deck/")+BRIDGE_TOKEN;ws.begin(BRIDGE_HOST,BRIDGE_PORT,path.c_str(),"");ws.setExtraHeaders("");ws.onEvent(socketEvent);ws.setReconnectInterval(3000);ws.enableHeartbeat(15000,3000,2);
  newClock=oldClock=currentClock();drawPage(MUSIC);
}
void loop(){touchLoop();if(WiFi.status()==WL_CONNECTED)ws.loop();else if(linkUp){ws.disconnect();linkUp=false;clearMedia();}if(linkUp&&millis()-lastPacket>45000){ws.disconnect();linkUp=false;clearMedia();}touchLoop();updateClock();if(millis()-lastProgress>=200){lastProgress=millis();drawProgress();}static uint32_t timerPaint=0;if(page==TIMER&&timerRunning&&millis()-timerPaint>=1000){timerPaint=millis();if((millis()-timerAnchor)/1000>=timerSeconds){timerRunning=false;timerSeconds=0;}drawTimer();}static uint32_t watchShown=0;uint32_t watchNow=watchElapsed()/1000;if(page==STOPWATCH&&watchRunning&&watchNow!=watchShown){watchShown=watchNow;tft.fillRect(60,65,360,100,TFT_BLACK);centered(timeText(watchElapsed()),240,115,8);}delay(8);}
