/**
 * LuminaOS Generic Printer Driver Header
 * 
 * Header file for the printer driver containing data structures,
 * function prototypes, and definitions for printer support.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#ifndef LUMINA_PRINTER_DRIVER_H
#define LUMINA_PRINTER_DRIVER_H

#include "driver_framework.h"

/**
 * Printer driver version
 */
#define PRINTER_DRIVER_VERSION "1.0.0"

/**
 * Printer IOCTL request codes
 */
#define PRINTER_IOCTL_GET_STATUS      _IO(IOCTL_BASE, 0x40)
#define PRINTER_IOCTL_GET_INFO        _IO(IOCTL_BASE, 0x41)
#define PRINTER_IOCTL_PRINT           _IO(IOCTL_BASE, 0x42)
#define PRINTER_IOCTL_PRINT_RAW       _IO(IOCTL_BASE, 0x43)
#define PRINTER_IOCTL_CANCEL          _IO(IOCTL_BASE, 0x44)
#define PRINTER_IOCTL_GET_JOB_LIST    _IO(IOCTL_BASE, 0x45)
#define PRINTER_IOCTL_CREATE_JOB      _IO(IOCTL_BASE, 0x46)
#define PRINTER_IOCTL_SEND_DOCUMENT   _IO(IOCTL_BASE, 0x47)
#define PRINTER_IOCTL_CANCEL_JOB      _IO(IOCTL_BASE, 0x48)
#define PRINTER_IOCTL_GET_CAPABILITY  _IO(IOCTL_BASE, 0x49)
#define PRINTER_IOCTL_SET_MODE        _IO(IOCTL_BASE, 0x4A)
#define PRINTER_IOCTL_GET_MODE        _IO(IOCTL_BASE, 0x4B)
#define PRINTER_IOCTL_CLEAN           _IO(IOCTL_BASE, 0x4C)
#define PRINTER_IOCTL_ALIGN           _IO(IOCTL_BASE, 0x4D)
#define PRINTER_IOCTL_GET_COUNTERS    _IO(IOCTL_BASE, 0x4E)
#define PRINTER_IOCTL_CLEAR_COUNTERS  _IO(IOCTL_BASE, 0x4F)

/**
 * Printer states
 */
typedef enum {
    PRINTER_STATE_OFFLINE = 0,
    PRINTER_STATE_ONLINE,
    PRINTER_STATE_PROCESSING,
    PRINTER_STATE_ERROR,
    PRINTER_STATE_WARNING,
    PRINTER_STATE_BUSY,
    PRINTER_STATE_INITIALIZING,
    PRINTER_STATE_BUSY_DOWNLOADING
} PrinterState;

/**
 * Printer types
 */
typedef enum {
    PRINTER_TYPE_UNKNOWN = 0,
    PRINTER_TYPE_LASER,
    PRINTER_TYPE_INKJET,
    PRINTER_TYPE_DOT_MATRIX,
    PRINTER_TYPE_THERMAL,
    PRINTER_TYPE_PLOTTER,
    PRINTER_TYPE_LED,
    PRINTER_TYPE_SUBLIMATION
} PrinterType;

/**
 * Printer color modes
 */
typedef enum {
    PRINTER_COLOR_MONO = 0,
    PRINTER_COLOR_COLOR,
    PRINK_COLOR_DUAL
} PrinterColorMode;

/**
 * Printer paper sizes
 */
typedef enum {
    PAPER_SIZE_UNKNOWN = 0,
    PAPER_SIZE_A0,
    PAPER_SIZE_A1,
    PAPER_SIZE_A2,
    PAPER_SIZE_A3,
    PAPER_SIZE_A4,
    PAPER_SIZE_A5,
    PAPER_SIZE_A6,
    PAPER_SIZE_B0,
    PAPER_SIZE_B1,
    PAPER_SIZE_B2,
    PAPER_SIZE_B3,
    PAPER_SIZE_B4,
    PAPER_SIZE_B5,
    PAPER_SIZE_B6,
    PAPER_SIZE_LETTER,
    PAPER_SIZE_LEGAL,
    PAPER_SIZE_LEDGER,
    PAPER_SIZE_EXECUTIVE,
    PAPER_SIZE_POSTCARD,
    PAPER_SIZE_ENVELOPE_DL,
    PAPER_SIZE_ENVELOPE_C5,
    PAPER_SIZE_CUSTOM
} PaperSize;

/**
 * Printer paper sources
 */
typedef enum {
    PAPER_SOURCE_UNKNOWN = 0,
    PAPER_SOURCE_TRAY1,
    PAPER_SOURCE_TRAY2,
    PAPER_SOURCE_TRAY3,
    PAPER_SOURCE_TRAY4,
    PAPER_SOURCE_MANUAL,
    PAPER_SOURCE_MULTI,
    PAPER_SOURCE_AUTO
} PaperSource;

/**
 * Print quality modes
 */
