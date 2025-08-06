/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//#include <google.h>
//#include <Vietnam.h>
//#include <girl.h>
#include "string.h"
//#include <button.h>
#include "Data_frame.h"
#include <stdint.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

DCMI_HandleTypeDef hdcmi;
DMA_HandleTypeDef hdma_dcmi;

DMA2D_HandleTypeDef hdma2d;

LTDC_HandleTypeDef hltdc;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_DCMI_Init(void);
static void MX_DMA2D_Init(void);
static void MX_LTDC_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define WIDTH 640 
#define HEIGHT 480

#define SIZE_BUFFER_1_FRAME 28800
#define SIZE_BUFFER_ROW 120
#define LENGTH_DCMI 28800 

#define ADDRESS_RAM_1 0x24061000
#define ADDRESS_RAM_2 0x240A0000

//uint32_t CLUT[8] = {0}; 

volatile uint8_t flag_capture = 0;
volatile uint8_t flag_average_frames = 0;

//__attribute__((section(".buffer_capture")))
//__attribute__((aligned(32)))
uint8_t buffer_capture[240][120] = {0};
//uint8_t buffer_capture_swap[240][120] = {0};
uint8_t buffer_row[120] = {0};

uint16_t buffer_a_16bit[HEIGHT][WIDTH] = {0};


uint16_t rgb111_to_rgb565_lut[8] = {
    0x0000, // 000
    0x0001, // 001
    0x0020, // 010
    0x0021, // 011
    0x0800, // 100
    0x0801, // 101
    0x0820, // 110
    0x0821  // 111
};
uint16_t rgb111_to_rgb565_lut_2[8] = {
    0x0000, // 000
    0x001F, // 001
    0x07E0, // 010
    0x07FF, // 011
    0xF800, // 100
    0xF81F, // 101
    0xFFE0, // 110
    0xFFFF  // 111
};

void rgb111_convert_16bits(uint8_t *buffer_input, uint8_t buffer_output[HEIGHT][WIDTH], uint16_t row)
{
    for (uint16_t i = 0; i < SIZE_BUFFER_ROW; i += 3) {

        uint32_t data = (buffer_input[i] << 16) | (buffer_input[i+1] << 8) | buffer_input[i+2];
	
        for (int j = 0; j < 8; j++) {
            uint8_t pixel_rgb111 = ((data >> (21 - j * 3)) & 0x07); 
            uint8_t byte1 = pixel_rgb111;
            uint8_t byte2 = pixel_rgb111;
					
            uint16_t x = ((i/3) * 8 + j) * 2;
					
            buffer_output[row][x] = byte1;
            buffer_output[row][x + 1] = byte2;
						buffer_output[row+1][x] = byte1;
            buffer_output[row+1][x + 1] = byte2;
        }
    } 
}



void Fill_Lookup8bit(uint8_t color8bit, uint8_t (*data)[WIDTH], uint32_t start_row, uint32_t stop_row, uint32_t start_colum, uint32_t stop_colum)
{
		for(uint32_t i = start_row; i < stop_row; i++) {
			for(uint32_t j = start_colum; j < stop_colum; j++)
			{
				data[i][j] = color8bit; 
			}				    
    }
}	


//void CLUT_Init()
//{
//	
//	CLUT[0x00] = 0xFF000000; //black
//	CLUT[0x01] = 0xFF0000FF; //blue
//	CLUT[0x02] = 0xFF00FF00; //green
//	CLUT[0x03] = 0xFF00FFFF; //green and blue = bright blue
//	CLUT[0x04] = 0xFFFF0000; //red
//	CLUT[0x05] = 0xFFFF00FF; //red and blue = purple
//	CLUT[0x06] = 0xFFFFFF00; //red and green = yellow
//	CLUT[0x07] = 0xFFFFFFFF; //white
////	for (int i = 0; i < 256; i++)
////	{
////		uint8_t r3 = (i >> 5) & 0x07;
////		uint8_t g3 = (i >> 2) & 0x07;
////		uint8_t b2 = i & 0x03;

////		uint8_t r8 = (r3 * 255) / 7;
////		uint8_t g8 = (g3 * 255) / 7;
////		uint8_t b8 = (b2 * 255) / 3;

