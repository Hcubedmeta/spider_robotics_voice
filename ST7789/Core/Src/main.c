/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "st7789.h"
ADC_HandleTypeDef hadc1;

SPI_HandleTypeDef hspi2;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart3;

uint8_t rx_byte;            
uint8_t rx_state = 0;       
uint8_t temp_cmd = 0;       
uint8_t active_cmd = 255;   
uint8_t new_cmd_flag = 0;   

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_ADC1_Init(void);
static void MX_SPI2_Init(void);
static void MX_USART3_UART_Init(void);

void Set_Servo_Angle(TIM_HandleTypeDef *htim, uint32_t Channel, uint8_t angle) {
    if (angle > 180) angle = 180;
    uint32_t pulse_length = 500 + ((uint32_t)angle * 2000) / 180;
    __HAL_TIM_SET_COMPARE(htim, Channel, pulse_length);
}
void Stop_Moving(void) 
{
    // 1. Đưa toàn bộ 4 Đầu gối (Knee) về góc 90 (chạm đất vững vàng)
    Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 90); // FL Knee
    Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 90); // FR Knee
    Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 90); // BR Knee
    Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 90); // BL Knee
    
    // 2. Đưa toàn bộ 4 Vai (Shoulder) về góc 90 (chĩa thẳng chân ra)
    Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 90); // FL Shoulder
    Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 90); // FR Shoulder
    Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 80); // BR Shoulder
    Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 90); // BL Shoulder
    
    // Chờ 300ms để tất cả Servo kịp quay về đúng vị trí
    HAL_Delay(300); 
}
void Stand_up(void){
		Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35); 
		Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145);
		Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35); 
		Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145);
		Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 90); 
		Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 90);
		Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 80); 
		Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 90);
}
// Hàm cho robot tiến lên n bước
void Walk_Forward(uint8_t steps) 
{
    for (uint8_t i = 0; i < steps; i++) 
    {
        // ========================================================
        // NỬA CHU KỲ 1: Nhấc FL & BR
        // ========================================================
        
        // 1. Nhấc gối cặp chéo 1 (Thu chân lên 30 độ so với lúc đứng)
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  //  Nhấc FL
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  //  Nhấc BR
        HAL_Delay(100); 

        // 2. Vung tới và Đẩy lùi (Giữ nguyên góc Vai đã căn chỉnh chuẩn)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125);  // shoulder FL vung ra trc
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  // shoulder BR vung ra trc
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125);  
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  
        HAL_Delay(150); 

        // 3. Hạ gối cặp chéo 1 (Đạp mạnh xuống đất theo góc Stand_up)
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  // FL cắm đất
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  // BR cắm đất
        HAL_Delay(100);


        // ========================================================
        // NỬA CHU KỲ 2: Nhấc FR & BL
        // ========================================================
        
        // 4. Nhấc gối cặp chéo 2 (Thu chân lên 30 độ so với lúc đứng)
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); //  Nhấc FR
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115);  //  Nhấc BL
        HAL_Delay(100);

        // 5. Vung tới và Đẩy lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); 
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); 
        HAL_Delay(150);

        // 6. Hạ gối cặp chéo 2 (Đạp mạnh xuống đất theo góc Stand_up)
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); // FR cắm đất
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); // BL cắm đất
        HAL_Delay(100);
    }
		Stand_up();
}
void Walk_Backward(uint8_t steps) 
{
    for (uint8_t i = 0; i < steps; i++) 
    {
        // --- NỬA CHU KỲ 1 ---
        // 1. Nhấc gối FL & BR
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  
        HAL_Delay(100); 

        // 2. VUNG LÙI và ĐẨY TỚI
        // FL & BR (lơ lửng) vung ra sau | FR & BL (bám đất) đẩy tới trước
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  // FL lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); // BR lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  // FR tới
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); // BL tới
        HAL_Delay(150); 

        // 3. Hạ gối FL & BR
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  
        HAL_Delay(100);

        // --- NỬA CHU KỲ 2 ---
        // 4. Nhấc gối FR & BL
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115); 
        HAL_Delay(100);

        // 5. VUNG LÙI và ĐẨY TỚI
        // FR & BL (lơ lửng) vung ra sau | FL & BR (bám đất) đẩy tới trước
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125); // FR lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  // BL lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125); // FL tới
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  // BR tới
        HAL_Delay(150);

        // 6. Hạ gối FR & BL
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); 
        HAL_Delay(100);
    }
		Stand_up();
}

