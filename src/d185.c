// Copyright 2025 Daniel C
#include "d185.h"
#include "data.h"
#include "fp.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <arpa/inet.h> // for endianness

const uint8_t D185_OUTGOING_N_PROPS = 28;
const uint8_t D185_INCOMING_N_PROPS = 27;

inline static int read_u8(const void *buf, uint8_t *out)
{
    const uint8_t *b = buf;
    *out = b[0];
    return 1;
}
inline static int read_u16(const void *buf, uint16_t *out)
{
    const uint8_t *b = buf;
    *out = (uint16_t)b[0] | ((uint16_t)b[1] << 8);
    return 2;
}
inline static int read_u32(const void *buf, uint32_t *out)
{
    const uint8_t *b = buf;
    *out = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    return 4;
}
inline static int write_u8(void *buf, uint8_t out)
{
    ((uint8_t*)buf)[0] = out;
    return 1;
}
inline static int write_u16(void *buf, uint16_t out)
{
    uint8_t *b = buf;
    b[0] = out & 0xFF;
    b[1] = (out >> 8) & 0xFF;
    return 2;
}
inline static int write_u32(void *buf, uint32_t out)
{
    uint8_t *b = buf;
    b[0] = out & 0xFF;
    b[1] = (out >> 8) & 0xFF;
    b[2] = (out >> 16) & 0xFF;
    b[3] = (out >> 24) & 0xFF;
    return 4;
}

static int copy_value_if_valid(uint32_t value, uint32_t *output, const struct FujiLookup *tbl)
{
    // todo: limit to 32 bits
    size_t i = 0;
    while (!(tbl[i].key == NULL && tbl[i].value == 0)) {
        if (value == tbl[i].value) {
            // value is present in the validator look-up
            *output = value;
            return 0;
        }
        i++;
    }

    // even if value 0 is not in the validator lookup, accept it still, because
    // 0 is kind of special, as a d185 property can be 0, when NA/ignore
    if (value == 0) {
        return 0;
    }
    return -1;
}