////		CLUT[i] = (r8 << 16) | (g8 << 8) | b8;
////	}
//	DMA2D_CLUTCfgTypeDef LUTconfig = {
//		.pCLUT = CLUT,          
//		.CLUTColorMode = DMA2D_CCM_ARGB8888, 
//		.Size = 8    
//	};	
//  HAL_DMA2D_CLUTLoad_IT(&hdma2d, LUTconfig, 1);
//}



void Fill_RGB565(uint16_t color8bit, uint16_t data[HEIGHT][WIDTH], uint32_t start_row, uint32_t stop_row, uint32_t start_colum, uint32_t stop_colum)
{
	for(uint32_t i = start_row; i < stop_row; i++) {
			for(uint32_t j = start_colum; j < stop_colum; j++)
			{
				data[i][j] = color8bit; 
			}				    
    }
}

//void process_single_frame(uint8_t buf1[240][120], uint16_t buffer_output[HEIGHT][WIDTH]) {
//	
//	register uint32_t i = 0;
//	register uint32_t j = 0;
//	register uint32_t k = 0;

//	register uint16_t row = 0;
//	register uint16_t colum = 0;

//	uint32_t data[8];
//	uint8_t pixel_data;
//	
//	for (i = 0; i < 120; i += 8) {
//		uint8_t *lines[8] = {
//			&buf1[i][0],
//			&buf1[i + 1][0],
//			&buf1[i + 2][0],
//			&buf1[i + 3][0],
//			&buf1[i + 4][0],
//			&buf1[i + 5][0],
//			&buf1[i + 6][0],
//			&buf1[i + 7][0],
//		};
//			
////			uint8_t *line0 = &buf1[i][0];
////			uint8_t *line1 = &buf1[i + 1][0];
////			uint8_t *line2 = &buf1[i + 2][0];
////			uint8_t *line3 = &buf1[i + 3][0];


//		for (j = 0; j < 120; j += 3){
//			for(int line = 0; line < 8; line++)
//			{
//				data[line] = (lines[line][j] << 16) | (lines[line][j+1] << 8) | (lines[line][j+2]); 
//			}
////			data[0] = (line0[j] << 16) | (line0[j + 1] << 8) | line0[j + 2];
////			data[1] = (line1[j] << 16) | (line1[j + 1] << 8) | line1[j + 2];
////			data[2] = (line2[j] << 16) | (line2[j + 1] << 8) | line2[j + 2];
////			data[3] = (line3[j] << 16) | (line3[j + 1] << 8) | line3[j + 2];
//			
//			uint16_t c = (j/3) * 8;
//				/*-----------------------------LOOP-------------------------------------*/
//			for (k = 0; k < 8; k++) {
//					colum = (c + k) * 2;
//					uint8_t shift = 21 - (k * 3);		

//					/*--------Handle line 1----------*/
//					pixel_data = (data[0] >> shift) & 0x07;							
//					
//					buffer_output[row][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 1][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 1][colum + 1] = rgb111_to_rgb565_lut[pixel_data];

//					/*--------Handle line 2----------*/
//					pixel_data = (data[1] >> shift) & 0x07;
//				
//					buffer_output[row +	2][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 2][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 3][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 3][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//						
//					/*--------Handle line 3----------*/
//					pixel_data = (data[2] >> shift) & 0x07;
//				
//					buffer_output[row +	4][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 4][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 5][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 5][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					
//					/*--------Handle line 4----------*/
//					pixel_data = (data[3] >> shift) & 0x07;
//				
//					buffer_output[row +	6][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 6][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 7][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 7][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					
//					/*--------Handle line 5----------*/
//					pixel_data = (data[4] >> shift) & 0x07;							
//					
//					buffer_output[row + 8][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 8][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 9][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 9][colum + 1] = rgb111_to_rgb565_lut[pixel_data];

