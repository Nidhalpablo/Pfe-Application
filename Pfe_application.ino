/*****************************************************

   ESP32-CAM 4WD ROBOT
   FINAL ULTRA FLUID VERSION
   LOW LAG + LIVE STREAM + FLASH

   BOARD:
   AI THINKER ESP32-CAM

*****************************************************/

#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ================= WIFI =================
const char* ssid = "iPhone";
const char* password = "51644371";

// ================= CAMERA PINS =================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// ================= MOTOR PINS =================
#define MOTOR_A_IN1 14
#define MOTOR_A_IN2 15

#define MOTOR_B_IN1 13
#define MOTOR_B_IN2 12

// ================= FLASH =================
#define FLASH_LED 4

// ================= STREAM =================
#define PART_BOUNDARY "123456789000000000000987654321"

static const char* _STREAM_CONTENT_TYPE =
"multipart/x-mixed-replace;boundary=" PART_BOUNDARY;

static const char* _STREAM_BOUNDARY =
"\r\n--" PART_BOUNDARY "\r\n";

static const char* _STREAM_PART =
"Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

httpd_handle_t camera_httpd = NULL;
httpd_handle_t stream_httpd = NULL;

// ================= HTML =================
static const char PROGMEM INDEX_HTML[] = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<style>

body{
  margin:0;
  background:#111;
  color:white;
  text-align:center;
  font-family:Arial;
}

h2{
  margin:10px;
}

img{
  width:100%;
  max-width:480px;
  border-radius:10px;
}

button{
  width:85px;
  height:85px;
  margin:8px;
  border:none;
  border-radius:50%;
  font-size:22px;
  background:#00b894;
  color:white;
}

button:active{
  background:red;
}

.grid{
  display:flex;
  justify-content:center;
  align-items:center;
  flex-wrap:wrap;
}

</style>

</head>

<body>

<h2>ESP32-CAM ROBOT</h2>

<img id="stream" src="">

<div>

<button onclick="send('flashon')">FLASH</button>
<button onclick="send('flashoff')">OFF</button>

</div>

<br>

<div class="grid">

<div style="width:100%">

<button
ontouchstart="send('forward')"
ontouchend="send('stop')"

onmousedown="send('forward')"
onmouseup="send('stop')"
>
↑
</button>

</div>

<div>

<button
ontouchstart="send('left')"
ontouchend="send('stop')"

onmousedown="send('left')"
onmouseup="send('stop')"
>
←
</button>

<button onclick="send('stop')">
■
</button>

<button
ontouchstart="send('right')"
ontouchend="send('stop')"

onmousedown="send('right')"
onmouseup="send('stop')"
>
→
</button>

</div>

<div style="width:100%">

<button
ontouchstart="send('backward')"
ontouchend="send('stop')"

onmousedown="send('backward')"
onmouseup="send('stop')"
>
↓
</button>

</div>

</div>

<script>

function send(cmd){

  var xhr = new XMLHttpRequest();

  xhr.open("GET", "/action?go=" + cmd, true);

  xhr.send();
}

window.onload = function(){

  document.getElementById("stream").src =
  window.location.href.replace(/\/$/,'') + ":81/stream";
}

</script>

</body>
</html>

)rawliteral";

// ================= INDEX =================
static esp_err_t index_handler(httpd_req_t *req){

  httpd_resp_set_type(req, "text/html");

  return httpd_resp_send(req,
  (const char *)INDEX_HTML,
  strlen(INDEX_HTML));
}

// ================= STREAM =================
static esp_err_t stream_handler(httpd_req_t *req){

  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];

  res = httpd_resp_set_type(req,
  _STREAM_CONTENT_TYPE);

  if(res != ESP_OK){
    return res;
  }

  while(true){

    fb = esp_camera_fb_get();

    if(!fb){

      Serial.println("Camera capture failed");

      res = ESP_FAIL;
    }
    else{

      size_t hlen = snprintf(part_buf,
      64,
      _STREAM_PART,
      fb->len);

      res = httpd_resp_send_chunk(req,
      part_buf,
      hlen);

      if(res == ESP_OK){

        res = httpd_resp_send_chunk(req,
        (const char *)fb->buf,
        fb->len);
      }

      if(res == ESP_OK){

        res = httpd_resp_send_chunk(req,
        _STREAM_BOUNDARY,
        strlen(_STREAM_BOUNDARY));
      }

      esp_camera_fb_return(fb);
    }

    if(res != ESP_OK){
      break;
    }
  }

  return res;
}

// ================= ROBOT FUNCTIONS =================
void stopRobot(){

  digitalWrite(MOTOR_A_IN1, LOW);
  digitalWrite(MOTOR_A_IN2, LOW);

  digitalWrite(MOTOR_B_IN1, LOW);
  digitalWrite(MOTOR_B_IN2, LOW);
}

void forward(){

  digitalWrite(MOTOR_A_IN1, HIGH);
  digitalWrite(MOTOR_A_IN2, LOW);

  digitalWrite(MOTOR_B_IN1, HIGH);
  digitalWrite(MOTOR_B_IN2, LOW);
}