typedef enum {
    PRINT_QUALITY_DRAFT = 0,
    PRINT_QUALITY_NORMAL,
    PRINT_QUALITY_HIGH,
    PRINT_QUALITY_BEST,
    PRINT_QUALITY_PHOTO
} PrintQuality;

/**
 * Printer duplex modes
 */
typedef enum {
    DUPLEX_OFF = 0,
    DUPLEX_MANUAL,
    DUPLEX_AUTO,
    DUPLEX_BOOK,
    DUPLEX_TABLET
} DuplexMode;

/**
 * Printer job states
 */
typedef enum {
    JOB_STATE_PENDING = 0,
    JOB_STATE_HELD,
    JOB_STATE_PROCESSING,
    JOB_STATE_PAUSED,
    JOB_STATE_COMPLETED,
    JOB_STATE_CANCELLED,
    JOB_STATE_ABORTED,
    JOB_STATE_ERROR
} PrinterJobState;

/**
 * Printer job priorities
 */
typedef enum {
    JOB_PRIORITY_LOW = 0,
    JOB_PRIORITY_NORMAL,
    JOB_PRIORITY_HIGH,
    JOB_PRIORITY_URGENT
} JobPriority;

/**
 * Printer job structure
 */
typedef struct {
    uint32_t job_id;
    char job_name[256];
    char user_name[64];
    uint32_t pages_total;
    uint32_t pages_printed;
    uint32_t copies;
    uint32_t size_bytes;
    uint32_t size_printed;
    PrinterJobState state;
    JobPriority priority;
    uint64_t submit_time;
    uint64_t start_time;
    uint64_t end_time;
    PaperSize paper_size;
    PrinterColorMode color_mode;
    PrintQuality quality;
    uint8_t* data;
    uint32_t data_length;
} PrinterJob;

/**
 * Printer capabilities structure
 */
typedef struct {
    PrinterType type;
    PrinterColorMode color_modes;
    uint16_t resolutions[8];      /* Supported resolutions in DPI */
    uint8_t resolution_count;
    PaperSize supported_papers[32];
    uint8_t paper_count;
    PaperSource paper_sources[8];
    uint8_t source_count;
    DuplexMode duplex_modes;
    PrintQuality qualities;
    uint8_t max_copies;
    uint16_t min_margin_top;
    uint16_t min_margin_bottom;
    uint16_t min_margin_left;
    uint16_t min_margin_right;
    double min_x_dpi;
    double min_y_dpi;
    double max_x_dpi;
    double max_y_dpi;
    int40_t max_page_width;
    int40_t max_page_height;
    int40_t min_page_width;
    int40_t min_page_height;
    int supports_raw;
    int supports_postscript;
    int supports_pcl;
    int supports_pdf;
    int supports_jpeg;
    int supports_png;
    uint32_t memory_size;
    uint32_t buffer_size;
} PrinterCapabilities;

/**
 * Printer status structure
 */
typedef struct {
    PrinterState state;
    PrinterType type;
    char manufacturer[64];
    char model[128];
    char serial_number[64];
    char firmware_version[32];
    uint8_t ink_levels[8];        /* Ink/toner levels percentage */
    uint8_t paper_levels[8];      /* Paper tray levels */
    PaperSource current_paper_source;
    PaperSize current_paper_size;
    uint32_t jobs_in_queue;
    uint32_t current_job_id;
    uint64_t page_count;
    uint64_t error_count;
    uint64_t jam_count;
    uint64_t last_maintenance;
    double temperature;
    int door_open;
    int paper_jam;
    int out_of_paper;
    int out_of_ink;
    int low_ink;
    int waste_full;
} PrinterStatus;

/**
 * Printer statistics
 */
typedef struct {
    uint64_t total_pages_printed;
    uint64_t total_copies_printed;
    uint64_t total_jobs_completed;
    uint64_t total_jobs_cancelled;
    uint64_t total_jobs_error;
    uint64_t total_paper_jams;
    uint64_t total_errors;
    uint32_t current_job_pages;
    uint32_t current_job_progress;
    uint32_t ink_consumed[8];
    uint64_t uptime_seconds;
} PrinterStatistics;

/**
 * Printer configuration
 */
typedef struct {
    PrinterColorMode color_mode;
    PaperSize default_paper;
    PaperSource default_source;
    PrintQuality default_quality;
    DuplexMode duplex_mode;
    uint32_t copies;
    uint16_t margin_top;
    uint16_t margin_bottom;
    uint16_t margin_left;
    uint16_t margin_right;
    int collate;
    int color_correction;
    int dithering;
    int halftoning;
    int eco_mode;
    int quiet_mode;
    int use_bidirectional;
} PrinterConfig;

/**
 * Ink/toner cartridge info
 */
