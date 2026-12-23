/**
  ******************************************************************************
  * @file    encoder.h
  * @author  Equip Embedded
  * @brief   Rotary encoder driver interface.
  * @note    This copyright applies only to this file.
  *
  *          This file may contain:
  *           - Rotary encoder direction detection.
  *           - GPIO initialization for encoder channels and push button.
  *           - Quadrature signal decoding.
  *
  ******************************************************************************
  * MIT License
  *
  * Copyright (c) 2026 Equip Embedded
  *
  * Permission is hereby granted, free of charge, to any person obtaining a copy
  * of this software and associated documentation files (the "Software"), to deal
  * in the Software without restriction, including without limitation the rights
  * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  * copies of the Software, and to permit persons to whom the Software is
  * furnished to do so, subject to the following conditions:
  *
  * The above copyright notice and this permission notice shall be included in
  * all copies or substantial portions of the Software.
  *
  * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  * THE SOFTWARE.
  ******************************************************************************
  */

#ifndef DEVICE_DRIVERS_ENCODER_H_
#define DEVICE_DRIVERS_ENCODER_H_

#include <stdint.h>
#include "device_drivers/gpio.h"

// External variables shared with the encoder source file.

// Stores the previous 2-bit state of the encoder channels.
extern uint8_t PrevState_u8;

// Tracks the encoder count as it rotates.
extern int8_t EncoderCount_8;

// Stores the current logic level of encoder channel A and B.
extern GPIO_Level_et Enc_A;
extern GPIO_Level_et Enc_B;

// Defines the possible rotation directions of the encoder.
typedef enum {
    DIR_RIGHT,    // Encoder is rotating clockwise.
    DIR_LEFT,     // Encoder is rotating counterclockwise.
    DIR_NEUTRAL   // No rotation detected.
} Direction_et;

// Initializes the rotary encoder.
//
// port:    GPIO port connected to the encoder.
// pin_A:   GPIO pin connected to encoder channel A.
// pin_B:   GPIO pin connected to encoder channel B.
// pushBTN: GPIO pin connected to the encoder push button.
void Encoder_Init(GPIO_TypeDef * port,
                  uint8_t pin_A,
                  uint8_t pin_B,
                  uint8_t pushBTN);

// Reads the encoder signals and determines the rotation direction.
//
// Returns:
// DIR_RIGHT   - Clockwise rotation.
// DIR_LEFT    - Counterclockwise rotation.
// DIR_NEUTRAL - No rotation detected.
Direction_et Encoder_GetDirection(GPIO_TypeDef * port,
                                  uint8_t pin_A,
                                  uint8_t pin_B);

#endif /* DEVICE_DRIVERS_ENCODER_H_ */
