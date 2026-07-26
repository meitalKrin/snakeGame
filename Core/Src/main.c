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
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "fonts.h"
/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define LCD_MIN_X   20
#define LCD_MAX_X   110
#define LCD_HEIGHT  160

int appleInField = 0;
int apple_x = 0;
int apple_y = 0;
uint16_t Applesize = 10;
uint16_t cursor_size = 10;

#define MAX_SNAKE_LENGTH 100
#define ST7735_CS_GPIO_Port  GPIOB
#define ST7735_CS_Pin        GPIO_PIN_14
#define ST7735_DC_GPIO_Port  GPIOB
#define ST7735_DC_Pin        GPIO_PIN_13
#define ST7735_RES_GPIO_Port GPIOB
#define ST7735_RES_Pin       GPIO_PIN_15
int snake_x[MAX_SNAKE_LENGTH];
int snake_y[MAX_SNAKE_LENGTH];
int snake_size = 1;
#define LCD_MIN_X   20
#define LCD_MAX_X   110
#define LCD_HEIGHT  160


#define MAX_SNAKE_LENGTH 100
int snake_x[MAX_SNAKE_LENGTH];
int snake_y[MAX_SNAKE_LENGTH];


// Declare movement state globally so GameOver can reset them
int dir_x = 0;
int dir_y = 0;
int old_x = 60;
int old_y = 80;
// Initialization before entering while(1):

/* USER CODE END PTD */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart2;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART2_UART_Init(void);
void LCD_Init(void);
void Lcdclose(void);
void LcdOpen(void);
void LCD_DataMode(uint8_t pin);
void LCD_CommandMode(uint8_t data);
void LCD_Fill(uint16_t color);
void LCD_courser(uint8_t x, uint8_t y, uint16_t color);
void SpawnApple(void);
void GameOver(int x, int y);
uint32_t Read_ADC_Channel(ADC_HandleTypeDef *hadc, uint32_t channel);
void DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void DrawChar(uint16_t x, uint16_t y, char ch, sFONT font, uint16_t color ,uint16_t bgcolor);
void DrawString(uint16_t x, uint16_t y,  char* str, sFONT font, uint16_t color,uint16_t bgcolor);
void LCD_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
/* USER CODE BEGIN 0 */
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_SPI1_Init();
  MX_USART2_UART_Init();

  LCD_Init();
  LCD_Fill(0xE007);

  uint32_t x_raw = 2048;
  uint32_t y_raw = 2048;
  int old_x = 60;
  int old_y = 80;
  static int dir_x = 0;
  static int dir_y = 0;
  snake_x[0] = old_x;
  snake_y[0] = old_y;
  char scoreBuf[10];

  int x_center_offset = 2150;
  int y_center_offset = 1900;
  appleInField = 0;

  uint32_t seed_val = Read_ADC_Channel(&hadc1, ADC_CHANNEL_1);
  srand(seed_val);

  // Draw initial snake head on screen
  LCD_courser((uint8_t)old_x, (uint8_t)old_y, 0xF086);

  /* Infinite loop */
  while (1)
  {
      uint32_t x_sum = 0, y_sum = 0;
      int samples = 8;

      for(int i = 0; i < samples; i++) {
          x_sum += Read_ADC_Channel(&hadc1, ADC_CHANNEL_1); // PA1
          y_sum += Read_ADC_Channel(&hadc1, ADC_CHANNEL_9); // PB1
      }

      x_raw = x_sum / samples;
      y_raw = y_sum / samples;

      int x_relative = (int)x_raw - x_center_offset;
      int y_relative = (int)y_raw - y_center_offset;

      int active_deadzone = 250;

      if (abs(x_relative) < active_deadzone) x_relative = 0;
      if (abs(y_relative) < active_deadzone) y_relative = 0;


      if (x_relative > active_deadzone && dir_x != -1)      { dir_x = 1;  dir_y = 0;  } // Right
      else if (x_relative < -active_deadzone && dir_x != 1) { dir_x = -1; dir_y = 0;  } // Left
      else if (y_relative > active_deadzone && dir_y != -1) { dir_x = 0;  dir_y = 1;  } // Down
      else if (y_relative < -active_deadzone && dir_y != 1) { dir_x = 0;  dir_y = -1; } // Up


      if (appleInField == 0) {
          SpawnApple();
      }


      if (dir_x != 0 || dir_y != 0) {

                int new_x = old_x + (dir_x * cursor_size);
                int new_y = old_y + (dir_y * cursor_size);


                GameOver(new_x, new_y);


                if (dir_x == 0 && dir_y == 0) {
                    continue;
                }


                int tail_x = snake_x[snake_size - 1];
                int tail_y = snake_y[snake_size - 1];

                for (int i = snake_size - 1; i > 0; i--) {
                    snake_x[i] = snake_x[i - 1];
                    snake_y[i] = snake_y[i - 1];
                }

                snake_x[0] = new_x;
                snake_y[0] = new_y;

                LCD_courser((uint8_t)tail_x, (uint8_t)tail_y, 0xE007);
                LCD_courser((uint8_t)new_x, (uint8_t)new_y, 0xF086);

                old_x = new_x;
                old_y = new_y;

                // Apple Check
                if (new_x < (apple_x + Applesize) &&
                   (new_x + cursor_size) > apple_x &&
                    new_y < (apple_y + Applesize) &&
                   (new_y + cursor_size) > apple_y)
                {
                    snake_size++;
                    sprintf(scoreBuf, "%d", snake_size);
                    DrawString(80, 5, scoreBuf, Font12, 0xFFFF, 0x0000);
                    if (snake_size > MAX_SNAKE_LENGTH) snake_size = MAX_SNAKE_LENGTH;
                    appleInField = 0;
                }
            }

      // Game Tick Delay
      HAL_Delay(120);
  }
}

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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
}

