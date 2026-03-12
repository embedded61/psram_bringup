/**
 ******************************************************************************
 * @file    logger.c
 * @brief   Simple logger implementation with log levels
 ******************************************************************************
 */

#include "logger.h"
#include "main.h"
#include <stdarg.h>
#include <stdio.h>

static LogLevel_t current_log_level = LOG_LEVEL_DEBUG;

static const char *log_level_strings[] = {
    "DEBUG",
    "INFO ",
    "WARN ",
    "ERROR"};

#define LOG_BUFFER_SIZE 256

extern UART_HandleTypeDef huart5;

static void Logger_Output(const char *buf, uint16_t len)
{
  if ((buf != NULL) && (len > 0U))
  {
    HAL_UART_Transmit(&huart5, (uint8_t *)buf, len, HAL_MAX_DELAY);
  }
}

void printf_mutex_init(void)
{
  /* Bare-metal build: no mutex required. */
}

void Logger_Init(void)
{
  current_log_level = LOG_LEVEL_DEBUG;
}

void Logger_SetLevel(LogLevel_t level)
{
  current_log_level = level;
}

LogLevel_t Logger_GetLevel(void)
{
  return current_log_level;
}

static void Logger_Log(LogLevel_t level, const char *tag, const char *format, va_list args)
{
  char buf[LOG_BUFFER_SIZE];
  int len = 0;
  int wrote = 0;
  uint32_t tick;

  if ((level < current_log_level) || (level >= LOG_LEVEL_NONE))
  {
    return;
  }

  if (tag == NULL)
  {
    tag = "LOG";
  }
  if (format == NULL)
  {
    format = "";
  }

  tick = HAL_GetTick();
  wrote = snprintf(buf, sizeof(buf), "[%6lu.%03lu] %s [%s] ",
                   tick / 1000UL, tick % 1000UL, log_level_strings[level], tag);
  if (wrote < 0)
  {
    return;
  }

  if (wrote >= (int)sizeof(buf))
  {
    len = (int)sizeof(buf) - 1;
  }
  else
  {
    len = wrote;
  }

  if (len < ((int)sizeof(buf) - 1))
  {
    wrote = vsnprintf(buf + len, sizeof(buf) - (size_t)len, format, args);
    if (wrote > 0)
    {
      if (wrote >= (int)(sizeof(buf) - (size_t)len))
      {
        len = (int)sizeof(buf) - 1;
      }
      else
      {
        len += wrote;
      }
    }
  }

  if (len < ((int)sizeof(buf) - 2))
  {
    buf[len++] = '\r';
    buf[len++] = '\n';
  }

  Logger_Output(buf, (uint16_t)len);
}

void Logger_Debug(const char *tag, const char *format, ...)
{
  va_list args;
  va_start(args, format);
  Logger_Log(LOG_LEVEL_DEBUG, tag, format, args);
  va_end(args);
}

void Logger_Info(const char *tag, const char *format, ...)
{
  va_list args;
  va_start(args, format);
  Logger_Log(LOG_LEVEL_INFO, tag, format, args);
  va_end(args);
}

void Logger_Warn(const char *tag, const char *format, ...)
{
  va_list args;
  va_start(args, format);
  Logger_Log(LOG_LEVEL_WARN, tag, format, args);
  va_end(args);
}

void Logger_Error(const char *tag, const char *format, ...)
{
  va_list args;
  va_start(args, format);
  Logger_Log(LOG_LEVEL_ERROR, tag, format, args);
  va_end(args);
}

int _write(int file, char *ptr, int len)
{
  (void)file;
  if ((ptr == NULL) || (len <= 0))
  {
    return 0;
  }

  Logger_Output(ptr, (uint16_t)len);
  return len;
}