static int d185_to_fp(struct FujiProfile *fp, int idx, uint32_t value)
{
    switch (idx) {
    case D185_UNKNOWN_0:
        return 0; // seems to always be 0
    case D185_SHOOTING_CONDITION:
        return copy_value_if_valid(value, &fp->ShootingCondition, fp_shooting_condition);
    case D185_FILE_TYPE:
        return copy_value_if_valid(value, &fp->FileType, fp_file_type);
    case D185_IMAGE_SIZE:
        return copy_value_if_valid(value, &fp->ImageSize, fp_image_size);
    case D185_IMAGE_QUALITY:
        return copy_value_if_valid(value, &fp->ImageQuality, fp_image_quality);
    case D185_EXPOSURE_BIAS:
        return copy_value_if_valid(value, &fp->ExposureBias, fp_exposure_bias);
    case D185_DYNAMIC_RANGE:
        // can only select equal or lower than in RAW
        // Note: shared with HDR field. HDR rejects drange. can go up to HDR800 (800)
        // HDR_PLUS = 800 + drange_prio = 3
        return copy_value_if_valid(value, &fp->DynamicRange, fp_drange);
    case D185_WIDE_D_RANGE:
        // Note: inhibits: DynamicRange (keeps original)
        // 		 rejects: HighlightTone (sets 0), ShadowTone (sets 0)
        return copy_value_if_valid(value, &fp->WideDRange, fp_drange_priority);
    case D185_FILM_SIMULATION:
        return copy_value_if_valid(value, &fp->FilmSimulation, fp_film_sim);
    case D185_GRAIN_EFFECT_AND_SIZE:
        // Note: FP_GRAIN_OFF inhibits FujiGrainEffectSize
        int rc;
        uint32_t value_no_grain_size = value;
        if (value_no_grain_size > FP_GRAIN_STRONG) {
            value_no_grain_size -= FP_GRAIN_SIZE_LARGE;
        }
        rc = copy_value_if_valid(value_no_grain_size, &fp->GrainEffect, fp_grain_effect);
        rc |= copy_value_if_valid((value - value_no_grain_size), &fp->GrainEffectSize, fp_grain_effect_size);
        return rc;
    case D185_CHROME_EFFECT:
        // COLOR CHROME EFFECT
        return copy_value_if_valid(value, &fp->ChromeEffect, fp_chrome_effect);
    case D185_WHITE_BALANCE_SHOOT_COND:
        // use as shot (wb shoot condition)
        fp->WBShootCond = value; // TODO
        // precedence: WBShootCond, WhiteBalance, WBColorTemp
        return copy_value_if_valid(value, &fp->WBShootCond, fp_white_balance_shoot_cond);
    case D185_WHITE_BALANCE_MODE:
        return copy_value_if_valid(value, &fp->WhiteBalance, fp_white_balance_mode);
        // Note: inhibits prop 14, unless WB_TEMPERATURE
    case D185_WHITE_BALANCE_SHIFT_RED_GREEN:
        return copy_value_if_valid(value, &fp->WBShiftR, fp_range_wb_shift);
    case D185_WHITE_BALANCE_SHIFT_BLUE_YELLOW:
        return copy_value_if_valid(value, &fp->WBShiftB, fp_range_wb_shift);
    case D185_WHITE_BALANCE_COLOR_TEMP:
        return copy_value_if_valid(value, &fp->WBColorTemp, fp_white_balance_color_temp);
    case D185_HIGHLIGHT_TONE:
        return copy_value_if_valid(value, &fp->HighlightTone, fp_get_highlight_tone(fp));
    case D185_SHADOW_TONE:
        return copy_value_if_valid(value, &fp->ShadowTone, fp_get_shadow_tone(fp));
    case D185_COLOR:
        return copy_value_if_valid(value, &fp->Color, fp_range);
    case D185_SHARPNESS:
        return copy_value_if_valid(value, &fp->Sharpness, fp_range);
    case D185_NOISE_REDUCTION:
        return copy_value_if_valid(value, &fp->NoisReduction, fp_noise_reduction);
    case D185_LENS_MODULATION_OPTIMIZATION:
        return copy_value_if_valid(value, &fp->LensModulationOpt, fp_lens_modulation);
    case D185_COLOR_SPACE:
        return copy_value_if_valid(value, &fp->ColorSpace, fp_color_space);
    case D185_BLACK_IMAGE_TONE:
        // something with WB presets
        //				22				25
        // take some "random values", that are reset to 0, when setting WB shift
        // e.g.
        // AsShot		0x08B08000		0x004F4005
        // Underwater	0x08FA2B80		0x08FA2B10
        // Incadecent	0x095C7000		0x004F4005
        // Shade		0x18C7A858		0x0
        // Daylight		0x09026000		0x004F4005
        // Fluo-1		0x097D3000		0x004F4005
        //
        // or if Acros or Monochrome, then: WC (WARM-COOL) shift in 0.1 steps up to +/-180
        return copy_value_if_valid(value, &fp->BlackImageTone, fp_range_mono_shift_warm_cold);
    case D185_UNKNOWN_24:
        return 0; // TODO, unknown
    case D185_COLOR_CHROME_BLUE:
        // COLOR CHROME FX BLUE
        return copy_value_if_valid(value, &fp->ColorChromeBlue, fp_color_chrome_blue);
    case D185_MONOCHROMATIC_COLOR_RG:
        // see prop 22 above
        // or if Acros or Monochrome, then: MG (MAGENTA-GREEN) shift up to +/-180
        return copy_value_if_valid(value, &fp->MonochromaticColor_RG, fp_range_mono_green_magenta);
    case D185_CLARITY:
        return copy_value_if_valid(value, &fp->Clarity, fp_clarity);
    case D185_UNKNOWN_28:
    case D185_UNKNOWN_29:
        return 0; // TODO, unknown
    default:
        return -1;
    }
}

