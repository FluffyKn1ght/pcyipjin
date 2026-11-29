/**
 * @file pce/vdc.h
 * @brief Emulates a HuC6270 Video Display Controller (VDC) chip
 */

#include "pce/vce.h"

#ifndef _PCYIPJIN_PCE_VDC_H
#define _PCYIPJIN_PCE_VDC_H

/**
 * @brief Rerpresents different IW register values on the VDC
 */
typedef enum : u8 {
    PCE_VDC_IW_1 = 0,
    PCE_VDC_IW_20,
    PCE_VDC_IW_40,
    PCE_VDC_IW_80,
} PCE_VDCMemoryIncrement;

/**
 * @brief Represents different tilemap (virtual screen) sizes on the VDC
 */
typedef enum : u8 {
    PCE_VDC_TILEMAP_32_32 = 0,
    PCE_VDC_TILEMAP_64_32,
    PCE_VDC_TILEMAP_128_32,
    PCE_VDC_TILEMAP_128_32_,
    PCE_VDC_TILEMAP_32_64_,
    PCE_VDC_TILEMAP_64_64,
    PCE_VDC_TILEMAP_128_64,
    PCE_VDC_TILEMAP_128_64_,
} PCE_VDCTilemapSize;

/**
 * @brief Represents different CGY modes for sprites on the VDC
 */
typedef enum : u8 {
    PCE_VDC_CGY_OFF = 0,
    PCE_VDC_CGY_2GY,
    PCE_VDC_CGY_NOT_USED,
    PCE_VDC_CGY_4CGY,
} PCE_VDC_CGY;

/**
 * @brief Represents a sprite on the HuC6270 VDC
 *
 * @note This doesn't map cleanly onto SATB contents, use pce_vdc_packspr()/pce_vdc_unpackspr()
 */
typedef struct {
    u16 pos_y; /**< Y position (scanline) */
    u16 pos_x; /**< X position */

    bool sg_select;   /**< SG0+SG1/SG2+SG3 select for 4 clocks SG mode */
    u16 pattern_code; /**< Sprite pattern code */

    u8 pallete;      /**< Pallete select (upper 4 bits of output) */
    bool priority;   /**< SPrite/BackGround priority (SPBG) */
    bool cgx;        /**< If true, displays 2 consecutive sprites on X axis */
    bool xflip;      /**< Horizontal flip */
    PCE_VDC_CGY cgy; /**< Consecutive Y display setting */
    bool yflip;      /**< Vertical flip */
} PCE_VDCSprite;

/**
 * @brief Represents a HuC6270 Video Display Controller (VDC) chip
 *
 * @warning See notes on hsync_in/vsync_in! pce_vdc_step() doesn't do all of the necessary work to
 * drive the VDC. You should use pce_vce_step() or pce_emu_step() instead!
 */
