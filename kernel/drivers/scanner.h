/**
 * LuminaOS Generic Scanner Driver Header
 * 
 * Header file for the scanner driver containing data structures,
 * function prototypes, and definitions for image scanner support.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#ifndef LUMINA_SCANNER_DRIVER_H
#define LUMINA_SCANNER_DRIVER_H

#include "driver_framework.h"

/**
 * Scanner driver version
 */
#define SCANNER_DRIVER_VERSION "1.0.0"

/**
 * Scanner IOCTL request codes
 */
#define SCANNER_IOCTL_GET_STATUS          _IO(IOCTL_BASE, 0x80)
#define SCANNER_IOCTL_GET_INFO            _IO(IOCTL_BASE, 0x81)
#define SCANNER_IOCTL_SCAN                _IO(IOCTL_BASE, 0x82)
#define SCANNER_IOCTL_SCAN_PREVIEW        _IO(IOCTL_BASE, 0x83)
#define SCANNER_IOCTL_SCAN_AREA           _IO(IOCTL_BASE, 0x84)
#define SCANNER_IOCTL_ABORT               _IO(IOCTL_BASE, 0x85)
#define SCANNER_IOCTL_GET_CAPABILITIES    _IO(IOCTL_BASE, 0x86)
#define SCANNER_IOCTL_SET_OPTIONS         _IO(IOCTL_BASE, 0x87)
#define SCANNER_IOCTL_GET_OPTIONS         _IO(IOCTL_BASE, 0x88)
#define SCANNER_IOCTL_CALIBRATE           _IO(IOCTL_BASE, 0x89)
#define SCANNER_IOCTL_CLEAN               _IO(IOCTL_BASE, 0x8A)
#define SCANNER_IOCTL_GET_GEOMETRY        _IO(IOCTL_BASE, 0x8B)
#define SCANNER_IOCTL_SET_GEOMETRY        _IO(IOCTL_BASE, 0x8C)
#define SCANNER_IOCTL_ADF_SCAN            _IO(IOCTL_BASE, 0x8D)
#define SCANNER_IOCTL_GET_ADF_STATUS      _IO(IOCTL_BASE, 0x8E)
#define SCANNER_IOCTL_SET_LAMP            _IO(IOCTL_BASE, 0x8F)

/**
 * Scanner states
 */
typedef enum {
    SCANNER_STATE_OFFLINE = 0,
    SCANNER_STATE_READY,
    SCANNER_STATE_SCANNING,
    SCANNER_STATE_PROCESSING,
    SCANNER_STATE_ERROR,
    SCANNER_STATE_BUSY,
    SCANNER_STATE_WARMING_UP,
    SCANNER_STATE_CALIBRATING,
    SCANNER_STATE_JAMMED,
    SCANNER_STATE_DOOR_OPEN,
    SCANNER_STATE_NO_PAPER
} ScannerState;

/**
 * Scanner types
 */
typedef enum {
    SCANNER_TYPE_UNKNOWN = 0,
    SCANNER_TYPE_FLATBED,
    SCANNER_TYPE_SHEET_FED,
    SCANNER_TYPE_FILM,
    SCANNER_TYPE_SLIDE,
    SCANNER_TYPE_HANDHELD,
    SCANNER_TYPE_DRUM,
    SCANNER_TYPE_PASSTHROUGH,
    SCANNER_TYPE_PASSTHROUGH_WITH_FLATBED,
    SCANNER_TYPE_CAMERA
} ScannerType;

/**
 * Scanner color modes
 */
typedef enum {
    SCAN_MODE_MONO = 0,
    SCAN_MODE_GRAY,
    SCAN_MODE_COLOR,
    SCAN_MODE_LINEART
} ScanColorMode;

/**
 * Scan resolution units
 */
typedef enum {
    RESOLUTION_UNIT_DPI = 0,
    RESOLUTION_UNIT_DPM
} ResolutionUnit;

/**
 * Scan data formats
 */
typedef enum {
    SCAN_FORMAT_RAW = 0,
    SCAN_FORMAT_BMP,
    SCAN_FORMAT_PNG,
    SCAN_FORMAT_JPEG,
    SCAN_FORMAT_TIFF,
    SCAN_FORMAT_PDF,
    SCAN_FORMAT_PNM,
    SCAN_FORMAT_GRAY
} ScanFormat;

