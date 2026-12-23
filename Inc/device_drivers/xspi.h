/**
  ******************************************************************************
  * @file    xspi.h
  * @author  Equip Embedded
  * @brief   Brief description of the file.
  * @note    This copyright applies only to this file.
  *
  *          This file contains:
  *           - PY25Q128HA command and configuration constants
  *           - XSPI status code enum
  *           - Public XSPI driver API declarations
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
#ifndef DEVICE_DRIVERS_XSPI_H_
#define DEVICE_DRIVERS_XSPI_H_

#include <stdint.h>
#include <stddef.h>
#include "device_headers/stm32c5a3xx.h"

/* ----------------------------------------------------------------------------
 * PY25Q128HA constants
 * -------------------------------------------------------------------------- */
#define PY25Q_CMD_RDID       0x9FU   // JEDEC ID read command
#define PY25Q_CMD_RDSR       0x05U   // Read status register command
#define PY25Q_CMD_WREN       0x06U   // Write enable command
#define PY25Q_CMD_PP         0x02U   // Page program command
#define PY25Q_CMD_READ       0x03U   // Read data command
#define PY25Q_CMD_SE         0x20U   // Sector erase (4 KB) command

#define PY25Q_DEVSIZE        23U     // 16 MB = 2^(23+1) bytes
#define PY25Q_CSHT           1U      // NCS high time: 2 clock cycles
#define PY25Q_PRESCALER      1U      // Clock divider: SCLK = ker_ck / 2

#define DCR1_MTYP_STD		0x02UL  // Memory type: standard SPI mode

#define READ_MEMORY			1U
#define WRITE_MEMORY			0U

#define HAS_ADDR				1U
#define NO_ADDR				0U

/* Status codes */
typedef enum {
    XSPI_OK           =  0,
    XSPI_ERR_PARAM    = -1,
    XSPI_ERR_START    = -2,
    XSPI_ERR_TIMEOUT  = -3,
    XSPI_ERR_TRANSFER = -4,
    XSPI_ERR_ID       = -5,
} xspi_status_t;


void XSPI_Enable(void);
xspi_status_t XSPI_Init(void);
xspi_status_t XSPI_CheckDeviceID(uint32_t expected_id, uint32_t *read_id);
xspi_status_t XSPI_Read(uint32_t addr, uint8_t *buf, uint32_t nbytes);
xspi_status_t XSPI_SectorErase(uint32_t addr);
xspi_status_t XSPI_WriteEnable(void);
xspi_status_t XSPI_PageProgram(uint32_t addr, const uint8_t *buf, uint32_t nbytes);
xspi_status_t XSPI_ReadStatus(uint8_t *status);
xspi_status_t XSPI_WaitReady(uint32_t timeout);

#endif /* DEVICE_DRIVERS_XSPI_H_ */
