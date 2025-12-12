#define UNO_SERIAL Serial1
int onoff = 0;
lv_obj_t * btn1;
lv_obj_t * btn2;
lv_obj_t * status_label;
// char status_code;

LV_FONT_DECLARE(lv_font_montserrat_48 );
LV_FONT_DECLARE(lv_font_montserrat_32 );
LV_FONT_DECLARE(lv_font_montserrat_22 ); 

void update_status_text(char status_code) {

        

    // if (status_label == NULL) return;

//Serial.print(status_code);

    switch (status_code) {
        case 'G': 
            lv_label_set_text(status_label, "DRIVING"); // 주행중
            lv_obj_set_style_text_color(status_label, lv_palette_main(LV_PALETTE_GREEN), 0);
            break;
        case 'U': 
            lv_label_set_text(status_label, "LIFT UP"); // 리프트 상승
            lv_obj_set_style_text_color(status_label, lv_palette_main(LV_PALETTE_ORANGE), 0);
            break;
        case 'P': 
            lv_label_set_text(status_label, "CROSSING"); // 장애물 통과중
            lv_obj_set_style_text_color(status_label, lv_palette_main(LV_PALETTE_BLUE), 0);
            break;
        case 'D': 
            lv_label_set_text(status_label, "LIFT DOWN"); // 리프트 하강
            lv_obj_set_style_text_color(status_label, lv_palette_main(LV_PALETTE_ORANGE), 0);
            break;
        case 'T': 
            lv_label_set_text(status_label, "STOP"); // 정지
            lv_obj_set_style_text_color(status_label, lv_palette_main(LV_PALETTE_RED), 0);
            break;
        default:  break; 
    }
    // 텍스트가 바뀌면 중앙 정렬 다시 맞춤
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -50);
}

static void btn_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    if((obj == btn1)&&(code == LV_EVENT_CLICKED)) {
      //Serial.println("Clicked START -> Send G");//Serial.println과 같은동작
      // digitalWrite(LED38, HIGH);
      Serial.write('G');
       
    }
    else if((obj == btn2)&&(code == LV_EVENT_CLICKED)) {
      //Serial.println("Clicked STOP -> Send T");//Serial.println과 같은동작
      //digitalWrite(LED38, LOW);     
      Serial.write('T');  
        
    }
}

void my_example_btn_1(void)
{
    

    lv_obj_t * label;//객체 생성, 이름은 마음대로


    static lv_style_t style_start;
    lv_style_init(&style_start);
    lv_style_set_bg_color(&style_start, lv_palette_main(LV_PALETTE_GREEN));
    lv_style_set_border_width(&style_start, 3);
    lv_style_set_border_color(&style_start, lv_color_black());
    lv_style_set_text_font(&style_start, &lv_font_montserrat_48);

    static lv_style_t style_stop;
    lv_style_init(&style_stop);
    lv_style_set_bg_color(&style_stop, lv_palette_main(LV_PALETTE_RED));
    lv_style_set_border_width(&style_stop, 3);
    lv_style_set_border_color(&style_stop, lv_color_black());
    lv_style_set_text_font(&style_stop, &lv_font_montserrat_48);
  

    btn1 = lv_btn_create(lv_scr_act());//lv_btn_create(lv_scr_act())에서 버튼생성
    lv_obj_add_event_cb(btn1, btn_event_handler, LV_EVENT_ALL, NULL);//lv_obj_add_event_cb로 이벤트
    lv_obj_align(btn1, LV_ALIGN_LEFT_MID, 50, -40);
    lv_obj_set_size(btn1, 150,60);
    lv_obj_add_style(btn1, &style_start, 0);//스타일 지정

    label = lv_label_create(btn1);
    lv_label_set_text(label, "START");
    lv_obj_center(label);

    btn2 = lv_btn_create(lv_scr_act());
    lv_obj_add_event_cb(btn2, btn_event_handler, LV_EVENT_ALL, NULL);
    lv_obj_align(btn2, LV_ALIGN_RIGHT_MID,-50, -40);
    // lv_obj_add_flag(btn2, LV_OBJ_FLAG_CHECKABLE);
    //lv_obj_set_height(btn2, LV_SIZE_CONTENT);
    lv_obj_set_size(btn2, 150,60);
    lv_obj_add_style(btn2, &style_stop, 0);

    label = lv_label_create(btn2);
    lv_label_set_text(label, "STOP");
    lv_obj_center(label);

    status_label = lv_label_create(lv_scr_act());
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -50);
    lv_label_set_text(status_label, "READY");
    
    static lv_style_t style_label;
    lv_style_init(&style_label);
    lv_style_set_text_font(&style_label, &lv_font_montserrat_32);
    lv_obj_add_style(status_label, &style_label, 0);
}