void backward(){

  digitalWrite(MOTOR_A_IN1, LOW);
  digitalWrite(MOTOR_A_IN2, HIGH);

  digitalWrite(MOTOR_B_IN1, LOW);
  digitalWrite(MOTOR_B_IN2, HIGH);
}

void left(){

  digitalWrite(MOTOR_A_IN1, LOW);
  digitalWrite(MOTOR_A_IN2, HIGH);

  digitalWrite(MOTOR_B_IN1, HIGH);
  digitalWrite(MOTOR_B_IN2, LOW);
}

void right(){

  digitalWrite(MOTOR_A_IN1, HIGH);
  digitalWrite(MOTOR_A_IN2, LOW);

  digitalWrite(MOTOR_B_IN1, LOW);
  digitalWrite(MOTOR_B_IN2, HIGH);
}

// ================= COMMAND HANDLER =================
static esp_err_t cmd_handler(httpd_req_t *req){

  char* buf;
  size_t buf_len;
  char variable[32] = {0};

  buf_len = httpd_req_get_url_query_len(req) + 1;

  if(buf_len > 1){

    buf = (char*)malloc(buf_len);

    if(httpd_req_get_url_query_str(req,
    buf,
    buf_len) == ESP_OK){

      if(httpd_query_key_value(buf,
      "go",
      variable,
      sizeof(variable)) == ESP_OK){

        if(!strcmp(variable, "forward")){
          forward();
        }

        else if(!strcmp(variable, "backward")){
          backward();
        }

        else if(!strcmp(variable, "left")){
          left();
        }

        else if(!strcmp(variable, "right")){
          right();
        }

        else if(!strcmp(variable, "flashon")){
          digitalWrite(FLASH_LED, HIGH);
        }

        else if(!strcmp(variable, "flashoff")){
          digitalWrite(FLASH_LED, LOW);
        }

        else{
          stopRobot();
        }
      }
    }

    free(buf);
  }

  httpd_resp_set_hdr(req,
  "Access-Control-Allow-Origin",
  "*");

  return httpd_resp_send(req, NULL, 0);
}

// ================= SERVER =================
void startCameraServer(){

  httpd_config_t config =
  HTTPD_DEFAULT_CONFIG();

  config.max_uri_handlers = 16;

  httpd_uri_t index_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = index_handler,
    .user_ctx = NULL
  };

  httpd_uri_t cmd_uri = {
    .uri = "/action",
    .method = HTTP_GET,
    .handler = cmd_handler,
    .user_ctx = NULL
  };

  httpd_uri_t stream_uri = {
    .uri = "/stream",
    .method = HTTP_GET,
    .handler = stream_handler,
    .user_ctx = NULL
  };

  // PORT 80
  if(httpd_start(&camera_httpd, &config) == ESP_OK){

    httpd_register_uri_handler(camera_httpd,
    &index_uri);

    httpd_register_uri_handler(camera_httpd,
    &cmd_uri);
  }

  // PORT 81
  config.server_port += 1;
  config.ctrl_port += 1;

  if(httpd_start(&stream_httpd,
  &config) == ESP_OK){

    httpd_register_uri_handler(stream_httpd,
    &stream_uri);
  }
}

// ================= SETUP =================
void setup(){

  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);

  // ===== MOTORS =====
  pinMode(MOTOR_A_IN1, OUTPUT);
  pinMode(MOTOR_A_IN2, OUTPUT);

  pinMode(MOTOR_B_IN1, OUTPUT);
  pinMode(MOTOR_B_IN2, OUTPUT);

  stopRobot();

  // ===== FLASH =====
  pinMode(FLASH_LED, OUTPUT);
  digitalWrite(FLASH_LED, LOW);

  // ===== CAMERA CONFIG =====
  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  // ===== ULTRA FLUID =====
  config.xclk_freq_hz = 10000000;

  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size = FRAMESIZE_QQVGA;

  config.jpeg_quality = 20;

  config.fb_count = 2;

  config.grab_mode = CAMERA_GRAB_LATEST;

  // ===== CAMERA INIT =====
  esp_err_t err = esp_camera_init(&config);

  if(err != ESP_OK){

    Serial.printf("Camera init failed: 0x%x\n", err);

    return;
  }

  // ===== EXTRA SPEED =====
  sensor_t * s = esp_camera_sensor_get();

  s->set_framesize(s, FRAMESIZE_QQVGA);
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);

  // ===== WIFI =====
  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, password);

  WiFi.setSleep(false);

  Serial.print("Connexion WiFi");

  int timeout = 0;

  while(WiFi.status() != WL_CONNECTED && timeout < 30){

    delay(1000);

    Serial.print(".");

    timeout++;
  }

  if(WiFi.status() == WL_CONNECTED){

    Serial.println("");
    Serial.println("WiFi connecte");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  }
  else{

    Serial.println("");
    Serial.println("ECHEC WIFI");

    return;
  }

  // ===== START SERVER =====
  startCameraServer();

  Serial.println("ESP32-CAM ROBOT READY");
}

// ================= LOOP =================
void loop(){

}
