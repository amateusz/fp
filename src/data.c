#include <stdarg.h>
#include "fp.h"

char fp_error_str[64] = {0};
const char *fp_get_error(void) {
	return fp_error_str;
}
void fp_set_error(const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	vsnprintf(fp_error_str, sizeof(fp_error_str), fmt, args);
	va_end(args);
}

int fp_merge_profile(const struct FujiProfile *from, struct FujiProfile *to) {
	// do not copy IOP, it is set by the PTP command
	to->Editable = from->Editable;
	to->ShootingCondition = from->ShootingCondition;
	to->FileType = from->FileType;
	to->ImageSize = from->ImageSize;
	to->RotationAngle = from->RotationAngle;
	to->ImageQuality = from->ImageQuality;
	to->ExposureBias = from->ExposureBias;
	to->DynamicRange = from->DynamicRange;
	to->WideDRange = from->WideDRange;
	to->FilmSimulation = from->FilmSimulation;
	to->BlackImageTone = from->BlackImageTone;
	to->MonochromaticColor_RG = from->MonochromaticColor_RG;
	to->GrainEffect = from->GrainEffect;
	to->GrainEffectSize = from->GrainEffectSize;
	to->ChromeEffect = from->ChromeEffect;
	to->ColorChromeBlue = from->ColorChromeBlue;
	to->SmoothSkinEffect = from->SmoothSkinEffect;
	to->WBShootCond = from->WBShootCond;
	to->WhiteBalance = from->WhiteBalance;
	to->WBShiftR = from->WBShiftR;
	to->WBShiftB = from->WBShiftB;
	to->WBColorTemp = from->WBColorTemp;
	to->HighlightTone = from->HighlightTone;
	to->ShadowTone = from->ShadowTone;
	to->Color = from->Color;
	to->Sharpness = from->Sharpness;
	to->NoisReduction = from->NoisReduction;
	to->Clarity = from->Clarity;
	to->LensModulationOpt = from->LensModulationOpt;
	to->ColorSpace = from->ColorSpace;
	to->HDR = from->HDR;
	return 0;
}

static int is_xprocessor5(uint32_t iop) {
	return (iop & 0x00ffff00) == 0x00179500;
}

struct FujiLookup *fp_get_highlight_tone(const struct FujiProfile *fp) {
	if (is_xprocessor5(fp->IOPCode)) {
		return fp_range_p4_n4_halfs;
	}
	return fp_range_p4_n2;
}
struct FujiLookup *fp_get_shadow_tone(const struct FujiProfile *fp) {
	if (is_xprocessor5(fp->IOPCode)) {
		return fp_range_p4_n4_halfs;
	}
	return fp_range_p4_n2;
}

struct FujiLookup fp_film_sim[] = {
	{"Provia", FP_Provia},
	{"Velvia", FP_Velvia},
	{"Astia", FP_Astia},
	{"Classic", FP_ClassicChrome},
	{"ClassicNEGA", FP_ClassicNegative},
	{"NEGAStd", FP_ProNegStd},
	{"NEGAhi", FP_PRONegHi},
	{"AcrosR", FP_AcrosRed},
	{"AcrosG", FP_AcrosGreen},
	{"AcrosYe", FP_AcrosYellow},
	{"Acros", FP_AcrosSTD},
	{"Eterna", FP_Eterna},
//	{"BleachBypass", -1},
	{"BW", FP_Monochrome},
	{"BYe", FP_MonochromeYellow},
	{"BR", FP_MonochromeRed},
	{"BG", FP_MonochromeGreen},
	{"Sepia", FP_Sepia},

	// Unimplemented film simulations, just map to an older simulation
	{"NostalgicNEGA", FP_ClassicChrome}, // TODO

