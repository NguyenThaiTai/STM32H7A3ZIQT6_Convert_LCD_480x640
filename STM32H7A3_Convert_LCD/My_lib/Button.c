#include "Button.h"
//-----------var button-----------------


__weak void btn_press_short_callback(Button_Typdef *ButtonX)
{

}

__weak void btn_release_callback(Button_Typdef *ButtonX)
{

}

__weak void btn_press_timeout_callback(Button_Typdef *ButtonX)
{

}
__weak void btn_pressing_callback(Button_Typdef *ButtonX)
{

}
void button_handle(Button_Typdef *ButtonX)
{ //------------Loc Nhieu-------------------
	uint8_t sta = HAL_GPIO_ReadPin(ButtonX->GPIOx, ButtonX-> GPIO_Pin);
	if(sta != ButtonX -> btn_filter)
	{
		ButtonX -> btn_filter = sta;
		ButtonX -> is_debouncing = 1;
		ButtonX -> time_deboune = HAL_GetTick();
	}
	//------------Tin hieu da loc nhieu-------------------
	if(ButtonX -> is_debouncing && (HAL_GetTick() - ButtonX -> time_deboune >= 15))
	{	
		ButtonX -> btn_current = ButtonX -> btn_filter;
		ButtonX -> is_debouncing = 0;
	}
	//------------xu li-------------------
	
	if(ButtonX -> btn_current != ButtonX -> btn_last)
	{
		if(ButtonX -> btn_current == 0)
		{
			ButtonX -> is_press_timeout = 1;
			btn_pressing_callback(ButtonX);
			ButtonX -> time_start_press = HAL_GetTick();
		}
		else
		{
			if(HAL_GetTick() - ButtonX -> time_start_press <=1000)
			{
				btn_press_short_callback(ButtonX);
			}
			btn_release_callback(ButtonX);
		}
		ButtonX -> btn_last = ButtonX -> btn_current;
	}
	if(ButtonX -> is_press_timeout && (HAL_GetTick() - ButtonX -> time_start_press >=3000))
	{
		btn_press_timeout_callback(ButtonX);
		ButtonX -> is_press_timeout = 0;
	}
}

void button_init(Button_Typdef *ButtonX, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	ButtonX->GPIOx = GPIOx;
	ButtonX->GPIO_Pin = GPIO_Pin;
	uint8_t sta = HAL_GPIO_ReadPin(ButtonX->GPIOx, ButtonX-> GPIO_Pin);
	ButtonX -> btn_filter = sta;
	ButtonX -> btn_current = sta;
	ButtonX -> btn_last = sta;
	
}

