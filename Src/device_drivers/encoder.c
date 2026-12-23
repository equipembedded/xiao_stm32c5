/**
  ******************************************************************************
  * @file    encoder.c
  * @author  Equip Embedded
  * @brief   Rotary encoder driver implementation.
  * @note    This copyright applies only to this file.
  *
  *          This file contains:
  *           - GPIO initialization for rotary encoder signals.
  *           - Quadrature decoding and state transition detection.
  *           - Rotation direction detection (clockwise/counterclockwise).
  *           - Encoder transition counting.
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

#include "device_drivers/encoder.h"

// Variables used to store the current logic levels of encoder channels A and B.
GPIO_Level_et Enc_A;
GPIO_Level_et Enc_B;

// Stores the previous combined 2-bit state of the encoder.
uint8_t PrevState_u8;

// Accumulates encoder transitions until a complete rotation step is detected.
int8_t EncoderCount_8;


// Initializes the rotary encoder GPIO pins.
void Encoder_Init(GPIO_TypeDef * port,

                  uint8_t pin_A,
                  uint8_t pin_B,
                  uint8_t pushBTN) {

    // Configure encoder channel A as an input with an internal pull-down resistor.
    GPIO_Init(port, pin_A, GPIO_MODE_INPUT,
              GPIO_OTYPE_PUSHPULL, GPIO_OUTPUT_SPEED_LOW, GPIO_PULL_DOWN);

    // Configure encoder channel B as an input with an internal pull-down resistor.
    GPIO_Init(port, pin_B, GPIO_MODE_INPUT,
              GPIO_OTYPE_PUSHPULL, GPIO_OUTPUT_SPEED_LOW, GPIO_PULL_DOWN);

    // Configure the encoder push button as an input.
    GPIO_Init(port, pushBTN, GPIO_MODE_INPUT,
              GPIO_OTYPE_PUSHPULL, GPIO_OUTPUT_SPEED_LOW, GPIO_PULL_DOWN);

    // Read the initial logic levels of both encoder channels.
    Enc_A = GPIO_ReadPin(port, pin_A);
    Enc_B = GPIO_ReadPin(port, pin_B);

    // Combine channels A and B into a single 2-bit state.
    // Channel A occupies bit 1, and channel B occupies bit 0.
    // Example: A = 1, B = 1 produces 0b11.
    PrevState_u8 = ((Enc_A << 1) | Enc_B);

}


// Reads encoder signals and determines the direction of rotation.
Direction_et Encoder_GetDirection(GPIO_TypeDef * port, uint8_t pin_A, uint8_t pin_B) {

    // Default direction is neutral when no complete rotation is detected.
    Direction_et direction_e = DIR_NEUTRAL;

    // Variable used to store the newly read 2-bit encoder state.
    uint8_t currentState_u8 = 0;

    // Read the current logic levels of encoder channels A and B.
    Enc_A = GPIO_ReadPin(port, pin_A);
    Enc_B = GPIO_ReadPin(port, pin_B);

    // Combine both channels into a single 2-bit state.
    currentState_u8 = ((Enc_A << 1) | Enc_B);

    // Check whether either encoder channel has changed state.
    if (currentState_u8 != PrevState_u8) {


		// Clockwise (CW) rotation sequence:
		// 11 -> 01 -> 00 -> 10 -> 11
		// Each valid transition decrements the encoder counter.
		if ((PrevState_u8 == 0b11 && currentState_u8 == 0b01) ||
			(PrevState_u8 == 0b01 && currentState_u8 == 0b00) ||
			(PrevState_u8 == 0b00 && currentState_u8 == 0b10) ||
			(PrevState_u8 == 0b10 && currentState_u8 == 0b11))
		{
			// Decrement the counter for each valid counterclockwise transition.
			EncoderCount_8++;
		}

        // Counterclockwise (CCW) rotation sequence:
        // 11 -> 10 -> 00 -> 01 -> 11
        // Each valid transition increments the encoder counter.
        if ((PrevState_u8 == 0b11 && currentState_u8 == 0b10) ||
            (PrevState_u8 == 0b10 && currentState_u8 == 0b00) ||
            (PrevState_u8 == 0b00 && currentState_u8 == 0b01) ||
            (PrevState_u8 == 0b01 && currentState_u8 == 0b11))
        {
            // Increment the counter for each valid clockwise transition.
            EncoderCount_8--;
        }



        // Save the current state for comparison during the next function call.
        PrevState_u8 = currentState_u8;

        // State 11 marks the end of a complete quadrature cycle.
        if (currentState_u8 == 0b11) {

            // Four negative transitions indicate one counterclockwise step.
            if (EncoderCount_8 == 4) {
                direction_e = DIR_RIGHT;
            }

            // Four positive transitions indicate one clockwise step.
            if (EncoderCount_8 == -4) {
                direction_e = DIR_LEFT;
            }

            // Reset the counter before tracking the next encoder cycle.
            EncoderCount_8 = 0;
        }

    }

    // Return the detected direction.
    // Returns DIR_NEUTRAL if a complete rotation step was not detected.
    return direction_e;

}