//					/*--------Handle line 6----------*/
//					pixel_data = (data[5] >> shift) & 0x07;
//				
//					buffer_output[row +	10][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 10][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 11][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 11][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//						
//					/*--------Handle line 7----------*/
//					pixel_data = (data[6] >> shift) & 0x07;
//				
//					buffer_output[row +	12][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 12][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 13][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 13][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					
//					/*--------Handle line 8----------*/
//					pixel_data = (data[7] >> shift) & 0x07;
//				
//					buffer_output[row +	14][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 14][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 15][colum] = rgb111_to_rgb565_lut[pixel_data];
//					buffer_output[row + 15][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//				}
//		}
//		row += 16;
//	}
//}
void test_process_frame_0(uint8_t buf1[240][120], uint16_t buffer_output[HEIGHT][WIDTH])
{
	register int i = 0;
	register int j = 0;
	register int k = 0;

	register uint16_t row = 0;
	register uint16_t colum = 0;

	uint32_t data[8] = {0};
	uint8_t pixel_data;
	
	for (i = 0; i < 240; i += 8) {
		uint8_t *lines[8] = {
			&buf1[i][0],
			&buf1[i + 1][0],
			&buf1[i + 2][0],
			&buf1[i + 3][0],
			&buf1[i + 4][0],
			&buf1[i + 5][0],
			&buf1[i + 6][0],
			&buf1[i + 7][0],
		};
			
//			uint8_t *line0 = &buf1[i][0];
//			uint8_t *line1 = &buf1[i + 1][0];
//			uint8_t *line2 = &buf1[i + 2][0];
//			uint8_t *line3 = &buf1[i + 3][0];

		for (j = 0; j < 120; j += 3){
			for(int line = 0; line < 8; line++)
			{
				data[line] = (lines[line][j] << 16) | (lines[line][j+1] << 8) | (lines[line][j+2]); 
			}
//			data[0] = (line0[j] << 16) | (line0[j + 1] << 8) | line0[j + 2];
//			data[1] = (line1[j] << 16) | (line1[j + 1] << 8) | line1[j + 2];
//			data[2] = (line2[j] << 16) | (line2[j + 1] << 8) | line2[j + 2];
//			data[3] = (line3[j] << 16) | (line3[j + 1] << 8) | line3[j + 2]; 
			
			uint16_t c = (j/3) * 8;
				/*-----------------------------LOOP-------------------------------------*/
			for (k = 0; k < 8; k++) {
					colum = (c + k) * 2;
					int shift = 21 - (k * 3);		

					/*--------------------------------------------------------Handle line 1----------------------------------------------------------------*/
					pixel_data = (data[0] >> shift) & 0x07;							
					buffer_output[row][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 1][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 1][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];

					/*--------------------------------------------------------Handle line 2----------------------------------------------------------------*/
					pixel_data = (data[1] >> shift) & 0x07;							
					buffer_output[row + 2][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 2][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 3][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 3][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					
					/*--------------------------------------------------------Handle line 3----------------------------------------------------------------*/
					pixel_data = (data[2] >> shift) & 0x07;							
					buffer_output[row + 4][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 4][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 5][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 5][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					
					/*--------------------------------------------------------Handle line 4----------------------------------------------------------------*/
					pixel_data = (data[3] >> shift) & 0x07;							
					buffer_output[row + 6][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 6][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 7][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 7][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];

					/*--------------------------------------------------------Handle line 5----------------------------------------------------------------*/
					pixel_data = (data[4] >> shift) & 0x07;							
					buffer_output[row + 8][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 8][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 9][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 9][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
				
					/*--------------------------------------------------------Handle line 6----------------------------------------------------------------*/
					pixel_data = (data[5] >> shift) & 0x07;							
					buffer_output[row + 10][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 10][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 11][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 11][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					
					/*--------------------------------------------------------Handle line 7----------------------------------------------------------------*/
					pixel_data = (data[6] >> shift) & 0x07;							
					buffer_output[row + 12][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 12][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 13][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 13][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					
					/*--------------------------------------------------------Handle line 8----------------------------------------------------------------*/
					pixel_data = (data[7] >> shift) & 0x07;							
					buffer_output[row + 14][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 14][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 15][colum] = rgb111_to_rgb565_lut_2[pixel_data];
					buffer_output[row + 15][colum + 1] = rgb111_to_rgb565_lut_2[pixel_data];
					
				}
		}
		row += 16;
	}
}

void process_single_frame(uint8_t buf1[240][120], uint16_t buffer_output[HEIGHT][WIDTH], uint8_t index){
	
	register int i = 0;
	register int j = 0;
	register int k = 0;

	register uint16_t row = 0;
	register uint16_t colum = 0;

	uint32_t data[8] = {0};
	uint8_t pixel_data;
	
	for (i = 0; i < 240; i += 8) {
		uint8_t *lines[8] = {
			&buf1[i][0],
			&buf1[i + 1][0],
			&buf1[i + 2][0],
			&buf1[i + 3][0],
			&buf1[i + 4][0],
			&buf1[i + 5][0],
			&buf1[i + 6][0],
			&buf1[i + 7][0],
		};
			
//			uint8_t *line0 = &buf1[i][0];
//			uint8_t *line1 = &buf1[i + 1][0];
//			uint8_t *line2 = &buf1[i + 2][0];
//			uint8_t *line3 = &buf1[i + 3][0];

		for (j = 0; j < 120; j += 3){
			for(int line = 0; line < 8; line++)
			{
				data[line] = (lines[line][j] << 16) | (lines[line][j+1] << 8) | (lines[line][j+2]); 
			}
//			data[0] = (line0[j] << 16) | (line0[j + 1] << 8) | line0[j + 2];
//			data[1] = (line1[j] << 16) | (line1[j + 1] << 8) | line1[j + 2];
//			data[2] = (line2[j] << 16) | (line2[j + 1] << 8) | line2[j + 2];
//			data[3] = (line3[j] << 16) | (line3[j + 1] << 8) | line3[j + 2];
			
			uint8_t r = 0;
			uint8_t g = 0;
			uint8_t b = 0;
			
			uint8_t cnt_red = 0;                  
			uint8_t cnt_green = 0;
			uint8_t cnt_blue = 0;
			
			uint16_t c = (j/3) * 8;
				/*-----------------------------LOOP-------------------------------------*/
			for (k = 0; k < 8; k++) {
					colum = (c + k) * 2;
					int shift = 21 - (k * 3);		

					/*--------------------------------------------------------Handle line 1----------------------------------------------------------------*/
					pixel_data = (data[0] >> shift) & 0x07;							
					                
					if(index == 0)
					{
						buffer_output[row][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 1][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 1][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index < NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;

						buffer_output[row][colum] = final_rgb;
						buffer_output[row][colum + 1] = final_rgb;
						buffer_output[row + 1][colum] = final_rgb;
						buffer_output[row + 1][colum + 1] = final_rgb;
					}

					/*--------------------------------------------------------Handle line 2----------------------------------------------------------------*/
					pixel_data = (data[1] >> shift) & 0x07;							
					
					if(index == 0)
					{ 
						buffer_output[row + 2][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 2][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 3][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 3][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index < NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 2][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 2][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 2][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 2][colum] = final_rgb ;
						buffer_output[row + 2][colum + 1] = final_rgb;
						buffer_output[row + 3][colum] = final_rgb;
						buffer_output[row + 3][colum + 1] = final_rgb;
					}
					
					
					/*--------------------------------------------------------Handle line 3----------------------------------------------------------------*/
					pixel_data = (data[2] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 4][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 4][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 5][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 5][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index < NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 4][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 4][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 4][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 4][colum] = final_rgb ;
						buffer_output[row + 4][colum + 1] = final_rgb;
						buffer_output[row + 5][colum] = final_rgb;
						buffer_output[row + 5][colum + 1] = final_rgb;
					}
					
					
					/*--------------------------------------------------------Handle line 4----------------------------------------------------------------*/
					pixel_data = (data[3] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 6][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 6][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 7][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 7][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index <= NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 6][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 6][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 6][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 6][colum] = final_rgb ;
						buffer_output[row + 6][colum + 1] = final_rgb;
						buffer_output[row + 7][colum] = final_rgb;
						buffer_output[row + 7][colum + 1] = final_rgb;
					}

					
					/*--------------------------------------------------------Handle line 5----------------------------------------------------------------*/
					pixel_data = (data[4] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 8][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 8][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 9][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 9][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index <= NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 8][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 8][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 8][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 8][colum] = final_rgb ;
						buffer_output[row + 8][colum + 1] = final_rgb;
						buffer_output[row + 9][colum] = final_rgb;
						buffer_output[row + 9][colum + 1] = final_rgb;
					}
					
					/*--------------------------------------------------------Handle line 6----------------------------------------------------------------*/
					pixel_data = (data[5] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 10][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 10][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 11][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 11][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index <= NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 10][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 10][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 10][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 10][colum] = final_rgb;
						buffer_output[row + 10][colum + 1] = final_rgb;
						buffer_output[row + 11][colum] = final_rgb;
						buffer_output[row + 11][colum + 1] = final_rgb;
					}
					
					
					/*--------------------------------------------------------Handle line 7----------------------------------------------------------------*/
					pixel_data = (data[6] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 12][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 12][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 13][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 13][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index <= NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 12][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 12][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 12][colum]) & 0x1F) + b;
						
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 12][colum] = final_rgb ;
						buffer_output[row + 12][colum + 1] = final_rgb;
						buffer_output[row + 13][colum] = final_rgb;
						buffer_output[row + 13][colum + 1] = final_rgb;
					}
					
					
					/*--------------------------------------------------------Handle line 8----------------------------------------------------------------*/
					pixel_data = (data[7] >> shift) & 0x07;							
					
					if(index == 0)
					{
						buffer_output[row + 14][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 14][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 15][colum] = rgb111_to_rgb565_lut[pixel_data];
						buffer_output[row + 15][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
					}
					else if(index >= 1 && index < NUMBER)
					{
						r = (pixel_data >> 2) & 0x01;
						g = (pixel_data >> 1) & 0x01;
						b = (pixel_data) & 0x01;
						
						cnt_red = ((buffer_output[row + 14][colum] >> 11)  & 0x1F) + r;
						cnt_green = ((buffer_output[row + 14][colum] >> 5)  & 0x3F) + g;
						cnt_blue = ((buffer_output[row + 14][colum]) & 0x1F) + b;
					 	
						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
						
						buffer_output[row + 14][colum] = final_rgb ;
						buffer_output[row + 14][colum + 1] = final_rgb;
						buffer_output[row + 15][colum] = final_rgb;
						buffer_output[row + 15][colum + 1] = final_rgb;
					}
					
				}
		}
		row += 16;
	}
}

