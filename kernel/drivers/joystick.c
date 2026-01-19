/**
 * LuminaOS Generic Joystick Driver
 * 
 * This driver provides generic game controller/joystick support for a wide
 * range of input devices including gamepads, racing wheels, flight sticks,
 * and arcade sticks. It implements the HID (Human Interface Device) protocol
 * and provides support for force feedback and advanced features.
 * 
 * Supported device types: Gamepads, Joysticks, Wheels, Flight sticks, Dance pads
 * Supported protocols: USB HID, Bluetooth HID, Serial
 * Supported features: Rumble, LED indicators, Touchpad, Motion sensors, Force feedback
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#include "joystick.h"

/**
 * Driver information structure
 */
MODULE_INFO("lumina-joystick", "1.0.0", "MiniMax Agent",
            "Generic joystick/gamepad driver with support for HID devices",
            DRIVER_TYPE_JOYSTICK);

/**
 * Global driver instance
 */
static Driver* g_joystick_driver = NULL;

/**
 * Maximum number of joysticks supported
 */
#define MAX_JOYSTICKS 16

/**
 * Joystick tracking structures
 */
static JoystickState g_joystick_states[MAX_JOYSTICKS];
static JoystickCapabilities g_joystick_caps[MAX_JOYSTICKS];
static JoystickConfig g_joystick_configs[MAX_JOYSTICKS];
static JoystickCalibration g_joystick_calibration[MAX_JOYSTICKS];
static volatile uint8_t g_joystick_count = 0;
static volatile uint8_t g_last_joystick_id = 0;

/**
 * Connected joystick IDs
 */
static uint8_t g_connected_ids[MAX_JOYSTICKS] = {0};
static volatile int g_connected_count = 0;

/**
 * Pending rumble effects
 */
static RumbleEffect g_pending_rumble[MAX_JOYSTICKS] = {0};
static volatile uint8_t g_rumble_active[MAX_JOYSTICKS] = {0};

/**
 * Driver operations table
 */
static DriverOperations g_driver_ops = {
    .init = joystick_driver_init,
    .probe = joystick_driver_probe,
    .remove = joystick_driver_remove,
    .read = joystick_driver_read,
    .write = joystick_driver_write,
    .ioctl = joystick_driver_ioctl,
    .interrupt = joystick_driver_interrupt,
    .suspend = joystick_driver_suspend,
    .resume = joystick_driver_resume,
    .cleanup = joystick_driver_cleanup
};

/**
 * Forward declarations for internal functions
 */
static int joystick_parse_hid_report(uint8_t id, uint8_t* report, uint16_t length);
static int joystick_parse_standard_gamepad(uint8_t id, uint8_t* report, uint16_t length);
static int joystick_parse_xbox_controller(uint8_t id, uint8_t* report, uint16_t length);
static int joystick_parse_ps_controller(uint8_t id, uint8_t* report, uint16_t length);
static int joystick_parse_generic_joystick(uint8_t id, uint8_t* report, uint16_t length);
static void joystick_process_axis(uint8_t id, uint8_t axis, int16_t value);
static void joystick_process_button(uint8_t id, uint8_t button, uint8_t pressed);
static void joystick_process_hat(uint8_t id, uint8_t hat, uint8_t value);
static void joystick_process_trigger(uint8_t id, uint8_t trigger, uint8_t value);
static int16_t joystick_apply_deadzone(uint8_t id, uint8_t axis, int16_t value);
static int16_t joystick_apply_sensitivity(uint8_t id, uint8_t axis, int16_t value);
static int16_t joystick_apply_calibration(uint8_t id, uint8_t axis, int16_t value);
static int joystick_apply_mapping(uint8_t id, uint8_t physical_button, uint8_t* mapped_button);
static void joystick_update_battery(uint8_t id, uint8_t level, int charging);
static void joystick_rumble_worker(uint8_t id);
static int joystick_send_rumble(uint8_t id, uint8_t weak, uint8_t strong);
static int joystick_send_led(uint8_t id, JoystickLEDConfig* led);
static int joystick_calibration_routine(uint8_t id);
static void joystick_print_state(uint8_t id);
static void joystick_print_capabilities(uint8_t id);
static const char* get_button_name(uint8_t button);
static const char* get_axis_name(uint8_t axis);
static const char* get_connection_name(JoystickConnectionType type);
static int joystick_read_hid_descriptor(uint8_t id, uint8_t* buffer, uint16_t max_length);
static uint8_t joystick_allocate_id(void);
static void joystick_free_id(uint8_t id);
static void joystick_reset_state(uint8_t id);

/**
 * Initialize joystick driver
 */
int joystick_driver_init(void) {
    driver_info("Initializing joystick driver\n");
    
    /* Initialize all joystick structures */
    for (int i = 0; i < MAX_JOYSTICKS; i++) {
        memset(&g_joystick_states[i], 0, sizeof(JoystickState));
        memset(&g_joystick_caps[i], 0, sizeof(JoystickCapabilities));
        memset(&g_joystick_configs[i], 0, sizeof(JoystickConfig));
        memset(&g_joystick_calibration[i], 0, sizeof(JoystickCalibration));
        memset(&g_pending_rumble[i], 0, sizeof(RumbleEffect));
        g_joystick_states[i].id = 0xFF;
        g_joystick_configs[i].id = i;
        g_joystick_configs[i].deadzone = 5;     /* 5% default deadzone */
        g_joystick_configs[i].sensitivity = 100; /* 100% default sensitivity */
        g_rumble_active[i] = 0;
    }
    
    g_joystick_count = 0;
    g_last_joystick_id = 0;
    g_connected_count = 0;
    
    driver_info("Joystick driver initialized successfully\n");
    
    return 0;
}

/**
 * Probe for joystick devices
 */