typedef struct {
    uint8_t cartridge_id;
    char name[32];
    char color[16];
    uint8_t level_percent;
    uint8_t is_low;
    uint8_t is_empty;
    uint8_t is_original;
    uint16_t pages_remaining;
    uint16_t pages_used;
    uint64_t serial_number;
} CartridgeInfo;

/**
 * Paper tray information
 */
typedef struct {
    uint8_t tray_id;
    char name[32];
    PaperSource source;
    PaperSize paper_size;
    uint8_t level_percent;
    uint8_t capacity;
    int is_auto;
    int is_custom_size;
    uint16_t custom_width;
    uint16_t custom_height;
} PaperTrayInfo;

/**
 * Print job submission parameters
 */
typedef struct {
    char document_name[256];
    char user_name[64];
    JobPriority priority;
    PaperSize paper_size;
    PaperSource paper_source;
    PrinterColorMode color_mode;
    PrintQuality quality;
    DuplexMode duplex_mode;
    uint32_t copies;
    int collate;
    int preview;
} PrintJobParams;

/**
 * Raw print data header
 */
typedef struct {
    uint32_t data_length;
    uint8_t data_type;  /* 0=RAW, 1=PCL, 2=PostScript, 3=PDF */
    uint8_t flags;
    uint16_t reserved;
} RawPrintHeader;

/**
 * Function prototypes
 */

/**
 * Initialize printer driver
 */
int printer_driver_init(void);

/**
 * Probe for printers
 */
int printer_driver_probe(void);

/**
 * Remove printer device
 */
int printer_driver_remove(uint32_t device_id);

/**
 * Read from printer
 */
ssize_t printer_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset);

/**
 * Write to printer
 */
ssize_t printer_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);

/**
 * Control printer device
 */
int printer_driver_ioctl(uint32_t device_id, uint32_t request, void* arg);

/**
 * Handle printer interrupt
 */
int printer_driver_interrupt(uint32_t device_id);

/**
 * Suspend printer device
 */
int printer_driver_suspend(uint32_t device_id);

/**
 * Resume printer device
 */
int printer_driver_resume(uint32_t device_id);

/**
 * Clean up printer driver
 */
void printer_driver_cleanup(void);

/**
 * Get printer status
 */
int printer_get_status(PrinterStatus* status);

/**
 * Get printer capabilities
 */
int printer_get_capabilities(PrinterCapabilities* caps);

/**
 * Get printer statistics
 */
int printer_get_statistics(PrinterStatistics* stats);

/**
 * Clear printer statistics
 */
int printer_clear_statistics(void);

/**
 * Create print job
 */
int printer_create_job(PrintJobParams* params, uint32_t* job_id);

/**
 * Send document to job
 */
int printer_send_document(uint32_t job_id, uint8_t* data, uint32_t length);

/**
 * Cancel print job
 */
int printer_cancel_job(uint32_t job_id);

/**
 * Pause print job
 */
int printer_pause_job(uint32_t job_id);

/**
 * Resume print job
 */
int printer_resume_job(uint32_t job_id);

/**
 * Get job list
 */
int printer_get_job_list(PrinterJob* jobs, int max_jobs, int* total_jobs);

/**
 * Get job status
 */
int printer_get_job_status(uint32_t job_id, PrinterJob* job);

/**
 * Print raw data
 */
int printer_print_raw(uint8_t* data, uint32_t length, PrinterConfig* config);

/**
 * Print PCL data
 */
int printer_print_pcl(uint8_t* data, uint32_t length, PrinterConfig* config);

/**
 * Print PostScript data
 */
int printer_print_postscript(uint8_t* data, uint32_t length, PrinterConfig* config);

/**
 * Print PDF data
 */
int printer_print_pdf(uint8_t* data, uint32_t length, PrinterConfig* config);

/**
 * Set printer configuration
 */
int printer_set_config(PrinterConfig* config);

/**
 * Get printer configuration
 */
int printer_get_config(PrinterConfig* config);

/**
 * Print test page
 */
int printer_print_test_page(void);

/**
 * Clean print heads
 */
int printer_clean_heads(uint8_t head_id);

/**
 * Align print heads
 */
int printer_align_heads(uint8_t pattern_id);

/**
 * Get ink levels
 */
int printer_get_ink_levels(CartridgeInfo* cartridges, int max_cartridges, int* count);

/**
 * Get paper levels
 */
int printer_get_paper_levels(PaperTrayInfo* trays, int max_trays, int* count);

/**
 * Configure paper tray
 */
int printer_configure_tray(uint8_t tray_id, PaperSize size, PaperSource source);

/**
 * Cancel all jobs
 */
int printer_cancel_all_jobs(void);

/**
 * Get printer ID string
 */
int printer_get_id_string(char* buffer, int max_length);

/**
 * Get error description
 */
const char* printer_get_error_string(uint32_t error_code);

/**
 * Driver entry point
 */
int driver_entry(void);

/**
 * Driver exit point
 */
void driver_exit(void);

#endif /* LUMINA_PRINTER_DRIVER_H */
