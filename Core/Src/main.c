/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "mecanum_chassis.h"
#include "ultrasound.h"
#include "oled.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "wonder_mv.h"
#include "global.h"
#include "stdio.h"
#include "stdlib.h"
#include "led.h"
#include "buzzer.h"
#include "adc_sample.h"
#include "robot_arm.h"
#include "serial_servo.h"


RecognitionHanleTypeDef color_result;
#define ULTRASOUND_OFFSET 10.0f
#define DETECTION_DISTANCE_MIN 50
#define DETECTION_DISTANCE_MAX 140
uint16_t dis;
uint8_t running_state;
uint8_t arm_select;




/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

// 路径追踪参数
#define IMG_CENTER_X 160     // 图像中心X坐标
#define BASE_SPEED 30        // 基础前进速度(0-100)
//#define MAX_ROT 40           // 最大旋转量
#define RED_ID 1           // 红色路径ID

// 路径追踪状态
typedef struct {
    bool path_detected;     // 路径检测标志
    int16_t path_center_x;  // 路径中心X坐标
    int16_t deviation;      // 中心偏差(像素)        
    uint8_t id;             // 路径ID
		uint8_t error;
} PathTrackingState;

PathTrackingState path_state = {0};

/*
  * @brief  更新路径追踪状态
  * @param  None
  * @retval None
  */
void update_path_tracking(void)
{
    RecognitionHanleTypeDef color_info;
    // 读取视觉信息
    if (wonder_mv_color_recognition(&color_info))
    {
//				u8g2_display_var(color_info.id);
				path_state.id= color_info.id[0];
        // 检查是否有红色路径(ID=1)
        if (path_state.id ==RED_ID)
        {
            path_state.path_detected = true;
            path_state.path_center_x = color_info.position[0].x;
            
            // 计算偏差 (图像中心X为160)
            path_state.deviation = path_state.path_center_x - IMG_CENTER_X;
            path_state.error=0;
        }
        else
        {
					path_state.error++;
					if(path_state.error>3)
						path_state.path_detected = false;
        }
				
    }
    else
    {
        path_state.path_detected = false;
    }
}

/*
  * @brief  控制车辆跟随路径
  * @param  None
  * @retval None
  */
void follow_path(void)
{
//    // 更新路径信息
//    update_path_tracking();
	  
    
    // 如果没有检测到路径，停止车辆
    if (!path_state.path_detected)
    {
        mecanum_chassis_run(0, 0, 0, false);
        return;
    }
    else
		{
    // 控制参数
    uint16_t angle = 0;         // 前进方向
    uint8_t speed = BASE_SPEED; // 前进速度
    
    // 控制车辆运动
		if(path_state.deviation>7)
			angle=2;
		else if(path_state.deviation<-7)
			angle=-2;
		else
			angle=0;
		mecanum_chassis_run(angle, speed, 0, false);
	}
}

void SystemClock_Config(void);
static void MX_NVIC_Init(void);

int fputc(int ch,FILE *f)
{
	/* 采用轮询方式发鿿1字节数据，超时时间设置为无限等待 */
	HAL_UART_Transmit(&huart1,(uint8_t *)&ch,1,HAL_MAX_DELAY);
	return ch;
}


