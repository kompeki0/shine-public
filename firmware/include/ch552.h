#ifndef SHINE_PROGRAMMABLE_CH552_H
#define SHINE_PROGRAMMABLE_CH552_H

#include <stdint.h>

__sfr __at (0xA1) SAFE_MOD;
__sfr __at (0xB1) GLOBAL_CFG;
#define bDATA_WE          0x04
__sfr __at (0xB9) CLOCK_CFG;
#define bOSC_EN_INT       0x80
#define MASK_SYS_CK_SEL   0x07
__sfr __at (0xA8) IE;
__sbit __at (0xAF) EA;
__sbit __at (0xAE) E_DIS;
__sbit __at (0xAD) ET2;
__sfr __at (0xE8) IE_EX;
__sbit __at (0xEA) IE_USB;

__sfr __at (0x84) ROM_ADDR_L;
__sfr __at (0x85) ROM_ADDR_H;
__sfr __at (0x86) ROM_CTRL;
__sfr __at (0x8E) ROM_DATA_L;
#define ROM_STATUS        ROM_CTRL
#define ROM_CMD_WRITE     0x9A
#define ROM_CMD_READ      0x8E
#define bROM_ADDR_OK      0x40
#define bROM_CMD_ERR      0x02
#define DATA_FLASH_ADDR_H 0xC0

__sfr __at (0x90) P1;
__sfr __at (0x92) P1_MOD_OC;
__sfr __at (0x93) P1_DIR_PU;
__sfr __at (0xB0) P3;
__sfr __at (0x96) P3_MOD_OC;
__sfr __at (0x97) P3_DIR_PU;

__sfr __at (0xC8) T2CON;
__sbit __at (0xCF) TF2;
__sbit __at (0xCA) TR2;
__sfr __at (0xC9) T2MOD;
#define bTMR_CLK          0x80
#define bT2_CLK           0x40
__sfr __at (0xCA) RCAP2L;
__sfr __at (0xCB) RCAP2H;
__sfr __at (0xCC) TL2;
__sfr __at (0xCD) TH2;

__sfr __at (0xD1) UDEV_CTRL;
#define bUD_PD_DIS        0x80
#define bUD_PORT_EN       0x01
__sfr __at (0xD2) UEP1_CTRL;
__sfr __at (0xD3) UEP1_T_LEN;
__sfr __at (0xD4) UEP2_CTRL;
__sfr __at (0xD5) UEP2_T_LEN;
__sfr __at (0xD8) USB_INT_FG;
__sbit __at (0xDA) UIF_SUSPEND;
__sbit __at (0xD9) UIF_TRANSFER;
__sbit __at (0xD8) UIF_BUS_RST;
__sfr __at (0xD9) USB_INT_ST;
__sfr __at (0xDA) USB_MIS_ST;
__sfr __at (0xDB) USB_RX_LEN;
__sfr __at (0xDC) UEP0_CTRL;
__sfr __at (0xDD) UEP0_T_LEN;
__sfr __at (0xE1) USB_INT_EN;
__sfr __at (0xE2) USB_CTRL;
__sfr __at (0xE3) USB_DEV_AD;
__sfr __at (0xEA) UEP4_1_MOD;
__sfr __at (0xEB) UEP2_3_MOD;
__sfr __at (0xE4) UEP2_DMA_L;
__sfr __at (0xE5) UEP2_DMA_H;
__sfr __at (0xEC) UEP0_DMA_L;
__sfr __at (0xED) UEP0_DMA_H;
__sfr __at (0xEE) UEP1_DMA_L;
__sfr __at (0xEF) UEP1_DMA_H;

#define bUIE_SUSPEND      0x04
#define bUIE_TRANSFER     0x02
#define bUIE_BUS_RST      0x01
#define bUC_DEV_PU_EN     0x20
#define bUC_INT_BUSY      0x08
#define bUC_RESET_SIE     0x04
#define bUC_CLR_ALL       0x02
#define bUC_DMA_EN        0x01
#define bUDA_GP_BIT       0x80
#define bUEP_R_TOG        0x80
#define bUEP_T_TOG        0x40
#define bUEP_AUTO_TOG     0x10
#define MASK_UEP_R_RES    0x0C
#define UEP_R_RES_ACK     0x00
#define UEP_R_RES_NAK     0x08
#define UEP_R_RES_STALL   0x0C
#define MASK_UEP_T_RES    0x03
#define UEP_T_RES_ACK     0x00
#define UEP_T_RES_NAK     0x02
#define UEP_T_RES_STALL   0x03
#define bUEP1_TX_EN       0x40
#define bUEP2_RX_EN       0x08
#define bUEP2_TX_EN       0x04
#define MASK_UIS_TOKEN    0x30
#define UIS_TOKEN_OUT     0x00
#define UIS_TOKEN_IN      0x20
#define UIS_TOKEN_SETUP   0x30
#define MASK_UIS_ENDP     0x0F
#define INT_NO_TMR2       5
#define INT_NO_USB        8

#endif
