
#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "audio/EffectProcessor.h"
#include "controls/DebouncedButton.h"
#include "controls/DetentEncoder.h"
#include "effects/Bypass.h"
#include "effects/Delay.h"
#include "effects/Distortion.h"
#include "effects/Tremolo.h"
#include "effects/Reverb.h"
#include "effects/Chorus.h"
#include "effects/Flanger.h"
#include "effects/Phaser.h"

// HARDWARE PINS
// Reserved by the audio shield (Rev D, Teensy 4.x):
//   7 TX, 8 RX, 20 LRCLK, 21 BCLK, 23 MCLK   (I2S audio)
//   18 SDA, 19 SCL                           (SGTL5000 + OLED, shared)
//   6, 10-13                                 (memory chip / SD card)
// Pins 2, 3, 4 and 14-16 are free, so nothing below conflicts.

const int POT1_PIN = A0;    // Pin 14
const int POT2_PIN = A1;    // Pin 15
const int POT3_PIN = A2;    // Pin 16

// EC11 encoder: common pin and second button leg go to GND.
// Pull-ups are internal, so no external resistors are needed.
const uint8_t ENCODER_A_PIN = 2;
const uint8_t ENCODER_B_PIN = 3;
const uint8_t ENCODER_BUTTON_PIN = 4;

// Quadrature edges per click: 4 for most EC11 parts, 2 for some.
// If one click skips two effects, set this to 4; if it takes two
// clicks to move once, set it to 2.
const int32_t ENCODER_COUNTS_PER_DETENT = 4;

// Set to true if clockwise selects the PREVIOUS effect.
const bool ENCODER_REVERSED = false;

const uint32_t BUTTON_DEBOUNCE_MS = 10;

// GAIN STAGING

// SGTL5000 line-in preamp: 0 = 3.12 Vpp (least sensitive)
const int LINE_IN_LEVEL = 15;

// SGTL5000 line-out level: 13 = 3.16 Vpp (loudest)
const int LINE_OUT_LEVEL = 13;

// SGTL5000 headphone volume
const float HEADPHONE_VOLUME = 0.7f;

// Digital master volume
const float MAX_DIGITAL_GAIN = 3.0f;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool screenOK = false;

// EFFECTS
fx::Bypass     bypass;
fx::Delay      delayFx;
fx::Distortion distortion;
fx::Tremolo    tremolo;
fx::Reverb     reverb;
fx::Chorus     chorus;
fx::Flanger    flanger;
fx::Phaser     phaser;

fx::Effect* const effects[] = {
    &delayFx,
    &distortion,
    &tremolo,
    &reverb,
    &chorus,
    &flanger,
    &phaser
};

const int NUM_EFFECTS = sizeof(effects) / sizeof(effects[0]);

// EFFECT SELECTOR (encoder + push button)
ctl::DetentEncoder selector(
    ENCODER_A_PIN, ENCODER_B_PIN,
    ENCODER_COUNTS_PER_DETENT, ENCODER_REVERSED
);

ctl::DebouncedButton bypassButton(
    ENCODER_BUTTON_PIN, BUTTON_DEBOUNCE_MS
);

int currentPosition = 0;   // index into effects[]
bool bypassed = false;     // true: audio runs through 'bypass'

bool screenDirty = true;   // redraw the OLED as soon as possible

unsigned long lastControl = 0;
unsigned long lastDisplay = 0;

// POTENTIOMETER
float pot1 = 0;
float pot2 = 0;
float pot3 = 0;

float volume = 0.5;

// AUDIO OBJECTS
//  guitarIn --> effectProcessor --> masterVolume --> audioOut (L + R)
AudioInputI2S        guitarIn;
EffectProcessor      effectProcessor;
AudioAmplifier       masterVolume;
AudioOutputI2S       audioOut;
AudioControlSGTL5000 audioShield;

AudioConnection c1(guitarIn, 0, effectProcessor, 0);
AudioConnection c2(effectProcessor, 0, masterVolume, 0);

// Mono output to both channels
AudioConnection c3(masterVolume, 0, audioOut, 0);
AudioConnection c4(masterVolume, 0, audioOut, 1);

// ANALOG INPUT
int readADC(int pin) {
    long sum = 0;

    for (int i = 0; i < 16; i++) {
        sum += analogRead(pin);
    }

    return sum / 16;
}

float readPot(int pin) {
    return readADC(pin) / 1023.0f;
}

void readPotentiometers() {

    // Exponential smoothing to reduce jitter
    pot1 = 0.8f * pot1 + 0.2f * readPot(POT1_PIN);
    pot2 = 0.8f * pot2 + 0.2f * readPot(POT2_PIN);
    pot3 = 0.8f * pot3 + 0.2f * readPot(POT3_PIN);

    volume = pot3 * MAX_DIGITAL_GAIN;
}

// EFFECT SELECTION
void applyActiveEffect() {

    fx::Effect* effect = effects[currentPosition];

    // Load current knob values first, so the effect starts
    // from the right parameters after reset()
    effect->setControls(pot1, pot2);

    effectProcessor.setEffect(bypassed ? &bypass : effect);

    Serial.print("Effect: ");
    Serial.print(effect->name());
    Serial.println(bypassed ? " (BYPASSED)" : "");

    screenDirty = true;
}

