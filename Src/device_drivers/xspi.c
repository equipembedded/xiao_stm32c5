/**
  ******************************************************************************
  * @file    xspi.c
  * @author  Equip Embedded
  * @brief   Brief description of the file.
  * @note    This copyright applies only to this file.
  *
  *          This file contains:
  *           - Low-level XSPI indirect-mode transaction helpers
  *           - XSPI initialization and enable
  *           - Device ID check
  *           - Memory read and page program
  *           - Sector erase
  *           - Write enable and status register read
  *           - Ready/busy polling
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

#include "device_drivers/xspi.h"

/* ----------------------------------------------------------------------------
 * Helpers
 * -------------------------------------------------------------------------- */
static xspi_status_t xspi_wait_idle(uint32_t timeout)
{
    while ((XSPI1->SR & XSPI_SR_BUSY) != 0u) {
        if (timeout-- == 0u) return XSPI_ERR_TIMEOUT;
    }
    return XSPI_OK;
}

static void xspi_clear_flags(void)
{
    XSPI1->FCR = XSPI_FCR_CTCF | XSPI_FCR_CTEF;
}

/* ----------------------------------------------------------------------------
 * XSPI_Enable
 * -------------------------------------------------------------------------- */
void XSPI_Enable(void)
{
    XSPI1->CR = 0u;
    XSPI1->CR |= XSPI_CR_EN;
}

/* ----------------------------------------------------------------------------
 * XSPI_Init
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_Init(void)
{
    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    XSPI1->DCR1 = (DCR1_MTYP_STD << XSPI_DCR1_MTYP_Pos)
                | (PY25Q_DEVSIZE << XSPI_DCR1_DEVSIZE_Pos)
                | (PY25Q_CSHT    << XSPI_DCR1_CSHT_Pos)
                | (1u << XSPI_DCR1_DLYBYP_Pos);

    XSPI1->DCR2 = (PY25Q_PRESCALER << XSPI_DCR2_PRESCALER_Pos);

    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * xspi_start_indirect
 * -------------------------------------------------------------------------- */
static xspi_status_t xspi_start_indirect(uint8_t opcode, uint32_t addr,   // Start one indirect transaction
                                         int has_addr, uint32_t nbytes, int is_read)
{
    uint32_t ccr;

    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;    // Wait until XSPI idle

    xspi_clear_flags();                                                  // Clear TCF/TEF

    ccr  = (0x1U << XSPI_CCR_IMODE_Pos);                                 // Instruction: 1 line
    ccr |= (0x0U << XSPI_CCR_ISIZE_Pos);                                 // Instruction size: 8-bit
    ccr |= (0x0U << XSPI_CCR_IDTR_Pos);                                  // Instruction: SDR

    if (has_addr) {                                                      // If address phase needed
        ccr |= (0x1U << XSPI_CCR_ADMODE_Pos);                            // Address: 1 line
        ccr |= (0x2U << XSPI_CCR_ADSIZE_Pos);                            // Address size: 24-bit
        ccr |= (0x0U << XSPI_CCR_ADDTR_Pos);                             // Address: SDR
    }

    if (nbytes != 0U) {                                                  // If data phase needed
        ccr |= (0x1U << XSPI_CCR_DMODE_Pos);                             // Data: 1 line
        ccr |= (0x0U << XSPI_CCR_DDTR_Pos);                              // Data: SDR
    }

    ccr |= (0U << XSPI_CCR_DQSE_Pos);                                    // No DQS

    XSPI1->CCR = ccr;                                                    // Write frame config

    XSPI1->TCR = 0U;                                                     // No dummy cycles

    XSPI1->DLR = (nbytes != 0U) ? (nbytes - 1U) : 0U;                    // Data length = bytes - 1

    XSPI1->CR = (XSPI1->CR & ~XSPI_CR_FMODE) |                           // Set functional mode
                (is_read ? (0x1u << XSPI_CR_FMODE_Pos) : 0U);            // Read=01, Write=00

    XSPI1->IR = (uint32_t)opcode;                                        // Load instruction opcode

    if (has_addr) {                                                      // If address phase present
        XSPI1->AR = addr;                                                // Write address -> triggers transfer
    }
    /* else: writing IR already triggered the transfer */

    return XSPI_OK;                                                      // Success
}