/**
 * ADF (Automatic Document Feeder) states
 */
typedef enum {
    ADF_EMPTY = 0,
    ADF_HAS_PAPER,
    ADF_JAMMED,
    ADF_COVER_OPEN
} ADFStatus;

/**
 * Scan job states
 */
typedef enum {
    SCAN_JOB_IDLE = 0,
    SCAN_JOB_PENDING,
    SCAN_JOB_RUNNING,
    SCAN_JOB_PAUSED,
    SCAN_JOB_COMPLETED,
    SCAN_JOB_CANCELLED,
    SCAN_JOB_ERROR
} ScanJobState;

/**
 * Scan job priorities
 */
typedef enum {
    SCAN_PRIORITY_LOW = 0,
    SCAN_PRIORITY_NORMAL,
    SCAN_PRIORITY_HIGH
} ScanPriority;

/**
 * Scanner capabilities structure
 */
typedef struct {
    ScannerType type;
    char manufacturer[64];
    char model[128];
    char serial_number[64];
    char firmware_version[32];
    
    /* Resolution capabilities */
    uint16_t min_resolution_x;
    uint16_t min_resolution_y;
    uint16_t max_resolution_x;
    uint16_t max_resolution_y;
    uint8_t resolution_step;
    ResolutionUnit resolution_unit;
    
    /* Geometry capabilities */
    int40_t max_width;
    int40_t max_height;
    int40_t min_width;
    int40_t min_height;
    int40_t max_scan_width;
    int40_t max_scan_height;
    int supports_custom_area;
    
    /* Color capabilities */
    ScanColorMode color_modes;
    uint8_t max_bpp;       /* Bits per pixel */
    uint8_t optical_bpp;   /* Optical bits per pixel */
    
    /* ADF capabilities */
    int has_adf;
    int adf_duplex;
    int adf_capacity;
    int40_t adf_max_width;
    int40_t adf_max_height;
    
    /* Glass capabilities */
    int has_transparency_adapter;
    int40_t max_film_width;
    int40_t max_film_height;
    
    /* Lamp capabilities */
    int has_variable_lamp;
    uint8_t min_lamp_power;
    uint8_t max_lamp_power;
    
    /* Features */
    int supports_preview;
    int supports_multi_scan;
    int supports_batch_scan;
    int supports_scan_to_network;
    int supports_scan_to_usb;
    int supports_scan_to_email;
    int supports_double_feed_detection;
    int supports_skip_blank_pages;
    
    /* Performance */
    uint32_t preview_time_ms;
    uint32_t scan_time_per_page_ms;
    uint32_t color_scan_time_ms;
    uint32_t mono_scan_time_ms;
    
    /* Interface */
    int is_network_scanner;
    int has_wifi;
    int has_ethernet;
    
    /* Sensor */
    int sensor_type;       /* CCD, CIS, CMOS */
    int has_color_filter;
    int has_ir_filter;
    
    /* Bit depth options */
    uint8_t supported_bpp[8];
    uint8_t supported_bpp_count;
} ScannerCapabilities;

/**
 * Scanner geometry settings
 */
typedef struct {
    int40_t tl_x;          /* Top-left X */
    int40_t tl_y;          /* Top-left Y */
    int40_t br_x;          /* Bottom-right X */
    int40_t br_y;          /* Bottom-right Y */
    int40_t width;
    int40_t height;
} ScannerGeometry;

/**
 * Scan options
 */
typedef struct {
    ScanColorMode color_mode;
    uint16_t resolution_x;
    uint16_t resolution_y;
    uint8_t bit_depth;
    ScanFormat format;
    double brightness;
    double contrast;
    double gamma;
    int negative;
    int mirror;
    int auto_correct;
    int enable_lamp;
    uint8_t lamp_power;
    int use_adf;
    int duplex_scan;
    int detect_double_feed;
    int skip_blank_pages;
    int auto_crop;
    int deskew;
    int despeckle;
    int remove_punch_holes;
    int smooth;
    int sharpen;
    int denoise;
    int color_correction;
    int icc_profile;
    char icc_profile_path[256];
} ScanOptions;

/**
 * Scan job structure
 */