	{0, 0},
};
struct FujiLookup fp_struct_ver[] = {
	"65536", 0x10000,
	{0, 0},
};
struct FujiLookup fp_on_off[] = {
	{"ON", FP_ON},
	{"OFF", FP_OFF},
	{0, 0},
};
struct FujiLookup fp_shooting_condition[] = {
	{"ON", FP_SHOOTING_CONIDITION_ON},
	{"OFF", FP_SHOOTING_CONIDITION_OFF},
	{0, 0},
};
struct FujiLookup fp_drange[] = {
	{"100", FP_DRANGE_100},
	{"200", FP_DRANGE_200},
	{"400", FP_DRANGE_400},
	{0, 0},
};
struct FujiLookup fp_hdr[] = {
	// those values will be passed to as todo see ref DynamicRange in d185 struct
	{NULL, 0},
	{"200", FP_HDR_200},
	{"400", FP_HDR_400},
	{"800", FP_HDR_800},
	{"800PLUS",FP_HDR_800_PLUS},
	{0, 0},
};
// also known as Wide Dynamic Range
struct FujiLookup fp_drange_priority[] = {
	{"OFF", FP_DRANGE_PRIO_OFF}, // is it used?
	{"0", FP_DRANGE_PRIO_OFF},
	{"P1", FP_DRANGE_PRIO_WEAK}, // WEAK
	{"P2", FP_DRANGE_PRIO_STRONG}, // STRONG
	{"P3", FP_DRANGE_PRIO_HDR800PLUS}, // set by HDR_PLUS (800PLUS): DR:800 + P3
	// there is no "AUTO", auto is decided by the camera
	{0, 0},
};
struct FujiLookup fp_bool[] = {
	{"TRUE", FP_TRUE},
	{"FALSE", FP_FALSE},
	{0, 0},
};
struct FujiLookup fp_grain_effect[] = {
	{"OFF", FP_GRAIN_OFF},
	{"WEAK", FP_GRAIN_WEAK},
	{"STRONG", FP_GRAIN_STRONG},
	{0, 0},
};
struct FujiLookup fp_chrome_effect[] = {
	{"OFF", FP_CHROME_FX_OFF},
	{"WEAK", FP_CHROME_FX_WEAK},
	{"STRONG", FP_CHROME_FX_STRONG},
	{0, 0},
};
struct FujiLookup fp_color_chrome_blue[] = {
	{"OFF", FP_COLOR_CHROME_BLUE_OFF},
	{"WEAK", FP_COLOR_CHROME_BLUE_WEAK},
	{"STRONG", FP_COLOR_CHROME_BLUE_STRONG},
	{0, 0},
};
struct FujiLookup fp_file_type[] = {
	{"JPG", FP_JPG},
	{"TIF", FP_TIFF_8_BIT},
	{"TIF_16BIT", FP_TIFF_16_BIT},
	{0, 0},
};
struct FujiLookup fp_grain_effect_size[] = {
	{"SMALL", FP_GRAIN_SIZE_SMALL},
	{"LARGE", FP_GRAIN_SIZE_LARGE},
	{0, 0},
};
struct FujiLookup fp_image_size[] = {
	{"L3x2", FP_L3x2},
	{"L16x9", FP_L16x9},
	{"L1x1", FP_L1x1},
	{"M3x2", FP_M3x2},
	{"M16x9", FP_M16x9},
	{"M1x1", FP_M1x1},
	{"S3x2", FP_S3x2},
	{"S16x9", FP_S16x9},
	{"S1x1", FP_S1x1},
	{0, 0},
};
struct FujiLookup fp_image_quality[] = {
	// What is 0?
	{"Fine", FP_FINE},
	{"Normal", FP_NORMAL},
	{0, 0},
};
struct FujiLookup fp_exposure_bias[] = {
	{"P3P00", FP_PLUS_3_EV},
	{"P2P67", FP_PLUS_2_2_3_EV},
	{"P2P33", FP_PLUS_2_1_3_EV},
	{"P2P0", FP_PLUS_2_EV},
	{"P1P67", FP_PLUS_1_2_3_EV},
	{"P1P33", FP_PLUS_1_1_3_EV},
	{"P1P00", FP_PLUS_1_EV},
	{"P0P67", FP_PLUS_2_3_EV},
	{"P0P33", FP_PLUS_1_3_EV},
	{"0", FP_ZERO_EV}, // No mention of P0P00 anywhere
	{"M0P33", FP_MIN_1_3_EV},
	{"M0P67", FP_MIN_2_3_EV},
	{"M1P00", FP_MIN_1_EV},
	{"M1P33", FP_MIN_1_1_3_EV},
	{"M1P67", FP_MIN_1_2_3_EV},
	{"M2P00", FP_MIN_2_EV},
	{"M2P33", FP_MIN_2_1_3_EV},
	{"M2P67", FP_MIN_2_2_3_EV},
	{"M3P00", FP_MIN_3_EV},
	{0, 0},
};
struct FujiLookup fp_white_balance_shoot_cond[] = {
	{"ON", FB_WB_SHOOT_COND_ON},   // AS SHOT use RAW-file WB
	{"OFF", FB_WB_SHOOT_COND_OFF}, // select from @see fp_white_balance_mode
	{0, 0},
};
struct FujiLookup fp_white_balance_mode[] = {
	{"INVALID", FP_WB_Invalid}, // This occurs when changing film sim to Acros (?)
	{"Auto", FP_WB_Auto},
	{"Custom1", FP_WB_Custom1},
	{"Custom2", FP_WB_Custom2},
	{"Custom3", FP_WB_Custom3},
	{"Temperature", FP_WB_Temperature},
	{"Daylight", FP_WB_Daylight},
	{"Shade", FP_WB_Shade},
	{"FLight1", FP_WB_FLUORESCENT_1},
	{"FLight2", FP_WB_FLUORESCENT_2},
	{"FLight3", FP_WB_FLUORESCENT_3},
	{"Incand", FP_WB_INCANDESCENT},
	{"Uwater", FP_WB_UNDERWATER},
	{0, 0},
};
struct FujiLookup fp_white_balance_color_temp[] = {
	{"10000K", 10000},
	{"9100K", 9100},
	{"8300K", 8300},
	{"7700K", 7700},
	{"7100K", 7100},
	{"6700K", 6700},
	{"6300K", 6300},
	{"5900K", 5900},
	{"5600K", 5600},
	{"5300K", 5300},
	{"5000K", 5000},
	{"4800K", 4800},
	{"4500K", 4500},
	{"4300K", 4300},
	{"4200K", 4200},
	{"4000K", 4000},
	{"3800K", 3800},
	{"3700K", 3700},
	{"3600K", 3600},
	{"3400K", 3400},
	{"3300K", 3300},
	{"3200K", 3200},
	{"3100K", 3100},
	{"3000K", 3000},
	{"2950K", 2950},
	{"2850K", 2850},
	{"2800K", 2800},
	{"2700K", 2700},
	{"2650K", 2650},
	{"2550K", 2550},
	{"2500K", 2500},
	{"0K", 0}, // Only valid if WhiteBalance is set to Temperature
	{0, 0},
};
struct FujiLookup fp_range[] = {
	{"4", FP_PLUS_4},
	{"3", FP_PLUS_3},
	{"2", FP_PLUS_2},
	{"1", FP_PLUS_1},
	{"0", FP_ZERO},
	{"-1", FP_MIN_1},
	{"-2", FP_MIN_2},
	{"-3", FP_MIN_3},
	{"-4", FP_MIN_4},
	{0, 0},
};
struct FujiLookup fp_range_wb_shift[] = {
    {"9",  FP_PLUS_9},
    {"8",  FP_PLUS_8},
    {"7",  FP_PLUS_7},
    {"6",  FP_PLUS_6},
    {"5",  FP_PLUS_5},
    {"4",  FP_PLUS_4},
    {"3",  FP_PLUS_3},
    {"2",  FP_PLUS_2},
    {"1",  FP_PLUS_1},
    {"0",  FP_ZERO},
    {"-1", FP_MIN_1},
    {"-2", FP_MIN_2},
    {"-3", FP_MIN_3},
    {"-4", FP_MIN_4},
    {"-5", FP_MIN_5},
    {"-6", FP_MIN_6},
    {"-7", FP_MIN_7},
    {"-8", FP_MIN_8},
    {"-9", FP_MIN_9},
};
struct FujiLookup fp_range_mono_shift_warm_cold[] = {
	{"18", FP_PLUS_18},
    {"17", FP_PLUS_17},
    {"16", FP_PLUS_16},
    {"15", FP_PLUS_15},
    {"14", FP_PLUS_14},
    {"13", FP_PLUS_13},
    {"12", FP_PLUS_12},
    {"11", FP_PLUS_11},
    {"10", FP_PLUS_10},
    {"9",  FP_PLUS_9},
    {"8",  FP_PLUS_8},
    {"7",  FP_PLUS_7},
    {"6",  FP_PLUS_6},
    {"5",  FP_PLUS_5},
    {"4",  FP_PLUS_4},
    {"3",  FP_PLUS_3},
    {"2",  FP_PLUS_2},
    {"1",  FP_PLUS_1},
    {"0",  FP_ZERO},
    {"-1", FP_MIN_1},
    {"-2", FP_MIN_2},
    {"-3", FP_MIN_3},
    {"-4", FP_MIN_4},
    {"-5", FP_MIN_5},
    {"-6", FP_MIN_6},
    {"-7", FP_MIN_7},
    {"-8", FP_MIN_8},
    {"-9", FP_MIN_9},
    {"-10", FP_MIN_10},
    {"-11", FP_MIN_11},
    {"-12", FP_MIN_12},
    {"-13", FP_MIN_13},
    {"-14", FP_MIN_14},
    {"-15", FP_MIN_15},
    {"-16", FP_MIN_16},
    {"-17", FP_MIN_17},
    {"-18", FP_MIN_18},
	{0, 0},
};
struct FujiLookup fp_range_mono_green_magenta[] = {
	{"18", FP_PLUS_18},
    {"17", FP_PLUS_17},
    {"16", FP_PLUS_16},
    {"15", FP_PLUS_15},
    {"14", FP_PLUS_14},
    {"13", FP_PLUS_13},
    {"12", FP_PLUS_12},
    {"11", FP_PLUS_11},
    {"10", FP_PLUS_10}, // this is not correct yet. "1" yields 10 (100)
    {"9",  FP_PLUS_9},
    {"8",  FP_PLUS_8},
    {"7",  FP_PLUS_7},
    {"6",  FP_PLUS_6},
    {"5",  FP_PLUS_5},
    {"4",  FP_PLUS_4},
    {"3",  FP_PLUS_3},
    {"2",  FP_PLUS_2},
    {"1",  FP_PLUS_1},  // this yields 10 (100). 1 (10) is achived by self-closing tag (NULL)
    {"0",  FP_ZERO},
    {"-1", FP_MIN_1},
    {"-2", FP_MIN_2},
    {"-3", FP_MIN_3},
    {"-4", FP_MIN_4},
    {"-5", FP_MIN_5},
    {"-6", FP_MIN_6},
    {"-7", FP_MIN_7},
    {"-8", FP_MIN_8},
    {"-9", FP_MIN_9},
    {"-10", FP_MIN_10},
    {"-11", FP_MIN_11},
    {"-12", FP_MIN_12},
    {"-13", FP_MIN_13},
    {"-14", FP_MIN_14},
    {"-15", FP_MIN_15},
    {"-16", FP_MIN_16},
    {"-17", FP_MIN_17},
    {"-18", FP_MIN_18},
	{0, 0},
};
struct FujiLookup fp_noise_reduction[] = {
	{"4", FP_NR_PLUS_4},
	{"3", FP_NR_PLUS_3},
	{"2", FP_NR_PLUS_2},
	{"1", FP_NR_PLUS_1},
	{"0", FP_NR_ZERO},
	{"-1", FP_NR_MIN_1},
	{"-2", FP_NR_MIN_2},
	{"-3", FP_NR_MIN_3},
	{"-4", FP_NR_MIN_4},
	{0, 0},
};
struct FujiLookup fp_clarity[] = {
	{"5", FP_PLUS_5},
	{"4", FP_PLUS_4},
	{"3", FP_PLUS_3},
	{"2", FP_PLUS_2},
	{"1", FP_PLUS_1},
	{"0", 0},
	{"-1", (int32_t) -FP_PLUS_1},
	{"-2", (int32_t) -FP_PLUS_2},
	{"-3", (int32_t) -FP_PLUS_3},
	{"-4", (int32_t) -FP_PLUS_4},
	{"-5", (int32_t) -FP_PLUS_5},
	{0, 0},
};
struct FujiLookup fp_range_p4_n2[] = {
	{"4", FP_PLUS_4},
	{"3", FP_PLUS_3},
	{"2", FP_PLUS_2},
	{"1", FP_PLUS_1},
	{"0", FP_ZERO},
	{"-1", FP_MIN_1},
	{"-2", FP_MIN_2},
	{0, 0},
};
struct FujiLookup fp_range_p4_n4_halfs[] = {
	{"4", FP_PLUS_4},
	{"3.5", FP_PLUS_3P5},
	{"3", FP_PLUS_3},
	{"2.5", FP_PLUS_2P5},
	{"2", FP_PLUS_2},
	{"1.5", FP_PLUS_1P5},
	{"1", FP_PLUS_1},
	{"0.5", FP_PLUS_P5}, // ??
	{"0", FP_ZERO},
	{"-0.5", FP_MIN_P5},
	{"-1", FP_MIN_1},
	{"-1.5", FP_MIN_1P5},
	{"-2", FP_MIN_2},
	{"-2.5", FP_MIN_2P5},
	{"-3", FP_MIN_3},
	{"-3.5", FP_MIN_3P5},
	{"-4", FP_MIN_4},
	{0, 0},
};
struct FujiLookup fp_lens_modulation[] = {
	{"ON", FB_LENS_MODULATION_ON},
	{"OFF", FB_LENS_MODULATION_OFF},
	{0, 0},
};
struct FujiLookup fp_color_space[] = {
	{"sRGB", 1},
	{"AdobeRGB", 2}, // "Adobe RGB"
	{0, 0},
};