//void process_single_frame(uint8_t buf1[240][120], uint16_t buffer_output[HEIGHT][WIDTH], uint8_t index){
//	
//	register int i = 0;
//	register int j = 0;
//	register int k = 0;

//	register uint16_t row = 0;
//	register uint16_t colum = 0;

//	uint32_t data = 0;
//	uint8_t pixel_data;
//	
//	for (i = 0; i < 240; i += 1) {
//		uint8_t *lines = &buf1[i][0];

//		for (j = 0; j < 120; j += 3){
//			data = (lines[j] << 16) | (lines[j+1] << 8) | (lines[j+2]); 

//			
//			uint8_t r = 0;
//			uint8_t g = 0;
//			uint8_t b = 0;
//			
//			uint8_t cnt_red = 0;                  
//			uint8_t cnt_green = 0;
//			uint8_t cnt_blue = 0;
//			
//			uint16_t c = (j/3) * 8;
//				/*-----------------------------LOOP-------------------------------------*/
//			for (k = 0; k < 8; k++) {
//					colum = (c + k) * 2;
//					int shift = 21 - (k * 3);		

//					/*--------------------------------------------------------Handle line----------------------------------------------------------------*/
//					pixel_data = (data >> shift) & 0x07;							
//					                
//					if(index == 0)
//					{
//						buffer_output[row][colum] = rgb111_to_rgb565_lut[pixel_data];
//						buffer_output[row][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//						buffer_output[row + 1][colum] = rgb111_to_rgb565_lut[pixel_data];
//						buffer_output[row + 1][colum + 1] = rgb111_to_rgb565_lut[pixel_data];
//					}
//					else if(index >= 1 && index < NUMBER)
//					{
//						r = (pixel_data >> 2) & 0x01;
//						g = (pixel_data >> 1) & 0x01;
//						b = (pixel_data >> 0) & 0x01;
//						
//						cnt_red = ((buffer_output[row][colum] >> 11)  & 0x1F) + r;
//						cnt_green = ((buffer_output[row][colum] >> 5)  & 0x3F) + g;
//						cnt_blue = ((buffer_output[row][colum]) & 0x1F) + b;
//						
//						uint16_t final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;