typedef struct {
    uint32_t job_id;
    char job_name[256];
    char user_name[64];
    ScanJobState state;
    ScanPriority priority;
    ScanOptions options;
    ScannerGeometry geometry;
    uint32_t pages_total;
    uint32_t pages_scanned;
    uint32_t current_page;
    uint64_t submit_time;
    uint64_t start_time;
    uint64_t end_time;
    uint32_t progress_percent;
    uint64_t data_size;
    uint64_t data_scanned;
    uint8_t* image_buffer;
    uint32_t buffer_size;
    uint32_t image_width;
    uint32_t image_height;
    uint8_t image_bpp;
    uint32_t image_row_bytes;
} ScanJob;

/**
 * Scanner status structure
 */
typedef struct {
    ScannerState state;
    ScannerType type;
    char manufacturer[64];
    char model[128];
    char serial_number[64];
    char firmware_version[32];
    
    /* Lamp status */
    int lamp_on;
    uint8_t lamp_warmup_percent;
    uint32_t lamp_hours;
    
    /* ADF status */
    ADFStatus adf_status;
    uint8_t adf_paper_count;
    int adf_has_duplex;
    
    /* Glass status */
    int glass_clean;
    
    /* Paper status */
    int has_paper;
    int paper_jam;
    int door_open;
    
    /* Progress */
    uint32_t current_job_id;
    uint8_t progress;
    uint32_t pages_scanned;
    
    /* Error */
    uint32_t error_code;
    char error_message[256];
} ScannerStatus;

/**
 * Scanner statistics
 */
typedef struct {
    uint64_t total_scans;
    uint64_t total_pages;
    uint64_t total_bytes;
    uint64_t scan_time_ms;
    uint64_t lamp_time_ms;
    uint32_t paper_jams;
    uint32_t errors;
    uint32_t calibrations;
} ScannerStatistics;

/**
 * ADF page info
 */
typedef struct {
    uint32_t page_number;
    int jam_detected;
    int blank_page;
    int double_feed;
    int size_mismatch;
} ADFPageInfo;

/**
 * Calibration data
 */
typedef struct {
    uint8_t calibrated;
    uint8_t calibration_type;
    uint32_t calibration_date;
    int16_t offset_r;
    int16_t offset_g;
    int16_t offset_b;
    int16_t gain_r;
    int16_t gain_g;
    int16_t gain_b;
    uint16_t dark_shading[1024];
    uint16_t white_shading[1024];
    uint16_t gamma_table[256];
} ScannerCalibration;

/**
 * Lamp configuration
 */
typedef struct {
    int is_on;
    uint8_t power_level;
    uint8_t warmup_progress;
    int auto_warmup;
    uint32_t warmup_delay_ms;
} LampConfig;

/**
 * Scan preview result
 */
typedef struct {
    uint8_t* preview_data;
    uint32_t preview_width;
    uint32_t preview_height;
    uint8_t preview_bpp;
    double actual_x_resolution;
    double actual_y_resolution;
    ScannerGeometry actual_geometry;
} ScanPreview;

/**
 * Image buffer for scan data
 */
typedef struct {
    uint8_t* data;
    uint32_t width;
    uint32_t height;
    uint8_t bpp;
    uint32_t row_bytes;
    uint32_t total_bytes;
    ScanFormat format;
    char filename[256];
} ScanImage;

/**
 * Function prototypes
 */

/**
 * Initialize scanner driver
 */
int scanner_driver_init(void);

/**
 * Probe for scanner devices
 */
int scanner_driver_probe(void);

/**
 * Remove scanner device
 */
int scanner_driver_remove(uint32_t device_id);

/**
 * Read from scanner
 */
ssize_t scanner_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset);

/**
 * Write to scanner
 */
ssize_t scanner_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);

/**
 * Control scanner device
 */
int scanner_driver_ioctl(uint32_t device_id, uint32_t request, void* arg);

/**
 * Handle scanner interrupt
 */
int scanner_driver_interrupt(uint32_t device_id);

/**
 * Suspend scanner device
 */
int scanner_driver_suspend(uint32_t device_id);

/**
 * Resume scanner device
 */
int scanner_driver_resume(uint32_t device_id);

/**
 * Clean up scanner driver
 */
void scanner_driver_cleanup(void);

/**
 * Get scanner status
 */