// Move 'steps' places through the list, wrapping at both ends.
void stepEffect(int steps) {

    int position = (currentPosition + steps) % NUM_EFFECTS;
    if (position < 0) position += NUM_EFFECTS;

    currentPosition = position;
    applyActiveEffect();
}

void toggleBypass() {
    bypassed = !bypassed;
    applyActiveEffect();
}

// EFFECT PARAMETERS
void updateEffects() {

    // POT 1 + POT 2: effect parameters (kept up to date while
    // bypassed too, so un-bypassing restores the knob settings)
    effects[currentPosition]->setControls(pot1, pot2);

    // POT 3: Master volume in every mode
    masterVolume.gain(volume);
}

// OLED
void drawBar(int x, int y, int width, float value) {

    value = constrain(value, 0.0f, 1.0f);

    display.drawRect(
        x, y, width, 7, SSD1306_WHITE
    );

    display.fillRect(
        x + 1,
        y + 1,
        (width - 2) * value,
        5,
        SSD1306_WHITE
    );
}

// OLED DISPLAY
void updateScreen() {

    if (!screenOK) return;

    const fx::Effect* effect = effects[currentPosition];

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // Effect name
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println(effect->name());

    display.drawLine(
        0, 17, 127, 17, SSD1306_WHITE
    );

    display.setTextSize(1);

    // POT 1
    display.setCursor(0, 21);
    effect->printControl(0, display);
    drawBar(58, 21, 70, pot1);

    // POT 2
    display.setCursor(0, 32);
    effect->printControl(1, display);
    drawBar(58, 32, 70, pot2);

    // POT 3
    display.setCursor(0, 43);
    display.print("VOL x");
    display.print(volume, 1);

    drawBar(58, 43, 70, pot3);

    display.setCursor(0, 55);
    display.print("FX ");
    display.print(currentPosition + 1);
    display.print("/");
    display.print(NUM_EFFECTS);

    if (bypassed) {
        display.fillRect(80, 54, 48, 10, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
        display.setCursor(86, 55);
        display.print("BYPASS");
        display.setTextColor(SSD1306_WHITE);
    } else {
        display.setCursor(110, 55);
        display.print("ON");
    }

    display.display();
}

// SETUP
void setup() {

    Serial.begin(115200);

    analogReadResolution(10);

    pinMode(POT1_PIN, INPUT);
    pinMode(POT2_PIN, INPUT);
    pinMode(POT3_PIN, INPUT);

    // Encoder A/B and button, all with internal pull-ups
    selector.begin();
    bypassButton.begin();

    // Initialize potentiometers
    pot1 = readPot(POT1_PIN);
    pot2 = readPot(POT2_PIN);
    pot3 = readPot(POT3_PIN);
    volume = pot3 * MAX_DIGITAL_GAIN;

    Wire.begin();

    // Delay buffers live inside the effects.
    AudioMemory(16);

    audioShield.enable();
    audioShield.inputSelect(AUDIO_INPUT_LINEIN);
    audioShield.lineInLevel(LINE_IN_LEVEL);
    audioShield.lineOutLevel(LINE_OUT_LEVEL);
    audioShield.volume(HEADPHONE_VOLUME);

    masterVolume.gain(volume);

    currentPosition = 0;
    bypassed = false;
    applyActiveEffect();

    // Initialize OLED
    screenOK = display.begin(
        SSD1306_SWITCHCAPVCC, 0x3C
    );

    if (screenOK) {
        Serial.println("OLED OK");
    } else {
        Serial.println("OLED FAILED");
    }

    updateEffects();
    updateScreen();
    screenDirty = false;

    Serial.println("OMNIPEDAL READY");
}

// MAIN LOOP
void loop() {

    unsigned long now = millis();

    // Encoder: one effect per detent, wrapping at both ends
    int steps = selector.read();
    if (steps != 0) {
        stepEffect(steps);
    }

    // Push button: toggle digital bypass
    bypassButton.update(now);
    if (bypassButton.pressed()) {
        toggleBypass();
    }

    // Read controls every 20ms
    if (now - lastControl >= 20) {

        lastControl = now;

        readPotentiometers();
        updateEffects();
    }

    // Update OLED every 150ms, or right away after a selection change
    if (screenDirty || now - lastDisplay >= 150) {

        screenDirty = false;
        lastDisplay = now;

        updateScreen();

        Serial.print("POS: ");
        Serial.print(currentPosition + 1);

        Serial.print(" | BYP: ");
        Serial.print(bypassed ? 1 : 0);

        Serial.print(" | ENC: ");
        Serial.print(selector.raw());
        Serial.print(" A");
        Serial.print(digitalRead(ENCODER_A_PIN));
        Serial.print(" B");
        Serial.print(digitalRead(ENCODER_B_PIN));
        Serial.print(" SW");
        Serial.print(digitalRead(ENCODER_BUTTON_PIN));

        Serial.print(" | P1: ");
        Serial.print(pot1, 2);

        Serial.print(" | P2: ");
        Serial.print(pot2, 2);

        Serial.print(" | P3: ");
        Serial.print(pot3, 2);

        Serial.print(" | CPU: ");
        Serial.print(AudioProcessorUsageMax(), 1);

        Serial.print("% | MEM: ");
        Serial.println(AudioMemoryUsageMax());
    }
}
