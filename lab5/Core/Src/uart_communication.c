#include "uart_communication.h"
#include "command_parser.h"

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

#define COMM_WAIT_RST 0
#define COMM_WAIT_OK  1
#define TIMEOUT_MS    3000

static uint8_t comm_state = COMM_WAIT_RST;
static uint32_t last_tick = 0;
static uint32_t adc_value = 0;
static char tx_buffer[32];
static uint16_t tx_len = 0;

static uint16_t format_adc_packet(uint32_t val, char *buf) {
  const char prefix[] = "!ADC=";
  uint16_t len = 0;
  for (uint16_t i = 0; prefix[i] != '\0'; i++) {
    buf[len++] = prefix[i];
  }

  char tmp[12];
  int i = 0;
  if (val == 0) {
    tmp[i++] = '0';
  } else {
    while (val > 0) {
      tmp[i++] = (char)('0' + (val % 10));
      val /= 10;
    }
  }
  while (i > 0) {
    buf[len++] = tmp[--i];
  }

  buf[len++] = '#';
  buf[len++] = '\r';
  buf[len++] = '\n';
  buf[len] = '\0';
  return len;
}

void uart_communication_fsm(void) {
  switch (comm_state) {
    case COMM_WAIT_RST:
      if (command_flag == 1) {
        command_flag = 0;
        if (command_data == CMD_RST) {
          adc_value = HAL_ADC_GetValue(&hadc1);
          tx_len = format_adc_packet(adc_value, tx_buffer);
          HAL_UART_Transmit(&huart2, (uint8_t *)tx_buffer, tx_len, 100);
          last_tick = HAL_GetTick();
          comm_state = COMM_WAIT_OK;
        }
      }
      break;

    case COMM_WAIT_OK:
      if (command_flag == 1) {
        command_flag = 0;
        if (command_data == CMD_OK) {
          comm_state = COMM_WAIT_RST;
        }
      } else if (HAL_GetTick() - last_tick >= TIMEOUT_MS) {
        HAL_UART_Transmit(&huart2, (uint8_t *)tx_buffer, tx_len, 100);
        last_tick = HAL_GetTick();
      }
      break;

    default:
      comm_state = COMM_WAIT_RST;
      break;
  }
}