/**
  * @brief ADC1 Initialization Function
  */
static void MX_ADC1_Init(void)
{
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE; // Fixed: Set to DISABLE for clean polling
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1; // Fixed: Single channel poll
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  */
static void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}

int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 0xFFFF);
  return len;
}

void LcdOpen(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
}

void Lcdclose(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
}

void LCD_Init(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    HAL_Delay(150);

    LCD_CommandMode(0x01); // Reset
    HAL_Delay(150);
    LCD_CommandMode(0x11); // Wake
    HAL_Delay(200);
    LCD_CommandMode(0x3A); // Color mode
    LCD_DataMode(0x05);    // 16-bit
    LCD_CommandMode(0x21);

    LCD_CommandMode(0x29); // On
    HAL_Delay(100);
}

void LCD_CommandMode(uint8_t data) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Command mode
    LcdOpen();
    HAL_SPI_Transmit(&hspi1, &data, 1, HAL_MAX_DELAY);
    Lcdclose();
}

void LCD_DataMode(uint8_t pin) {
   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET); // Data mode
   LcdOpen();
   HAL_SPI_Transmit(&hspi1, &pin, 1, HAL_MAX_DELAY);
   Lcdclose();
}

void LCD_Fill(uint16_t color) {

    LCD_CommandMode(0x2A);
    LCD_DataMode(0x00); LCD_DataMode(LCD_MIN_X);
    LCD_DataMode(0x00); LCD_DataMode(LCD_MAX_X);


    LCD_CommandMode(0x2B);
    LCD_DataMode(0x00); LCD_DataMode(0x00);
    LCD_DataMode(0x00); LCD_DataMode(0x9F);

    LCD_CommandMode(0x2C);

    uint8_t data[] = {(uint8_t)(color & 0xFF), (uint8_t)(color >> 8)};
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
    LcdOpen();

    uint32_t active_width = (LCD_MAX_X - LCD_MIN_X + 1);
    for (uint32_t i = 0; i < (active_width * LCD_HEIGHT); i++) {
        HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);
    }
    Lcdclose();
}

void LCD_courser(uint8_t x, uint8_t y, uint16_t color) {

    uint16_t size = cursor_size;
    uint8_t data[] = {(uint8_t)(color & 0xFF)  ,  (uint8_t)(color >> 8) };
    uint16_t x_end = x + size - 1;
    uint16_t y_end = y + size - 1;

    LCD_CommandMode(0x2A);
    LCD_DataMode((x >> 8) & 0xFF);     LCD_DataMode(x & 0xFF);
    LCD_DataMode((x_end >> 8) & 0xFF); LCD_DataMode(x_end & 0xFF);

    LCD_CommandMode(0x2B);
    LCD_DataMode((y >> 8) & 0xFF);     LCD_DataMode(y & 0xFF);
    LCD_DataMode((y_end >> 8) & 0xFF); LCD_DataMode(y_end & 0xFF);

    LCD_CommandMode(0x2C);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
    LcdOpen();
    for(int i = 0; i < (size * size); i++) {
        HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);
    }
    Lcdclose();
}

