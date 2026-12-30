#include <WiFi.h>
#include <WebServer.h>
#include <driver/i2s.h>
#include <esp_random.h>
#include <esp_heap_caps.h>

// Smart AI Recorder V2.1 | ESP32-S3 | Arduino ESP32 3.3.12
constexpr int RED_PIN=4, GREEN_PIN=6, BLUE_PIN=7, REC_PIN=5, OK_PIN=8;
constexpr int MIC_BCLK=9, MIC_WS=10, MIC_DATA=11; // Check wiring first
constexpr int CHANNEL=0; // SEL grounded = left
constexpr int RATE=16000, MAX_SECONDS=30;
constexpr i2s_port_t PORT=I2S_NUM_0;
WebServer web(80);
enum RecorderMode { REC_READY, REC_CAPTURING, REC_PENDING, REC_ASLEEP };
RecorderMode mode=REC_READY;
uint8_t *wav=nullptr;
size_t samples=0, capacity=0;
bool approved=false;
#if __has_include("arduino_secrets.h")
#include "arduino_secrets.h"
#endif
#ifdef RECORDER_AP_PASSWORD
constexpr char key[]=RECORDER_AP_PASSWORD;
static_assert(sizeof(key)>=9 && sizeof(key)<=64, "Use 8 to 63 password bytes");
#else
char key[17];
#endif
uint32_t lastAudio=0;
int32_t frames[512];

struct Button {
  int pin;
  bool raw=HIGH, stable=HIGH;
  uint32_t changed=0, down=0;
  explicit Button(int p):pin(p){}
  int released(){
    uint32_t now=millis();
    bool b=digitalRead(pin);
    if(b!=raw){raw=b; changed=now;}
    if(now-changed<30 || stable==raw) return -1;
    stable=raw;
    if(!stable){down=now; return -1;}
    return int(now-down);
  }
};
Button recordButton(REC_PIN), approveButton(OK_PIN);

