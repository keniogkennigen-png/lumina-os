/**
 * LuminaOS Generic Joystick Driver Header
 * 
 * Header file for the joystick driver containing data structures,
 * function prototypes, and definitions for game controller support.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#ifndef LUMINA_JOYSTICK_DRIVER_H
#define LUMINA_JOYSTICK_DRIVER_H

#include "driver_framework.h"

/**
 * Joystick driver version
 */
#define JOYSTICK_DRIVER_VERSION "1.0.0"

/**
 * Joystick IOCTL request codes
 */
#define JOYSTICK_IOCTL_GET_STATUS          _IO(IOCTL_BASE, 0x60)
#define JOYSTICK_IOCTL_GET_INFO            _IO(IOCTL_BASE, 0x61)
#define JOYSTICK_IOCTL_GET_STATE           _IO(IOCTL_BASE, 0x62)
#define JOYSTICK_IOCTL_SET_RUMBLE          _IO(IOCTL_BASE, 0x63)
#define JOYSTICK_IOCTL_SET_LED             _IO(IOCTL_BASE, 0x64)
#define JOYSTICK_IOCTL_SET_AUTOCENTER      _IO(IOCTL_BASE, 0x65)
#define JOYSTICK_IOCTL_GET_CAPABILITIES    _IO(IOCTL_BASE, 0x66)
#define JOYSTICK_IOCTL_CALIBRATE           _IO(IOCTL_BASE, 0x67)
#define JOYSTICK_IOCTL_GET_CALIBRATION     _IO(IOCTL_BASE, 0x68)
#define JOYSTICK_IOCTL_SET_DEADZONE        _IO(IOCTL_BASE, 0x69)
#define JOYSTICK_IOCTL_SET_SENSITIVITY     _IO(IOCTL_BASE, 0x6A)
#define JOYSTICK_IOCTL_SET_MAPPING         _IO(IOCTL_BASE, 0x6B)
#define JOYSTICK_IOCTL_GET_MAPPING         _IO(IOCTL_BASE, 0x6C)
#define JOYSTICK_IOCTL_GET_BATTERY         _IO(IOCTL_BASE, 0x6D)
#define JOYSTICK_IOCTL_SET_POWER_OFF       _IO(IOCTL_BASE, 0x6E)
#define JOYSTICK_IOCTL_WRITE_HID           _IO(IOCTL_BASE, 0x6F)

/**
 * Joystick connection types
 */
typedef enum {
    CONNECTION_TYPE_UNKNOWN = 0,
    CONNECTION_TYPE_USB,
    CONNECTION_TYPE_BLUETOOTH,
    CONNECTION_TYPE_WIRELESS_2_4GHZ,
    CONNECTION_TYPE_DONGLE,
    CONNECTION_TYPE_SERIAL,
    CONNECTION_TYPE_PARALLEL
} JoystickConnectionType;

/**
 * Joystick power states
 */
typedef enum {
    POWER_STATE_WIRED = 0,
    POWER_STATE_BATTERY,
    POWER_STATE_CHARGING,
    POWER_STATE_LOW_BATTERY,
    POWER_STATE_CRITICAL_BATTERY
} JoystickPowerState;

/**
 * Joystick button states
 */
typedef enum {
    BUTTON_STATE_RELEASED = 0,
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_HELD,
    BUTTON_STATE_LONG_PRESS
} JoystickButtonState;

/**
 * Joystick trigger types
 */
typedef enum {
    TRIGGER_TYPE_ANALOG = 0,
    TRIGGER_TYPE_DIGITAL,
    TRIGGER_TYPE_BOTH
} JoystickTriggerType;

/**
 * Joystick hat switch directions
 */
typedef enum {
    HAT_CENTER = 0,
    HAT_UP,
    HAT_UP_RIGHT,
    HAT_RIGHT,
    HAT_DOWN_RIGHT,
    HAT_DOWN,
    HAT_DOWN_LEFT,
    HAT_LEFT,
    HAT_UP_LEFT
} JoystickHatDirection;

/**
 * Joystick stick types
 */
typedef enum {
    STICK_TYPE_ANALOG = 0,
    STICK_TYPE_DIGITAL,
    STICK_TYPE_ACCELEROMETER,
    STICK_TYPE_GYRO,
    STICK_TYPE_TOUCHPAD
} JoystickStickType;

/**
 * Joystick axis mappings
 */
typedef enum {
    AXIS_LEFT_X = 0,
    AXIS_LEFT_Y,
    AXIS_RIGHT_X,
    AXIS_RIGHT_Y,
    AXIS_TRIGGER_LEFT,
    AXIS_TRIGGER_RIGHT,
    AXIS_ACCEL_X,
    AXIS_ACCEL_Y,
    AXIS_ACCEL_Z,
    AXIS_GYRO_X,
    AXIS_GYRO_Y,
    AXIS_GYRO_Z,
    AXIS_TILT_X,
    AXIS_TILT_Y,
    AXIS_MAX
} JoystickAxis;

/**
 * Joystick button mappings (standard gamepad layout)
 */