void Turn_Left(uint8_t steps) 
{
    // Rẽ Trái: Nửa trái (FL, BL) bước lùi - Nửa phải (FR, BR) bước tới
    for (uint8_t i = 0; i < steps; i++) 
    {
        // --- NỬA CHU KỲ 1: Nhấc FL & BR ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  
        HAL_Delay(100); 

        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  // FL lùi (bước lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); // BL tới (kéo thân lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  // BR tới (bước tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125); // FR lùi (kéo thân tới)
        HAL_Delay(150); 

        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  
        HAL_Delay(100);

        // --- NỬA CHU KỲ 2: Nhấc FR & BL ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115); 
        HAL_Delay(100);

        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  // FR tới (bước tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); // BR lùi (kéo thân tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  // BL lùi (bước lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125); // FL tới (kéo thân lùi)
        HAL_Delay(150);

        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); 
        HAL_Delay(100);
    }
		Stand_up();
}

void Turn_Right(uint8_t steps) 
{
    // Rẽ Phải: Nửa trái (FL, BL) bước tới - Nửa phải (FR, BR) bước lùi
    for (uint8_t i = 0; i < steps; i++) 
    {
        // --- NỬA CHU KỲ 1: Nhấc FL & BR ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  
        HAL_Delay(100); 

        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125); // FL tới (bước tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  // BL lùi (kéo thân tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); // BR lùi (bước lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  // FR tới (kéo thân lùi)
        HAL_Delay(150); 

        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  
        HAL_Delay(100);

        // --- NỬA CHU KỲ 2: Nhấc FR & BL ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115); 
        HAL_Delay(100);

        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125); // FR lùi (bước lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  // BR tới (kéo thân lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); // BL tới (bước tới)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  // FL lùi (kéo thân tới)
        HAL_Delay(150);

        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); 
        HAL_Delay(100);
    }
		Stand_up();
}

void Spin_Around(uint8_t cycles) 
{
    // Dùng nguyên lý của Turn_Right nhưng chớp nhoáng (Delay cực ngắn)
    for (uint8_t i = 0; i < cycles; i++) 
    {
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  
        HAL_Delay(70); 

        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125); 
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); 
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  
        HAL_Delay(100); 

        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  
        HAL_Delay(70);

        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115); 
        HAL_Delay(70);

        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125); 
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); 
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  
        HAL_Delay(100);

        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); 
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); 
        HAL_Delay(70);
    }
    Stand_up(); // Xoay xong thì trở về thế đứng chuẩn
}

void Jump_Pounce(void) 
{
    // BƯỚC 1: Cân bằng Vai (đưa Vai về điểm giữa của góc Tiến/Lùi)
    Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 95); 
    Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 95); 
    Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 80); 
    Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 80); 
    HAL_Delay(200);

    // BƯỚC 2: Nhún lấy đà (Thu Gối lên cực cao sát bụng)
    Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 90); 
    Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 90); 
    Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 90);  
    Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 90);   
    HAL_Delay(400); 

    // BƯỚC 3: Bật mạnh (Duỗi thẳng cẳng chân kịch kim)
    Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 0);  
    Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 0);  
    Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 180); 
    Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 180);  
    HAL_Delay(150); 

    // BƯỚC 4: Tiếp đất an toàn bằng hàm Stand_up của bạn
    Stand_up(); 
}