typedef struct {
    u16* vram; /**< Video Memory. This must point to a u16[VDC_VRAM_SIZE] */
    u16* satb; /**< Sprite Attribute Table Buffer. This must point to a u16[4 * VDC_SPRITE_COUNT] */

    u8 ar; // Address Register, 5-bit

    union {
        u8 byte;
        struct {
            bool cr : 1; /**< Collision Detect */
            bool or : 1; /**< Sprite Overflow Detect */
            bool rr : 1; /**< Raster Compare Detect */
            bool ds : 1; /**< SATB DMA End Detect */
            bool dv : 1; /**< VRAM DMA End Detect */
            bool vd : 1; /**< VBlank Detect */

            bool bsy : 1; /**< VRAM Access State */
        };
    } sr; /**< Status Register, 7-bit */

    union {
        u16 word;
        struct {
            bool ie_cc : 1; /**< Collision Detect [IE] */
            bool ie_oc : 1; /**< Sprite Overflow Detect [IE] */
            bool ie_rc : 1; /**< Raster Compare Detect [IE] */
            bool ie_vc : 1; /**< VBlank Detect [IE] */

            u8 _exsync : 2;

            bool sb : 1; /**< Background Blanking */
            bool bb : 1; /**< Sprite Blanking */

            u8 _disp : 2;
            bool _dram_refresh : 1;
            PCE_VDCMemoryIncrement iw : 2;
        };
    } cr; /**< Control Register, 13-bit */

    u16 rcr; /**< Raster Comprare Value, 10-bit */

    u16 bgx; /**< Background Scroll X, 10-bit */
    u16 bgy; /**< Background Scroll Y, 9-bit */

    bool bg_use_2_bitplanes; /**< Whether to use 2 CG bitplanes instead of 4 (MWR.VM == 3) */
    bool sg_use_2_bitplanes; /**< Whether to use 2 SG bitplanes instead of 4 (MWR.SM == 1) */

    PCE_VDCTilemapSize tilemap_size; /**< BG tilemap size (MWR.SCREEN) */

    bool use_cg1; /** Whether to use CG1 instead of CG0 when bg_use_2_bitplanes is set */

    u8 hds; /**< Horizontal Display Start Position, 7-bit */
    u8 hdw; /**< Horizontal Display Width, 7-bit */
    u8 hde; /**< Horizontal Display End Position, 7-bit */

    u8 vds; /**< Vertical Display Start Position, 8-bit */
    u8 vdw; /**< Vertical Display Width, 9-bit */
    u8 vcr; /**< Vertical Display End Position, 8-bit */

    union {
        u8 byte;
        struct {
            bool dsc : 1; /**< SATB DMA Complete IRQ */
            bool dvc : 1; /**< VRAM DMA Complete IRQ */
            bool sid : 1; /**< Source Address INC/DEC */
            bool did : 1; /**< Destination Address INC/DEC */
            bool dsr : 1; /**< SATB DMA Auto-Repeat on VBlank */
        };
    } dcr; /**< DMA Control Register */

    u16 sour; /**< VRAM DMA Source */
    u16 desr; /**< VRAM DMA Destination */
    u16 lenr; /**< VRAM DMA Length */

    u16 dvssr; /**< SATB DMA Source */

    u16 _satb_dma_words_left;

    u8 _vram_rw_buf;
    bool _vram_read_write;

    bool _irq;

    struct {
        // Re-latched on HBlank

        u16 bgx, bgy;
        bool use_cg1;
        u8 hsw, hds, hdw, hde;

        // Re-latched on VBlank

        u8 vsw, vds;
        u16 vdw;
        u8 vcr;
        bool bg_use_2_bitplanes;
        bool sg_use_2_bitplanes;
        PCE_VDCTilemapSize tilemap_size;
    } _latched;
} HuC6270;

/**
 * @brief Creates a new HuC6270 VDC chip instance
 *
 * @return The created VDC instance
 */
HuC6270* pce_vdc_create();

/**
 * @brief Resets the provided VDC
 *
 * @param vdc The VDC to reset
 */
void pce_vdc_reset(HuC6270* vdc);

/**
 * @brief Destroys the provided VDC
 *
 * @param vdc The VDC to destroy
 */
void pce_vdc_destroy(HuC6270* vdc);

/**
 * @brief Steps the provided VDC one pixel forward
 *
 * @param vdc The VDC to step forward
 *
 * @return The VDC's pixel and sync outputs
 */
PCE_DisplayChipOut pce_vdc_step(HuC6270* vdc);

/**
 * @brief Reads data from the VDC
 *
 * @param vdc The VDC to read data from
 * @param addr The register/address to read from
 *
 * @return The value that was read
 */
u8 pce_vdc_read(HuC6270* vdc, u8 addr);

/**
 * @brief Writes data to the VDC
 *
 * @param vdc The VDC to write data to
 * @param addr The register/address to write to
 * @param value The value to write
 */
void pce_vdc_write(HuC6270* vdc, u8 addr, u8 value);

/**
 * @brief Checks whether the VDC wants to raise an IRQ
 *
 * @note This automatically resets the IRQ flag
 *
 * @param vdc The VDC to poll the IRQ status from
 *
 * @return Whether an IRQ was requested
 */
bool pce_vdc_irq(HuC6270* vdc);

#endif