void fail(const char* why){
  while(true){
    Serial.println(why);
    digitalWrite(RED_PIN,HIGH); delay(150);
    digitalWrite(RED_PIN,LOW); delay(850);
  }
}
void showInfo(){
  Serial.printf("Smart AI Recorder V2.1 | limit %u seconds\n",unsigned(capacity/RATE));
  Serial.printf("Wi-Fi: SmartRecorder | password: %s\n",key);
  Serial.print("Open http://"); Serial.println(WiFi.softAPIP());
}
void header(){
  uint32_t bytes=samples*2;
  uint32_t fields[]={36+bytes,16,RATE,2*RATE,bytes};
  memcpy(wav,"RIFF....WAVEfmt ....\x01\x00\x01\x00........\x02\x00\x10\x00" "data....",44);
  int offsets[]={4,16,24,28,40};
  for(int i=0;i<5;i++) memcpy(wav+offsets[i],&fields[i],4);
}
void initMic(){
  i2s_config_t cfg={};
  cfg.mode=i2s_mode_t(I2S_MODE_MASTER|I2S_MODE_RX);
  cfg.sample_rate=32000;
  cfg.bits_per_sample=I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format=I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags=0;
  cfg.dma_buf_count=6;
  cfg.dma_buf_len=256;
  i2s_pin_config_t pins={};
  pins.mck_io_num=I2S_PIN_NO_CHANGE;
  pins.bck_io_num=MIC_BCLK;
  pins.ws_io_num=MIC_WS;
  pins.data_out_num=I2S_PIN_NO_CHANGE;
  pins.data_in_num=MIC_DATA;
  if(i2s_driver_install(PORT,&cfg,0,nullptr)!=ESP_OK ||
     i2s_set_pin(PORT,&pins)!=ESP_OK) fail("I2S setup failed");
}
void finishClip(){
  mode=samples?REC_PENDING:REC_READY;
  Serial.printf("Captured %.2f seconds\n",samples/float(RATE));
  if(samples) Serial.println("Tap approve to share locally or hold 2s to discard.");
}
void readMic(){
  size_t bytes=0;
  esp_err_t result=i2s_read(PORT,frames,sizeof(frames),&bytes,pdMS_TO_TICKS(12));
  if(mode!=REC_CAPTURING) return; // drain stale audio
  if(result!=ESP_OK || bytes<16){
    if(millis()-lastAudio>1000){
      samples=0; mode=REC_READY; Serial.println("I2S timeout");
    }
    return;
  }
  lastAudio=millis();
  int16_t* pcm=reinterpret_cast<int16_t*>(wav+44);
  // Average pairs of 32 kHz frames and amplify the selected channel.
  for(size_t i=0;i+3<bytes/4 && samples<capacity;i+=4){
    int32_t value=(int64_t(frames[i+CHANNEL])+frames[i+2+CHANNEL])>>14;
    pcm[samples++]=constrain(value,-32768,32767);
  }
  if(samples==capacity) finishClip();
}
void setup(){
  Serial.begin(115200);
  pinMode(REC_PIN,INPUT_PULLUP); pinMode(OK_PIN,INPUT_PULLUP);
  pinMode(RED_PIN,OUTPUT); pinMode(GREEN_PIN,OUTPUT); pinMode(BLUE_PIN,OUTPUT);
  initMic();
  WiFi.mode(WIFI_AP);
#ifndef RECORDER_AP_PASSWORD
  snprintf(key,sizeof(key),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
#endif
  if(!WiFi.softAP("SmartRecorder",key)) fail("Wi-Fi AP failed");
  if(psramFound()){
    for(int s=MAX_SECONDS;s>=1 && !wav;s--){
      capacity=s*RATE;
      wav=(uint8_t*)ps_malloc(44+capacity*2);
    }
  }
  for(int s=3;s>=1 && !wav;s--){
    capacity=s*RATE;
    size_t n=44+capacity*2;
    if(ESP.getFreeHeap()>n+50000)
      wav=(uint8_t*)heap_caps_malloc(n,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  }
  if(!wav) fail("Insufficient RAM. Check PSRAM settings.");
  web.on("/",HTTP_GET,[](){
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"text/html",approved?
      "<h2>Smart Recorder</h2><audio controls src='/clip.wav'></audio><p><a href='/clip.wav' download>Download WAV</a></p>":
      "<h2>No approved clip</h2><p>Approve a recording and refresh.</p>");
  });
  web.on("/clip.wav",HTTP_GET,[](){
    if(!approved){web.send(404,"text/plain","No approved clip"); return;}
    web.sendHeader("Cache-Control","no-store");
    web.send_P(200,"audio/wav",reinterpret_cast<const char*>(wav),44+samples*2);
  });
  web.begin();
  showInfo();
}
void loop(){
  readMic();
  int rec=recordButton.released(), ok=approveButton.released();
  if(rec>=5000){
    if(mode==REC_READY) mode=REC_ASLEEP;
    else if(mode==REC_ASLEEP) mode=REC_READY;
  } else if(rec>=0){
    if(mode==REC_READY){
      approved=false; samples=0; mode=REC_CAPTURING; lastAudio=millis();
      Serial.println("Recording");
    } else if(mode==REC_CAPTURING) finishClip();
  } else if(ok>=0 && mode==REC_PENDING){
    if(ok>=2000){
      memset(wav,0,44+samples*2); samples=0; Serial.println("Discarded");
    } else {
      header(); approved=true; Serial.println("Approved. Refresh the page.");
    }
    mode=REC_READY;
  }
  digitalWrite(RED_PIN,mode==REC_CAPTURING);
  digitalWrite(GREEN_PIN,mode==REC_READY || (mode==REC_PENDING && (millis()/500)%2));
  digitalWrite(BLUE_PIN,WiFi.softAPgetStationNum()>0);
  if(mode!=REC_CAPTURING && mode!=REC_ASLEEP) web.handleClient();
  if(Serial.available() && Serial.read()=='?') showInfo();
  static uint32_t nextInfo=0;
  if(millis()<30000 && millis()>=nextInfo){showInfo(); nextInfo=millis()+5000;}
}