void Turn_Back(uint8_t steps) 
{
    // Xoay ngoắt 180 độ bằng cách pivot (xoay trụ) tốc độ cao
    // Nguyên lý: Tương tự rẽ phải nhưng đánh lái cực mạnh và nhanh
    for (uint8_t i = 0; i < steps; i++) 
    {
        // --- NỬA CHU KỲ 1: Nhấc FL & BR ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 65);  // Nhấc gối FL
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 65);  // Nhấc gối BR
        HAL_Delay(80); // Delay ngắn để tạo lực văng

        // Nửa Trái vươn tới (FL tới, BL lùi kéo thân tới) 
        // Nửa Phải gập lùi cực mạnh (BR lùi, FR tới kéo thân lùi)
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 125); // FL vung tới
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 55);  // BL đẩy lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 110); // BR vung lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 70);  // FR đẩy tới
        HAL_Delay(120); 

        // Hạ FL & BR phanh lại (Cắm xuống theo góc Stand_up)
        Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35);  
        HAL_Delay(80);

        // --- NỬA CHU KỲ 2: Nhấc FR & BL ---
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 115); // Nhấc gối FR
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 115); // Nhấc gối BL
        HAL_Delay(80);

        // Nửa Trái vươn tới - Nửa Phải gập lùi cực mạnh
        Set_Servo_Angle(&htim3, TIM_CHANNEL_2, 125); // FR vung lùi
        Set_Servo_Angle(&htim3, TIM_CHANNEL_3, 55);  // BR đẩy tới
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 110); // BL vung tới
        Set_Servo_Angle(&htim3, TIM_CHANNEL_1, 70);  // FL đẩy lùi
        HAL_Delay(120);

        // Hạ FR & BL phanh lại
        Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145);  
        Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145);  
        HAL_Delay(80);
    }
    
    // Gọi hàm Stand_up để đứng thẳng hiên ngang sau khi quay xong 180 độ
    Stand_up();
}
void Say_Hi(void) 
{
    // BƯỚC 1: Tư thế "Ngồi ngoan" (Dog-sitting)
    // - Hạ 2 đầu gối sau (BR, BL) xuống góc 90 độ (sát đất)
    // - Giữ 2 đầu gối trước (FL, FR) đứng thẳng để ngẩng cao đầu
    Set_Servo_Angle(&htim2, TIM_CHANNEL_3, 35); // BR gập sát bụng
    Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 145); // BL gập sát bụng
    Set_Servo_Angle(&htim2, TIM_CHANNEL_1, 35); // FL chống thẳng (giữ nguyên góc Stand_up)
    Set_Servo_Angle(&htim2, TIM_CHANNEL_2, 145); // FR chống thẳng (giữ nguyên góc Stand_up)
    HAL_Delay(400); // Chờ lấy thăng bằng

    // BƯỚC 2: Giơ "tay" lên trời (Nhấc bổng chân FR)
    // Đứng đang là 145 độ, ngang bụng là 90 độ -> Góc 45 độ sẽ là chĩa hất lên trời
    Set_Servo_Angle(&htim2, TIM_CHANNEL_4, 45); 
    HAL_Delay(300);

    // BƯỚC 3: Vẫy tay (Lắc khớp vai Shoulder của FR)
    // Quạt qua quạt lại 3 lần
    for (uint8_t i = 0; i < 3; i++) 
    {
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 40);  // Quạt ra ngoài
        HAL_Delay(200);
        Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 140); // Quạt vào trong
        HAL_Delay(200);
    }

    // BƯỚC 4: Thu vai về vị trí nhìn thẳng
    Set_Servo_Angle(&htim3, TIM_CHANNEL_4, 90);
    HAL_Delay(200);

    // BƯỚC 5: Gọi lại hàm Stand_up() để robot đứng thẳng dậy như cũ
    Stand_up();
}
/* ==================================================================== */
/* HÀM HỖ TRỢ: Vẽ khuôn mặt cơ bản (Mặt vàng, 2 mắt đen)                */
/* ==================================================================== */
void Draw_Base_Face(uint16_t skin_color) {
    // Xoá nền đen
    ST7789_Fill_Color(BLACK);
    
    // Vẽ khuôn mặt (tâm 120,120, bán kính 100)
    ST7789_DrawFilledCircle(120, 120, 100, skin_color);
    
    // Vẽ 2 mắt (x=85 và x=155, y=90, bán kính 15)
    ST7789_DrawFilledCircle(85, 90, 15, BLACK);
    ST7789_DrawFilledCircle(155, 90, 15, BLACK);
}

/* ==================================================================== */
/* 1. BIỂU CẢM VUI (HAPPY)                                              */
/* ==================================================================== */
void Draw_Face_Happy(void) {
    // Gọi lại hàm khuôn mặt gốc (mặt vàng, 2 mắt đen)
    Draw_Base_Face(YELLOW);
    
    // 1. Thêm 2 má hồng chúm chím để phá nét "chú hề"
    ST7789_DrawFilledCircle(70, 115, 10, RED);   // Má trái
    ST7789_DrawFilledCircle(170, 115, 10, RED);  // Má phải
    
    // 2. Chỉnh lại nụ cười mỏng và hiền hơn
    // Bán kính giảm (30 thay vì 40)
    // Tâm hình đè (135) chỉ cách hình gốc (140) đúng 5 pixel để tạo nét mỏng
    ST7789_DrawFilledCircle(120, 140, 30, BLACK);   // Nền đen của miệng
    ST7789_DrawFilledCircle(120, 135, 32, YELLOW);  // Hình vàng đè lên sát hơn, bán kính to hơn tí để gọt 2 mép
}

/* ==================================================================== */
/* 2. BIỂU CẢM BUỒN (SAD)                                               */
/* ==================================================================== */
void Draw_Face_Sad(void) {
    Draw_Base_Face(YELLOW);
    
    // Vẽ miệng mếu bằng thủ thuật chồng hình tròn
    // Tròn đen bên trên, tròn vàng đè dưới để tạo hình trăng khuyết úp
    ST7789_DrawFilledCircle(120, 160, 40, BLACK);
    ST7789_DrawFilledCircle(120, 175, 45, YELLOW); 
}