static int d185_from_fp(const struct FujiProfile *fp, int idx, uint32_t *value)
{
    switch (idx) {
    case D185_UNKNOWN_0:
        // seems to always be 0
        (*value) = 0;
        return 0;
    case D185_SHOOTING_CONDITION:
        return copy_value_if_valid(fp->ShootingCondition, value, fp_shooting_condition);
    case D185_FILE_TYPE:
        return copy_value_if_valid(fp->FileType, value, fp_file_type);
    case D185_IMAGE_SIZE:
        return copy_value_if_valid(fp->ImageSize, value, fp_image_size);
    case D185_IMAGE_QUALITY:
        return copy_value_if_valid(fp->ImageQuality, value, fp_image_quality);
    case D185_EXPOSURE_BIAS:
        return copy_value_if_valid(fp->ExposureBias, value, fp_exposure_bias);
    case D185_DYNAMIC_RANGE:
        return copy_value_if_valid(fp->DynamicRange, value, fp_drange);
    case D185_WIDE_D_RANGE:
        return copy_value_if_valid(fp->WideDRange, value, fp_drange_priority);
    case D185_FILM_SIMULATION:
        return copy_value_if_valid(fp->FilmSimulation, value, fp_film_sim);
    case D185_GRAIN_EFFECT_AND_SIZE:
        // this binary property is composed of 2 XML properties
        int rc;
        uint32_t value_size;
        rc = copy_value_if_valid(fp->GrainEffect, value, fp_grain_effect);
        rc |= copy_value_if_valid(fp->GrainEffectSize, &value_size, fp_grain_effect_size);
        *value += value_size;
        return rc;
    case D185_CHROME_EFFECT:
        return copy_value_if_valid(fp->ChromeEffect, value, fp_chrome_effect);
    case D185_WHITE_BALANCE_SHOOT_COND:
        return copy_value_if_valid(fp->WBShootCond, value, fp_white_balance_shoot_cond);
    case D185_WHITE_BALANCE_MODE:
        return copy_value_if_valid(fp->WhiteBalance, value, fp_white_balance_mode);
    case D185_WHITE_BALANCE_SHIFT_RED_GREEN:
        return copy_value_if_valid(fp->WBShiftR, value, fp_range_wb_shift);
    case D185_WHITE_BALANCE_SHIFT_BLUE_YELLOW:
        return copy_value_if_valid(fp->WBShiftB, value, fp_range_wb_shift);
    case D185_WHITE_BALANCE_COLOR_TEMP:
        return copy_value_if_valid(fp->WBColorTemp, value, fp_white_balance_color_temp);
    case D185_HIGHLIGHT_TONE:
        return copy_value_if_valid(fp->HighlightTone, value, fp_get_highlight_tone(fp));
    case D185_SHADOW_TONE:
        return copy_value_if_valid(fp->ShadowTone, value, fp_get_shadow_tone(fp));
    case D185_COLOR:
        return copy_value_if_valid(fp->Color, value, fp_range);
    case D185_SHARPNESS:
        return copy_value_if_valid(fp->Sharpness, value, fp_range);
    case D185_NOISE_REDUCTION:
        return copy_value_if_valid(fp->NoisReduction, value, fp_noise_reduction);
    case D185_LENS_MODULATION_OPTIMIZATION:
        return copy_value_if_valid(fp->LensModulationOpt, value, fp_lens_modulation);
    case D185_COLOR_SPACE:
        return copy_value_if_valid(fp->ColorSpace, value, fp_color_space);
    case D185_BLACK_IMAGE_TONE:
        return copy_value_if_valid(fp->BlackImageTone, value, fp_range_mono_shift_warm_cold);
    case D185_UNKNOWN_24:
        // TODO, unknown
        (*value) = 0;
        return 0;
    case D185_COLOR_CHROME_BLUE:
        return copy_value_if_valid(fp->ColorChromeBlue, value, fp_color_chrome_blue);
    case D185_MONOCHROMATIC_COLOR_RG:
        return copy_value_if_valid(fp->MonochromaticColor_RG, value, fp_range_mono_green_magenta);
    case D185_CLARITY:
        return copy_value_if_valid(fp->Clarity, value, fp_clarity);
    case D185_UNKNOWN_28:
        // TODO, unknown
        (*value) = 0;
        return 0;
    case D185_UNKNOWN_29:
        // TODO, unknown
        (*value) = 0;
        return 0;
    default:
        return -1;
    }
}