//						buffer_output[row][colum] = final_rgb;
//						buffer_output[row][colum + 1] = final_rgb;
//						buffer_output[row + 1][colum] = final_rgb;
//						buffer_output[row + 1][colum + 1] = final_rgb;
//					}			
//				}
//		}
//		row += 2;
//	}
//}

void average_Frames(uint16_t buffer_output[HEIGHT][WIDTH])
{
	register int i = 0;
	register int j = 0;
	register int k = 0;

	register uint16_t row = 0;
	register uint16_t colum = 0;
	uint16_t final_rgb = 0;
	for (i = 0; i < 240; i += 1) {
		for (j = 0; j < 120; j += 3){
			
			uint8_t cnt_red = 0;                  
			uint8_t cnt_green = 0;
			uint8_t cnt_blue = 0;
			
			uint16_t c = (j/3) * 8;
				/*-----------------------------LOOP-------------------------------------*/
			for (k = 0; k < 8; k++) {
					colum = (c + k) * 2;

					/*--------------------------------------------------------Handle line----------------------------------------------------------------*/
		
					cnt_red = (((buffer_output[row][colum] >> 11)  & 0x1F) * 32 / NUMBER);
					cnt_green = ((buffer_output[row][colum] >> 5)  & 0x3F) * 64 / NUMBER;
					cnt_blue = ((buffer_output[row][colum]) & 0x1F) * 32 / NUMBER;
					
					final_rgb = (cnt_red << 11) | (cnt_green << 5) | cnt_blue;
					
					buffer_output[row][colum] = final_rgb;
					buffer_output[row][colum + 1] = final_rgb;
					buffer_output[row + 1][colum] = final_rgb;
					buffer_output[row + 1][colum + 1] = final_rgb;
			}
		}
	}
	row += 2;
}