/* ==================================================================== */
/* 3. BIỂU CẢM KHÓC (CRYING)                                            */
/* ==================================================================== */
void Draw_Face_Crying(void) {
    Draw_Face_Sad(); // Lấy khuôn mặt buồn làm gốc
    
    // Vẽ 2 dòng nước mắt màu xanh
    ST7789_DrawFilledRectangle(75, 115, 20, 45, BLUE);  // Nước mắt trái
    ST7789_DrawFilledRectangle(145, 115, 20, 45, BLUE); // Nước mắt phải
}

/* ==================================================================== */
/* 4. BIỂU CẢM GIẬN DỮ / SẦU NỘ (ANGRY)                                 */
/* ==================================================================== */
void Draw_Face_Angry(void) {
    // Mặt giận thì chuyển sang màu ĐỎ cho ngầu
    Draw_Base_Face(RED);
    
    // Vẽ lông mày xếch xuống (Dùng hàm vẽ Line, vẽ sát nhau để tạo độ dày)
    // Lông mày trái
    ST7789_DrawLine(60, 60, 105, 85, BLACK);
    ST7789_DrawLine(60, 61, 105, 86, BLACK);
    ST7789_DrawLine(60, 62, 105, 87, BLACK);
    // Lông mày phải
    ST7789_DrawLine(180, 60, 135, 85, BLACK);
    ST7789_DrawLine(180, 61, 135, 86, BLACK);
    ST7789_DrawLine(180, 62, 135, 87, BLACK);
    
    // Vẽ miệng hình chữ nhật (nghiến răng/căng thẳng)
    ST7789_DrawFilledRectangle(90, 160, 60, 10, BLACK);
}

/* ==================================================================== */
/* HÀM DEMO: Chạy thử các vòng lặp biểu cảm                             */
/* ==================================================================== */
void Show_Emotions_Demo(void) {
    Draw_Face_Happy();
    HAL_Delay(2000); // Đợi 2 giây (Dùng hàm HAL của STM32)
    
    Draw_Face_Sad();
    HAL_Delay(2000);
    
    Draw_Face_Crying();
    HAL_Delay(2000);
    
    Draw_Face_Angry();
    HAL_Delay(2000);
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  MX_SPI2_Init();
  MX_USART3_UART_Init();
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
	ST7789_Init();
	Draw_Face_Happy();
//  ST7789_Test();
  while (1)
  {
      if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_RXNE) == SET)
      {
          HAL_UART_Receive(&huart3, &rx_byte, 1, 1);
          switch (rx_state) 
          {
              case 0: 
                  if (rx_byte == 0xAA) rx_state = 1; 
                  break;
              case 1: 
                  temp_cmd = rx_byte; 
                  rx_state = 2; 
                  break;
              case 2: 
                  if (rx_byte == 0xFF) {
                      active_cmd = temp_cmd;
                      new_cmd_flag = 1; // �� nh?n d? khung 3 byte, b?t c?
                  }
                  rx_state = 0; 
                  break;
          }
      }

      if (new_cmd_flag == 1)
      {
          new_cmd_flag = 0; 
          
          switch (active_cmd) 
          {
              case 0: //move forward
									Walk_Forward(5);
                  break;
              case 1://move backward
									Walk_Backward(5);
                  break;
              case 2: //turn left
									Turn_Left(3);
									break;
              case 3: //turn right
									Turn_Right(3);
                  break;          
              case 4: //stop moving 
									Stop_Moving();
                  break;
              case 5: //spin around
									Spin_Around(3);
                  break;
              case 6: //stand up
									Stand_up();
                  break;
              case 7://lie down
									Stop_Moving();
                  break;
              case 8://turn back
                  Turn_Back(5); 
                  break;
              case 9://jumping
                  Jump_Pounce();
                  break;
							case 10: //happy
									Draw_Face_Happy();
									break;
							case 11: // sad
									Draw_Face_Sad();
									break;
							case 12: // angry
									Draw_Face_Angry();
									break;
							case 13: // crying
									Draw_Face_Crying();
									break;
							case 14: // say good bye
									Say_Hi();
									break;
              default:
									Show_Emotions_Demo();
                  break;
          }
      }
		}
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV8;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_1LINE;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 71;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 20000;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 71;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 20000;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, RST_Pin|DC_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CS_GPIO_Port, CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : RST_Pin DC_Pin */
  GPIO_InitStruct.Pin = RST_Pin|DC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : CS_Pin */
  GPIO_InitStruct.Pin = CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
