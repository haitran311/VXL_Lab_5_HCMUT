#include "command_parser.h"
#include <string.h>

#define PARSER_WAIT_START 0
#define PARSER_READ_CMD   1
#define CMD_MAX_LEN       16

uint8_t buffer[MAX_BUFFER_SIZE];
uint8_t index_buffer = 0;
uint8_t buffer_flag = 0;

uint8_t command_flag = 0;
uint8_t command_data = CMD_NONE;

static uint8_t read_index = 0;
static uint8_t parser_state = PARSER_WAIT_START;
static char cmd_buf[CMD_MAX_LEN];
static uint8_t cmd_index = 0;

void command_parser_fsm(void) {
  while (read_index != index_buffer) {
    uint8_t c = buffer[read_index++];
    if (read_index >= MAX_BUFFER_SIZE) {
      read_index = 0;
    }

    switch (parser_state) {
      case PARSER_WAIT_START:
        if (c == '!') {
          cmd_index = 0;
          parser_state = PARSER_READ_CMD;
        }
        break;

      case PARSER_READ_CMD:
        if (c == '!') {
          cmd_index = 0;
        } else if (c == '#') {
          cmd_buf[cmd_index] = '\0';
          if (strcmp(cmd_buf, "RST") == 0) {
            command_flag = 1;
            command_data = CMD_RST;
          } else if (strcmp(cmd_buf, "OK") == 0) {
            command_flag = 1;
            command_data = CMD_OK;
          }
          parser_state = PARSER_WAIT_START;
        } else {
          if (cmd_index < CMD_MAX_LEN - 1) {
            cmd_buf[cmd_index++] = (char)c;
          } else {
            parser_state = PARSER_WAIT_START;
          }
        }
        break;

      default:
        parser_state = PARSER_WAIT_START;
        break;
    }
  }
}