int main(void)
{

  HAL_Init();

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  __HAL_RCC_I2C1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();  
  
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM3_Init();
  MX_USART3_UART_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM4_Init();
  MX_USART2_UART_Init();

	ultrasound_init();
  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */
  robot_arm_init();
	wonder_mv_init();
	u8g2_init();
  /* USER CODE END 2 */
	mecanum_chassis_init();

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	 robot_arm_claw_set(90, 0);
   robot_arm_coordinate_set(15.0f, 0, -5, -60, -90, -45, 1000);
   HAL_Delay(1000);
    
   dis = 0;
   running_state = 0; // 初始状态为检测
   arm_select = 0;
	
  while (1)
  {	

			
        switch(running_state)
        {
            /* 状态0：检测前方是否有物体 */
            case 0:
							    // 更新路径信息
							update_path_tracking();
							dis = get_ultrasound_distance();
							u8g2_display_var(dis);  
							if(dis>DETECTION_DISTANCE_MAX)
							{
//								if(color_result.id[1]||color_result.id[2])
//									mecanum_chassis_run(0, 0, 0, false);
//								else
									follow_path();
								
								}
							else if(dis >= DETECTION_DISTANCE_MIN && dis <= DETECTION_DISTANCE_MAX)
							{
								mecanum_chassis_run(0, 0, 0, false);
								HAL_Delay(300);
								
								dis = get_ultrasound_distance();
								if(dis <= DETECTION_DISTANCE_MAX)
								{
									HAL_Delay(1000);
									wonder_mv_color_recognition(&color_result);
//									if(color_result.id[1]||color_result.id[2])
//									{
//									robot_arm_coordinate_set((float)(dis / 10) + ULTRASOUND_OFFSET , 0, -13, 0, -90, 90, 1000);
//									HAL_Delay(1000);
									// 先移动到目标位置的正上方（不下压）
									robot_arm_coordinate_set(15.0f, 0, 0, -30, -60, 60, 500);
									HAL_Delay(500);

									// 再下压
									robot_arm_coordinate_set(15.0f, 0, -25, -60, -90, 90, 500);
									HAL_Delay(500);
									running_state = 1;
//									}
								}
							}
							break;
//                if (dis > DETECTION_DISTANCE_MAX) 
//                {
//									/* USER CODE END WHILE */
//									follow_path();
//							/* USER CODE BEGIN 3 */
//									}
//								else if (dis >= DETECTION_DISTANCE_MIN && dis <= DETECTION_DISTANCE_MAX) 
//							{
//														// 停止移动
//								mecanum_chassis_run(0, 0, 0, false);
//								HAL_Delay(500);
//								robot_arm_coordinate_set((float)(dis / 10) + ULTRASOUND_OFFSET+8.0f , 0, -15, 0, -90, 90, 1000);
//								HAL_Delay(500);
//								running_state = 1;
//							}
// 							状态1：移动到底部，准备夹取
						case 1:
						robot_arm_coordinate_set(15.0f, 0, -20, 0, -90, 90, 800); // pitch 要负点才压下去
						HAL_Delay(800);
						running_state = 2;
						break;

// 							状态2：夹取
						case 2:
						robot_arm_claw_set(10, 200);  // 闭合爪子
						HAL_Delay(300);
						running_state = 3;
						break;

// 						状态3：抬起
						case 3:
						robot_arm_coordinate_set(15.0f, 0, 20, 0, -90, 90, 1000); // 抬起来
						HAL_Delay(1100);
						running_state = 4;
						break;

						/* 状态4：放下物块 */
						case 4:
//							mecanum_chassis_run(0, 0, 0, false);
						
						if(color_result.id[1])
						{robot_arm_coordinate_set(5.0f, -12.0f, -5, 0, -90, 90, 1000);
							HAL_Delay(1100);
						}
						else if(color_result.id[2])
						{robot_arm_coordinate_set(5.0f, 12.0f, -5, 0, -90, 90, 1000);
							HAL_Delay(1100);
						}
//						else
//						{robot_arm_coordinate_set(25.0f, 0, -10, -20, -90, 0, 800);
//							HAL_Delay(1100);
//						}
							running_state = 5;	
							break;	

						/* 状态5：恢复初始状态，准备下一次检测 */
						case 5:
//							mecanum_chassis_run(0, 0, 0, false);
							robot_arm_claw_set(90, 0);
							HAL_Delay(200);
							robot_arm_coordinate_set(15.0f, 0, -5, -60, -90, -45, 1000);
							HAL_Delay(1100);
							running_state = 0;	
							break;
  }
 }
 }
  /* USER CODE END 3 */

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
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV2;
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
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief NVIC Configuration.
  * @retval None
  */
static void MX_NVIC_Init(void)
{
  /* USART1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART1_IRQn, 3, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USART2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART2_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
  /* USART3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART3_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  /* DMA1_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);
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