void SpawnApple(void) {
    uint8_t data[] = { 0x00, 0xF8 };

    // Keep the apple at least this many pixels away from any wall
    #define APPLE_BORDER_MARGIN 10

    uint16_t MIN_X = LCD_MIN_X + APPLE_BORDER_MARGIN;
    uint16_t MAX_X = LCD_MAX_X - Applesize - APPLE_BORDER_MARGIN;

    uint16_t MIN_Y = 20 + APPLE_BORDER_MARGIN;
    uint16_t MAX_Y = LCD_HEIGHT - Applesize - APPLE_BORDER_MARGIN;

    uint16_t x, y;
    int overlap;
    int attempts = 0;
    do {
        overlap = 0;
        attempts++;

        x = MIN_X + ((rand() % (MAX_X - MIN_X + 1)) / Applesize) * Applesize;
        y = MIN_Y + ((rand() % (MAX_Y - MIN_Y + 1)) / Applesize) * Applesize;

        for (int i = 0; i < snake_size; i++) {
            if (x < (snake_x[i] + cursor_size) &&
               (x + Applesize) > snake_x[i] &&
                y < (snake_y[i] + cursor_size) &&
               (y + Applesize) > snake_y[i])
            {
                overlap = 1;
                break;
            }
        }

        if (attempts > 100) {
            break;
        }

    } while (overlap);

    uint16_t x_end = x + Applesize - 1;
    uint16_t y_end = y + Applesize - 1;

    LCD_CommandMode(0x2A);
    LCD_DataMode((x >> 8) & 0xFF);     LCD_DataMode(x & 0xFF);
    LCD_DataMode((x_end >> 8) & 0xFF); LCD_DataMode(x_end & 0xFF);

    LCD_CommandMode(0x2B);
    LCD_DataMode((y >> 8) & 0xFF);     LCD_DataMode(y & 0xFF);
    LCD_DataMode((y_end >> 8) & 0xFF); LCD_DataMode(y_end & 0xFF);

    LCD_CommandMode(0x2C);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);

    LcdOpen();
    for (int i = 0; i < (Applesize * Applesize); i++) {
        HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);
    }
    Lcdclose();

    appleInField = 1;
    apple_x = x;
    apple_y = y;
}
uint32_t Read_ADC_Channel(ADC_HandleTypeDef *hadc, uint32_t channel) {
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_56CYCLES;

    HAL_ADC_ConfigChannel(hadc, &sConfig);

    HAL_ADC_Start(hadc);
    HAL_ADC_PollForConversion(hadc, 10);
    uint32_t val = HAL_ADC_GetValue(hadc);
    HAL_ADC_Stop(hadc);

    return val;
}

void GameOver(int x, int y) {
    int is_game_over = 0;

    if (x < LCD_MIN_X || x > (LCD_MAX_X - cursor_size) ||
        y < 0         || y > (LCD_HEIGHT - cursor_size))
    {
        is_game_over = 1;
    }

    for (int i = 0; i < snake_size - 1; i++) {
        if (x == snake_x[i] && y == snake_y[i]) {
            is_game_over = 1;
            break;
        }
    }

    if (is_game_over) {
        LCD_Fill(0xF800);
        DrawString(30, 70, "GAME OVER", Font12, 0xFFFF, 0xF800);
        HAL_Delay(1500);
        NVIC_SystemReset();
    }
}

void LCD_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1){
	 LCD_CommandMode(0x2A);
	 uint8_t dataX[] ={ 0x00, x0 + 1, 0x00, x1 + 1 };
	 for(int i=0; i<4; i++){

		 LCD_DataMode(dataX[i]);

	 }
	 LCD_CommandMode(0x2B);
	 uint8_t dataY[] ={ 0x00, y0 + 1, 0x00, y1 + 1 };
	 for(int i=0; i<4; i++){

		 LCD_DataMode(dataY[i]);

	 }
	 LCD_CommandMode(0x2C);
}
void DrawPixel(uint16_t x, uint16_t y, uint16_t color){
	   LCD_SetAddressWindow(x, y, x, y);
	   uint8_t data[] = {color & 0xFF, color >> 8};
	      LCD_DataMode(data[0]);
	      LCD_DataMode(data[1]);

}

void DrawChar(uint16_t x, uint16_t y, char ch, sFONT font, uint16_t color ,uint16_t bgcolor) {
    uint16_t bytesPerRow = (font.Width + 7) / 8;
    uint16_t JumpDistance = bytesPerRow * font.Height;
    uint32_t charLocation = (ch - 32) * JumpDistance;


    for(int i = 0; i < font.Height; i++) {
        for(int j = 0; j < font.Width; j++) {

            uint8_t byte = font.table[charLocation + (i * bytesPerRow) + (j / 8)];

            if (byte & (0x80 >> (j % 8))) {

                DrawPixel(x + (font.Height - 1 - i), y + j, color);
            } else{
            	DrawPixel(x + (font.Height - 1 - i), y + j, bgcolor);
            }
        }
    }
}

void DrawString(uint16_t x, uint16_t y, char* str, sFONT font, uint16_t color,uint16_t bgcolor) {


    while(*str) {
        DrawChar(x, y, *str, font, color,bgcolor);
        y += font.Width;
        str++;
    }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
