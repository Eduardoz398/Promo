#pragma once
#include "adc_cali.h"
typedef enum { ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF, ADC_CALI_LINE_FITTING_EFUSE_VAL_EFUSE_VREF } adc_cali_line_fitting_efuse_val_t;
typedef struct { int unit_id, atten, bitwidth, default_vref; } adc_cali_line_fitting_config_t;
esp_err_t adc_cali_scheme_line_fitting_check_efuse(adc_cali_line_fitting_efuse_val_t *);
esp_err_t adc_cali_create_scheme_line_fitting(const adc_cali_line_fitting_config_t *, adc_cali_handle_t *);
