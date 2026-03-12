/**
  ******************************************************************************
  * @file    logger.h
  * @brief   Simple logger implementation with log levels
  ******************************************************************************
  */

#ifndef __LOGGER_H
#define __LOGGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum {
  LOG_LEVEL_DEBUG = 0,
  LOG_LEVEL_INFO  = 1,
  LOG_LEVEL_WARN  = 2,
  LOG_LEVEL_ERROR = 3,
  LOG_LEVEL_NONE  = 4
} LogLevel_t;

void Logger_Init(void);
void Logger_SetLevel(LogLevel_t level);
LogLevel_t Logger_GetLevel(void);
void printf_mutex_init(void);

void Logger_Debug(const char *tag, const char *format, ...);
void Logger_Info(const char *tag, const char *format, ...);
void Logger_Warn(const char *tag, const char *format, ...);
void Logger_Error(const char *tag, const char *format, ...);

#define LOG_DEBUG(tag, ...) Logger_Debug(tag, __VA_ARGS__)
#define LOG_INFO(tag, ...)  Logger_Info(tag, __VA_ARGS__)
#define LOG_WARN(tag, ...)  Logger_Warn(tag, __VA_ARGS__)
#define LOG_ERROR(tag, ...) Logger_Error(tag, __VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* __LOGGER_H */
