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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include <stdio.h>
#include "string.h"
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

/* USER CODE BEGIN PV */
u8 lcd_page = 0;
u32 lcd_uwtick = 0;
u8 lcd_buf[30];
u32 key_uwtick = 0;
char psd_disp[4] = "@@@";    // 用于 LCD 显示的 3 位字符串 [cite: 79, 115]
char cur_password[4] = "123"; // 系统当前真实密码 [cite: 113]
u8 status_password = 0;       // 0: 验证未通过(1KHz), 1: 验证通过(2KHz 5s) 
u8 error_cnt = 0;             // 密码错误计数 [cite: 108]
u8 rx_data = 0;
u32 Fre_PA1 = 0;
u32 duty = 0;
u32 Cul_uwtick1 = 0;
u32 Cul_uwtick2 = 0;
u32 Uart_uwtick = 0;
u32 led_uwtick1 = 0;
u32 led_uwtick2 = 0;
u32 led_uwtick3 = 0;
u16 rx_count = 0;
u8 rx_buf[100];
u8 tx_buf[100];
u8 led_val = 0;
u8 Error_count = 0;//记录错误密码次数
char new_password[10];
char old_password[10];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void LCD_Proc(void);
u8 KEY_Scan(void);
void KEY_Proc(void);
void Calculate(void);
void Uart_Proc(void);
void LED_disp(u8 led);
void LED_Proc(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void LCD_Proc(void)
{
	if(HAL_GetTick() - lcd_uwtick < 100) return;
	lcd_uwtick = HAL_GetTick();

	if(lcd_page == 0)
	{

    sprintf(lcd_buf,"       PSD    ");
		LCD_DisplayStringLine(Line1, lcd_buf);

    sprintf(lcd_buf,"   B1:%c      ",psd_disp[0]);
    LCD_DisplayStringLine(Line3, lcd_buf);
    sprintf(lcd_buf,"   B2:%c      ",psd_disp[1]);
    LCD_DisplayStringLine(Line4, lcd_buf);
    sprintf(lcd_buf,"   B3:%c      ",psd_disp[2]); 
    LCD_DisplayStringLine(Line5, lcd_buf);
    

	}

	else if(lcd_page == 1)
	{
    
	    sprintf(lcd_buf,"       STA    ");
		LCD_DisplayStringLine(Line1, lcd_buf);

     sprintf(lcd_buf,"    F:%dHz   ",Fre_PA1);
    LCD_DisplayStringLine(Line3, lcd_buf);
    sprintf(lcd_buf,"    D:%d%%   ",duty);
    LCD_DisplayStringLine(Line4, lcd_buf);
      LCD_ClearLine(Line5);



 
	}

}

u8 KEY_Scan(void)
{
  u8 key_val = 0;
  if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET){key_val = 1;}
  if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET){key_val = 2;}
  if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET){key_val = 3;}
  if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET){key_val = 4;}

  return key_val;
}

void KEY_Proc(void)
{
  if(HAL_GetTick() - key_uwtick < 20) return;
  key_uwtick = HAL_GetTick();
  
  u8 key_val,key_down,key_up = 0;
  static u8 key_old = 0;

  key_val = KEY_Scan();
  key_down = key_val &(key_val^key_old);
  key_up = ~key_val &(key_val^key_old);
  key_old = key_val;

 if(key_down >= 1 && key_down < 4)
 {
  int index = key_down - 1;//用来代表0，1，2
  if(psd_disp[index] == '@'){ psd_disp[index] = '0';}
  else{
    psd_disp[index]++;
    if(psd_disp[index] > '9') psd_disp[index] = '0';
  }
}
  if(key_down == 4 && lcd_page == 0)
  {
    if(strcmp(psd_disp, cur_password) == 0)//密码正确
    {
    
      error_cnt = 0;
      lcd_page = 1;
      status_password = 1;
      Cul_uwtick2 = HAL_GetTick();
    }

    else
    {
    error_cnt++;
    strcpy(psd_disp, "@@@");
    if(error_cnt >= 3)
    {
        // 记录下达到 3 次错误的瞬间时间！激活 LED 函数里的 5 秒倒计时！
        led_uwtick3 = HAL_GetTick(); 
    }
    }

  }


}

