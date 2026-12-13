#include "serial_control.h"
#include "function.h"
#include "vofa.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SERIAL_COMMAND_LENGTH 48U
#define SERIAL_MAX_VOLTAGE_RMS_V 25.0f
#define SERIAL_MAX_CURRENT_RMS_A 8.0f

static char commandLine[SERIAL_COMMAND_LENGTH];
static uint16_t commandLength;
static bool discardCommand;

static char SerialControl_ToUpper(char value)
{
    if((value >= 'a') && (value <= 'z'))
    {
        value = (char)(value - 'a' + 'A');
    }
    return value;
}

static bool SerialControl_ParseFloat(const char *text, float32_t maximum, float32_t *value)
{
    // 这里使用小型解析器，避免在实时工程中引入 printf/scanf。
    float32_t parsed = 0.0f;
    float32_t fractionScale = 0.1f;
    bool hasDigit = false;
    bool fraction = false;

    if(*text == '+') text++;

    while(*text != '\0')
    {
        if((*text >= '0') && (*text <= '9'))
        {
            hasDigit = true;
            if(fraction)
            {
                parsed += (float32_t)(*text - '0') * fractionScale;
                fractionScale *= 0.1f;
            }
            else
            {
                parsed = parsed * 10.0f + (float32_t)(*text - '0');
            }
            if(parsed > maximum) return false;
        }
        else if((*text == '.') && !fraction)
        {
            fraction = true;
        }
        else
        {
            return false;
        }
        text++;
    }

    if(!hasDigit)
    {
        return false;
    }

    *value = parsed;
    return true;
}

static void SerialControl_Execute(char *line)
{
    char *argument = line;
    char *command = line;
    char *separator;
    float32_t value;

    // 命令统一转成大写，后面的比较就不区分大小写。
    while(*argument != '\0')
    {
        *argument = SerialControl_ToUpper(*argument);
        argument++;
    }

    while((argument > command) && ((argument[-1] == ' ') || (argument[-1] == '\t')))
    {
        *--argument = '\0';
    }
    while((*command == ' ') || (*command == '\t')) command++;
    separator = command;
    while((*separator != '\0') && (*separator != ' ') && (*separator != '\t')) separator++;
    if(*separator != '\0')
    {
        *separator++ = '\0';
        while((*separator == ' ') || (*separator == '\t')) separator++;
    }

    // 一行只执行一个命令，设置值先写入 CPU 请求变量。
    if(strcmp(command, "MODE") == 0)
    {
        if(strcmp(separator, "OPEN") == 0) Control_SetMode(CONTROL_LOOP_OPEN);
        else if(strcmp(separator, "CVCC") == 0) Control_SetMode(CONTROL_LOOP_CVCC);
        else if(strcmp(separator, "CC") == 0) Control_SetMode(CONTROL_LOOP_CC);
    }
    else if((strcmp(command, "V") == 0) &&
            SerialControl_ParseFloat(separator, SERIAL_MAX_VOLTAGE_RMS_V, &value))
    {
        Control_SetVoltage(value);
    }
    else if((strcmp(command, "I") == 0) &&
            SerialControl_ParseFloat(separator, SERIAL_MAX_CURRENT_RMS_A, &value))
    {
        Control_SetCurrent(value);
    }
    else if((*separator == '\0') && (strcmp(command, "START") == 0))
    {
        Control_SetEnabled(true);
    }
    else if((*separator == '\0') && (strcmp(command, "STOP") == 0))
    {
        Control_SetEnabled(false);
    }
}

void SerialControl_Poll(void)
{
    uint16_t data;

    while(VOFA_ReadByte(&data))
    {
        // RX ISR 只搬运字节，协议解析放在主循环。
        if((data == '\r') || (data == '\n'))
        {
            if((commandLength != 0U) && !discardCommand)
            {
                commandLine[commandLength] = '\0';
                SerialControl_Execute(commandLine);
                commandLength = 0U;
            }
            discardCommand = false;
        }
        else if(discardCommand)
        {
            continue;
        }
        else if(((data == '\t') || ((data >= 32U) && (data <= 126U))) &&
                (commandLength < (SERIAL_COMMAND_LENGTH - 1U)))
        {
            commandLine[commandLength++] = (char)data;
        }
        else
        {
            // 行过长或含非法字符时，丢弃到下一次换行。
            commandLength = 0U;
            discardCommand = true;
        }
    }
}
