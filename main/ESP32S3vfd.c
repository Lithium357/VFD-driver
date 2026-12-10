#include <driver/gpio.h>
#include <esp_rom_sys.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define CMD_DISPLAY_LENGTH 0xE0
#define CMD_BRIGHTNESS     0xE4
#define CMD_DISPLAY_ON     0xE8
#define CMD_DISPLAY_OFF    0xEA
#define CMD_NORMAL_MODE    0xEC
#define CMD_STANDBY        0xED

#define CMD_DCRAM_WRITE    0x20
#define CMD_CGRAM_WRITE    0x40
#define CMD_ADRAM_WRITE    0x60
#define CMD_URAM_WRITE     0x80

#define DISPLAY_DIGITS     6
#define CHAR_WIDTH         5
#define CHAR_HEIGHT        7
#define CUSTOM_CHAR_COUNT  8

int ChipSelect = 4;
int DataIn = 5;
int Clock = 6;

int Digits = DISPLAY_DIGITS;
int Framebuffer[7][40] = {0};

void SendByte(int Data){
    for(int BitIndex = 0; BitIndex < 8; BitIndex++){
        gpio_set_level(Clock, 0);
        gpio_set_level(DataIn, (Data >> BitIndex) & 1);
        esp_rom_delay_us(10);

        gpio_set_level(Clock, 1);
        esp_rom_delay_us(10);
    }
}

void SendCommand(int Command, int Argument){
    gpio_set_level(ChipSelect, 0);
    esp_rom_delay_us(10);

    SendByte(Command);

    if(Argument >= 0){
        SendByte(Argument);
    }

    esp_rom_delay_us(10);
    gpio_set_level(ChipSelect, 1);
}

void Brightness(int Level){
    if(Level < 0){Level = 0;}
    if(Level > 240){Level = 240;}

    SendCommand(CMD_BRIGHTNESS, Level);
}

void DisplayOn(void){
    SendCommand(CMD_DISPLAY_ON, -1);
}

void DisplayOff(void){
    SendCommand(CMD_DISPLAY_OFF, -1);
}

int Char(int Position, int Character){
    if(Position < 0 || Position >= Digits){return 0;}
    if(Character < 0 || Character > 255){return 0;}

    SendCommand(CMD_DCRAM_WRITE + Digits - 1 - Position, Character);

    return 1;
}

void Text(const char String[]){
    int Length = 0;

    while(String[Length] != 0){
        Length++;
    }

    for(int Position = 0; Position < Digits; Position++){
        if(Position < Length){
            Char(Position, String[Position] & 255);
        }else{
            Char(Position, 32);
        }
    }
}

void Clear(void){
    Text("");
}

void Scroll(const char String[], int Speed){
    int Length = 0;

    while(String[Length] != 0){
        Length++;
    }

    if(Length <= Digits){
        Text(String);
        return;
    }

    for(int Offset = 0; Offset <= Length - Digits; Offset++){
        for(int Position = 0; Position < Digits; Position++){
            Char(Position, String[Offset + Position] & 255);
        }

        vTaskDelay(pdMS_TO_TICKS(Speed));
    }
}

int DefineChar(int CharacterIndex, const int Bitmap[], int Length){
    if(CharacterIndex < 0 || CharacterIndex >= CUSTOM_CHAR_COUNT){return 0;}
    if(Length != CHAR_WIDTH || !Bitmap){return 0;}

    gpio_set_level(ChipSelect, 0);
    esp_rom_delay_us(10);

    SendByte(CMD_CGRAM_WRITE + CharacterIndex);

    for(int Column = 0; Column < CHAR_WIDTH; Column++){
        SendByte(Bitmap[Column]);
    }

    esp_rom_delay_us(10);
    gpio_set_level(ChipSelect, 1);

    return 1;
}

int Pixel(int PixelX, int PixelY, int State){
    if(PixelX < 0 || PixelX >= Digits * CHAR_WIDTH){return 0;}
    if(PixelY < 0 || PixelY >= CHAR_HEIGHT){return 0;}

    if(State){
        Framebuffer[PixelY][PixelX] = 1;
    }else{
        Framebuffer[PixelY][PixelX] = 0;
    }

    return 1;
}

void Show(void){
    for(int Position = 0; Position < Digits; Position++){
        int Bitmap[5] = {0};

        for(int Column = 0; Column < CHAR_WIDTH; Column++){
            for(int Row = 0; Row < CHAR_HEIGHT; Row++){
                Bitmap[Column] = Bitmap[Column] << 1;
                Bitmap[Column] = Bitmap[Column] | Framebuffer[Row][Position * CHAR_WIDTH + Column];
            }
        }

        DefineChar(Position, Bitmap, 5);
        Char(Position, Position);
    }
}

int Initialize(int ChipSelectPin, int DataInPin, int ClockPin, int DigitCount){
    if(DigitCount < 1 || DigitCount > 8){return 0;}

    ChipSelect = ChipSelectPin;
    DataIn = DataInPin;
    Clock = ClockPin;
    Digits = DigitCount;

    if(gpio_set_direction(ChipSelect, GPIO_MODE_OUTPUT) != 0){return 0;}
    if(gpio_set_direction(DataIn, GPIO_MODE_OUTPUT) != 0){return 0;}
    if(gpio_set_direction(Clock, GPIO_MODE_OUTPUT) != 0){return 0;}

    gpio_set_level(ChipSelect, 1);
    gpio_set_level(DataIn, 0);
    gpio_set_level(Clock, 1);

    for(int Row = 0; Row < 7; Row++){
        for(int Column = 0; Column < 40; Column++){
            Framebuffer[Row][Column] = 0;
        }
    }

    vTaskDelay(pdMS_TO_TICKS(500));

    SendCommand(CMD_DISPLAY_LENGTH, Digits - 1);
    Brightness(128);
    DisplayOn();
    Clear();

    return 1;
}

void app_main(void){
    if(!Initialize(4, 5, 6, DISPLAY_DIGITS)){
        return;
    }

    Text("FCK PY");
}