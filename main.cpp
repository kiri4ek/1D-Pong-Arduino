#include <Arduino.h>
#include <FastLED.h>      // Библиотека для работы с адресной лентой

// --- Настройки железа ---
#define NUM_LEDS 90       // Количество светодиодов в ленте
#define PIN_STRIP 6       // Пин, к которому подключена лента (DIN)
#define PIN_BTN_1 2       // Пин кнопки 1 игрока
#define PIN_BTN_2 3       // Пин кнопки 2 игрока

// --- Настройки игры ---
#define BTN_DEB 50        // Антидребезг кнопок в миллисекундах
#define HIT_ZONE 5        // Зона отбивания (в светодиодах от края)

CRGB leds[NUM_LEDS];

// Структура для удобной работы с кнопками (с программным антидребезгом)
struct Button {
    uint8_t pin;
    uint32_t lastMillis;
    bool flag;

    Button(uint8_t p) {
        pin = p;
        lastMillis = 0;
        flag = false;
    }

    bool isPressed() {
        bool state = !digitalRead(pin); // Кнопка замыкает на GND, поэтому инвертируем
        if (state && !flag && (millis() - lastMillis > BTN_DEB)) {
            flag = true;
            lastMillis = millis();
            return true;
        }
        if (!state && flag && (millis() - lastMillis > BTN_DEB)) {
            flag = false;
            lastMillis = millis();
        }
        return false;
    }
};

// Инициализация кнопок
Button btn1(PIN_BTN_1);
Button btn2(PIN_BTN_2);

// Игровые переменные
int pos = 300;     // Позиция мяча (умноженная на 10 для плавности)
int vel = 15;      // Текущая скорость и направление (положительная - вправо, отрицательная - влево)
byte hue = 0;      // Цвет мяча

void setup() {
    // Инициализация пинов кнопок с внутренней подтяжкой (INPUT_PULLUP)
    pinMode(PIN_BTN_1, INPUT_PULLUP);
    pinMode(PIN_BTN_2, INPUT_PULLUP);

    // Инициализация ленты
    FastLED.addLeds<WS2812B, PIN_STRIP, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(150); // Яркость от 0 до 255
    FastLED.clear();
    FastLED.show();
}

void loop() {
    // 1. Создаем эффект "кометы" (затухающий хвост)
    // Вместо полной очистки (FastLED.clear()), мы немного затемняем все светодиоды каждый кадр
    fadeToBlackBy(leds, NUM_LEDS, 80); // Чем больше число (до 255), тем короче хвост

    // 2. Движение мяча
    pos += vel;

    // Ограничители, чтобы мяч не улетел за пределы ленты (если игрок пропустил)
    if (pos < 0) {
        pos = 0;
        vel = -vel; // Отскок от "стены" (в реальной игре тут засчитывается гол)
    }
    if (pos >= (NUM_LEDS - 1) * 10) {
        pos = (NUM_LEDS - 1) * 10;
        vel = -vel;
    }

    // 3. Отрисовка мяча (делим на 10, чтобы перевести в реальные координаты светодиодов)
    int actualLed = pos / 10;
    
    // Динамический цвет: чем выше скорость (abs(vel)), тем "горячее" цвет
    hue = map(abs(vel), 10, 50, 96, 0); // От зеленого (96) к красному (0)
    leds[actualLed] = CHSV(hue, 255, 255);

    // 4. Обработка кнопок (отбивание)
    if (btn1.isPressed()) {
        // Если мяч в зоне первого игрока
        if (actualLed <= HIT_ZONE && vel < 0) {
            vel = -vel; // Меняем направление
            vel += 2;   // Увеличиваем скорость после удара
        }
    }

    if (btn2.isPressed()) {
        // Если мяч в зоне второго игрока
        if (actualLed >= (NUM_LEDS - 1 - HIT_ZONE) && vel > 0) {
            vel = -vel; // Меняем направление
            vel -= 2;   // Увеличиваем скорость (в отрицательную сторону)
        }
    }

    // 5. Выводим изменения на ленту
    FastLED.show();
    
    // Небольшая задержка для стабилизации частоты кадров
    delay(20);
}