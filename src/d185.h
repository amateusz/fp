/// @file
/// @brief Describes and documents "D185"
///
/// D185, or more accurately 0xD185, is a proprietary Fujifilm PTP property that can be read & written
/// @ref PTP_DPC_FUJI_RawConvProfile. It is used to get/set RAW conversion profile data. Together
/// with PTP_DPC_FUJI_StartRawConversion (0xD183) they allow to command a compatible Fujifilm camera
/// to perform RAW file conversions over PTP.
///
/// Note: this is *not complete* yet, still some binary fields are not entirely understood. If you can help
/// figure it out, please contribute! This is how I joined.
///
/// Conversion profile entries coming from the XML FP2 file generally match 1:1 to binary fields in the
/// D185 property list. But there are some anomalies.
///
/// The X-PRO3 camera sends a list of 27 properties, but X-RAW Studio program is observed to send 28 to
/// the camera.
///
/// The properties are always 32-bit, most likely signed, but maybe some of them work as bit-fields.
///
/// Opposed to XML, there cannot be empty tags. There needs to be some value, even if it is not used.
/// Fujifilm cameras tend to either leave the old value or set to 0.
/// This library assumes 0 is safe to use for unused values.
#ifndef D185_H_
#define D185_H_

#include <stddef.h>
#include <stdint.h>

#include <uchar.h> // for char16_t

#define D185_UNUSED_VAL (0)

extern const uint8_t D185_OUTGOING_N_PROPS; 
extern const uint8_t D185_INCOMING_N_PROPS;

#define D185_PROPS_START_ADDR (0x201-4) // can't have nice things in C

enum D185_Prop_Enum_t {
    D185_UNKNOWN_0 = 0,
    D185_SHOOTING_CONDITION = 1,
    D185_FILE_TYPE = 2,
    D185_IMAGE_SIZE = 3,
    D185_IMAGE_QUALITY = 4,
    D185_EXPOSURE_BIAS = 5,
    D185_DYNAMIC_RANGE = 6,
    D185_WIDE_D_RANGE = 7,
    D185_FILM_SIMULATION = 8,
    D185_GRAIN_EFFECT_AND_SIZE = 9,
    D185_CHROME_EFFECT = 10,
    D185_WHITE_BALANCE_SHOOT_COND = 11,
    D185_WHITE_BALANCE_MODE = 12,
    D185_WHITE_BALANCE_SHIFT_RED_GREEN = 13,
    D185_WHITE_BALANCE_SHIFT_BLUE_YELLOW = 14,
    D185_WHITE_BALANCE_COLOR_TEMP = 15,
    D185_HIGHLIGHT_TONE = 16,
    D185_SHADOW_TONE = 17,
    D185_COLOR = 18,
    D185_SHARPNESS = 19,
    D185_NOISE_REDUCTION = 20,
    D185_LENS_MODULATION_OPTIMIZATION = 21,
    D185_COLOR_SPACE = 22,
    D185_BLACK_IMAGE_TONE = 23,
    D185_UNKNOWN_24 = 24,
    D185_COLOR_CHROME_BLUE = 25,
    D185_MONOCHROMATIC_COLOR_RG = 26,
    D185_CLARITY = 27,
    D185_UNKNOWN_28 = 28,
    D185_UNKNOWN_29 = 29,
    NR_OF_D185_PROPERTIES,
};

typedef uint16_t props_len_t;
typedef uint8_t iopcode_len_t;

#define D185_IOP_SECTION_LEN (D185_PROPS_START_ADDR - (sizeof(props_len_t) + sizeof(iopcode_len_t)))

struct __attribute__((packed)) D185_t {
    props_len_t props_len;
    struct __attribute__((packed)) {
        iopcode_len_t IOPCode_len;
        union __attribute__((packed)) {
            char16_t IOPCode[0]; // for some reason "* IOPCode" does not work
            uint8_t IOPCode_section[D185_IOP_SECTION_LEN];
        };
    };
    uint32_t prop[NR_OF_D185_PROPERTIES];
};

#endif // D185_H_