void test()
{
	GPIOC->BSRR = GPIO_PIN_12;
	process_single_frame(Data_Frame_1, buffer_a_16bit, 0);
	GPIOC->BSRR = (uint32_t)GPIO_PIN_12 << 16U;
	
	process_single_frame(Data_Frame_2, buffer_a_16bit, 1);
	
	GPIOC->BSRR = GPIO_PIN_12;
	process_single_frame(Data_Frame_3, buffer_a_16bit, 2);
	GPIOC->BSRR = (uint32_t)GPIO_PIN_12 << 16U;
	

	
	process_single_frame(Data_Frame_4, buffer_a_16bit, 3);
	process_single_frame(Data_Frame_5, buffer_a_16bit, 4);
	process_single_frame(Data_Frame_6, buffer_a_16bit, 5);
	process_single_frame(Data_Frame_7, buffer_a_16bit, 6);
	process_single_frame(Data_Frame_8, buffer_a_16bit, 7);
	process_single_frame(Data_Frame_9, buffer_a_16bit, 8);
	process_single_frame(Data_Frame_10, buffer_a_16bit, 9);
	
	GPIOC->BSRR = GPIO_PIN_12;
	average_Frames(buffer_a_16bit);
	GPIOC->BSRR = (uint32_t)GPIO_PIN_12 << 16U;
		
}

void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef *hdcmi)
{
	HAL_DCMI_Stop(hdcmi);
//	HAL_UART_Transmit(&huart2, (uint8_t*)buffer_capture, sizeof(buffer_capture), HAL_MAX_DELAY);
	flag_capture = 1;
}
void HAL_DCMI_ErrorCallback(DCMI_HandleTypeDef *hdcmi)
{
		flag_capture = 3;
}
void HAL_DCMI_LineEventCallback(DCMI_HandleTypeDef *hdcmi)
{
//	HAL_DCMI_Stop(hdcmi);
	HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_0);
	flag_capture = 2;
}
void HAL_DCMI_VsyncEventCallback(DCMI_HandleTypeDef *hdcmi)
{
//	HAL_DCMI_Stop(hdcmi);
//		HAL_UART_Transmit(&huart2, (uint8_t*)buffer_capture, sizeof(buffer_capture), HAL_MAX_DELAY);
	
	flag_capture = 4;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	
  /* USER CODE END 1 */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_DCMI_Init();
  MX_DMA2D_Init();
  MX_LTDC_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_SET); // MODE DE
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
//	HAL_LTDC_SetAddress(&hltdc, (uint32_t)buffer_a_16bit , 0);
	HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)buffer_capture, sizeof(buffer_capture));
//	HAL_DCMI_Init(&hdcmi);
	__HAL_DCMI_ENABLE_IT(&hdcmi, DCMI_IT_FRAME | DCMI_IT_LINE);
	__HAL_DCMI_ENABLE_IT(&hdcmi, DCMI_IT_ERR | DCMI_IT_OVR);

//	CLUT_Init();
//	HAL_LTDC_Reload(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);
	

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
				if(GPIOA->IDR & GPIO_PIN_4)  // N?u PA4 = HIGH
				{
						HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0); // Ð?o tr?ng thái PA0
				}

