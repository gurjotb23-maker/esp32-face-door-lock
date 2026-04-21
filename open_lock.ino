#include "esp_camera.h"
#include "fd_forward.h"
#include "fr_forward.h"
#include "fr_flash.h"

// Servo controlled via direct PWM (no library) to avoid conflicts with camera
// Using ledcAnalogWrite to translate degrees to PWM duty cycle
void ledcAnalogWrite(uint8_t channel, uint32_t value, uint32_t valueMax = 180) {
  uint32_t duty = (8191 / valueMax) * min(value, valueMax);
  ledcWrite(channel, duty);
}

#define ENROLL_CONFIRM_TIMES 5
#define FACE_ID_SAVE_NUMBER  7
#define LED_BUILTIN          4
#define BUTTON_PIN           16

int pan_center = 90;

unsigned long currentMillis = 0;
unsigned long openedMillis  = 0;
long interval = 10000;

int led_state        = LOW;
int button_state;
int last_button_state;

static inline mtmn_config_t app_mtmn_config() {
  mtmn_config_t mtmn_config = {0};
  mtmn_config.type                        = FAST;
  mtmn_config.min_face                    = 80;
  mtmn_config.pyramid                     = 0.707;
  mtmn_config.pyramid_times               = 4;
  mtmn_config.p_threshold.score           = 0.6;
  mtmn_config.p_threshold.nms             = 0.7;
  mtmn_config.p_threshold.candidate_number = 20;
  mtmn_config.r_threshold.score           = 0.7;
  mtmn_config.r_threshold.nms             = 0.7;
  mtmn_config.r_threshold.candidate_number = 10;
  mtmn_config.o_threshold.score           = 0.7;
  mtmn_config.o_threshold.nms             = 0.7;
  mtmn_config.o_threshold.candidate_number = 1;
  return mtmn_config;
}

mtmn_config_t mtmn_config = app_mtmn_config();
static face_id_list id_list = {0};

dl_matrix3du_t* image_matrix  = NULL;
camera_fb_t*    fb             = NULL;
dl_matrix3du_t* aligned_face   = dl_matrix3du_alloc(1, FACE_WIDTH, FACE_HEIGHT, 3);

void setup() {
  Serial.begin(115200);

  // Servo on pin 2, 50Hz PWM, 16-bit resolution
  ledcSetup(2, 50, 16);
  ledcAttachPin(2, 2);
  ledcAnalogWrite(2, 90); // Start at locked position

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  button_state = digitalRead(BUTTON_PIN);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0  = 5;
  config.pin_d1  = 18;
  config.pin_d2  = 19;
  config.pin_d3  = 21;
  config.pin_d4  = 36;
  config.pin_d5  = 39;
  config.pin_d6  = 34;
  config.pin_d7  = 35;
  config.pin_xclk     = 0;
  config.pin_pclk     = 22;
  config.pin_vsync    = 25;
  config.pin_href     = 23;
  config.pin_sscb_sda = 26;
  config.pin_sscb_scl = 27;
  config.pin_pwdn     = 32;
  config.pin_reset    = -1;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_SVGA;
  config.jpeg_quality = 12;
  config.fb_count     = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  sensor_t* s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_QVGA);

  face_id_init(&id_list, FACE_ID_SAVE_NUMBER, ENROLL_CONFIRM_TIMES);
  read_face_id_from_flash(&id_list); // Load saved faces from flash
}

void rzoCheckForFace() {
  currentMillis = millis();
  if (run_face_recognition()) {
    Serial.println("Face recognised");
    ledcAnalogWrite(2, 180); // Unlock
    openedMillis = millis();
    digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN, LOW);
    delay(15000); // Stay unlocked for 15 seconds
  }
  if (currentMillis - interval > openedMillis) {
    ledcAnalogWrite(2, 90); // Re-lock
  }
}

bool run_face_recognition() {
  bool faceRecognised = false;

  int64_t start_time = esp_timer_get_time();
  fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return false;
  }

  int64_t fb_get_time = esp_timer_get_time();
  Serial.printf("Get one frame in %u ms.\n", (fb_get_time - start_time) / 1000);

  image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
  uint32_t res = fmt2rgb888(fb->buf, fb->len, fb->format, image_matrix->item);
  if (!res) {
    Serial.println("to rgb888 failed");
    dl_matrix3du_free(image_matrix);
  }
  esp_camera_fb_return(fb);

  box_array_t* net_boxes = face_detect(image_matrix, &mtmn_config);
  if (net_boxes) {
    if (align_face(net_boxes, image_matrix, aligned_face) == ESP_OK) {
      int matched_id = recognize_face(&id_list, aligned_face);
      if (matched_id >= 0) {
        Serial.printf("Match Face ID: %u\n", matched_id);
        faceRecognised = true;
      } else {
        Serial.println("No Match Found");
      }
    } else {
      Serial.println("Face Not Aligned");
    }
    free(net_boxes->box);
    free(net_boxes->landmark);
    free(net_boxes);
  }

  dl_matrix3du_free(image_matrix);
  return faceRecognised;
}

void loop() {
  rzoCheckForFace();

  last_button_state = button_state;
  button_state = digitalRead(BUTTON_PIN);

  if (last_button_state == HIGH && button_state == LOW) {
    Serial.println("The button is pressed");
    led_state = !led_state;
    digitalWrite(LED_BUILTIN, led_state);
  }
}