void Calculate(void)
{
  if(HAL_GetTick() - Cul_uwtick1 < 100) return;
  Cul_uwtick1 = HAL_GetTick();
  
  if(status_password == 0)//密码不对或未输入
  {
    TIM2->ARR = 999;
    u32 CCR2 = 500;
  __HAL_TIM_SetCompare(&htim2, TIM_CHANNEL_2, CCR2);
  Fre_PA1 = 1000000 /(TIM2->ARR + 1);
  duty = (CCR2*100)/(TIM2->ARR + 1);
  }
  else
  {
    TIM2->ARR = 499;
    u32 CCR2 = 50;
  __HAL_TIM_SetCompare(&htim2, TIM_CHANNEL_2, CCR2);
  Fre_PA1 = 1000000 /(TIM2->ARR + 1);
  duty = (CCR2*100)/(TIM2->ARR + 1);
  if(HAL_GetTick() - Cul_uwtick2 > 5000) 
  {
    status_password = 0;
    strcpy(psd_disp, "@@@");
    lcd_page = 0;
  }
  
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if(huart == &huart1)
  {
  rx_buf[rx_count++] = rx_data;
  HAL_UART_Receive_IT(&huart1,&rx_data, 1);
  }
  
}
void Uart_Proc(void)
{
    // 当接收到了正好 7 个字符时才开始处理（比如输入 "123-456"）
    if(rx_count == 7)
    {

        int parsed = sscanf((char*)rx_buf, "%3s-%3s", old_password, new_password);
        
        // 只有成功提取到了 2 个字符串，才算格式正确
        if(parsed == 2) 
        {
          if(strcmp(old_password, cur_password) == 0)
          {
            sprintf((char*)tx_buf, "Success! Old:%s New:%s\r\n", old_password, new_password);
            HAL_UART_Transmit(&huart1, tx_buf, strlen((char*)tx_buf), 100);

            strcpy(cur_password, new_password);
            
          }
          else
          {
            sprintf((char*)tx_buf, "ERROR: Old Password!\r\n");
            HAL_UART_Transmit(&huart1, tx_buf, strlen((char*)tx_buf), 100);
          
          }


        }
        else 
        {
            sprintf((char*)tx_buf, "ERROR: Format Wrong!\r\n");
            HAL_UART_Transmit(&huart1, tx_buf, strlen((char*)tx_buf), 100);
        }
        
        // 【打扫战场】不管对错，处理完一句话后立刻清空数组和计数器
        rx_count = 0;
        memset(rx_buf, 0, sizeof(rx_buf)); 
        memset(old_password, 0, sizeof(old_password)); // 顺手把密码缓存也洗干净
        memset(new_password, 0, sizeof(new_password));
    }
    
    // 如果 rx_count > 7，说明用户瞎发了一长串废话，直接清空防止卡死
    else if(rx_count > 7) 
    {
        rx_count = 0;
        memset(rx_buf, 0, sizeof(rx_buf)); 
    }
}

void LED_disp(u8 led)
{
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,0xFF00,GPIO_PIN_SET);	
	HAL_GPIO_WritePin(GPIOC,led<<8,GPIO_PIN_RESET);	
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
}

void LED_Proc(void)
{
  // 1. 整个 LED 函数的刷新节拍（100ms 进一次）
  if(HAL_GetTick() - led_uwtick1 < 100) return;
  led_uwtick1 = HAL_GetTick();

  // ---------------- 处理 LED1 (密码正确提示) ----------------
  if(status_password == 1) 
  {
      led_val |= 0x01;  // 密码正确：点亮 LED1 (使用 |= 不干扰其他灯)
  }
  else 
  {
      led_val &= ~0x01; // 密码错误或上锁：熄灭 LED1
  }

  // ---------------- 处理 LED2 (错误 3 次报警) ----------------
  if(error_cnt >= 3)
  {
      // 在 5 秒的有效期内
      if(HAL_GetTick() - led_uwtick3 < 5000)
      {
          led_val ^= 0x02; // 因为外层每 100ms 才进来一次，直接翻转就能实现 100ms 闪烁！
      }
      else 
      {
          led_val &= ~0x02; // 5秒到了，强制熄灭 LED2
          error_cnt = 0;  // 【关键】报警结束，把错误次数清零，允许重新输入！
      }
  }
  else
  {
      led_val &= ~0x02;     // 错误次数不到 3 次时，确保 LED2 是熄灭的
  }
   
  // 3. 最后，把计算好的状态一次性写入硬件
  LED_disp(led_val);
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
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  LCD_Init();


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    LCD_Clear(Black);
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_UART_Receive_IT(&huart1, &rx_data, 1);
  while (1)
  {
    Uart_Proc();
    Calculate();
    LED_Proc();
    LCD_Proc();
    KEY_Proc(); 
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV3;
  RCC_OscInitStruct.PLL.PLLN = 20;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
#ifdef USE_FULL_ASSERT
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