typedef enum {
    BUTTON_A = 0,
    BUTTON_B,
    BUTTON_X,
    BUTTON_Y,
    BUTTON_LB,
    BUTTON_RB,
    BUTTON_BACK,
    BUTTON_START,
    BUTTON_GUIDE,
    BUTTON_L3,      /* Left stick click */
    BUTTON_R3,      /* Right stick click */
    BUTTON_DPAD_UP,
    BUTTON_DPAD_DOWN,
    BUTTON_DPAD_LEFT,
    BUTTON_DPAD_RIGHT,
    BUTTON_MISC1,   /* Share button on modern controllers */
    BUTTON_TOUCHPAD,
    BUTTON_MAX
} JoystickButton;

/**
 * Joystick capabilities structure
 */
typedef struct {
    uint8_t id;
    char name[128];
    char manufacturer[64];
    char serial_number[64];
    JoystickConnectionType connection;
    
    /* Axes */
    uint8_t axis_count;
    uint8_t analog_axis_count;
    uint8_t digital_axis_count;
    JoystickStickType axis_types[16];
    int axis_invert[16];
    uint16_t axis_range_min[16];
    uint16_t axis_range_max[16];
    
    /* Buttons */
    uint8_t button_count;
    uint8_t analog_button_count;
    uint8_t digital_button_count;
    
    /* Triggers */
    uint8_t trigger_count;
    JoystickTriggerType trigger_type;
    
    /* Hats/DPads */
    uint8_t hat_count;
    uint8_t hat_switches;
    
    /* Features */
    int has_rumble;
    int has_led;
    int has_touchpad;
    int has_accelerometer;
    int has_gyro;
    int has_autocenter;
    int has_force_feedback;
    
    /* Touchpad */
    uint16_t touchpad_x_max;
    uint16_t touchpad_y_max;
    
    /* Trigger ranges */
    uint16_t trigger_min;
    uint16_t trigger_max;
    
    /* Deadzone and saturation */
    uint16_t deadzone_min;
    uint16_t deadzone_max;
    uint16_t saturation_min;
    uint16_t saturation_max;
} JoystickCapabilities;

/**
 * Joystick state structure
 */
typedef struct {
    uint8_t id;
    uint64_t timestamp;
    
    /* Axes (normalized -32768 to 32767) */
    int16_t axes[16];
    
    /* Buttons (0 = released, 1 = pressed) */
    uint8_t buttons[BUTTON_MAX];
    
    /* Analog buttons (0-255 or 0-1023) */
    uint8_t analog_buttons[BUTTON_MAX];
    
    /* Triggers (0-255) */
    uint8_t trigger_left;
    uint8_t trigger_right;
    
    /* Hats (0-7, 8 = center) */
    uint8_t hat_count;
    uint8_t hats[4];
    
    /* Touchpad */
    uint16_t touch_x;
    uint16_t touch_y;
    int touch_active;
    
    /* Motion sensors */
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
    
    /* Connection state */
    JoystickPowerState power_state;
    uint8_t battery_level;
    
    /* Device state */
    int is_connected;
    int is_wireless;
    int is_charging;
} JoystickState;

/**
 * Joystick calibration data
 */
typedef struct {
    uint8_t id;
    int calibrated;
    int16_t axis_offset[16];
    int16_t axis_min[16];
    int16_t axis_max[16];
    int16_t axis_deadzone[16];
    uint8_t button_threshold;
} JoystickCalibration;

/**
 * Joystick configuration
 */
typedef struct {
    uint8_t id;
    uint8_t deadzone;           /* Global deadzone percentage */
    uint8_t sensitivity;        /* Global sensitivity percentage */
    int invert_axes[16];        /* Per-axis invert */
    uint8_t trigger_deadzone;
    uint8_t trigger_sensitivity;
    int auto_center;
    int swap_sticks;
    int use_accelerometer;
    int use_gyro;
    uint8_t gyro_sensitivity;
} JoystickConfig;

/**
 * Rumble effects
 */
typedef enum {
    RUMBLE_NONE = 0,
    RUMBLE_CONSTANT,
    RUMBLE_RAMP,
    RUMBLE_SINE,
    RUMBLE_SQUARE,
    RUMBLE_TRIANGLE,
    RUMBLE_SAWTOOTH_UP,
    RUMBLE_SAWTOOTH_DOWN,
    RUMBLE_CUSTOM
} RumbleType;

/**
 * Rumble parameters
 */
typedef struct {
    RumbleType type;
    uint16_t duration;          /* Milliseconds */
    uint16_t start_delay;       /* Milliseconds */
    uint8_t weak_magnitude;     /* 0-255 */
    uint8_t strong_magnitude;   /* 0-255 */
    uint8_t ramp_start;         /* 0-255 */
    uint8_t ramp_end;           /* 0-255 */
    uint16_t frequency;         /* Hz (usually 40-200) */
} RumbleEffect;

/**
 * LED configuration
 */
