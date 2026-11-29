/**
 * @file pce/vce.h
 * @brief Emulates a HuC6260 Video Color Encoder (VCE) chip
 */

#ifndef _PCYIPJIN_PCE_VCE_H
#define _PCYIPJIN_PCE_VCE_H

#define VCE_MAX_PIXELS_PER_SCANLINE 565
#define VCE_SCANLINE_COUNT 242

/**
 * @brief Represents various supported VCE output formats
 */
typedef enum : u8 {
    PCE_VCE_OUTFMT_RGB888,   // Red-green-blue, 8 bits per channel, 3 bytes per pixel
    PCE_VCE_OUTFMT_RGBA8888, // Red-green-blue-alpha, 8 bits per channel, 4 bytes per pixel
    PCE_VCE_OUTFMT_BGR888, // Blue-green-red (reversed order), 8 bits per channel, 3 bytes per pixel
    PCE_VCE_OUTFMT_ABGR8888,   // Blue-green-red-alpha (reversed order), 8 bits per channel, 4 bytes
                               // per pixel
    PCE_VCE_OUTFMT_RAW_GRB333, // Green-red-blue (raw VCE output), 3 bits per channel, 2 bytes per
                               // pixel. Little-endian (lower byte first)
    PCE_VCE_OUTFMT_COUNT
} PCE_VCEOutputFormat;

/**
 * @brief Represents different VCE clock speeds
 */
typedef enum : u8 {
    PCE_VCE_PXCLOCK_5_37 = 0,
    PCE_VCE_PXCLOCK_7_16 = 1,
    PCE_VCE_PXCLOCK_10_74 = 2,
    PCE_VCE_PXCLOCK_10_74_ = 3,
} PCE_VCEPixelClock;

/**
 * @brief Represents a 9-bit GRB333 VCE color
 */
typedef union {
    u16 word; /**< Entire color as one word */
    struct {
        u8 b : 3; /**< Blue */
        u8 r : 3; /**< Red */
        u8 g : 3; /**< Green */
    };
} PCE_VCEColor;

/**
 * @brief Represents a HuC6260 Video Color Encoder (VCE) chip
 */
typedef struct {
    PCE_VCEOutputFormat output_fmt; /**< Selected output format */

    PCE_VCEPixelClock px_clock; /**< Current pixel clock (bits 0-1 of CR) */
    bool grayscale;             /**< Whether to strip the colorburst (bit 7 of CR, undocumented) */

    u16 cta;            /**< Color Table Address, 9 bits */
    PCE_VCEColor* cram; /**< Color/Pallete RAM. Must point to a PCE_VCEColor[512] */

    bool _last_hsync;
    bool _last_vsync;

    u8 _clock_modulo;
    u32 _clock_timer;

    u8* _output_buf;
    bool _getframe_called;
    u16 _beampos_x;
    u16 _beampos_y;
} HuC6260;

/**
 * @brief Represents the output of a display chip (VDC/VPC)
 */
typedef struct {
    u8 cram_addr; /**< Lower 8 bits of CRAM address */
    bool spbg;    /**< Bit 9 of CRAM address */

    bool hsync; /**< Horizontal Sync */
    bool vsync; /**< Vertical Sync */
} PCE_DisplayChipOut;

/**
 * @brief Creates a new HuC6260 VCE instance
 *
 * @param output_fmt The format the VCE should output pixels in
 *
 * @return The created HuC6260 instance
 */
HuC6260* pce_vce_create(PCE_VCEOutputFormat output_fmt);

/**
 * @brief Resets the provided VCE instance
 *
 * @param vce The VCE to reset
 */
void pce_vce_reset(HuC6260* vce);

/**
 * @brief Destroys the provided VCE instance
 *
 * @param vce The VCE to destroy
 */
void pce_vce_destroy(HuC6260* vce);

/**
 * @brief Steps the provided VCE instance forward
 *
 * @param vce The VCE to step forward
 * @param cycles How many cycles to step forward
 * @param dispchip_step_func The function to call to step the next display chip in the pipeline
 * (VDC/VPC)
 * @param dispchip_step_arg The argument to pass into dispchip_step_func
 */
void pce_vce_step(HuC6260* vce, u16 cycles, PCE_DisplayChipOut (*dispchip_step_func)(void*),
                  void* dispchip_step_arg);

/**
 * @brief Reads data from the VCE
 *
 * @param vce The VCE to read data from
 * @param addr The register/address to read from
 *
 * @return The value that was read
 */
u8 pce_vce_read(HuC6260* vce, u32 addr);

/**
 * @brief Writes data to the VCE
 *
 * @param vce The VCE to write data to
 * @param addr The register/address to write to
 * @param value The value to write
 */
void pce_vce_write(HuC6260* vce, u32 addr, u8 value);

/**
 * @brief Attempts to get a *new* frame from the VCE
 *
 * @note This function will return NULL unless the VCE is currently in VBlank AND this is the first
 * pce_vce_getframe() call in this VBlank
 *
 * @param vce The VCE to get a frame from
 *
 * @return Pointer to pixel data, in the format specified for the VCE
 * @retval NULL VCE is currently midway through frame or no new frame is ready yet
 */
void* pce_vce_getframe(HuC6260* vce);

#endif
