#include <Arduino_GFX_Library.h>
#include <lvgl.h>
// #define UNO_SERIAL Serial1
#include <demos/lv_demos.h>
//#include <examples/lv_examples.h>
//Função de start do Barramento do Display (Verificar pinos junto com o projeto de Hardware) e parametros do display:
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
  40 /* DE */, 41 /* VSYNC */, 39 /* HSYNC */, 0 /* PCLK */,
  45 /* R0 */, 48 /* R1 */, 47 /* R2 */, 21 /* R3 */, 14 /* R4 */,
  5 /* G0 */, 6 /* G1 */, 7 /* G2 */, 15 /* G3 */, 16 /* G4 */, 4 /* G5 */,
  8 /* B0 */, 3 /* B1 */, 46 /* B2 */, 9 /* B3 */, 1 /* B4 */,

  0 /* hsync_polarity */, 210 /* hsync_front_porch */, 4 /* hsync_pulse_width */, 43 /* hsync_back_porch */,
  0 /* vsync_polarity */, 22 /* vsync_front_porch */, 4 /* vsync_pulse_width */, 12 /* vsync_back_porch */,
  0 /* pclk_active_neg */, 8000000 /* prefer_speed */);

Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800 /* width */, 480 /* height */, rgbpanel);

#include "touch.h"


#define TFT_BL 2

void my_example_btn_1(void);
void update_status_text(char status_code);

static uint32_t screenWidth = 800;
static uint32_t screenHeight = 480;
static lv_disp_draw_buf_t draw_buf;
static lv_color_t *disp_draw_buf;
static lv_disp_drv_t disp_drv;


void f_SetupDisplay() {
  gfx->begin();
  pinMode(TFT_BL, OUTPUT);
  analogWrite(TFT_BL, 150);

  //
  //    Wire.begin(19, 20);
  //  Out.reset();
  //  Out.setMode(IO_OUTPUT);  //设置为输出模式
  //
  //  Out.setState(IO0, IO_LOW);
  //  Out.setState(IO1, IO_LOW);
  //  delay(20);
  //  Out.setState(IO0, IO_HIGH);
  //  delay(100);
  //  Out.setMode(IO1, IO_INPUT);
  ////  dht20.begin();
  //IO口引脚
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);

  lv_init();
  touch_init();

  screenWidth = gfx->width();
  screenHeight = gfx->height();

  disp_draw_buf = (lv_color_t *)heap_caps_malloc(sizeof(lv_color_t) * screenWidth * screenHeight / 4, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  lv_disp_draw_buf_init(&draw_buf, disp_draw_buf, NULL, screenWidth * screenHeight / 10);
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = screenWidth;
  disp_drv.ver_res = screenHeight;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

}

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);
#if (LV_COLOR_16_SWAP != 0)
  gfx->draw16bitBeRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#else
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#endif

  lv_disp_flush_ready(disp);
}

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  if (touch_has_signal()) {
    if (touch_touched()) {+
      data->state = LV_INDEV_STATE_PR;
      data->point.x = touch_last_x;
      data->point.y = touch_last_y;

      // Serial.print( "Data x :" );
      // Serial.print( touch_last_x );

      // Serial.print( " , " );
      // Serial.println( touch_last_y );

    } else if (touch_released()) {
      data->state = LV_INDEV_STATE_REL;
    }
  }
  else {
    data->state = LV_INDEV_STATE_REL;
  }
  delay(15);
}

void setup() {
  Serial.begin(9600);

  // 우노와 통신할 Serial1 시작 (GPIO_D 포트)
  // RX: 43, TX: 44
  // Serial1.begin(9600, SERIAL_8N1, 43, 44);

  f_SetupDisplay();
  //lv_demo_widgets();

  //------------ 백그라운드 이미지------------
  

  //바탕 노란색
  // lv_obj_set_style_bg_color(lv_scr_act(), lv_palette_main(LV_PALETTE_YELLOW), LV_PART_MAIN);


  // 바탕 로고 이미지
  // LV_IMG_DECLARE(ss);
  // lv_obj_t *img1 = lv_img_create(lv_scr_act());

  // lv_img_set_src(img1, &ss);
  // lv_obj_align(img1, LV_ALIGN_CENTER, 0, 0);
  // lv_refr_now(NULL);

  my_example_btn_1();
}

void loop() {

  lv_timer_handler(); /* let the GUI do its work */
  if (Serial.available()) {
    char status = Serial.read();



    // 읽은 문자를 gui.cpp에 있는 라벨 업데이트 함수로 전달
    update_status_text(status);
  }
  delay( 5 );
}