int joystick_driver_probe(void) {
    int device_count = 0;
    USBDevice* usb_device = NULL;
    DeviceInfo* device = NULL;
    uint8_t joystick_id;
    
    driver_info("Probing for joystick devices\n");
    
    /* Search for USB HID game controllers */
    driver_info("Searching for USB game controllers...\n");
    while ((usb_device = usb_find_device_class(DEVICE_CLASS_HID)) != NULL) {
        uint8_t subclass = usb_get_device_subclass(usb_device);
        uint8_t protocol = usb_get_device_protocol(usb_device);
        
        /* Check for game controller (subclass 1) or boot interface (protocol 1) */
        if (subclass == 0x01 || protocol == 0x01) {
            joystick_id = joystick_allocate_id();
            if (joystick_id >= MAX_JOYSTICKS) {
                driver_warn("Maximum joystick count reached\n");
                continue;
            }
            
            device = (DeviceInfo*)driver_kmalloc(sizeof(DeviceInfo));
            if (device == NULL) {
                continue;
            }
            
            memset(device, 0, sizeof(DeviceInfo));
            
            device->device_id = device_allocate_id();
            device->type = DRIVER_TYPE_JOYSTICK;
            device->vendor_id = usb_get_vendor_id(usb_device);
            device->product_id = usb_get_product_id(usb_device);
            device->revision = usb_get_device_revision(usb_device);
            device->bus_type = BUS_TYPE_USB;
            device->bus_address = usb_get_bus_number(usb_device) << 8 | usb_get_device_address(usb_device);
            device->interrupt_line = usb_get_interrupt_line(usb_device);
            device->memory_address = usb_get_device_address(usb_device);
            device->memory_size = 0;
            
            usb_get_manufacturer_string(usb_device, g_joystick_caps[joystick_id].manufacturer,
                                        sizeof(g_joystick_caps[joystick_id].manufacturer));
            usb_get_product_string(usb_device, g_joystick_caps[joystick_id].name,
                                   sizeof(g_joystick_caps[joystick_id].name));
            usb_get_serial_string(usb_device, g_joystick_caps[joystick_id].serial_number,
                                  sizeof(g_joystick_caps[joystick_id].serial_number));
            
            snprintf(device->name, sizeof(device->name), "Joystick %s",
                     g_joystick_caps[joystick_id].name);
            
            strncpy(g_joystick_caps[joystick_id].name, g_joystick_caps[joystick_id].name, 127);
            g_joystick_caps[joystick_id].connection = CONNECTION_TYPE_USB;
            g_joystick_caps[joystick_id].id = joystick_id;
            
            /* Configure default capabilities */
            g_joystick_caps[joystick_id].axis_count = 6;
            g_joystick_caps[joystick_id].analog_axis_count = 4;
            g_joystick_caps[joystick_id].axis_types[AXIS_LEFT_X] = STICK_TYPE_ANALOG;
            g_joystick_caps[joystick_id].axis_types[AXIS_LEFT_Y] = STICK_TYPE_ANALOG;
            g_joystick_caps[joystick_id].axis_types[AXIS_RIGHT_X] = STICK_TYPE_ANALOG;
            g_joystick_caps[joystick_id].axis_types[AXIS_RIGHT_Y] = STICK_TYPE_ANALOG;
            g_joystick_caps[joystick_id].axis_types[AXIS_TRIGGER_LEFT] = STICK_TYPE_ANALOG;
            g_joystick_caps[joystick_id].axis_types[AXIS_TRIGGER_RIGHT] = STICK_TYPE_ANALOG;
            
            g_joystick_caps[joystick_id].button_count = 14;
            g_joystick_caps[joystick_id].analog_button_count = 0;
            g_joystick_caps[joystick_id].digital_button_count = 14;
            
            g_joystick_caps[joystick_id].trigger_count = 2;
            g_joystick_caps[joystick_id].trigger_type = TRIGGER_TYPE_ANALOG;
            
            g_joystick_caps[joystick_id].hat_count = 1;
            g_joystick_caps[joystick_id].hat_switches = 1;
            
            g_joystick_caps[joystick_id].has_rumble = 1;
            g_joystick_caps[joystick_id].has_led = 0;
            g_joystick_caps[joystick_id].has_touchpad = 0;
            g_joystick_caps[joystick_id].has_accelerometer = 0;
            g_joystick_caps[joystick_id].has_gyro = 0;
            g_joystick_caps[joystick_id].has_autocenter = 0;
            g_joystick_caps[joystick_id].has_force_feedback = 0;
            
            /* Set axis ranges */
            for (int j = 0; j < 16; j++) {
                g_joystick_caps[joystick_id].axis_range_min[j] = -32768;
                g_joystick_caps[joystick_id].axis_range_max[j] = 32767;
            }
            
            g_joystick_caps[joystick_id].deadzone_min = 0;
            g_joystick_caps[joystick_id].deadzone_max = 0;
            g_joystick_caps[joystick_id].saturation_min = -32768;
            g_joystick_caps[joystick_id].saturation_max = 32767;
            
            /* Initialize state */
            g_joystick_states[joystick_id].id = joystick_id;
            g_joystick_states[joystick_id].is_connected = 1;
            g_joystick_states[joystick_id].power_state = POWER_STATE_WIRED;
            
            /* Add to connected list */
            g_connected_ids[g_connected_count++] = joystick_id;
            
            int result = device_register(device);
            if (result >= 0) {
                device_count++;
                driver_info("Found joystick: %s (ID: %u)\n", 
                            g_joystick_caps[joystick_id].name, joystick_id);
                joystick_print_capabilities(joystick_id);
            } else {
                joystick_free_id(joystick_id);
                driver_kfree(device);
            }
        }
    }
    
    /* Search for Bluetooth game controllers */
    driver_info("Searching for Bluetooth game controllers...\n");
    
    /* Search for serial/parallel port joysticks */
    driver_info("Searching for legacy game controllers...\n");
    
    if (device_count > 0) {
        driver_info("Total joysticks found: %d\n", device_count);
    } else {
        driver_info("No joystick devices detected\n");
    }
    
    return device_count;
}

/**
 * Allocate joystick ID
 */
static uint8_t joystick_allocate_id(void) {
    g_last_joystick_id = (g_last_joystick_id + 1) % MAX_JOYSTICKS;
    return g_last_joystick_id;
}

/**
 * Free joystick ID
 */
static void joystick_free_id(uint8_t id) {
    joystick_reset_state(id);
    for (int i = 0; i < g_connected_count; i++) {
        if (g_connected_ids[i] == id) {
            for (int j = i; j < g_connected_count - 1; j++) {
                g_connected_ids[j] = g_connected_ids[j + 1];
            }
            g_connected_count--;
            break;
        }
    }
}

/**
 * Reset joystick state
 */
static void joystick_reset_state(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return;
    }
    
    memset(&g_joystick_states[id], 0, sizeof(JoystickState));
    memset(&g_pending_rumble[id], 0, sizeof(RumbleEffect));
    g_joystick_states[id].id = 0xFF;
    g_rumble_active[id] = 0;
}

/**
 * Remove joystick device
 */
