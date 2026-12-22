#include "Direct.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <cJSON.h>
#include "Site.h"

namespace Direct {
namespace {
httpd_handle_t server=nullptr;
QueueHandle_t requests,results;
struct Reply {char text[640];};
char ssid[24],pass[20],auth[42],wifiCode[86],siteCode[72];
bool joined=false;
volatile uint32_t lastUse=0;

esp_err_t fail(httpd_req_t *r,const char *status) {
  httpd_resp_set_status(r,status);
  return httpd_resp_sendstr(r,"{}");
}
int field(cJSON *json,const char *key,int fallback=-1) {
  auto value=cJSON_GetObjectItemCaseSensitive(json,key);
  return cJSON_IsNumber(value)?value->valueint:fallback;
}
esp_err_t handle(httpd_req_t *r) {
  char buf[512];
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_hdr(r,"Referrer-Policy","no-referrer");
  if(httpd_req_get_hdr_value_str(r,"Host",buf,sizeof buf)!=ESP_OK || strcmp(buf,"192.168.4.1"))
    return fail(r,"403 Forbidden");
  if(r->method==HTTP_GET) {
    for(auto const &f:files)if(!strcmp(f.url,r->uri)){
      httpd_resp_set_type(r,f.type);
      httpd_resp_set_hdr(r,"Content-Encoding","gzip");
      return httpd_resp_send(r,(const char*)f.data,f.size);
    }
  }
  if(httpd_req_get_hdr_value_str(r,"Authorization",buf,sizeof buf)!=ESP_OK||strcmp(buf,auth))
    return fail(r,"401 Unauthorized");
  Request req={};
  if(r->method==HTTP_GET&&!strcmp(r->uri,"/api/state"))strcpy(req.action,"status");
  else if(r->method==HTTP_POST&&!strcmp(r->uri,"/api/action")){
    if(!r->content_len||r->content_len>=sizeof buf)return fail(r,"400 Bad Request");
    size_t offset=0;
    while(offset<r->content_len){
      int n=httpd_req_recv(r,buf+offset,r->content_len-offset);
      if(n<=0)return ESP_FAIL;
      offset+=n;
    }
    buf[offset]=0;
    auto json=cJSON_Parse(buf);
    if(!json)return fail(r,"400 Bad Request");
    auto action=cJSON_GetObjectItemCaseSensitive(json,"action");
    if(cJSON_IsString(action))strlcpy(req.action,action->valuestring,sizeof req.action);
    req.value=field(json,"value");
    req.epoch=field(json,"epoch",0);req.sec=field(json,"sec");req.east=field(json,"east",0);
    req.rise=field(json,"rise");req.set=field(json,"set");
    req.weather=field(json,"weather");req.wind=field(json,"wind");req.temp=field(json,"temp",-999);
    cJSON_Delete(json);
  }else return fail(r,"404 Not Found");
  // Keep the server task away from the display, I2C and countdown.
  lastUse=millis();
  xQueueReset(results);
  if(!xQueueSend(requests,&req,0))return fail(r,"503 Busy");
  Reply reply;
  if(!xQueueReceive(results,&reply,pdMS_TO_TICKS(750)))return fail(r,"503 Busy");
  if(!reply.text[0])return fail(r,"409 Conflict");
  httpd_resp_set_type(r,"application/json");
  return httpd_resp_sendstr(r,reply.text);
}
} // namespace

bool active(){return server!=nullptr;}
bool start() {
  if(active())return true;
  if(!requests)requests=xQueueCreate(1,sizeof(Request));
  if(!results)results=xQueueCreate(1,sizeof(Reply));
  if(!requests||!results)return false;
  xQueueReset(requests);xQueueReset(results);
  WiFi.persistent(false);
  if(!WiFi.mode(WIFI_AP))return false;
  snprintf(ssid,sizeof ssid,"Leaf-%04X",unsigned(ESP.getEfuseMac()&65535));
  snprintf(pass,sizeof pass,"%08lx%08lx",esp_random(),esp_random());
  snprintf(auth,sizeof auth,"Bearer %08lx%08lx%08lx%08lx",esp_random(),esp_random(),esp_random(),esp_random());
  snprintf(wifiCode,sizeof wifiCode,"WIFI:T:WPA;S:%s;P:%s;;",ssid,pass);
  snprintf(siteCode,sizeof siteCode,"http://192.168.4.1/#%s",auth+7);
  if(!WiFi.softAP(ssid,pass,1,0,2)){stop();return false;}
  httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
  cfg.lru_purge_enable=true;
  cfg.stack_size=6144;
  cfg.uri_match_fn=httpd_uri_match_wildcard;
  cfg.recv_wait_timeout=3;cfg.send_wait_timeout=4;
  if(httpd_start(&server,&cfg)!=ESP_OK){server=nullptr;stop();return false;}
  for(auto method:{HTTP_GET,HTTP_POST}) {
    httpd_uri_t route={};
    route.uri="/*";route.method=method;route.handler=handle;
    if(httpd_register_uri_handler(server,&route)!=ESP_OK){stop();return false;}
  }
  joined=false;lastUse=millis();
  return true;
}

void stop(){
  if(server)httpd_stop(server);
  server=nullptr;
  WiFi.mode(WIFI_OFF);
}
const char* code(){lastUse=millis();return joined?siteCode:wifiCode;}
bool changed(){
  if(!server)return false;
  if(millis()-lastUse>300000){stop();return false;}
  bool connected=WiFi.softAPgetStationNum()>0;
  if(joined==connected)return false;
  joined=connected;
  return joined;
}
bool receive(Request &req){return server&&xQueueReceive(requests,&req,0);}
void reply(const char *json){
  Reply result;
  strlcpy(result.text,json,sizeof result.text);
  xQueueOverwrite(results,&result);
}

// USB diagnostic. Run the normal HTTP routes over the board's own network
// interface, without printing the per-session key or joining a home network.
static void checkServer(void*){
  for(int i=0;i<3;i++){
    WiFiClient client;
    bool ok=client.connect(IPAddress(192,168,4,1),80,1200);
    if(ok){
      const char *path=i==0?"/":"/api/state";
      client.printf("GET %s HTTP/1.1\r\nHost: 192.168.4.1\r\nAuthorization: %s\r\nConnection: close\r\n\r\n",path,i==2?auth:"");
      client.setTimeout(2);
      String status=client.readStringUntil('\n');
      ok=status.indexOf(i==1?"401":"200")>=0;
      if(i==2)ok=ok&&client.find("\"direct\":true");
      client.stop();
    }
    Serial.printf("! %lu direct.test.%d %s\n",millis(),i,ok?"pass":"fail");
  }
  vTaskDelete(nullptr);
}
void selfTest(){if(active())xTaskCreate(checkServer,"http-check",6144,nullptr,1,nullptr);}
} // namespace Direct