int fp_create_d185(const struct FujiProfile *fp, struct D185_t *binary_profile, int len)
{
    if (!(len >= 0x274)) {
        return -1;
    }

    char temp_iop_code[32];
    snprintf(temp_iop_code, sizeof(temp_iop_code), "%08X", fp->IOPCode);
    binary_profile->IOPCode_len = strlen(temp_iop_code) + 1; // for some reason includes NULL

    mbstate_t state = { 0 };
    const char *p_in = temp_iop_code;
    char16_t *p_out = binary_profile->IOPCode;
    size_t rc;
    for (; (rc = mbrtoc16(p_out, p_in, binary_profile->IOPCode_len, &state));) {
        if (rc == (size_t)-1) // invalid input
            break;
        else if (rc == (size_t)-2) // truncated input
            break;
        else if (rc == (size_t)-3) // UTF-16 high surrogate
            p_out += 1;
        else {
            p_in += rc;
            p_out += 1;
        };
    }

    if (rc) {
        return rc; // something else than a '\0'
    }

    binary_profile->props_len = D185_OUTGOING_N_PROPS;
    for (int i = 0; i < (int)binary_profile->props_len; i++) {
        uint32_t value;
        int rc = d185_from_fp(fp, i, &value);
        printf("d185 from fuji profile %d: %lu\n", i, value);

        if (rc) {
            fp_set_error("Error packing fp property %d", i);
            return rc;
        }
        binary_profile->prop[i] = value;
    }

    return 0;
}

int fp_parse_d185(const struct D185_t *binary_profile, int len, struct FujiProfile *fp)
{
    if (len < D185_IOP_SECTION_LEN) {
        return -1;
    }
    if (len < D185_PROPS_START_ADDR + sizeof(binary_profile->prop[0])  *binary_profile->props_len) {
        fp_set_error("Mismatch in D185 binary data: expected %lu bytes (%d properties), got %lu bytes)\n", D185_PROPS_START_ADDR + sizeof(uint32_t)  *binary_profile->props_len, binary_profile->props_len, len);
        return -1;
    }

    memset(fp, 0, sizeof(struct FujiProfile));

    // convert on-the-wire BIG ENDIAN the host endianness

    char iop_char;
    uint32_t iop_code = 0;

    mbstate_t state = { 0 };
    for (size_t i = 0; i < binary_profile->IOPCode_len; i++) {
        int rc = c16rtomb(&iop_char, *(binary_profile->IOPCode + i), &state);

        if (iop_char == 0) {
            break; // Skip NULL character (the camera doesn't even include it)
        } else {
            iop_code <<= 4; // next nibble
        }

        if (iop_char >= '0' && iop_char <= '9') {
            iop_code += (iop_char - '0');
        } else if (iop_char >= 'A' && iop_char <= 'F') {
            iop_code += (iop_char - 'A' + ('9' - '0' + 1));
        } else {
            fp_set_error("Invalid char in IOPCode");
            return -1;
        }
    }
    fp->IOPCode = iop_code;

    // parse the va list of properties
    for (int i = 0; i < (int)binary_profile->props_len; i++) {
        uint32_t value = binary_profile->prop[i];
        int rc = d185_to_fp(fp, i, value);
        printf("parsed %d:\t%lu\n", i, value);
        if (rc) {
            if (value == 0) {
                printf("Warning: parsed property is empty at index %d\n", i);
            } else {
                fp_set_error("Error parsing property of value 0x%X at index %d", value, i);
                return -1;
            }
        }
    }
    return 0;
}