typedef struct {
    uint8_t player_leds;        /* Bitmask for player indicator LEDs */
    uint8_t brightness;         /* LED brightness 0-255 */
    uint8_t pulse_speed;        /* Pulse speed 0-255 */
    int pulse_enabled;
} JoystickLEDConfig;

/**
 * Button mapping
 */
typedef struct {
    JoystickButton physical_button;
    uint8_t report_button;      /* Button value in HID report */
    uint8_t axis_mapping;       /* Mapped axis if button acts as axis */
    int invert_axis;
} JoystickButtonMapping;

/**
 * HID report descriptor info
 */
typedef struct {
    uint8_t report_id;
    uint8_t report_size;
    uint8_t report_count;
    uint8_t usage_page;
    uint16_t usage;
    uint32_t logical_min;
    uint32_t logical_max;
    uint32_t physical_min;
    uint32_t physical_max;
    uint8_t unit;
    uint8_t unit_exponent;
} HIDReportField;

/**
 * Extended HID report information
 */
typedef struct {
    uint8_t report_id;
    uint8_t report_type;        /* 1=Input, 2=Output, 3=Feature */
    uint16_t report_length;
    HIDReportField fields[32];
    uint8_t field_count;
} HIDReportInfo;

/**
 * Force feedback effect parameters
 */
typedef struct {
    uint16_t effect_type;
    uint16_t gain;
    uint16_t trigger_button;
    uint16_t directions;
    uint16_t duration;
    uint16_t period;
    uint16_t sample_period;
    int32_t constant_force[3];
    int32_t ramp_force_start[3];
    int32_t ramp_force_end[3];
    int32_t custom_force[32];
    uint16_t custom_force_count;
} ForceFeedbackEffect;

/**
 * Function prototypes
 */

/**
 * Initialize joystick driver
 */
int joystick_driver_init(void);

/**
 * Probe for joystick devices
 */
int joystick_driver_probe(void);

/**
 * Remove joystick device
 */
int joystick_driver_remove(uint32_t device_id);

/**
 * Read from joystick
 */
ssize_t joystick_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset);

/**
 * Write to joystick
 */
ssize_t joystick_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);

/**
 * Control joystick device
 */
int joystick_driver_ioctl(uint32_t device_id, uint32_t request, void* arg);

/**
 * Handle joystick interrupt
 */
int joystick_driver_interrupt(uint32_t device_id);

/**
 * Suspend joystick device
 */
int joystick_driver_suspend(uint32_t device_id);

/**
 * Resume joystick device
 */
int joystick_driver_resume(uint32_t device_id);

/**
 * Clean up joystick driver
 */
void joystick_driver_cleanup(void);

/**
 * Get joystick state
 */
int joystick_get_state(uint8_t id, JoystickState* state);

/**
 * Get joystick capabilities
 */
int joystick_get_capabilities(uint8_t id, JoystickCapabilities* caps);

/**
 * Set rumble effect
 */
int joystick_set_rumble(uint8_t id, RumbleEffect* effect);

/**
 * Set LED configuration
 */
int joystick_set_led(uint8_t id, JoystickLEDConfig* led);

/**
 * Set autocenter
 */
int joystick_set_autocenter(uint8_t id, uint8_t strength);

/**
 * Calibrate joystick
 */
int joystick_calibrate(uint8_t id);

/**
 * Get calibration data
 */
int joystick_get_calibration(uint8_t id, JoystickCalibration* calibration);

/**
 * Set deadzone
 */
int joystick_set_deadzone(uint8_t id, uint8_t deadzone_percent);

/**
 * Set sensitivity
 */
int joystick_set_sensitivity(uint8_t id, uint8_t sensitivity_percent);

/**
 * Set button mapping
 */
int joystick_set_mapping(uint8_t id, JoystickButtonMapping* mapping, int count);

/**
 * Get button mapping
 */
int joystick_get_mapping(uint8_t id, JoystickButtonMapping* mappings, int* count);

/**
 * Get battery status
 */
int joystick_get_battery(uint8_t id, uint8_t* level, JoystickPowerState* state);

/**
 * Power off controller
 */
int joystick_power_off(uint8_t id);

/**
 * Write raw HID report
 */
int joystick_write_hid(uint8_t id, uint8_t* report, uint8_t length);

/**
 * Read HID report descriptor
 */
int joystick_get_hid_report(uint8_t id, HIDReportInfo* report);

/**
 * Send force feedback effect
 */
int joystick_send_force_feedback(uint8_t id, ForceFeedbackEffect* effect);

/**
 * Stop force feedback
 */
int joystick_stop_force_feedback(uint8_t id);

/**
 * Poll joystick state
 */
int joystick_poll(uint8_t id);

/**
 * Enumerate joysticks
 */
int joystick_enumerate(uint8_t* ids, int max_count);

/**
 * Check if joystick is connected
 */
int joystick_is_connected(uint8_t id);

/**
 * Get joystick name
 */
const char* joystick_get_name(uint8_t id);

/**
 * Driver entry point
 */
int driver_entry(void);

/**
 * Driver exit point
 */
void driver_exit(void);

#endif /* LUMINA_JOYSTICK_DRIVER_H */