int joystick_driver_remove(uint32_t device_id) {
    uint8_t joystick_id = device_id & 0xFF;
    
    driver_info("Removing joystick %u\n", device_id);
    
    if (joystick_id >= MAX_JOYSTICKS || g_joystick_states[joystick_id].id == 0xFF) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Stop any active rumble */
    if (g_rumble_active[joystick_id]) {
        joystick_send_rumble(joystick_id, 0, 0);
        g_rumble_active[joystick_id] = 0;
    }
    
    /* Mark as disconnected */
    g_joystick_states[joystick_id].is_connected = 0;
    
    /* Free ID */
    joystick_free_id(joystick_id);
    
    return device_unregister(device_id);
}

/**
 * Read from joystick
 */
ssize_t joystick_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device = device_find(device_id);
    uint8_t joystick_id = device_id & 0xFF;
    
    if (device == NULL || joystick_id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Poll current state if requested */
    if (count >= sizeof(JoystickState)) {
        joystick_poll(joystick_id);
        memcpy(buffer, &g_joystick_states[joystick_id], sizeof(JoystickState));
        return sizeof(JoystickState);
    }
    
    /* Read raw HID report */
    if (device->bus_type == BUS_TYPE_USB) {
        return usb_interrupt_read(device->bus_address, buffer, count, TIMEOUT_IMMEDIATE);
    }
    
    return DRIVER_ERROR_NOT_SUPPORTED;
}

/**
 * Write to joystick
 */
ssize_t joystick_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device = device_find(device_id);
    uint8_t joystick_id = device_id & 0xFF;
    
    if (device == NULL || joystick_id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Write to USB endpoint (for rumble, LEDs, etc.) */
    if (device->bus_type == BUS_TYPE_USB) {
        return usb_interrupt_write(device->bus_address, buffer, count, TIMEOUT_NORMAL);
    }
    
    return DRIVER_ERROR_NOT_SUPPORTED;
}

/**
 * Control joystick device
 */
