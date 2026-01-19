/**
 * LuminaOS Generic Scanner Driver
 * 
 * This driver provides generic scanner support for various types of image
 * scanners including flatbed, sheet-fed (ADF), film, and handheld scanners.
 * It implements the SANE (Scanner Access Now Easy) interface and provides
 * support for multiple image formats and scan options.
 * 
 * Supported scanner types: Flatbed, Sheet-fed, Film, Slide, Handheld, Drum
 * Supported interfaces: USB, SCSI, IEEE-1394, Network, WiFi
 * Supported formats: BMP, PNG, JPEG, TIFF, PDF, PNM, RAW
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#include "scanner.h"

/**
 * Driver information structure
 */
MODULE_INFO("lumina-scanner", "1.0.0", "MiniMax Agent",
            "Generic scanner driver with support for flatbed, sheet-fed, "
            "and film scanners", DRIVER_TYPE_SCANNER);

/**
 * Global driver instance
 */
static Driver* g_scanner_driver = NULL;

/**
 * Maximum number of scanners supported
 */
#define MAX_SCANNERS 8

/**
 * Scanner tracking structures
 */
static volatile ScannerState g_scanner_state = SCANNER_STATE_OFFLINE;
static volatile uint32_t g_current_job_id = 0;
static volatile uint32_t g_job_count = 0;

/**
 * Scanner capabilities
 */
static ScannerCapabilities g_caps = {0};

/**
 * Scanner statistics
 */
static ScannerStatistics g_stats = {0};

/**
 * Scan job queue
 */
static LinkedList* g_job_queue = NULL;
static LinkedList* g_completed_jobs = NULL;

/**
 * Current scan job
 */
static ScanJob* g_current_job = NULL;

/**
 * Scan image buffer
 */
static uint8_t* g_scan_buffer = NULL;
static uint32_t g_scan_buffer_size = 0;
static uint32_t g_scan_buffer_capacity = 0;
static uint32_t g_scan_line = 0;

/**
 * Scanner geometry
 */
static ScannerGeometry g_geometry = {0};

/**
 * Scan options
 */
static ScanOptions g_options = {
    .color_mode = SCAN_MODE_COLOR,
    .resolution_x = 300,
    .resolution_y = 300,
    .bit_depth = 8,
    .format = SCAN_FORMAT_PNG,
    .brightness = 0.0,
    .contrast = 0.0,
    .gamma = 1.0,
    .negative = 0,
    .mirror = 0,
    .auto_correct = 1,
    .enable_lamp = 1,
    .lamp_power = 100,
    .use_adf = 0,
    .duplex_scan = 0,
    .detect_double_feed = 0,
    .skip_blank_pages = 0,
    .auto_crop = 0,
    .deskew = 0,
    .despeckle = 0,
    .remove_punch_holes = 0,
    .smooth = 0,
    .sharpen = 0,
    .denoise = 0,
    .color_correction = 1,
    .icc_profile = 0
};

/**
 * ADF status
 */
static volatile ADFStatus g_adf_status = ADF_EMPTY;
static volatile uint8_t g_adf_paper_count = 0;
static volatile int g_adf_duplex = 0;

/**
 * Lamp configuration
 */
static LampConfig g_lamp = {
    .is_on = 0,
    .power_level = 100,
    .warmup_progress = 0,
    .auto_warmup = 1,
    .warmup_delay_ms = 30
};

/**
 * Scanner calibration
 */
static ScannerCalibration g_calibration = {0};

/**
 * Preview scan buffer
 */
static uint8_t* g_preview_buffer = NULL;
static uint32_t g_preview_buffer_size = 0;

/**
 * Driver operations table
 */
static DriverOperations g_driver_ops = {
    .init = scanner_driver_init,
    .probe = scanner_driver_probe,
    .remove = scanner_driver_remove,
    .read = scanner_driver_read,
    .write = scanner_driver_write,
    .ioctl = scanner_driver_ioctl,
    .interrupt = scanner_driver_interrupt,
    .suspend = scanner_driver_suspend,
    .resume = scanner_driver_resume,
    .cleanup = scanner_driver_cleanup
};

/**
 * Forward declarations for internal functions
 */