//		for(uint8_t i = 0; i<240; i++)
//		{
//				rgb111_convert_16bits_debug(Data_Frame[i], buffer_a_8bit, ROW_buffer8bit);
//				rgb111_convert_16bits_debug(Data_Frame[i], buffer_a_8bit, ROW_buffer8bit+1);
//				ROW_buffer8bit+=2;
//				HAL_Delay(1);
//				if(ROW_buffer8bit >= HEIGHT)
//				{
//					HAL_DMA2D_PollForTransfer(&hdma2d, HAL_MAX_DELAY);
//					HAL_DMA2D_Start(&hdma2d, (uint32_t)buffer_a_8bit, hltdc.LayerCfg[0].FBStartAdress , hltdc.LayerCfg[0].ImageHeight , hltdc.LayerCfg[0].ImageWidth);
//					ROW_buffer8bit = 0;
//				}
//		}
//		if(flag_capture == 1)
//		{		
//			
//				if(ROW_buffer8bit >= HEIGHT)
//				{
//					HAL_DMA2D_Start_IT(&hdma2d, (uint32_t)buffer_a_8bit, hltdc.LayerCfg[0].FBStartAdress , hltdc.LayerCfg[0].ImageHeight , hltdc.LayerCfg[0].ImageWidth);
//					ROW_buffer8bit = 0;
//				}

//					rgb111_convert_16bits(buffer_capture, buffer_a_8bit, ROW_buffer8bit);
//					ROW_buffer8bit+=2;						
//				flag_capture = 0;
//		}

//		ROW_buffer8bit = 0;
//		if(flag_capture == 1)
//		{		
//			HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET);
//			
//			HAL_DCMI_Stop(&hdcmi);
//			for (uint16_t i = 0; i < 240; i++) {
//				for(uint16_t j = 0; j < 120; j+= 3)
//				{
//					uint32_t data = (buffer_capture[i][j] << 16) | (buffer_capture[i][j+1] << 8) | buffer_capture[i][j+2];
//					
//					for (int k = 0; k < 8; k++) {
//							uint8_t pixel_rgb111 = ((data >> (21 - k * 3)) & 0x07); 
//							uint8_t byte1 = pixel_rgb111;
//							uint8_t byte2 = pixel_rgb111;
//						
//							uint16_t x = ((j/3) * 8 + k) * 2;
//						
//							buffer_a_8bit[ROW_buffer8bit][x] = byte1;
//							buffer_a_8bit[ROW_buffer8bit][x + 1] = byte2;
//							buffer_a_8bit[ROW_buffer8bit+1][x] = byte1;
//							buffer_a_8bit[ROW_buffer8bit+1][x + 1] = byte2;
//					}			
//				} 
//				ROW_buffer8bit+=2;
//			}
//      
//			while(flag_capture_2 == 0){};
//			flag_capture_2 = 0;
//			HAL_DMA2D_Start_IT(&hdma2d, (uint32_t)buffer_a_8bit, hltdc.LayerCfg[0].FBStartAdress , hltdc.LayerCfg[0].ImageHeight , hltdc.LayerCfg[0].ImageWidth);
//			HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)buffer_capture, LENGTH_DCMI);
//			HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_RESET);
//				
//			flag_capture = 0;
//		}

//	if(flag_capture == 1)
//	{
//		HAL_DCMI_Stop(&hdcmi);
//		
//		process_single_frame(buffer_capture_1, buffer_a_16bit);
//		HAL_DMA2D_Start(&hdma2d, (uint32_t)buffer_a_16bit, hltdc.LayerCfg[0].FBStartAdress, hltdc.LayerCfg[0].ImageHeight , hltdc.LayerCfg[0].ImageWidth);
//		flag_capture = 0;
//		
//		HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)buffer_capture_1, LENGTH_DCMI);
//	}
	/************************************************/
//		if(flag_average_frames == 1)
//		{
////			GPIOC->BSRR = GPIO_PIN_12;
//			average_Frames(buffer_a_16bit);
//			HAL_LTDC_SetAddress(&hltdc, (uint32_t)buffer_a_16bit , 0);
//			
//			flag_average_frames = 0;
//			HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)buffer_capture, LENGTH_DCMI);
////			GPIOC->BSRR = (uint32_t)GPIO_PIN_12 << 16U;
//		}
 		