/* ----------------------------------------------------------------------------
 * xspi_wait_tcf
 * -------------------------------------------------------------------------- */
static xspi_status_t xspi_wait_tcf(uint32_t timeout)
{
    while ((XSPI1->SR & XSPI_SR_TCF) == 0u) {
        if (XSPI1->SR & XSPI_SR_TEF) return XSPI_ERR_TRANSFER;
        if (timeout-- == 0u) return XSPI_ERR_TIMEOUT;
    }
    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_CheckDeviceID
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_CheckDeviceID(uint32_t expected_id, uint32_t *read_id)
{
    volatile uint8_t *dr8 = (volatile uint8_t *)&XSPI1->DR;
    uint32_t id;

    if (xspi_start_indirect(PY25Q_CMD_RDID, 0u, NO_ADDR, 3u, READ_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    id  = (uint32_t)dr8[0] << 16;
    id |= (uint32_t)dr8[0] << 8;
    id |= (uint32_t)dr8[0];

    if (read_id) *read_id = id;

    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    xspi_clear_flags();

    return (id == expected_id) ? XSPI_OK : XSPI_ERR_ID;
}

/* ----------------------------------------------------------------------------
 * XSPI_Read
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_Read(uint32_t addr, uint8_t *buf, uint32_t nbytes)
{
    volatile uint8_t *dr8 = (volatile uint8_t *)&XSPI1->DR;

    if (nbytes == 0u || buf == NULL) return XSPI_ERR_PARAM;

    if (xspi_start_indirect(PY25Q_CMD_READ, addr, HAS_ADDR, nbytes, READ_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    for (uint32_t i = 0; i < nbytes; i++) {
        while ((XSPI1->SR & XSPI_SR_FTF) == 0u) { /* wait for byte */ }
        buf[i] = dr8[0];
    }

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;
    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    xspi_clear_flags();

    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_SectorErase
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_SectorErase(uint32_t addr)
{
    if (xspi_start_indirect(PY25Q_CMD_SE, addr, HAS_ADDR, 0u, WRITE_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;
    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    xspi_clear_flags();
    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_WriteEnable
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_WriteEnable(void)
{
    if (xspi_start_indirect(PY25Q_CMD_WREN, 0u, NO_ADDR, 0u, WRITE_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;
    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    xspi_clear_flags();

    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_PageProgram
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_PageProgram(uint32_t addr, const uint8_t *buf, uint32_t nbytes)
{
    if (nbytes == 0u || nbytes > 256u || buf == NULL) return XSPI_ERR_PARAM;

    if (xspi_start_indirect(PY25Q_CMD_PP, addr, HAS_ADDR, nbytes, WRITE_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    volatile uint8_t *dr8 = (volatile uint8_t *)&XSPI1->DR;
    for (uint32_t i = 0; i < nbytes; i++)
        dr8[0] = buf[i];

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;
    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;
    xspi_clear_flags();
    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_ReadStatus
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_ReadStatus(uint8_t *status)
{
    volatile uint8_t *dr8 = (volatile uint8_t *)&XSPI1->DR;

    if (status == NULL) return XSPI_ERR_PARAM;

    if (xspi_start_indirect(PY25Q_CMD_RDSR, 0u, NO_ADDR, 1u, READ_MEMORY) != XSPI_OK)
        return XSPI_ERR_START;

    if (xspi_wait_tcf(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    *status = dr8[0];

    if (xspi_wait_idle(1000000u) != XSPI_OK) return XSPI_ERR_TIMEOUT;

    xspi_clear_flags();

    return XSPI_OK;
}

/* ----------------------------------------------------------------------------
 * XSPI_WaitReady
 * -------------------------------------------------------------------------- */
xspi_status_t XSPI_WaitReady(uint32_t timeout)
{
    uint8_t sr;

    while (timeout--) {
        if (XSPI_ReadStatus(&sr) != XSPI_OK) return XSPI_ERR_START;

        if ((sr & 0x01u) == 0u) return XSPI_OK;
    }

    return XSPI_ERR_TIMEOUT;
}