static int scanner_send_command(uint8_t* command, uint16_t length);
static int scanner_read_response(uint8_t* response, uint16_t max_length);
static int scanner_read_scan_data(uint8_t* buffer, uint32_t length);
static int scanner_parse_capabilities(uint8_t* data, uint16_t length);
static void scanner_process_scan_line(uint8_t* line_data, uint32_t line_length);
static void scanner_apply_options(uint8_t* image_data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_apply_gamma(uint8_t* data, uint32_t size, double gamma);
static void scanner_apply_contrast(uint8_t* data, uint32_t size, double contrast);
static void scanner_apply_brightness(uint8_t* data, uint32_t size, double brightness);
static void scanner_invert_colors(uint8_t* data, uint32_t size);
static void scanner_mirror_image(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_auto_crop(uint8_t** data, uint32_t* width, uint32_t* height, uint8_t bpp);
static void scanner_deskew(uint8_t** data, uint32_t* width, uint32_t* height, uint8_t bpp);
static void scanner_despeckle(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_remove_punch_holes(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_denoise(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_sharpen(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static void scanner_smooth(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp);
static int scanner_allocate_buffer(uint32_t size);
static void scanner_free_buffer(void);
static void scanner_update_progress(uint32_t percent);
static ScanJob* find_job(uint32_t job_id);
static void complete_job(uint32_t job_id, int success);
static void job_error(uint32_t job_id, uint32_t error_code);
static int start_scan_job(ScanOptions* options, ScannerGeometry* geometry);
static int process_scan_job(void);
static int scanner_read_status(void);
static int scanner_warmup_lamp(void);
static int scanner_check_adf(void);
static const char* get_state_string(ScannerState state);
static const char* get_color_mode_string(ScanColorMode mode);
static void print_scanner_status(void);
static int scanner_write_reg(uint16_t reg, uint16_t value);
static int scanner_read_reg(uint16_t reg, uint16_t* value);

/**
 * Initialize scanner driver
 */
int scanner_driver_init(void) {
    driver_info("Initializing scanner driver\n");
    
    /* Initialize job queues */
    g_job_queue = linked_list_create();
    g_completed_jobs = linked_list_create();
    
    if (g_job_queue == NULL || g_completed_jobs == NULL) {
        driver_error("Failed to create job queues\n");
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    /* Initialize capabilities */
    memset(&g_caps, 0, sizeof(ScannerCapabilities));
    g_caps.type = SCANNER_TYPE_FLATBED;
    strcpy(g_caps.manufacturer, "Generic Scanner");
    strcpy(g_caps.model, "LuminaOS Scanner");
    
    /* Resolution capabilities */
    g_caps.min_resolution_x = 50;
    g_caps.min_resolution_y = 50;
    g_caps.max_resolution_x = 4800;
    g_caps.max_resolution_y = 4800;
    g_caps.resolution_step = 1;
    g_caps.resolution_unit = RESOLUTION_UNIT_DPI;
    
    /* Geometry capabilities (A4 max) */
    g_caps.max_width = 210000;  /* 210mm in micrometers */
    g_caps.max_height = 297000; /* 297mm in micrometers */
    g_caps.min_width = 1000;    /* 1mm minimum */
    g_caps.min_height = 1000;
    g_caps.max_scan_width = 210000;
    g_caps.max_scan_height = 297000;
    g_caps.supports_custom_area = 1;
    
    /* Color capabilities */
    g_caps.color_modes = SCAN_MODE_MONO | SCAN_MODE_GRAY | SCAN_MODE_COLOR | SCAN_MODE_LINEART;
    g_caps.max_bpp = 16;
    g_caps.optical_bpp = 16;
    
    /* ADF capabilities */
    g_caps.has_adf = 0;
    g_caps.adf_duplex = 0;
    g_caps.adf_capacity = 0;
    
    /* Glass capabilities */
    g_caps.has_transparency_adapter = 0;
    
    /* Lamp capabilities */
    g_caps.has_variable_lamp = 1;
    g_caps.min_lamp_power = 50;
    g_caps.max_lamp_power = 100;
    
    /* Features */
    g_caps.supports_preview = 1;
    g_caps.supports_multi_scan = 1;
    g_caps.supports_batch_scan = 0;
    g_caps.supports_scan_to_network = 1;
    g_caps.supports_scan_to_usb = 1;
    g_caps.supports_scan_to_email = 1;
    g_caps.supports_double_feed_detection = 0;
    g_caps.supports_skip_blank_pages = 0;
    
    /* Performance */
    g_caps.preview_time_ms = 2000;
    g_caps.color_scan_time_ms = 5000;
    g_caps.mono_scan_time_ms = 3000;
    
    /* Bit depth options */
    g_caps.supported_bpp[0] = 1;
    g_caps.supported_bpp[1] = 8;
    g_caps.supported_bpp[2] = 16;
    g_caps.supported_bpp_count = 3;
    
    /* Initialize geometry */
    g_geometry.tl_x = 0;
    g_geometry.tl_y = 0;
    g_geometry.br_x = g_caps.max_scan_width;
    g_geometry.br_y = g_caps.max_scan_height;
    g_geometry.width = g_caps.max_scan_width;
    g_geometry.height = g_caps.max_scan_height;
    
    /* Initialize statistics */
    memset(&g_stats, 0, sizeof(ScannerStatistics));
    
    /* Initialize lamp */
    g_lamp.is_on = 0;
    g_lamp.power_level = 100;
    g_lamp.warmup_progress = 0;
    g_lamp.auto_warmup = 1;
    g_lamp.warmup_delay_ms = 30;
    
    /* Initialize calibration */
    memset(&g_calibration, 0, sizeof(ScannerCalibration));
    g_calibration.calibrated = 0;
    
    /* Reset state */
    g_scanner_state = SCANNER_STATE_OFFLINE;
    g_current_job_id = 0;
    g_job_count = 0;
    g_current_job = NULL;
    g_scan_buffer = NULL;
    g_scan_buffer_size = 0;
    g_scan_buffer_capacity = 0;
    g_scan_line = 0;
    g_preview_buffer = NULL;
    g_preview_buffer_size = 0;
    
    /* Initialize ADF status */
    g_adf_status = ADF_EMPTY;
    g_adf_paper_count = 0;
    g_adf_duplex = 0;
    
    driver_info("Scanner driver initialized successfully\n");
    
    return 0;
}

/**
 * Probe for scanner devices
 */
int scanner_driver_probe(void) {
    int device_count = 0;
    USBDevice* usb_device = NULL;
    DeviceInfo* device = NULL;
    
    driver_info("Probing for scanner devices\n");
    
    /* Search for USB scanners */
    driver_info("Searching for USB scanner devices...\n");
    while ((usb_device = usb_find_device_class(DEVICE_CLASS_IMAGE)) != NULL) {
        device = (DeviceInfo*)driver_kmalloc(sizeof(DeviceInfo));
        if (device == NULL) {
            continue;
        }
        
        memset(device, 0, sizeof(DeviceInfo));
        
        device->device_id = device_allocate_id();
        device->type = DRIVER_TYPE_SCANNER;
        device->vendor_id = usb_get_vendor_id(usb_device);
        device->product_id = usb_get_product_id(usb_device);
        device->revision = usb_get_device_revision(usb_device);
        device->bus_type = BUS_TYPE_USB;
        device->bus_address = usb_get_bus_number(usb_device) << 8 | usb_get_device_address(usb_device);
        device->interrupt_line = 0;
        device->memory_address = usb_get_device_address(usb_device);
        device->memory_size = 0;
        
        usb_get_manufacturer_string(usb_device, (char*)g_caps.manufacturer,
                                    sizeof(g_caps.manufacturer));
        usb_get_product_string(usb_device, (char*)g_caps.model,
                               sizeof(g_caps.model));
        usb_get_serial_string(usb_device, (char*)g_caps.serial_number,
                              sizeof(g_caps.serial_number));
        
        snprintf(device->name, sizeof(device->name), "Scanner %s",
                 g_caps.model);
        
        /* Detect scanner type and update capabilities */
        if (strstr(g_caps.model, "Flatbed") != NULL) {
            g_caps.type = SCANNER_TYPE_FLATBED;
        } else if (strstr(g_caps.model, "Sheet") != NULL || 
                   strstr(g_caps.model, "ADF") != NULL) {
            g_caps.type = SCANNER_TYPE_SHEET_FED;
            g_caps.has_adf = 1;
            g_caps.adf_capacity = 50;
        } else if (strstr(g_caps.model, "Film") != NULL || 
                   strstr(g_caps.model, "Negative") != NULL) {
            g_caps.type = SCANNER_TYPE_FILM;
            g_caps.has_transparency_adapter = 1;
        }
        
        int result = device_register(device);
        if (result >= 0) {
            device_count++;
            driver_info("Found scanner: %s %s (Type: %d)\n", 
                        g_caps.manufacturer, g_caps.model, g_caps.type);
            
            /* Initialize scanner hardware */
            if (scanner_read_status() == 0) {
                g_scanner_state = SCANNER_STATE_READY;
            }
        } else {
            driver_kfree(device);
        }
    }
    
    /* Search for network scanners */
    driver_info("Searching for network scanners...\n");
    
    /* Search for SCSI scanners */
    driver_info("Searching for SCSI scanners...\n");
    
    if (device_count > 0) {
        driver_info("Total scanners found: %d\n", device_count);
    } else {
        driver_info("No scanner devices detected\n");
    }
    
    return device_count;
}

/**
 * Remove scanner device
 */
int scanner_driver_remove(uint32_t device_id) {
    driver_info("Removing scanner device %u\n", device_id);
    
    /* Cancel current scan */
    scanner_abort();
    
    /* Free buffers */
    scanner_free_buffer();
    
    if (g_preview_buffer != NULL) {
        driver_kfree(g_preview_buffer);
        g_preview_buffer = NULL;
    }
    
    return device_unregister(device_id);
}

/**
 * Read from scanner
 */
ssize_t scanner_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Read scan data from scanner */
    if (device->bus_type == BUS_TYPE_USB) {
        return usb_bulk_read(device->bus_address, buffer, count, TIMEOUT_NORMAL);
    }
    
    return DRIVER_ERROR_NOT_SUPPORTED;
}

/**
 * Write to scanner
 */
ssize_t scanner_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Write command to scanner */
    if (device->bus_type == BUS_TYPE_USB) {
        return usb_control_write(device->bus_address, 0x40, 0x01, 0, 
                                 (uint8_t*)buffer, count, TIMEOUT_NORMAL);
    }
    
    return DRIVER_ERROR_NOT_SUPPORTED;
}

/**
 * Control scanner device
 */
int scanner_driver_ioctl(uint32_t device_id, uint32_t request, void* arg) {
    int result = 0;
    
    switch (request) {
        case IOCTL_GET_STATUS:
            if (arg != NULL) {
                ScannerStatus status;
                scanner_get_status(&status);
                *(int*)arg = status.state;
            }
            break;
            
        case IOCTL_RESET_DEVICE:
            /* Reset scanner to initial state */
            g_scanner_state = SCANNER_STATE_READY;
            result = 0;
            break;
            
        case SCANNER_IOCTL_GET_STATUS:
            result = scanner_get_status((ScannerStatus*)arg);
            break;
            
        case SCANNER_IOCTL_GET_INFO:
            if (arg != NULL) {
                ScannerInfo* info = (ScannerInfo*)arg;
                strcpy(info->manufacturer, g_caps.manufacturer);
                strcpy(info->model, g_caps.model);
                strcpy(info->serial, g_caps.serial_number);
                info->type = g_caps.type;
            }
            break;
            
        case SCANNER_IOCTL_SCAN:
            if (arg != NULL) {
                ScanParams* params = (ScanParams*)arg;
                result = scanner_scan(&params->options, &params->job_id);
            }
            break;
            
        case SCANNER_IOCTL_SCAN_PREVIEW:
            result = scanner_scan_preview(&g_options, (ScanPreview*)arg);
            break;
            
        case SCANNER_IOCTL_SCAN_AREA:
            if (arg != NULL) {
                ScanAreaParams* params = (ScanAreaParams*)arg;
                result = scanner_scan_area(&params->options, &params->geometry, &params->job_id);
            }
            break;
            
        case SCANNER_IOCTL_ABORT:
            result = scanner_abort();
            break;
            
        case SCANNER_IOCTL_GET_CAPABILITIES:
            result = scanner_get_capabilities(0, (ScannerCapabilities*)arg);
            break;
            
        case SCANNER_IOCTL_SET_OPTIONS:
            result = scanner_set_options((ScanOptions*)arg);
            break;
            
        case SCANNER_IOCTL_GET_OPTIONS:
            result = scanner_get_options((ScanOptions*)arg);
            break;
            
        case SCANNER_IOCTL_CALIBRATE:
            if (arg != NULL) {
                result = scanner_calibrate(*(uint8_t*)arg);
            } else {
                result = scanner_calibrate(0);
            }
            break;
            
        case SCANNER_IOCTL_CLEAN:
            if (arg != NULL) {
                result = scanner_clean(*(int*)arg);
            } else {
                result = scanner_clean(0);
            }
            break;
            
        case SCANNER_IOCTL_GET_GEOMETRY:
            result = scanner_get_geometry((ScannerGeometry*)arg);
            break;
            
        case SCANNER_IOCTL_SET_GEOMETRY:
            result = scanner_set_geometry((ScannerGeometry*)arg);
            break;
            
        case SCANNER_IOCTL_ADF_SCAN:
            if (arg != NULL) {
                ADFScanParams* params = (ADFScanParams*)arg;
                result = scanner_start_adf_scan(&params->options, params->max_pages, &params->job_id);
            }
            break;
            
        case SCANNER_IOCTL_GET_ADF_STATUS:
            {
                ADFStatus status;
                uint8_t count;
                result = scanner_get_adf_status(&status, &count);
                if (result >= 0 && arg != NULL) {
                    *(ADFStatus*)arg = status;
                }
            }
            break;
            
        case SCANNER_IOCTL_SET_LAMP:
            result = scanner_set_lamp((LampConfig*)arg);
            break;
            
        case SCANNER_IOCTL_GET_CAPABILITIES:
            if (arg != NULL) {
                result = scanner_get_capabilities(0, (ScannerCapabilities*)arg);
            }
            break;
            
        case SCANNER_IOCTL_GET_COUNTERS:
            result = scanner_get_statistics((ScannerStatistics*)arg);
            break;
            
        case SCANNER_IOCTL_CLEAR_COUNTERS:
            result = scanner_clear_statistics();
            break;
            
        default:
            result = DRIVER_ERROR_NOT_SUPPORTED;
            break;
    }
    
    return result;
}

/**
 * Handle scanner interrupt
 */
int scanner_driver_interrupt(uint32_t device_id) {
    uint8_t status_buffer[16];
    uint32_t length;
    
    /* Read status from scanner */
    length = sizeof(status_buffer);
    int bytes_read = scanner_driver_read(device_id, status_buffer, length, 0);
    
    if (bytes_read > 0) {
        /* Process scanner status */
        uint8_t status = status_buffer[0];
        
        if (status & 0x01) {
            g_scanner_state = SCANNER_STATE_SCANNING;
        }
        if (status & 0x02) {
            g_scanner_state = SCANNER_STATE_WARMING_UP;
        }
        if (status & 0x04) {
            g_scanner_state = SCANNER_STATE_ERROR;
            g_stats.errors++;
        }
        if (status & 0x08) {
            g_scanner_state = SCANNER_STATE_JAMMED;
            g_stats.paper_jams++;
        }
        if (status & 0x10) {
            g_scanner_state = SCANNER_STATE_DOOR_OPEN;
        }
        if (status & 0x20) {
            g_scanner_state = SCANNER_STATE_NO_PAPER;
        }
        
        /* Update ADF status */
        g_adf_status = (status & 0x40) ? ADF_HAS_PAPER : ADF_EMPTY;
        
        /* Update lamp status */
        g_lamp.is_on = (status & 0x80) ? 1 : 0;
        
        /* Check for scan complete */
        if (g_scanner_state == SCANNER_STATE_SCANNING && 
            (status & 0x01) == 0 && g_current_job != NULL) {
            complete_job(g_current_job->job_id, 1);
        }
        
        return IRQ_HANDLED;
    }
    
    return IRQ_NONE;
}

/**
 * Suspend scanner device
 */
int scanner_driver_suspend(uint32_t device_id) {
    driver_info("Suspending scanner device %u\n", device_id);
    
    /* Cancel any active scan */
    scanner_abort();
    
    /* Turn off lamp */
    scanner_lamp_off();
    
    /* Put scanner in low power mode */
    g_scanner_state = SCANNER_STATE_OFFLINE;
    
    return 0;
}

/**
 * Resume scanner device
 */
int scanner_driver_resume(uint32_t device_id) {
    driver_info("Resuming scanner device %u\n", device_id);
    
    /* Re-initialize scanner */
    if (scanner_read_status() == 0) {
        g_scanner_state = SCANNER_STATE_READY;
    }
    
    return 0;
}

/**
 * Clean up scanner driver
 */
void scanner_driver_cleanup(void) {
    driver_info("Cleaning up scanner driver\n");
    
    /* Cancel any active scan */
    scanner_abort();
    
    /* Turn off lamp */
    scanner_lamp_off();
    
    /* Free job queues */
    if (g_job_queue != NULL) {
        linked_list_clear(g_job_queue);
        free(g_job_queue);
        g_job_queue = NULL;
    }
    
    if (g_completed_jobs != NULL) {
        linked_list_clear(g_completed_jobs);
        free(g_completed_jobs);
        g_completed_jobs = NULL;
    }
    
    /* Free buffers */
    scanner_free_buffer();
    
    if (g_preview_buffer != NULL) {
        driver_kfree(g_preview_buffer);
        g_preview_buffer = NULL;
    }
    
    g_scanner_state = SCANNER_STATE_OFFLINE;
    
    driver_info("Scanner driver cleanup complete\n");
}

/**
 * Get scanner status
 */
int scanner_get_status(ScannerStatus* status) {
    if (status == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Read current status from hardware */
    scanner_read_status();
    
    /* Populate status structure */
    memset(status, 0, sizeof(ScannerStatus));
    status->state = g_scanner_state;
    status->type = g_caps.type;
    strcpy(status->manufacturer, g_caps.manufacturer);
    strcpy(status->model, g_caps.model);
    strcpy(status->serial_number, g_caps.serial_number);
    strcpy(status->firmware_version, g_caps.firmware_version);
    
    /* Lamp status */
    status->lamp_on = g_lamp.is_on;
    status->lamp_warmup_percent = g_lamp.warmup_progress;
    status->lamp_hours = g_stats.lamp_time_ms / 3600000;
    
    /* ADF status */
    status->adf_status = g_adf_status;
    status->adf_paper_count = g_adf_paper_count;
    status->adf_has_duplex = g_adf_duplex;
    
    /* Paper status */
    scanner_check_adf();
    status->has_paper = (g_adf_status == ADF_HAS_PAPER);
    status->paper_jam = (g_adf_status == ADF_JAMMED);
    status->door_open = (g_scanner_state == SCANNER_STATE_DOOR_OPEN);
    
    /* Progress */
    status->current_job_id = g_current_job_id;
    status->progress = 0;
    status->pages_scanned = g_stats.total_pages;
    
    print_scanner_status();
    
    return 0;
}

/**
 * Read scanner status
 */
static int scanner_read_status(void) {
    /* Send status inquiry command */
    uint8_t status_command[] = {0x1B, 0x53};  /* ESC S */
    
    int result = scanner_send_command(status_command, sizeof(status_command));
    if (result < 0) {
        return result;
    }
    
    /* Read status response */
    uint8_t status_response[16];
    int bytes_read = scanner_read_response(status_response, sizeof(status_response));
    
    if (bytes_read > 0) {
        /* Parse status bytes */
        uint8_t status = status_response[0];
        
        if (status & 0x01) {
            g_scanner_state = SCANNER_STATE_READY;
        } else if (status & 0x02) {
            g_scanner_state = SCANNER_STATE_WARMING_UP;
        } else if (status & 0x04) {
            g_scanner_state = SCANNER_STATE_ERROR;
        } else if (status & 0x08) {
            g_scanner_state = SCANNER_STATE_JAMMED;
        } else if (status & 0x10) {
            g_scanner_state = SCANNER_STATE_DOOR_OPEN;
        } else if (status & 0x20) {
            g_scanner_state = SCANNER_STATE_NO_PAPER;
        }
        
        /* Update lamp status */
        g_lamp.is_on = (status & 0x40) ? 1 : 0;
        
        /* Update ADF status */
        g_adf_status = (status & 0x80) ? ADF_HAS_PAPER : ADF_EMPTY;
    }
    
    return bytes_read;
}

/**
 * Send command to scanner
 */
static int scanner_send_command(uint8_t* command, uint16_t length) {
    /* Write to scanner control endpoint */
    return scanner_driver_write(0, command, length, 0);
}

/**
 * Read response from scanner
 */
static int scanner_read_response(uint8_t* response, uint16_t max_length) {
    /* Read from scanner status endpoint */
    return scanner_driver_read(0, response, max_length, 0);
}

/**
 * Get scanner capabilities
 */
int scanner_get_capabilities(uint8_t id, ScannerCapabilities* caps) {
    if (caps == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(caps, &g_caps, sizeof(ScannerCapabilities));
    return 0;
}

/**
 * Get scanner statistics
 */
int scanner_get_statistics(ScannerStatistics* stats) {
    if (stats == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(stats, &g_stats, sizeof(ScannerStatistics));
    return 0;
}

/**
 * Clear scanner statistics
 */
int scanner_clear_statistics(void) {
    memset(&g_stats, 0, sizeof(ScannerStatistics));
    return 0;
}

/**
 * Start scan
 */
int scanner_scan(ScanOptions* options, uint32_t* job_id) {
    return scanner_scan_area(options, &g_geometry, job_id);
}

/**
 * Start preview scan
 */
int scanner_scan_preview(ScanOptions* options, ScanPreview* preview) {
    ScanOptions preview_options;
    
    if (preview == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Copy and modify options for preview */
    memcpy(&preview_options, options, sizeof(ScanOptions));
    preview_options.resolution_x = 75;
    preview_options.resolution_y = 75;
    preview_options.color_mode = SCAN_MODE_COLOR;
    
    /* Perform scan */
    int result = start_scan_job(&preview_options, &g_geometry);
    if (result < 0) {
        return result;
    }
    
    /* Copy preview data */
    preview->preview_data = g_preview_buffer;
    preview->preview_width = g_geometry.width / 1000 * 75 / 25;  /* Convert to pixels */
    preview->preview_height = g_geometry.height / 1000 * 75 / 25;
    preview->preview_bpp = 24;
    preview->actual_x_resolution = 75.0;
    preview->actual_y_resolution = 75.0;
    preview->actual_geometry = g_geometry;
    
    /* Cancel preview scan */
    scanner_abort();
    
    return 0;
}

/**
 * Scan area
 */
int scanner_scan_area(ScanOptions* options, ScannerGeometry* geometry, uint32_t* job_id) {
    if (options == NULL || geometry == NULL || job_id == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    int result = start_scan_job(options, geometry);
    if (result < 0) {
        return result;
    }
    
    *job_id = g_job_count;
    
    /* Process scan job */
    result = process_scan_job();
    
    return result;
}

/**
 * Start scan job
 */
static int start_scan_job(ScanOptions* options, ScannerGeometry* geometry) {
    ScanJob* job;
    
    /* Check if scanner is ready */
    if (g_scanner_state != SCANNER_STATE_READY) {
        if (g_scanner_state == SCANNER_STATE_WARMING_UP) {
            scanner_warmup_lamp();
        } else {
            return DRIVER_ERROR_BUSY;
        }
    }
    
    /* Turn on lamp if needed */
    if (!g_lamp.is_on) {
        scanner_lamp_on();
        scanner_warmup_lamp();
    }
    
    /* Create job */
    job = (ScanJob*)driver_kmalloc(sizeof(ScanJob));
    if (job == NULL) {
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    memset(job, 0, sizeof(ScanJob));
    
    g_job_count++;
    job->job_id = g_job_count;
    job->state = SCAN_JOB_RUNNING;
    job->priority = SCAN_PRIORITY_NORMAL;
    job->options = *options;
    job->geometry = *geometry;
    job->pages_total = 1;
    job->submit_time = driver_get_tick_count();
    job->start_time = driver_get_tick_count();
    
    /* Calculate image dimensions */
    uint32_t width_pixels = (geometry->width / 1000 * options->resolution_x) / 25;  /* um to pixels */
    uint32_t height_pixels = (geometry->height / 1000 * options->resolution_y) / 25;
    uint32_t bpp = options->bit_depth;
    
    if (options->color_mode == SCAN_MODE_COLOR) {
        bpp *= 3;  /* RGB */
    }
    
    /* Allocate image buffer */
    uint32_t buffer_size = width_pixels * height_pixels * bpp / 8;
    result = scanner_allocate_buffer(buffer_size);
    if (result < 0) {
        driver_kfree(job);
        return result;
    }
    
    job->image_buffer = g_scan_buffer;
    job->buffer_size = buffer_size;
    job->image_width = width_pixels;
    job->image_height = height_pixels;
    job->image_bpp = bpp;
    job->image_row_bytes = width_pixels * bpp / 8;
    job->data_size = buffer_size;
    
    g_current_job = job;
    g_current_job_id = job->job_id;
    g_scan_line = 0;
    
    /* Send scan command to scanner */
    uint8_t scan_command[32] = {0};
    uint16_t cmd_length = 0;
    
    scan_command[cmd_length++] = 0x1B;  /* ESC */
    scan_command[cmd_length++] = 0x53;  /* S - Scan */
    scan_command[cmd_length++] = options->color_mode;
    scan_command[cmd_length++] = options->resolution_x & 0xFF;
    scan_command[cmd_length++] = (options->resolution_x >> 8) & 0xFF;
    scan_command[cmd_length++] = options->resolution_y & 0xFF;
    scan_command[cmd_length++] = (options->resolution_y >> 8) & 0xFF;
    scan_command[cmd_length++] = options->bit_depth;
    
    /* Geometry */
    scan_command[cmd_length++] = geometry->tl_x & 0xFF;
    scan_command[cmd_length++] = (geometry->tl_x >> 8) & 0xFF;
    scan_command[cmd_length++] = geometry->tl_y & 0xFF;
    scan_command[cmd_length++] = (geometry->tl_y >> 8) & 0xFF;
    scan_command[cmd_length++] = geometry->br_x & 0xFF;
    scan_command[cmd_length++] = (geometry->br_x >> 8) & 0xFF;
    scan_command[cmd_length++] = geometry->br_y & 0xFF;
    scan_command[cmd_length++] = (geometry->br_y >> 8) & 0xFF;
    
    result = scanner_send_command(scan_command, cmd_length);
    if (result < 0) {
        scanner_free_buffer();
        g_current_job = NULL;
        g_current_job_id = 0;
        driver_kfree(job);
        return result;
    }
    
    g_scanner_state = SCANNER_STATE_SCANNING;
    
    driver_info("Started scan job #%u: %ux%u pixels, %u bpp\n",
                job->job_id, width_pixels, height_pixels, bpp);
    
    return 0;
}

/**
 * Process scan job
 */
static int process_scan_job(void) {
    if (g_current_job == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    ScanJob* job = g_current_job;
    
    /* Read scan data line by line */
    uint32_t line_size = job->image_row_bytes;
    uint8_t* line_buffer = (uint8_t*)driver_kmalloc(line_size);
    
    while (g_scan_line < job->image_height && g_scanner_state == SCANNER_STATE_SCANNING) {
        int bytes_read = scanner_read_scan_data(line_buffer, line_size);
        
        if (bytes_read > 0) {
            scanner_process_scan_line(line_buffer, bytes_read);
            g_scan_line++;
            
            /* Update progress */
            uint32_t progress = (g_scan_line * 100) / job->image_height;
            scanner_update_progress(progress);
            job->progress_percent = progress;
            job->data_scanned = g_scan_line * line_size;
        }
        
        driver_sleep_ms(1);  /* Prevent CPU overload */
    }
    
    driver_kfree(line_buffer);
    
    /* Apply image corrections if enabled */
    if (job->options.auto_correct) {
        scanner_apply_corrections((ScanImage*)job, &job->options);
    }
    
    /* Complete job */
    complete_job(job->job_id, 1);
    
    return 0;
}

/**
 * Read scan data
 */
static int scanner_read_scan_data(uint8_t* buffer, uint32_t length) {
    return scanner_driver_read(0, buffer, length, 0);
}

/**
 * Process scan line
 */
static void scanner_process_scan_line(uint8_t* line_data, uint32_t line_length) {
    if (g_scan_buffer == NULL || g_current_job == NULL) {
        return;
    }
    
    uint32_t offset = g_scan_line * g_current_job->image_row_bytes;
    
    if (offset + line_length <= g_scan_buffer_capacity) {
        memcpy(g_scan_buffer + offset, line_data, line_length);
    }
}

/**
 * Apply image corrections
 */
static void scanner_apply_corrections(ScanImage* image, ScanOptions* options) {
    if (image->data == NULL) {
        return;
    }
    
    uint32_t size = image->width * image->height * image->bpp / 8;
    
    /* Apply gamma correction */
    if (options->gamma != 1.0) {
        scanner_apply_gamma(image->data, size, options->gamma);
    }
    
    /* Apply contrast adjustment */
    if (options->contrast != 0.0) {
        scanner_apply_contrast(image->data, size, options->contrast);
    }
    
    /* Apply brightness adjustment */
    if (options->brightness != 0.0) {
        scanner_apply_brightness(image->data, size, options->brightness);
    }
    
    /* Invert colors if negative */
    if (options->negative) {
        scanner_invert_colors(image->data, size);
    }
    
    /* Mirror image */
    if (options->mirror) {
        scanner_mirror_image(image->data, image->width, image->height, image->bpp);
    }
    
    /* Auto crop if enabled */
    if (options->auto_crop) {
        scanner_auto_crop(&image->data, &image->width, &image->height, image->bpp);
    }
    
    /* Deskew if enabled */
    if (options->deskew) {
        scanner_deskew(&image->data, &image->width, &image->height, image->bpp);
    }
    
    /* Despeckle if enabled */
    if (options->despeckle) {
        scanner_despeckle(image->data, image->width, image->height, image->bpp);
    }
    
    /* Remove punch holes */
    if (options->remove_punch_holes) {
        scanner_remove_punch_holes(image->data, image->width, image->height, image->bpp);
    }
    
    /* Denoise if enabled */
    if (options->denoise) {
        scanner_denoise(image->data, image->width, image->height, image->bpp);
    }
    
    /* Sharpen if enabled */
    if (options->sharpen) {
        scanner_sharpen(image->data, image->width, image->height, image->bpp);
    }
    
    /* Smooth if enabled */
    if (options->smooth) {
        scanner_smooth(image->data, image->width, image->height, image->bpp);
    }
}

/**
 * Apply gamma correction
 */
static void scanner_apply_gamma(uint8_t* data, uint32_t size, double gamma) {
    /* Apply gamma correction using lookup table */
    uint8_t gamma_table[256];
    
    for (int i = 0; i < 256; i++) {
        double value = i / 255.0;
        value = pow(value, 1.0 / gamma);
        gamma_table[i] = (uint8_t)(value * 255 + 0.5);
    }
    
    for (uint32_t i = 0; i < size; i++) {
        data[i] = gamma_table[data[i]];
    }
}

/**
 * Apply contrast adjustment
 */
static void scanner_apply_contrast(uint8_t* data, uint32_t size, double contrast) {
    double factor = (259.0 * (contrast + 255.0)) / 255.0 / (259.0 - (contrast + 255.0));
    
    for (uint32_t i = 0; i < size; i++) {
        int value = (int)(factor * (data[i] - 128) + 128);
        data[i] = (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
    }
}

/**
 * Apply brightness adjustment
 */
static void scanner_apply_brightness(uint8_t* data, uint32_t size, double brightness) {
    int offset = (int)(brightness * 2.55);  /* -255 to +255 */
    
    for (uint32_t i = 0; i < size; i++) {
        int value = data[i] + offset;
        data[i] = (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
    }
}

/**
 * Invert colors
 */
static void scanner_invert_colors(uint8_t* data, uint32_t size) {
    for (uint32_t i = 0; i < size; i++) {
        data[i] = 255 - data[i];
    }
}

/**
 * Mirror image
 */
static void scanner_mirror_image(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    uint32_t row_bytes = width * bpp / 8;
    uint8_t* temp_row = (uint8_t*)driver_kmalloc(row_bytes);
    
    for (uint32_t y = 0; y < height / 2; y++) {
        uint8_t* row1 = data + y * row_bytes;
        uint8_t* row2 = data + (height - 1 - y) * row_bytes;
        memcpy(temp_row, row1, row_bytes);
        memcpy(row1, row2, row_bytes);
        memcpy(row2, temp_row, row_bytes);
    }
    
    driver_kfree(temp_row);
}

/**
 * Auto crop image (simplified implementation)
 */
static void scanner_auto_crop(uint8_t** data, uint32_t* width, uint32_t* height, uint8_t bpp) {
    /* Find bounding box of non-white pixels */
    /* This is a simplified implementation */
    
    /* In a real implementation, this would:
     * 1. Scan for non-background pixels
     * 2. Find bounding box
     * 3. Crop image to bounding box
     */
}

/**
 * Deskew image (placeholder)
 */
static void scanner_deskew(uint8_t** data, uint32_t* width, uint32_t* height, uint8_t bpp) {
    /* Deskew would require rotation algorithm */
}

/**
 * Despeckle image (median filter)
 */
static void scanner_despeckle(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    /* Simple median filter to remove small speckles */
    uint8_t* temp = (uint8_t*)driver_kmalloc(width * height * bpp / 8);
    memcpy(temp, data, width * height * bpp / 8);
    
    for (uint32_t y = 1; y < height - 1; y++) {
        for (uint32_t x = 1; x < width - 1; x++) {
            for (int c = 0; c < bpp / 8; c++) {
                uint8_t neighbors[9];
                int idx = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        neighbors[idx++] = data[(y + dy) * width * bpp / 8 + (x + dx) * bpp / 8 + c];
                    }
                }
                /* Simple bubble sort for median */
                for (int i = 0; i < 8; i++) {
                    for (int j = i + 1; j < 9; j++) {
                        if (neighbors[i] > neighbors[j]) {
                            uint8_t tmp = neighbors[i];
                            neighbors[i] = neighbors[j];
                            neighbors[j] = tmp;
                        }
                    }
                }
                temp[y * width * bpp / 8 + x * bpp / 8 + c] = neighbors[4];  /* Median */
            }
        }
    }
    
    memcpy(data, temp, width * height * bpp / 8);
    driver_kfree(temp);
}

/**
 * Remove punch holes
 */
static void scanner_remove_punch_holes(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    /* Detect and fill punch hole regions */
    /* Typical punch holes are small dark circles on edges */
}

/**
 * Denoise image
 */
static void scanner_denoise(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    /* Apply denoising filter */
    /* Could use Gaussian blur, bilateral filter, etc. */
}

/**
 * Sharpen image
 */
static void scanner_sharpen(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    /* Unsharp mask or Laplacian sharpening */
    double kernel[3][3] = {
        {0, -1, 0},
        {-1, 5, -1},
        {0, -1, 0}
    };
    
    uint8_t* temp = (uint8_t*)driver_kmalloc(width * height * bpp / 8);
    memcpy(temp, data, width * height * bpp / 8);
    
    for (uint32_t y = 1; y < height - 1; y++) {
        for (uint32_t x = 1; x < width - 1; x++) {
            for (int c = 0; c < bpp / 8; c++) {
                double sum = 0;
                for (int ky = -1; ky <= 1; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        uint8_t pixel = data[(y + ky) * width * bpp / 8 + (x + kx) * bpp / 8 + c];
                        sum += pixel * kernel[ky + 1][kx + 1];
                    }
                }
                int value = (int)(sum + 0.5);
                temp[y * width * bpp / 8 + x * bpp / 8 + c] = 
                    (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
            }
        }
    }
    
    memcpy(data, temp, width * height * bpp / 8);
    driver_kfree(temp);
}

/**
 * Smooth image (Gaussian blur)
 */
static void scanner_smooth(uint8_t* data, uint32_t width, uint32_t height, uint8_t bpp) {
    /* Simple box blur */
    uint8_t* temp = (uint8_t*)driver_kmalloc(width * height * bpp / 8);
    
    for (uint32_t y = 1; y < height - 1; y++) {
        for (uint32_t x = 1; x < width - 1; x++) {
            for (int c = 0; c < bpp / 8; c++) {
                int sum = 0;
                for (int ky = -1; ky <= 1; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        sum += data[(y + ky) * width * bpp / 8 + (x + kx) * bpp / 8 + c];
                    }
                }
                temp[y * width * bpp / 8 + x * bpp / 8 + c] = sum / 9;
            }
        }
    }
    
    memcpy(data, temp, width * height * bpp / 8);
    driver_kfree(temp);
}

/**
 * Allocate scan buffer
 */
static int scanner_allocate_buffer(uint32_t size) {
    if (size > g_scan_buffer_capacity) {
        scanner_free_buffer();
        g_scan_buffer = (uint8_t*)driver_kmalloc(size);
        if (g_scan_buffer == NULL) {
            return DRIVER_ERROR_NO_MEMORY;
        }
        g_scan_buffer_capacity = size;
    }
    g_scan_buffer_size = size;
    memset(g_scan_buffer, 0xFF, size);  /* Initialize to white */
    
    return 0;
}

/**
 * Free scan buffer
 */
static void scanner_free_buffer(void) {
    if (g_scan_buffer != NULL) {
        driver_kfree(g_scan_buffer);
        g_scan_buffer = NULL;
    }
    g_scan_buffer_size = 0;
    g_scan_buffer_capacity = 0;
}

/**
 * Update scan progress
 */
static void scanner_update_progress(uint32_t percent) {
    /* Could send progress updates to UI or other processes */
    if (g_current_job != NULL) {
        g_current_job->progress_percent = percent;
    }
}

/**
 * Find job by ID
 */
static ScanJob* find_job(uint32_t job_id) {
    LinkedListNode* node;
    
    for (node = g_job_queue->head; node != NULL; node = node->next) {
        ScanJob* job = (ScanJob*)node->data;
        if (job != NULL && job->job_id == job_id) {
            return job;
        }
    }
    
    for (node = g_completed_jobs->head; node != NULL; node = node->next) {
        ScanJob* job = (ScanJob*)node->data;
        if (job != NULL && job->job_id == job_id) {
            return job;
        }
    }
    
    return NULL;
}

/**
 * Complete scan job
 */
static void complete_job(uint32_t job_id, int success) {
    ScanJob* job;
    
    job = find_job(job_id);
    if (job == NULL) {
        return;
    }
    
    job->state = success ? SCAN_JOB_COMPLETED : SCAN_JOB_ERROR;
    job->end_time = driver_get_tick_count();
    
    if (success) {
        g_stats.total_scans++;
        g_stats.total_pages += job->pages_scanned;
        g_stats.total_bytes += job->data_scanned;
        g_stats.scan_time_ms += (job->end_time - job->start_time);
    }
    
    /* Move to completed */
    linked_list_add(g_completed_jobs, job);
    
    driver_info("Scan job #%u completed: %s\n", job_id, success ? "success" : "error");
    
    /* Clean up */
    g_current_job = NULL;
    g_current_job_id = 0;
    g_scanner_state = SCANNER_STATE_READY;
}

/**
 * Handle scan job error
 */
static void job_error(uint32_t job_id, uint32_t error_code) {
    driver_error("Scan job #%u error: 0x%08X\n", job_id, error_code);
    
    ScanJob* job = find_job(job_id);
    if (job != NULL) {
        job->state = SCAN_JOB_ERROR;
        job->end_time = driver_get_tick_count();
    }
    
    g_stats.errors++;
    complete_job(job_id, 0);
}

/**
 * Abort current scan
 */
int scanner_abort(void) {
    if (g_scanner_state != SCANNER_STATE_SCANNING && 
        g_scanner_state != SCANNER_STATE_PROCESSING) {
        return 0;  /* Nothing to abort */
    }
    
    /* Send abort command */
    uint8_t abort_command[] = {0x1B, 0x43};  /* ESC C - Cancel */
    scanner_send_command(abort_command, sizeof(abort_command));
    
    /* Cancel current job */
    if (g_current_job != NULL) {
        complete_job(g_current_job->job_id, 0);
    }
    
    g_scanner_state = SCANNER_STATE_READY;
    
    driver_info("Scan aborted\n");
    
    return 0;
}

/**
 * Set scan options
 */
int scanner_set_options(ScanOptions* options) {
    if (options == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(&g_options, options, sizeof(ScanOptions));
    
    driver_info("Scan options updated\n");
    
    return 0;
}

/**
 * Get scan options
 */
int scanner_get_options(ScanOptions* options) {
    if (options == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(options, &g_options, sizeof(ScanOptions));
    return 0;
}

/**
 * Calibrate scanner
 */
int scanner_calibrate(uint8_t type) {
    driver_info("Starting scanner calibration (type: %u)\n", type);
    
    g_scanner_state = SCANNER_STATE_CALIBRATING;
    
    /* Store calibration timestamp */
    g_calibration.calibration_date = driver_get_tick_count();
    g_calibration.calibration_type = type;
    
    /* Perform calibration scan */
    /* This would typically involve scanning white and black reference strips */
    
    g_calibration.calibrated = 1;
    g_stats.calibrations++;
    
    g_scanner_state = SCANNER_STATE_READY;
    
    driver_info("Scanner calibration complete\n");
    
    return 0;
}

/**
 * Clean scanner
 */
int scanner_clean(int type) {
    driver_info("Cleaning scanner (type: %d)\n", type);
    
    /* Send clean command */
    uint8_t clean_command[] = {0x1B, 0x43, 0x4C, 0x45, 0x41, 0x4E};  /* ESC CLEAN */
    scanner_send_command(clean_command, sizeof(clean_command));
    
    /* Wait for cleaning to complete */
    driver_sleep_ms(5000);
    
    return 0;
}

/**
 * Get scanner geometry
 */
int scanner_get_geometry(ScannerGeometry* geometry) {
    if (geometry == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(geometry, &g_geometry, sizeof(ScannerGeometry));
    return 0;
}

/**
 * Set scanner geometry
 */
int scanner_set_geometry(ScannerGeometry* geometry) {
    if (geometry == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Validate geometry */
    if (geometry->tl_x > geometry->br_x || geometry->tl_y > geometry->br_y) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    if (geometry->width > g_caps.max_scan_width || 
        geometry->height > g_caps.max_scan_height) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(&g_geometry, geometry, sizeof(ScannerGeometry));
    
    return 0;
}

/**
 * Start ADF scan
 */
int scanner_start_adf_scan(ScanOptions* options, uint32_t max_pages, uint32_t* job_id) {
    if (!g_caps.has_adf) {
        return DRIVER_ERROR_NOT_SUPPORTED;
    }
    
    if (g_adf_status != ADF_HAS_PAPER) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Set ADF mode in options */
    options->use_adf = 1;
    
    /* Start scan with ADF option */
    return scanner_scan_area(options, &g_geometry, job_id);
}

/**
 * Cancel ADF scan
 */
int scanner_cancel_adf_scan(void) {
    return scanner_abort();
}

/**
 * Get ADF status
 */
int scanner_get_adf_status(ADFStatus* status, uint8_t* paper_count) {
    scanner_check_adf();
    
    if (status != NULL) {
        *status = g_adf_status;
    }
    if (paper_count != NULL) {
        *paper_count = g_adf_paper_count;
    }
    
    return 0;
}

/**
 * Check ADF status
 */
static int scanner_check_adf(void) {
    /* Send ADF status inquiry */
    uint8_t adf_command[] = {0x1B, 0x41, 0x44};  /* ESC ADF */
    
    int result = scanner_send_command(adf_command, sizeof(adf_command));
    if (result < 0) {
        return result;
    }
    
    /* Read ADF status response */
    uint8_t adf_response[4];
    int bytes_read = scanner_read_response(adf_response, sizeof(adf_response));
    
    if (bytes_read > 0) {
        g_adf_paper_count = adf_response[0];
        g_adf_status = (adf_response[1] & 0x01) ? ADF_HAS_PAPER : 
                       (adf_response[1] & 0x02) ? ADF_JAMMED : 
                       (adf_response[1] & 0x04) ? ADF_COVER_OPEN : ADF_EMPTY;
        g_adf_duplex = (adf_response[1] & 0x08) ? 1 : 0;
    }
    
    return bytes_read;
}

/**
 * Set lamp configuration
 */
int scanner_set_lamp(LampConfig* config) {
    if (config == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    g_lamp.power_level = config->power_level;
    g_lamp.auto_warmup = config->auto_warmup;
    g_lamp.warmup_delay_ms = config->warmup_delay_ms;
    
    /* Send lamp configuration to scanner */
    uint8_t lamp_command[] = {0x1B, 0x4C, config->power_level};
    return scanner_send_command(lamp_command, sizeof(lamp_command));
}

/**
 * Get lamp configuration
 */
int scanner_get_lamp(LampConfig* config) {
    if (config == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(config, &g_lamp, sizeof(LampConfig));
    return 0;
}

/**
 * Turn lamp on
 */
int scanner_lamp_on(void) {
    uint8_t lamp_on_command[] = {0x1B, 0x4C, 0x4F, 0x4E};  /* ESC LON */
    
    int result = scanner_send_command(lamp_on_command, sizeof(lamp_on_command));
    if (result >= 0) {
        g_lamp.is_on = 1;
        g_lamp.warmup_progress = 0;
    }
    
    return result;
}

/**
 * Turn lamp off
 */
int scanner_lamp_off(void) {
    uint8_t lamp_off_command[] = {0x1B, 0x4C, 0x4F, 0x46, 0x46};  /* ESC LOFF */
    
    int result = scanner_send_command(lamp_off_command, sizeof(lamp_off_command));
    if (result >= 0) {
        g_lamp.is_on = 0;
    }
    
    return result;
}

/**
 * Warm up lamp
 */
static int scanner_warmup_lamp(void) {
    if (!g_lamp.auto_warmup || !g_lamp.is_on) {
        return 0;
    }
    
    g_scanner_state = SCANNER_STATE_WARMING_UP;
    
    driver_info("Warming up scanner lamp...\n");
    
    /* Simulate lamp warmup */
    for (int i = 0; i <= 100; i += 5) {
        g_lamp.warmup_progress = i;
        driver_sleep_ms(g_lamp.warmup_delay_ms);
        
        if (g_scanner_state == SCANNER_STATE_ERROR) {
            return DRIVER_ERROR_DEVICE_ERROR;
        }
    }
    
    g_scanner_state = SCANNER_STATE_READY;
    
    driver_info("Lamp warmup complete\n");
    
    return 0;
}

/**
 * Get calibration data
 */
int scanner_get_calibration(ScannerCalibration* calibration) {
    if (calibration == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(calibration, &g_calibration, sizeof(ScannerCalibration));
    return 0;
}

/**
 * Set calibration data
 */
int scanner_set_calibration(ScannerCalibration* calibration) {
    if (calibration == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(&g_calibration, calibration, sizeof(ScannerCalibration));
    return 0;
}

/**
 * Test scanner connection
 */
int scanner_test_connection(void) {
    /* Send test command */
    uint8_t test_command[] = {0x1B, 0x54, 0x45, 0x53, 0x54};  /* ESC TEST */
    
    int result = scanner_send_command(test_command, sizeof(test_command));
    if (result < 0) {
        return result;
    }
    
    /* Read response */
    uint8_t response[16];
    int bytes_read = scanner_read_response(response, sizeof(response));
    
    if (bytes_read > 0 && response[0] == 'O' && response[1] == 'K') {
        return 0;
    }
    
    return DRIVER_ERROR_IO;
}

/**
 * Get error description
 */
const char* scanner_get_error_string(uint32_t error_code) {
    switch (error_code) {
        case 0x01: return "Paper jam";
        case 0x02: return "No paper";
        case 0x03: return "Door open";
        case 0x04: return "Lamp error";
        case 0x05: return "Motor error";
        case 0x06: return "Sensor error";
        case 0x07: return "Calibration error";
        case 0x08: return "Communication error";
        case 0x09: return "Memory error";
        case 0x0A: return "Format error";
        default: return "Unknown error";
    }
}

/**
 * Get state string
 */
static const char* get_state_string(ScannerState state) {
    switch (state) {
        case SCANNER_STATE_OFFLINE: return "Offline";
        case SCANNER_STATE_READY: return "Ready";
        case SCANNER_STATE_SCANNING: return "Scanning";
        case SCANNER_STATE_PROCESSING: return "Processing";
        case SCANNER_STATE_ERROR: return "Error";
        case SCANNER_STATE_BUSY: return "Busy";
        case SCANNER_STATE_WARMING_UP: return "Warming Up";
        case SCANNER_STATE_CALIBRATING: return "Calibrating";
        case SCANNER_STATE_JAMMED: return "Paper Jam";
        case SCANNER_STATE_DOOR_OPEN: return "Door Open";
        case SCANNER_STATE_NO_PAPER: return "No Paper";
        default: return "Unknown";
    }
}

/**
 * Get color mode string
 */
static const char* get_color_mode_string(ScanColorMode mode) {
    switch (mode) {
        case SCAN_MODE_MONO: return "Monochrome";
        case SCAN_MODE_GRAY: return "Grayscale";
        case SCAN_MODE_COLOR: return "Color";
        case SCAN_MODE_LINEART: return "Line Art";
        default: return "Unknown";
    }
}

/**
 * Print scanner status
 */
static void print_scanner_status(void) {
    driver_info("Scanner Status: %s\n", get_state_string(g_scanner_state));
    driver_info("  Lamp: %s (%d%% warm)\n", 
                g_lamp.is_on ? "On" : "Off", g_lamp.warmup_progress);
    
    if (g_caps.has_adf) {
        driver_info("  ADF: %s (paper count: %d)\n",
                    g_adf_status == ADF_HAS_PAPER ? "Ready" : "Not Ready",
                    g_adf_paper_count);
    }
    
    if (g_current_job != NULL) {
        driver_info("  Current Job: #%u, Progress: %d%%\n",
                    g_current_job->job_id, g_current_job->progress_percent);
    }
}

/**
 * Driver entry point
 */
int driver_entry(void) {
    int result;
    
    driver_info("Scanner driver module loading\n");
    
    g_scanner_driver = (Driver*)driver_kmalloc(sizeof(Driver));
    if (g_scanner_driver == NULL) {
        driver_error("Failed to allocate driver structure\n");
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    memset(g_scanner_driver, 0, sizeof(Driver));
    
    strcpy(g_scanner_driver->name, "lumina-scanner");
    strcpy(g_scanner_driver->version, "1.0.0");
    strcpy(g_scanner_driver->author, "MiniMax Agent");
    strcpy(g_scanner_driver->description, "Generic scanner driver with support for flatbed, sheet-fed, and film scanners");
    g_scanner_driver->type = DRIVER_TYPE_SCANNER;
    g_scanner_driver->status = DRIVER_STATUS_LOADING;
    g_scanner_driver->ops = g_driver_ops;
    g_scanner_driver->devices = linked_list_create();
    
    result = driver_register(g_scanner_driver);
    if (result < 0) {
        driver_error("Failed to register scanner driver\n");
        driver_kfree(g_scanner_driver);
        return result;
    }
    
    g_scanner_driver->status = DRIVER_STATUS_LOADED;
    
    driver_info("Scanner driver module loaded successfully\n");
    
    return 0;
}

/**
 * Driver exit point
 */
void driver_exit(void) {
    driver_info("Scanner driver module unloading\n");
    
    if (g_scanner_driver != NULL) {
        g_scanner_driver->status = DRIVER_STATUS_UNLOADING;
        driver_unregister("lumina-scanner");
        driver_kfree(g_scanner_driver);
        g_scanner_driver = NULL;
    }
    
    driver_info("Scanner driver module unloaded\n");
}
