/*
* Copyright (c) 2006(2025) Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
/***********************************************************************/
/*                                                                     */
/*  FILE        :Main.c or Main.cpp                                    */
/*  DESCRIPTION :Main Program                                          */
/*  CPU TYPE    :                                                      */
/*                                                                     */
/*  History     : 1.00  (2006-10-31)                                   */
/*              : 1.00A (2025-04-11)                                   */
/*                                                                     */
/*  NOTE:THIS IS A TYPICAL EXAMPLE.                                    */
/*                                                                     */
/***********************************************************************/
//#include "typedefine.h"
#ifdef __cplusplus
//#include <ios>                        // Remove the comment when you use ios
//_SINT ios_base::Init::init_cnt;       // Remove the comment when you use ios
#endif
#include "r_smc_entry.h"
/* Includes board and MCU related header files. */
#include "platform.h"
#include "r_flash_rx_if.h"
#include "r_flash_rx_config.h"

void main(void);

static void update_idcode_in_block0(uint8_t *new_idcode);

volatile uint8_t    g_buf[FLASH_DF_BLOCK_SIZE];
volatile uint8_t    g_block0_backup[FLASH_CF_BLOCK_SIZE];  // Buffer for Block 0 backup

/* IDCODE location in Flash */
#define IDCODE_ADDRESS          0xFFFFFFA0U
#define IDCODE_OFFSET           (IDCODE_ADDRESS - (uint32_t)FLASH_CF_BLOCK_0)  // Offset within Block 0
#define IDCODE_SIZE             16U  // 16 bytes


#ifdef __cplusplus
extern "C" {
void abort(void);
}
#endif

void main(void)
{
    uint32_t    i;
    flash_err_t err;

    /* New IDCODE to write (example: 0x450102030405060708090a0bccddeeff) */
    /* Note: For little-endian, bytes are arranged as shown below */
    uint8_t new_idcode[IDCODE_SIZE] = {
        0x03, 0x02, 0x01, 0x45,  // 0xFFFFFFA0: 0x03020145 (little-endian)
        0x07, 0x06, 0x05, 0x04,  // 0xFFFFFFA4: 0x07060504 (little-endian)
        0x0b, 0xa, 0x09, 0x08,  // 0xFFFFFFA8: 0x0b0a0908 (little-endian)
        0xff, 0xee, 0xdd, 0xcc   // 0xFFFFFFAC: 0xffeeddcc (little-endian)
    };

    /* Initialize data to write */
    for (i = 0; i < sizeof(g_buf); i++)
    {
        g_buf[i] = (uint8_t)i;
    }

    /* Open driver */
    err = R_FLASH_Open();
    if (err != FLASH_SUCCESS)
        while(1);

    /** Disable interrupts */
    clrpsw_i();
    /* UPDATE IDCODE IN BLOCK 0 */
   update_idcode_in_block0(new_idcode);
  //  cf_driver_ram_code();
   /** Enable interrupts */
          setpsw_i();
    while(1)
    {
        i++;        // do nothing infinite loop
    }


}


/*******************************************************************************
* Outline      : Update IDCODE in Flash Block 0
* Function Name: update_idcode_in_block0
* Description  : Reads Block 0 content, modifies IDCODE, erases Block 0,
*              : and writes back the modified content.
* Arguments    : new_idcode - pointer to 16-byte array containing new IDCODE
* Return Value : none
* Note         : Block 0 (0xFFFFFC00 - 0xFFFFFFFF) must be erased before writing.
*              : IDCODE is located at 0xFFFFFFA0-0xFFFFFFAF (16 bytes).
*              : All other content in Block 0 is preserved.
*******************************************************************************/
static void update_idcode_in_block0(uint8_t *new_idcode)
{
    uint32_t    i;
    flash_err_t result;
    flash_err_t err;
    volatile uint32_t    addr;
    volatile uint8_t     *block0_ptr;
    flash_access_window_config_t  accessInfo;

    /* Step 1: Read current Block 0 content into RAM buffer */
    block0_ptr = (uint8_t *)FLASH_CF_BLOCK_0;
    for (i = 0; i < FLASH_CF_BLOCK_SIZE; i++)
    {
        g_block0_backup[i] = block0_ptr[i];
    }

    /* Step 2: Modify IDCODE in the backup buffer */
    for (i = 0U; i < IDCODE_SIZE; i++)
    {
        g_block0_backup[IDCODE_OFFSET + i] = new_idcode[i];
    }

    /* Step 3: Set access window to allow Block 0 erase/write */
    accessInfo.start_addr = (uint32_t)FLASH_CF_BLOCK_0;
    accessInfo.end_addr = (uint32_t)FLASH_CF_BLOCK_END;
    err = R_FLASH_Control(FLASH_CMD_ACCESSWINDOW_SET, (void *)&accessInfo);
    if (err != FLASH_SUCCESS)
    {
        while (1);  // Error: Failed to set access window
    }

    /* Step 4: Erase Block 0 */
    err = R_FLASH_Erase(FLASH_CF_BLOCK_0, 1);
    if (err != FLASH_SUCCESS)
    {
        while (1);  // Error: Failed to erase Block 0
    }

    /* Step 5: Verify Block 0 is erased */
    err = R_FLASH_BlankCheck((uint32_t)FLASH_CF_BLOCK_0, FLASH_CF_BLOCK_SIZE, &result);
    if ((err != FLASH_SUCCESS) || (result != FLASH_RES_BLANK))
    {
        while (1);  // Error: Block 0 not blank after erase
    }

    /* Step 6: Write modified content back to Block 0 */
    /* Write complete Block 0 with modified IDCODE */
    addr = (uint32_t)FLASH_CF_BLOCK_0;
    err = R_FLASH_Write((uint32_t)g_block0_backup, addr, FLASH_CF_BLOCK_SIZE);
    if (err != FLASH_SUCCESS)
    {
        while (1);  // Error: Failed to write to Block 0
    }

    /* Step 7: Verify write */
    for (i = 0U; i < FLASH_CF_BLOCK_SIZE; i++)
    {
        if (g_block0_backup[i] != *((uint8_t *)(addr + i)))
        {
            while (1);  // Error: Verification failed
        }
    }

    /* Success: IDCODE updated successfully in Block 0 */
}

#ifdef __cplusplus
void abort(void)
{

}
#endif