int scanner_get_status(ScannerStatus* status);

/**
 * Get scanner capabilities
 */
int scanner_get_capabilities(ScannerCapabilities* caps);

/**
 * Get scanner statistics
 */
int scanner_get_statistics(ScannerStatistics* stats);

/**
 * Clear scanner statistics
 */
int scanner_clear_statistics(void);

/**
 * Start scan
 */
int scanner_scan(ScanOptions* options, uint32_t* job_id);

/**
 * Start preview scan
 */
int scanner_scan_preview(ScanOptions* options, ScanPreview* preview);

/**
 * Scan area
 */
int scanner_scan_area(ScanOptions* options, ScannerGeometry* geometry, uint32_t* job_id);

/**
 * Abort current scan
 */
int scanner_abort(void);

/**
 * Get scan capabilities
 */
int scanner_get_capabilities(uint8_t id, ScannerCapabilities* caps);

/**
 * Set scan options
 */
int scanner_set_options(ScanOptions* options);

/**
 * Get scan options
 */
int scanner_get_options(ScanOptions* options);

/**
 * Calibrate scanner
 */
int scanner_calibrate(uint8_t type);

/**
 * Clean scanner
 */
int scanner_clean(int type);

/**
 * Get scanner geometry
 */
int scanner_get_geometry(ScannerGeometry* geometry);

/**
 * Set scanner geometry
 */
int scanner_set_geometry(ScannerGeometry* geometry);

/**
 * ADF scan
 */
int scanner_adf_scan(ScanOptions* options, uint32_t* job_id, uint32_t max_pages);

/**
 * Get ADF status
 */
int scanner_get_adf_status(ADFStatus* status, uint8_t* paper_count);

/**
 * Set lamp configuration
 */
int scanner_set_lamp(LampConfig* config);

/**
 * Get lamp configuration
 */
int scanner_get_lamp(LampConfig* config);

/**
 * Turn lamp on
 */
int scanner_lamp_on(void);

/**
 * Turn lamp off
 */
int scanner_lamp_off(void);

/**
 * Start ADF document feeder scan
 */
int scanner_start_adf_scan(ScanOptions* options, uint32_t max_pages, uint32_t* job_id);

/**
 * Cancel ADF scan
 */
int scanner_cancel_adf_scan(void);

/**
 * Get ADF page status
 */
int scanner_get_adf_page_status(ADFPageInfo* page_info);

/**
 * Process scan line
 */
int scanner_process_line(uint8_t* line_data, uint32_t line_length);

/**
 * Complete scan
 */
int scanner_complete_scan(uint32_t job_id);

/**
 * Cancel scan job
 */
int scanner_cancel_job(uint32_t job_id);

/**
 * Pause scan job
 */
int scanner_pause_job(uint32_t job_id);

/**
 * Resume scan job
 */
int scanner_resume_job(uint32_t job_id);

/**
 * Get job status
 */
int scanner_get_job_status(uint32_t job_id, ScanJob* job);

/**
 * Save scan to file
 */
int scanner_save_to_file(uint32_t job_id, const char* filename, ScanFormat format);

/**
 * Save scan to buffer
 */
int scanner_save_to_buffer(uint32_t job_id, uint8_t** buffer, uint32_t* buffer_size, ScanFormat format);

/**
 * Get scan image info
 */
int scanner_get_image_info(uint32_t job_id, uint32_t* width, uint32_t* height, uint8_t* bpp);

/**
 * Convert scan data format
 */
int scanner_convert_format(ScanImage* image, ScanFormat target_format, uint8_t** output, uint32_t* output_size);

/**
 * Apply image corrections
 */
int scanner_apply_corrections(ScanImage* image, ScanOptions* options);

/**
 * Get calibration data
 */
int scanner_get_calibration(ScannerCalibration* calibration);

/**
 * Set calibration data
 */
int scanner_set_calibration(ScannerCalibration* calibration);

/**
 * Test scanner connection
 */
int scanner_test_connection(void);

/**
 * Get error description
 */
const char* scanner_get_error_string(uint32_t error_code);

/**
 * Driver entry point
 */
int driver_entry(void);

/**
 * Driver exit point
 */
void driver_exit(void);

#endif /* LUMINA_SCANNER_DRIVER_H */