//		if(flag_capture == 1)
//		{			
//			test_process_frame_0(buffer_capture, buffer_a_16bit);
//			HAL_LTDC_SetAddress(&hltdc, (uint32_t)buffer_a_16bit , 0);
//			flag_capture = 0;
//			HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)buffer_capture, sizeof(buffer_capture));

//			__HAL_DCMI_ENABLE_IT(&hdcmi, DCMI_IT_FRAME);
//			__HAL_DCMI_ENABLE_IT(&hdcmi, DCMI_IT_ERR | DCMI_IT_OVR);
//		}
		
//		if(flag_capture == 3)
//		{
//			test_process_frame_0(buffer_row, buffer_a_16bit);
//			HAL_LTDC_SetAddress(&hltdc, (uint32_t)buffer_a_16bit , 0);
////			flag_capture = 0;
//		}
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /*AXI clock gating */
  RCC->CKGAENR = 0xFFFFFFFF;

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 32;
  RCC_OscInitStruct.PLL.PLLN = 280;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_7) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief DCMI Initialization Function
  * @param None
  * @retval None
  */
static void MX_DCMI_Init(void)
{

  /* USER CODE BEGIN DCMI_Init 0 */

  /* USER CODE END DCMI_Init 0 */

  /* USER CODE BEGIN DCMI_Init 1 */

  /* USER CODE END DCMI_Init 1 */
  hdcmi.Instance = DCMI;
  hdcmi.Init.SynchroMode = DCMI_SYNCHRO_HARDWARE;
  hdcmi.Init.PCKPolarity = DCMI_PCKPOLARITY_FALLING;
  hdcmi.Init.VSPolarity = DCMI_VSPOLARITY_HIGH;
  hdcmi.Init.HSPolarity = DCMI_HSPOLARITY_HIGH;
  hdcmi.Init.CaptureRate = DCMI_CR_ALL_FRAME;
  hdcmi.Init.ExtendedDataMode = DCMI_EXTEND_DATA_8B;
  hdcmi.Init.JPEGMode = DCMI_JPEG_DISABLE;
  hdcmi.Init.ByteSelectMode = DCMI_BSM_ALL;
  hdcmi.Init.ByteSelectStart = DCMI_OEBS_ODD;
  hdcmi.Init.LineSelectMode = DCMI_LSM_ALL;
  hdcmi.Init.LineSelectStart = DCMI_OELS_ODD;
  if (HAL_DCMI_Init(&hdcmi) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DCMI_Init 2 */

  /* USER CODE END DCMI_Init 2 */

}

/**
  * @brief DMA2D Initialization Function
  * @param None
  * @retval None
  */
static void MX_DMA2D_Init(void)
{

  /* USER CODE BEGIN DMA2D_Init 0 */

  /* USER CODE END DMA2D_Init 0 */

  /* USER CODE BEGIN DMA2D_Init 1 */

  /* USER CODE END DMA2D_Init 1 */
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB565;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  hdma2d.LayerCfg[1].AlphaInverted = DMA2D_REGULAR_ALPHA;
  hdma2d.LayerCfg[1].RedBlueSwap = DMA2D_RB_REGULAR;
  hdma2d.LayerCfg[1].ChromaSubSampling = DMA2D_NO_CSS;
  if (HAL_DMA2D_Init(&hdma2d) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DMA2D_Init 2 */

  /* USER CODE END DMA2D_Init 2 */

}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */

  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 10;
  hltdc.Init.VerticalSync = 10;
  hltdc.Init.AccumulatedHBP = 154;
  hltdc.Init.AccumulatedVBP = 23;
  hltdc.Init.AccumulatedActiveW = 794;
  hltdc.Init.AccumulatedActiveH = 503;
  hltdc.Init.TotalWidth = 844;
  hltdc.Init.TotalHeigh = 528;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 640;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 480;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = 0;
  pLayerCfg.ImageWidth = 640;
  pLayerCfg.ImageHeight = 480;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */

  /* USER CODE END LTDC_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);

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
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LTDC_MODE_DE_GPIO_Port, LTDC_MODE_DE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : LTDC_MODE_DE_Pin */
  GPIO_InitStruct.Pin = LTDC_MODE_DE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LTDC_MODE_DE_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PG8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PC12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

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