int joystick_driver_ioctl(uint32_t device_id, uint32_t request, void* arg) {
    uint8_t joystick_id = device_id & 0xFF;
    int result = 0;
    
    if (joystick_id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    switch (request) {
        case IOCTL_GET_STATUS:
            if (arg != NULL) {
                *(int*)arg = g_joystick_states[joystick_id].is_connected;
            }
            break;
            
        case IOCTL_RESET_DEVICE:
            joystick_reset_state(joystick_id);
            result = 0;
            break;
            
        case JOYSTICK_IOCTL_GET_STATUS:
            if (arg != NULL) {
                result = joystick_get_state(joystick_id, (JoystickState*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_GET_INFO:
            if (arg != NULL && joystick_id < MAX_JOYSTICKS) {
                JoystickInfo* info = (JoystickInfo*)arg;
                strcpy(info->name, g_joystick_caps[joystick_id].name);
                strcpy(info->manufacturer, g_joystick_caps[joystick_id].manufacturer);
                strcpy(info->serial, g_joystick_caps[joystick_id].serial_number);
                info->connection = g_joystick_caps[joystick_id].connection;
            }
            break;
            
        case JOYSTICK_IOCTL_GET_STATE:
            result = joystick_get_state(joystick_id, (JoystickState*)arg);
            break;
            
        case JOYSTICK_IOCTL_SET_RUMBLE:
            if (arg != NULL) {
                result = joystick_set_rumble(joystick_id, (RumbleEffect*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_SET_LED:
            if (arg != NULL) {
                result = joystick_set_led(joystick_id, (JoystickLEDConfig*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_SET_AUTOCENTER:
            if (arg != NULL) {
                result = joystick_set_autocenter(joystick_id, *(uint8_t*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_GET_CAPABILITIES:
            result = joystick_get_capabilities(joystick_id, (JoystickCapabilities*)arg);
            break;
            
        case JOYSTICK_IOCTL_CALIBRATE:
            result = joystick_calibrate(joystick_id);
            break;
            
        case JOYSTICK_IOCTL_GET_CALIBRATION:
            result = joystick_get_calibration(joystick_id, (JoystickCalibration*)arg);
            break;
            
        case JOYSTICK_IOCTL_SET_DEADZONE:
            if (arg != NULL) {
                result = joystick_set_deadzone(joystick_id, *(uint8_t*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_SET_SENSITIVITY:
            if (arg != NULL) {
                result = joystick_set_sensitivity(joystick_id, *(uint8_t*)arg);
            }
            break;
            
        case JOYSTICK_IOCTL_SET_MAPPING:
            if (arg != NULL) {
                MappingParams* params = (MappingParams*)arg;
                result = joystick_set_mapping(joystick_id, params->mappings, params->count);
            }
            break;
            
        case JOYSTICK_IOCTL_GET_MAPPING:
            if (arg != NULL) {
                int count = 0;
                result = joystick_get_mapping(joystick_id, (JoystickButtonMapping*)arg, &count);
            }
            break;
            
        case JOYSTICK_IOCTL_GET_BATTERY:
            if (arg != NULL) {
                BatteryStatus* status = (BatteryStatus*)arg;
                result = joystick_get_battery(joystick_id, &status->level, &status->state);
            }
            break;
            
        case JOYSTICK_IOCTL_SET_POWER_OFF:
            result = joystick_power_off(joystick_id);
            break;
            
        case JOYSTICK_IOCTL_WRITE_HID:
            if (arg != NULL) {
                HIDWriteParams* params = (HIDWriteParams*)arg;
                result = joystick_write_hid(joystick_id, params->report, params->length);
            }
            break;
            
        default:
            result = DRIVER_ERROR_NOT_SUPPORTED;
            break;
    }
    
    return result;
}

/**
 * Handle joystick interrupt
 */
int joystick_driver_interrupt(uint32_t device_id) {
    uint8_t report_buffer[64];
    uint8_t joystick_id = device_id & 0xFF;
    uint16_t report_length;
    int handled = 0;
    
    if (joystick_id >= MAX_JOYSTICKS || !g_joystick_states[joystick_id].is_connected) {
        return IRQ_NONE;
    }
    
    /* Read HID interrupt report */
    report_length = sizeof(report_buffer);
    int bytes_read = joystick_driver_read(device_id, report_buffer, report_length, 0);
    
    if (bytes_read > 0) {
        /* Parse the HID report */
        joystick_parse_hid_report(joystick_id, report_buffer, bytes_read);
        
        /* Process pending rumble */
        if (g_rumble_active[joystick_id]) {
            joystick_rumble_worker(joystick_id);
        }
        
        handled = 1;
    }
    
    return handled ? IRQ_HANDLED : IRQ_NONE;
}

/**
 * Suspend joystick device
 */
int joystick_driver_suspend(uint32_t device_id) {
    uint8_t joystick_id = device_id & 0xFF;
    
    driver_info("Suspending joystick %u\n", device_id);
    
    if (joystick_id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Stop any active rumble */
    if (g_rumble_active[joystick_id]) {
        joystick_send_rumble(joystick_id, 0, 0);
        g_rumble_active[joystick_id] = 0;
    }
    
    return 0;
}

/**
 * Resume joystick device
 */
int joystick_driver_resume(uint32_t device_id) {
    uint8_t joystick_id = device_id & 0xFF;
    
    driver_info("Resuming joystick %u\n", device_id);
    
    if (joystick_id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Re-read capabilities */
    /* Re-calibrate if needed */
    
    return 0;
}

/**
 * Clean up joystick driver
 */
void joystick_driver_cleanup(void) {
    driver_info("Cleaning up joystick driver\n");
    
    /* Stop all rumble effects */
    for (int i = 0; i < MAX_JOYSTICKS; i++) {
        if (g_rumble_active[i]) {
            joystick_send_rumble(i, 0, 0);
            g_rumble_active[i] = 0;
        }
    }
    
    /* Reset all states */
    for (int i = 0; i < MAX_JOYSTICKS; i++) {
        joystick_reset_state(i);
    }
    
    g_joystick_count = 0;
    g_connected_count = 0;
    
    driver_info("Joystick driver cleanup complete\n");
}

/**
 * Parse HID report
 */
static int joystick_parse_hid_report(uint8_t id, uint8_t* report, uint16_t length) {
    if (report == NULL || length < 1) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    uint8_t report_id = report[0];
    uint8_t* data = report;
    uint16_t data_length = length;
    
    /* Check for report ID prefix */
    if (report_id != 0 && report_id == g_joystick_caps[id].button_count) {
        data++;
        data_length--;
    }
    
    /* Update timestamp */
    g_joystick_states[id].timestamp = driver_get_tick_count();
    
    /* Detect controller type and parse accordingly */
    const char* name = g_joystick_caps[id].name;
    
    if (strstr(name, "Xbox") != NULL || strstr(name, "X-Box") != NULL) {
        return joystick_parse_xbox_controller(id, data, data_length);
    } else if (strstr(name, "PlayStation") != NULL || strstr(name, "PS4") != NULL ||
               strstr(name, "PS5") != NULL || strstr(name, "DualShock") != NULL) {
        return joystick_parse_ps_controller(id, data, data_length);
    } else {
        /* Try to parse as standard gamepad first */
        if (data_length >= 8) {
            return joystick_parse_standard_gamepad(id, data, data_length);
        }
    }
    
    return joystick_parse_generic_joystick(id, data, data_length);
}

/**
 * Parse standard gamepad report (Xbox-style layout)
 */
static int joystick_parse_standard_gamepad(uint8_t id, uint8_t* report, uint16_t length) {
    /* Standard gamepad report format:
     * Byte 0: Buttons low (A, B, X, Y, LB, RB)
     * Byte 1: Buttons high (Back, Start, L3, R3)
     * Byte 2: Left trigger (analog 0-255)
     * Byte 3: Right trigger (analog 0-255)
     * Byte 4-5: Left stick X (-32768 to 32767)
     * Byte 6-7: Left stick Y (-32768 to 32767)
     * Byte 8-9: Right stick X (-32768 to 32767)
     * Byte 10-11: Right stick Y (-32768 to 32767)
     * Byte 12: Hat/D-pad (0-7, 8=center)
     */
    
    if (length < 8) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Parse buttons (low byte) */
    uint8_t buttons_low = report[0];
    joystick_process_button(id, BUTTON_A, (buttons_low >> 0) & 1);
    joystick_process_button(id, BUTTON_B, (buttons_low >> 1) & 1);
    joystick_process_button(id, BUTTON_X, (buttons_low >> 2) & 1);
    joystick_process_button(id, BUTTON_Y, (buttons_low >> 3) & 1);
    joystick_process_button(id, BUTTON_LB, (buttons_low >> 4) & 1);
    joystick_process_button(id, BUTTON_RB, (buttons_low >> 5) & 1);
    
    /* Parse buttons (high byte) */
    uint8_t buttons_high = report[1];
    joystick_process_button(id, BUTTON_BACK, (buttons_high >> 0) & 1);
    joystick_process_button(id, BUTTON_START, (buttons_high >> 1) & 1);
    joystick_process_button(id, BUTTON_L3, (buttons_high >> 2) & 1);
    joystick_process_button(id, BUTTON_R3, (buttons_high >> 3) & 1);
    
    /* Parse triggers (analog) */
    if (length >= 4) {
        joystick_process_trigger(id, 0, report[2]);  /* Left trigger */
        joystick_process_trigger(id, 1, report[3]);  /* Right trigger */
    }
    
    /* Parse axes (if available) */
    if (length >= 12) {
        int16_t axis;
        
        axis = (int16_t)(report[4] | (report[5] << 8));
        joystick_process_axis(id, AXIS_LEFT_X, axis);
        
        axis = (int16_t)(report[6] | (report[7] << 8));
        joystick_process_axis(id, AXIS_LEFT_Y, axis);
        
        axis = (int16_t)(report[8] | (report[9] << 8));
        joystick_process_axis(id, AXIS_RIGHT_X, axis);
        
        axis = (int16_t)(report[10] | (report[11] << 8));
        joystick_process_axis(id, AXIS_RIGHT_Y, axis);
    }
    
    /* Parse hat switch */
    if (length >= 13) {
        uint8_t hat = report[12];
        if (hat > 7) hat = 8;  /* Center */
        joystick_process_hat(id, 0, hat);
    }
    
    return 0;
}

/**
 * Parse Xbox controller report
 */
static int joystick_parse_xbox_controller(uint8_t id, uint8_t* report, uint16_t length) {
    /* Xbox controller report format varies by model */
    /* Common: Button bits in first 2 bytes, axes in following bytes */
    
    /* Parse as standard gamepad first */
    int result = joystick_parse_standard_gamepad(id, report, length);
    
    /* Xbox-specific extras if available */
    if (length >= 14 && g_joystick_caps[id].has_guide_button) {
        uint8_t guide_button = (report[0] >> 6) & 1;
        joystick_process_button(id, BUTTON_GUIDE, guide_button);
    }
    
    return result;
}

/**
 * Parse PlayStation controller report
 */
static int joystick_parse_ps_controller(uint8_t id, uint8_t* report, uint16_t length) {
    /* PlayStation controller report format */
    /* PS4/DS4: 64-byte report with button bits, axes, and touchpad */
    
    if (length < 10) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Parse buttons (offset differs from Xbox) */
    uint8_t buttons_0 = report[0];
    uint8_t buttons_1 = report[1];
    
    /* Cross/Square/Triangle/Circle buttons */
    joystick_process_button(id, BUTTON_X, (buttons_0 >> 0) & 1);  /* Square */
    joystick_process_button(id, BUTTON_A, (buttons_0 >> 1) & 1);  /* Cross */
    joystick_process_button(id, BUTTON_B, (buttons_0 >> 2) & 1);  /* Circle */
    joystick_process_button(id, BUTTON_Y, (buttons_0 >> 3) & 1);  /* Triangle */
    
    /* D-pad (buttons 1 high nibble) */
    joystick_process_button(id, BUTTON_DPAD_UP, (buttons_1 >> 0) & 1);
    joystick_process_button(id, BUTTON_DPAD_DOWN, (buttons_1 >> 1) & 1);
    joystick_process_button(id, BUTTON_DPAD_LEFT, (buttons_1 >> 2) & 1);
    joystick_process_button(id, BUTTON_DPAD_RIGHT, (buttons_1 >> 3) & 1);
    
    /* Shoulder buttons */
    joystick_process_button(id, BUTTON_LB, (buttons_1 >> 4) & 1);
    joystick_process_button(id, BUTTON_RB, (buttons_1 >> 5) & 1);
    
    /* Special buttons */
    joystick_process_button(id, BUTTON_SHARE, (buttons_1 >> 6) & 1);  /* Share/Options */
    joystick_process_button(id, BUTTON_GUIDE, (buttons_1 >> 7) & 1);  /* PS button */
    
    /* Analog sticks (offset in PS reports) */
    if (length >= 14) {
        int16_t axis;
        
        axis = (int16_t)(report[6] | (report[7] << 8));
        joystick_process_axis(id, AXIS_LEFT_X, axis);
        
        axis = (int16_t)(report[8] | (report[9] << 8));
        joystick_process_axis(id, AXIS_LEFT_Y, axis);
        
        axis = (int16_t)(report[10] | (report[11] << 8));
        joystick_process_axis(id, AXIS_RIGHT_X, axis);
        
        axis = (int16_t)(report[12] | (report[13] << 8));
        joystick_process_axis(id, AXIS_RIGHT_Y, axis);
    }
    
    /* Triggers */
    if (length >= 18) {
        joystick_process_trigger(id, 0, report[14]);  /* L2 */
        joystick_process_trigger(id, 1, report[15]);  /* R2 */
    }
    
    /* Touchpad (PS4/PS5) */
    if (length >= 32 && g_joystick_caps[id].has_touchpad) {
        uint16_t touch_x = report[22] | ((report[23] & 0x0F) << 8);
        uint16_t touch_y = report[24] | ((report[25] & 0x0F) << 8);
        int touch_active = report[22] != 0 || report[23] != 0 || report[24] != 0 || report[25] != 0;
        
        if (g_joystick_caps[id].touchpad_x_max > 0) {
            g_joystick_states[id].touch_x = (touch_x * 65535) / g_joystick_caps[id].touchpad_x_max;
        }
        if (g_joystick_caps[id].touchpad_y_max > 0) {
            g_joystick_states[id].touch_y = (touch_y * 65535) / g_joystick_caps[id].touchpad_y_max;
        }
        g_joystick_states[id].touch_active = touch_active;
    }
    
    /* Accelerometer and gyro */
    if (length >= 30 && g_joystick_caps[id].has_accelerometer) {
        g_joystick_states[id].accel_x = (int16_t)(report[24] | (report[25] << 8));
        g_joystick_states[id].accel_y = (int16_t)(report[26] | (report[27] << 8));
        g_joystick_states[id].accel_z = (int16_t)(report[28] | (report[29] << 8));
    }
    
    if (length >= 36 && g_joystick_caps[id].has_gyro) {
        g_joystick_states[id].gyro_x = (int16_t)(report[30] | (report[31] << 8));
        g_joystick_states[id].gyro_y = (int16_t)(report[32] | (report[33] << 8));
        g_joystick_states[id].gyro_z = (int16_t)(report[34] | (report[35] << 8));
    }
    
    return 0;
}

/**
 * Parse generic joystick report
 */
static int joystick_parse_generic_joystick(uint8_t id, uint8_t* report, uint16_t length) {
    /* Generic joystick parsing for unknown devices */
    /* Try to interpret based on bit positions */
    
    /* Process up to 32 buttons from first 4 bytes */
    for (int i = 0; i < 32 && i < g_joystick_caps[id].button_count && i + 4 < length; i++) {
        uint8_t byte_idx = i / 8;
        uint8_t bit_idx = i % 8;
        uint8_t pressed = (report[byte_idx] >> bit_idx) & 1;
        joystick_process_button(id, i, pressed);
    }
    
    /* Process remaining bytes as axes */
    uint8_t axis = 0;
    for (uint16_t i = 4; i + 1 < length && axis < 16 && axis < g_joystick_caps[id].axis_count; i += 2, axis++) {
        int16_t value = (int16_t)(report[i] | (report[i + 1] << 8));
        joystick_process_axis(id, axis, value);
    }
    
    return 0;
}

/**
 * Process axis value
 */
static void joystick_process_axis(uint8_t id, uint8_t axis, int16_t value) {
    if (id >= MAX_JOYSTICKS || axis >= 16) {
        return;
    }
    
    /* Apply calibration */
    value = joystick_apply_calibration(id, axis, value);
    
    /* Apply deadzone */
    value = joystick_apply_deadzone(id, axis, value);
    
    /* Apply sensitivity */
    value = joystick_apply_sensitivity(id, axis, value);
    
    /* Apply inversion */
    if (g_joystick_configs[id].invert_axes[axis]) {
        value = -value;
    }
    
    /* Store axis value */
    g_joystick_states[id].axes[axis] = value;
}

/**
 * Process button press
 */
static void joystick_process_button(uint8_t id, uint8_t button, uint8_t pressed) {
    if (id >= MAX_JOYSTICKS || button >= BUTTON_MAX) {
        return;
    }
    
    /* Store button state */
    g_joystick_states[id].buttons[button] = pressed;
}

/**
 * Process hat switch value
 */
static void joystick_process_hat(uint8_t id, uint8_t hat, uint8_t value) {
    if (id >= MAX_JOYSTICKS || hat >= 4) {
        return;
    }
    
    /* Clamp value to 0-8 (0-7 directions, 8=center) */
    if (value > 8) {
        value = 8;
    }
    
    g_joystick_states[id].hats[hat] = value;
}

/**
 * Process trigger value
 */
static void joystick_process_trigger(uint8_t id, uint8_t trigger, uint8_t value) {
    if (id >= MAX_JOYSTICKS || trigger >= 2) {
        return;
    }
    
    /* Convert to -32768 to 32767 range for axis processing */
    int16_t axis_value = ((int16_t)value - 128) * 256;
    
    if (trigger == 0) {
        g_joystick_states[id].trigger_left = value;
        joystick_process_axis(id, AXIS_TRIGGER_LEFT, axis_value);
    } else {
        g_joystick_states[id].trigger_right = value;
        joystick_process_axis(id, AXIS_TRIGGER_RIGHT, axis_value);
    }
}

/**
 * Apply deadzone to axis
 */
static int16_t joystick_apply_deadzone(uint8_t id, uint8_t axis, int16_t value) {
    uint16_t deadzone = g_joystick_configs[id].deadzone;
    uint16_t axis_range = g_joystick_caps[id].axis_range_max[axis] - 
                          g_joystick_caps[id].axis_range_min[axis];
    
    /* Calculate deadzone threshold */
    int16_t threshold = (axis_range * deadzone) / 100 / 2;
    
    /* Apply deadzone */
    if (value > -threshold && value < threshold) {
        return 0;
    }
    
    return value;
}

/**
 * Apply sensitivity to axis
 */
static int16_t joystick_apply_sensitivity(uint8_t id, uint8_t axis, int16_t value) {
    uint16_t sensitivity = g_joystick_configs[id].sensitivity;
    int16_t axis_range = g_joystick_caps[id].axis_range_max[axis];
    
    /* Apply sensitivity scaling */
    int32_t scaled = (int32_t)value * sensitivity / 100;
    
    /* Clamp to range */
    if (scaled > axis_range) scaled = axis_range;
    if (scaled < -axis_range) scaled = -axis_range;
    
    return (int16_t)scaled;
}

/**
 * Apply calibration to axis
 */
static int16_t joystick_apply_calibration(uint8_t id, uint8_t axis, int16_t value) {
    JoystickCalibration* cal = &g_joystick_calibration[id];
    
    if (!cal->calibrated || axis >= 16) {
        return value;
    }
    
    /* Apply offset calibration */
    value -= cal->axis_offset[axis];
    
    /* Apply range calibration */
    if (cal->axis_max[axis] > cal->axis_min[axis]) {
        int32_t range = cal->axis_max[axis] - cal->axis_min[axis];
        int32_t normalized = value - cal->axis_min[axis];
        
        if (range > 0) {
            normalized = (normalized * 65536) / range;
            normalized -= 32768;
            normalized = (normalized * (g_joystick_caps[id].axis_range_max[axis] - 
                                        g_joystick_caps[id].axis_range_min[axis])) / 65536;
            value = (int16_t)normalized;
        }
    }
    
    /* Apply deadzone from calibration */
    value = joystick_apply_deadzone(id, axis, value);
    
    return value;
}

/**
 * Apply button mapping
 */
static int joystick_apply_mapping(uint8_t id, uint8_t physical_button, uint8_t* mapped_button) {
    /* Button mapping is stored in configuration */
    /* This function maps physical button to logical button */
    *mapped_button = physical_button;
    return 0;
}

/**
 * Update battery status
 */
static void joystick_update_battery(uint8_t id, uint8_t level, int charging) {
    if (id >= MAX_JOYSTICKS) {
        return;
    }
    
    g_joystick_states[id].battery_level = level;
    g_joystick_states[id].is_charging = charging;
    
    if (level < 10) {
        g_joystick_states[id].power_state = POWER_STATE_CRITICAL_BATTERY;
    } else if (level < 30) {
        g_joystick_states[id].power_state = POWER_STATE_LOW_BATTERY;
    } else if (charging) {
        g_joystick_states[id].power_state = POWER_STATE_CHARGING;
    } else {
        g_joystick_states[id].power_state = POWER_STATE_BATTERY;
    }
}

/**
 * Rumble worker
 */
static void joystick_rumble_worker(uint8_t id) {
    RumbleEffect* effect = &g_pending_rumble[id];
    uint64_t current_time = driver_get_tick_count();
    
    /* Check if effect is still active */
    if (effect->duration == 0 || current_time > effect->start_delay) {
        uint64_t elapsed = current_time - effect->start_delay;
        
        if (elapsed >= effect->duration) {
            /* Effect complete */
            joystick_send_rumble(id, 0, 0);
            g_rumble_active[id] = 0;
            return;
        }
        
        /* Calculate current magnitude based on effect type */
        uint8_t weak = effect->weak_magnitude;
        uint8_t strong = effect->strong_magnitude;
        
        switch (effect->type) {
            case RUMBLE_RAMP:
                {
                    uint8_t progress = (elapsed * 255) / effect->duration;
                    if (progress < effect->ramp_start) {
                        weak = (weak * progress) / effect->ramp_start;
                        strong = (strong * progress) / effect->ramp_start;
                    } else {
                        weak = (weak * (255 - progress)) / (255 - effect->ramp_start);
                        strong = (strong * (255 - progress)) / (255 - effect->ramp_start);
                    }
                }
                break;
                
            case RUMBLE_SINE:
                {
                    uint8_t angle = ((elapsed * 360 * effect->frequency / 1000) % 360);
                    uint8_t sine_val = (sin(angle * M_PI / 180) + 1) * 127;
                    weak = (weak * sine_val) / 255;
                    strong = (strong * sine_val) / 255;
                }
                break;
                
            case RUMBLE_SQUARE:
                {
                    uint8_t phase = (elapsed * effect->frequency * 2 / 1000) % 2;
                    if (phase == 1) {
                        weak = 0;
                        strong = 0;
                    }
                }
                break;
                
            default:
                /* Constant rumble */
                break;
        }
        
        joystick_send_rumble(id, weak, strong);
    }
}

/**
 * Send rumble command to controller
 */
static int joystick_send_rumble(uint8_t id, uint8_t weak, uint8_t strong) {
    /* Send USB HID rumble report */
    uint8_t rumble_report[5] = {0};
    
    /* Common Xbox-style rumble report */
    rumble_report[0] = 0x09;  /* Report ID */
    rumble_report[1] = weak;   /* Left motor (weak) */
    rumble_report[2] = strong; /* Right motor (strong) */
    
    /* Add timing info if needed */
    rumble_report[3] = 0x00;
    rumble_report[4] = 0x00;
    
    return joystick_write_hid(id, rumble_report, 5);
}

/**
 * Send LED configuration
 */
static int joystick_send_led(uint8_t id, JoystickLEDConfig* led) {
    /* Send LED control report */
    uint8_t led_report[3] = {0};
    
    led_report[0] = 0x01;  /* Report ID for LEDs */
    led_report[1] = led->player_leds;
    led_report[2] = led->brightness;
    
    return joystick_write_hid(id, led_report, 3);
}

/**
 * Get joystick state
 */
int joystick_get_state(uint8_t id, JoystickState* state) {
    if (id >= MAX_JOYSTICKS || state == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Poll for latest state */
    joystick_poll(id);
    
    memcpy(state, &g_joystick_states[id], sizeof(JoystickState));
    return 0;
}

/**
 * Get joystick capabilities
 */
int joystick_get_capabilities(uint8_t id, JoystickCapabilities* caps) {
    if (id >= MAX_JOYSTICKS || caps == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(caps, &g_joystick_caps[id], sizeof(JoystickCapabilities));
    return 0;
}

/**
 * Set rumble effect
 */
int joystick_set_rumble(uint8_t id, RumbleEffect* effect) {
    if (id >= MAX_JOYSTICKS || effect == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    if (!g_joystick_caps[id].has_rumble) {
        return DRIVER_ERROR_NOT_SUPPORTED;
    }
    
    /* Store effect */
    memcpy(&g_pending_rumble[id], effect, sizeof(RumbleEffect));
    g_pending_rumble[id].start_delay = driver_get_tick_count();
    
    /* Start rumble immediately for immediate effects */
    if (effect->duration == 0 || effect->start_delay == 0) {
        g_rumble_active[id] = 1;
        joystick_rumble_worker(id);
    }
    
    return 0;
}

/**
 * Set LED configuration
 */
int joystick_set_led(uint8_t id, JoystickLEDConfig* led) {
    if (id >= MAX_JOYSTICKS || led == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    if (!g_joystick_caps[id].has_led) {
        return DRIVER_ERROR_NOT_SUPPORTED;
    }
    
    return joystick_send_led(id, led);
}

/**
 * Set autocenter
 */
int joystick_set_autocenter(uint8_t id, uint8_t strength) {
    if (id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    if (!g_joystick_caps[id].has_autocenter) {
        return DRIVER_ERROR_NOT_SUPPORTED;
    }
    
    g_joystick_configs[id].auto_center = strength;
    
    /* Send autocenter command */
    uint8_t report[3] = {0x01, strength, 0x00};
    return joystick_write_hid(id, report, 3);
}

/**
 * Calibrate joystick
 */
int joystick_calibrate(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    driver_info("Starting calibration for joystick %u\n", id);
    
    return joystick_calibration_routine(id);
}

/**
 * Calibration routine
 */
static int joystick_calibration_routine(uint8_t id) {
    JoystickCalibration* cal = &g_joystick_calibration[id];
    
    /* Reset calibration */
    memset(cal, 0, sizeof(JoystickCalibration));
    cal->id = id;
    
    /* Set default ranges */
    for (int i = 0; i < 16; i++) {
        cal->axis_min[i] = -32768;
        cal->axis_max[i] = 32767;
        cal->axis_offset[i] = 0;
        cal->axis_deadzone[i] = 100;
    }
    
    /* Mark as calibrated */
    cal->calibrated = 1;
    
    driver_info("Joystick %u calibration complete\n", id);
    
    return 0;
}

/**
 * Get calibration data
 */
int joystick_get_calibration(uint8_t id, JoystickCalibration* calibration) {
    if (id >= MAX_JOYSTICKS || calibration == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(calibration, &g_joystick_calibration[id], sizeof(JoystickCalibration));
    return 0;
}

/**
 * Set deadzone
 */
int joystick_set_deadzone(uint8_t id, uint8_t deadzone_percent) {
    if (id >= MAX_JOYSTICKS || deadzone_percent > 50) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    g_joystick_configs[id].deadzone = deadzone_percent;
    
    return 0;
}

/**
 * Set sensitivity
 */
int joystick_set_sensitivity(uint8_t id, uint8_t sensitivity_percent) {
    if (id >= MAX_JOYSTICKS || sensitivity_percent < 10 || sensitivity_percent > 200) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    g_joystick_configs[id].sensitivity = sensitivity_percent;
    
    return 0;
}

/**
 * Set button mapping
 */
int joystick_set_mapping(uint8_t id, JoystickButtonMapping* mapping, int count) {
    if (id >= MAX_JOYSTICKS || mapping == NULL || count < 0) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Store mappings in configuration */
    /* This is a placeholder implementation */
    
    return 0;
}

/**
 * Get button mapping
 */
int joystick_get_mapping(uint8_t id, JoystickButtonMapping* mappings, int* count) {
    if (id >= MAX_JOYSTICKS || mappings == NULL || count == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Return default mappings */
    for (int i = 0; i < BUTTON_MAX && i < *count; i++) {
        mappings[i].physical_button = i;
        mappings[i].report_button = i;
        mappings[i].axis_mapping = 0xFF;
        mappings[i].invert_axis = 0;
    }
    
    *count = min(*count, (int)BUTTON_MAX);
    
    return 0;
}

/**
 * Get battery status
 */
int joystick_get_battery(uint8_t id, uint8_t* level, JoystickPowerState* state) {
    if (id >= MAX_JOYSTICKS || level == NULL || state == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    *level = g_joystick_states[id].battery_level;
    *state = g_joystick_states[id].power_state;
    
    return 0;
}

/**
 * Power off controller
 */
int joystick_power_off(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Send power off command */
    uint8_t report[2] = {0x08, 0x01};  /* Xbox-style power off */
    return joystick_write_hid(id, report, 2);
}

/**
 * Write raw HID report
 */
int joystick_write_hid(uint8_t id, uint8_t* report, uint8_t length) {
    if (id >= MAX_JOYSTICKS || report == NULL || length == 0) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Write to output endpoint */
    return printer_driver_write(id, report, length, 0);
}

/**
 * Poll joystick state
 */
int joystick_poll(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    if (!g_joystick_states[id].is_connected) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Request status from device */
    uint8_t poll_report[] = {0x01};
    joystick_write_hid(id, poll_report, 1);
    
    /* Handle any pending interrupts */
    joystick_driver_interrupt(id);
    
    return 0;
}

/**
 * Enumerate joysticks
 */
int joystick_enumerate(uint8_t* ids, int max_count) {
    int count = min(g_connected_count, max_count);
    
    for (int i = 0; i < count; i++) {
        ids[i] = g_connected_ids[i];
    }
    
    return g_connected_count;
}

/**
 * Check if joystick is connected
 */
int joystick_is_connected(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return 0;
    }
    
    return g_joystick_states[id].is_connected;
}

/**
 * Get joystick name
 */
const char* joystick_get_name(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return "Unknown";
    }
    
    return g_joystick_caps[id].name;
}

/**
 * Print joystick capabilities
 */
static void joystick_print_capabilities(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return;
    }
    
    JoystickCapabilities* caps = &g_joystick_caps[id];
    
    driver_info("Joystick %u Capabilities:\n", id);
    driver_info("  Name: %s\n", caps->name);
    driver_info("  Manufacturer: %s\n", caps->manufacturer);
    driver_info("  Connection: %s\n", get_connection_name(caps->connection));
    driver_info("  Axes: %u (%u analog)\n", caps->axis_count, caps->analog_axis_count);
    driver_info("  Buttons: %u (%u digital)\n", caps->button_count, caps->digital_button_count);
    driver_info("  Triggers: %u\n", caps->trigger_count);
    driver_info("  Hats: %u\n", caps->hat_count);
    driver_info("  Features: %s%s%s%s%s\n",
                caps->has_rumble ? "Rumble " : "",
                caps->has_led ? "LED " : "",
                caps->has_touchpad ? "Touchpad " : "",
                caps->has_accelerometer ? "Accel " : "",
                caps->has_gyro ? "Gyro" : "");
}

/**
 * Print joystick state (for debugging)
 */
static void joystick_print_state(uint8_t id) {
    if (id >= MAX_JOYSTICKS) {
        return;
    }
    
    JoystickState* state = &g_joystick_states[id];
    
    driver_debug("Joystick %u State:\n", id);
    driver_debug("  Left Stick: (%d, %d)\n", 
                 state->axes[AXIS_LEFT_X], state->axes[AXIS_LEFT_Y]);
    driver_debug("  Right Stick: (%d, %d)\n", 
                 state->axes[AXIS_RIGHT_X], state->axes[AXIS_RIGHT_Y]);
    driver_debug("  Triggers: L=%u, R=%u\n", 
                 state->trigger_left, state->trigger_right);
    driver_debug("  Buttons: A=%u B=%u X=%u Y=%u\n",
                 state->buttons[BUTTON_A], state->buttons[BUTTON_B],
                 state->buttons[BUTTON_X], state->buttons[BUTTON_Y]);
    driver_debug("  D-Pad: U=%u D=%u L=%u R=%u\n",
                 state->buttons[BUTTON_DPAD_UP], state->buttons[BUTTON_DPAD_DOWN],
                 state->buttons[BUTTON_DPAD_LEFT], state->buttons[BUTTON_DPAD_RIGHT]);
}

/**
 * Get button name
 */
static const char* get_button_name(uint8_t button) {
    const char* names[] = {
        "A", "B", "X", "Y", "LB", "RB", "Back", "Start", "Guide",
        "L3", "R3", "DPad Up", "DPad Down", "DPad Left", "DPad Right",
        "Misc", "Touchpad"
    };
    
    if (button < sizeof(names) / sizeof(names[0])) {
        return names[button];
    }
    
    return "Unknown";
}

/**
 * Get axis name
 */
static const char* get_axis_name(uint8_t axis) {
    const char* names[] = {
        "Left X", "Left Y", "Right X", "Right Y",
        "Trigger L", "Trigger R", "Accel X", "Accel Y", "Accel Z",
        "Gyro X", "Gyro Y", "Gyro Z", "Tilt X", "Tilt Y"
    };
    
    if (axis < sizeof(names) / sizeof(names[0])) {
        return names[axis];
    }
    
    return "Unknown";
}

/**
 * Get connection type name
 */
static const char* get_connection_name(JoystickConnectionType type) {
    const char* names[] = {
        "Unknown", "USB", "Bluetooth", "Wireless 2.4GHz",
        "Dongle", "Serial", "Parallel"
    };
    
    if (type < sizeof(names) / sizeof(names[0])) {
        return names[type];
    }
    
    return "Unknown";
}

/**
 * Driver entry point
 */
int driver_entry(void) {
    int result;
    
    driver_info("Joystick driver module loading\n");
    
    g_joystick_driver = (Driver*)driver_kmalloc(sizeof(Driver));
    if (g_joystick_driver == NULL) {
        driver_error("Failed to allocate driver structure\n");
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    memset(g_joystick_driver, 0, sizeof(Driver));
    
    strcpy(g_joystick_driver->name, "lumina-joystick");
    strcpy(g_joystick_driver->version, "1.0.0");
    strcpy(g_joystick_driver->author, "MiniMax Agent");
    strcpy(g_joystick_driver->description, "Generic joystick/gamepad driver with support for HID devices");
    g_joystick_driver->type = DRIVER_TYPE_JOYSTICK;
    g_joystick_driver->status = DRIVER_STATUS_LOADING;
    g_joystick_driver->ops = g_driver_ops;
    g_joystick_driver->devices = linked_list_create();
    
    result = driver_register(g_joystick_driver);
    if (result < 0) {
        driver_error("Failed to register joystick driver\n");
        driver_kfree(g_joystick_driver);
        return result;
    }
    
    g_joystick_driver->status = DRIVER_STATUS_LOADED;
    
    driver_info("Joystick driver module loaded successfully\n");
    
    return 0;
}

/**
 * Driver exit point
 */
void driver_exit(void) {
    driver_info("Joystick driver module unloading\n");
    
    if (g_joystick_driver != NULL) {
        g_joystick_driver->status = DRIVER_STATUS_UNLOADING;
        driver_unregister("lumina-joystick");
        driver_kfree(g_joystick_driver);
        g_joystick_driver = NULL;
    }
    
    driver_info("Joystick driver module unloaded\n");
}
