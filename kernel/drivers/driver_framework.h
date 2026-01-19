/**
 * LuminaOS Kernel Driver Framework
 * 
 * This header file defines the common framework and interfaces for all
 * kernel drivers in the LuminaOS operating system. It provides base
 * structures, function prototypes, and macros for device driver development.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#ifndef LUMINA_DRIVER_FRAMEWORK_H
#define LUMINA_DRIVER_FRAMEWORK_H

#include "../include/stdint.h"
#include "../include/stdbool.h"
#include "../include/string.h"
#include "../include/stdlib.h"
#include "../include/stdio.h"
#include "../include/linked_list.h"
#include "pci.h"
#include "usb.h"
#include "acpi.h"

/**
 * Driver Status Enumeration
 * Represents the current state of a driver
 */
typedef enum {
    DRIVER_STATUS_UNLOADED = 0,
    DRIVER_STATUS_LOADING,
    DRIVER_STATUS_LOADED,
    DRIVER_STATUS_RUNNING,
    DRIVER_STATUS_ERROR,
    DRIVER_STATUS_SUSPENDED,
    DRIVER_STATUS_UNLOADING
} DriverStatus;

/**
 * Driver Type Enumeration
 * Identifies the category of a device driver
 */
typedef enum {
    DRIVER_TYPE_UNKNOWN = 0,
    DRIVER_TYPE_STORAGE,
    DRIVER_TYPE_NETWORK,
    DRIVER_TYPE_DISPLAY,
    DRIVER_TYPE_AUDIO,
    DRIVER_TYPE_INPUT,
    DRIVER_TYPE_USB,
    DRIVER_TYPE_BLUETOOTH,
    DRIVER_TYPE_WIFI,
    DRIVER_TYPE_PRINTER,
    DRIVER_TYPE_SCANNER,
    DRIVER_TYPE_JOYSTICK,
    DRIVER_TYPE_VIRTUAL,
    DRIVER_TYPE_FILESYSTEM,
    DRIVER_TYPE_POWER,
    DRIVER_TYPE_CLOCK,
    DRIVER_TYPE_I2C,
    DRIVER_TYPE_SPI,
    DRIVER_TYPE_UART
} DriverType;

/**
 * Device Class Enumeration
 * USB device class codes for classification
 */
typedef enum {
    DEVICE_CLASS_UNKNOWN = 0,
    DEVICE_CLASS_AUDIO = 1,
    DEVICE_CLASS_COMMUNICATION = 2,
    DEVICE_CLASS_HID = 3,
    DEVICE_CLASS_PHYSICAL = 5,
    DEVICE_CLASS_IMAGE = 6,
    DEVICE_CLASS_PRINTER = 7,
    DEVICE_CLASS_STORAGE = 8,
    DEVICE_CLASS_HUB = 9,
    DEVICE_CLASS_DATA = 10,
    DEVICE_CLASS_SMART_CARD = 11,
    DEVICE_CLASS_VIDEO = 14,
    DEVICE_CLASS_WEARABLE = 15,
    DEVICE_CLASS_MISCELLANEOUS = 239,
    DEVICE_CLASS_VENDOR_SPECIFIC = 255
} DeviceClass;

/**
 * Driver Operations Structure
 * Function pointers for driver operations
 */
typedef struct driver_ops {
    /**
     * Initialize the driver
     * Called when the driver is first loaded
     * @return 0 on success, negative error code on failure
     */
    int (*init)(void);
    
    /**
     * Probe for devices
     * Called to detect and initialize supported devices
     * @return Number of devices found, negative error code on failure
     */
    int (*probe)(void);
    
    /**
     * Remove a device
     * Called when a device is being removed or hot-unplugged
     * @param device_id The device to remove
     * @return 0 on success, negative error code on failure
     */
    int (*remove)(uint32_t device_id);
    
    /**
     * Read from device
     * Read data from the device
     * @param device_id The device to read from
     * @param buffer Buffer to store read data
     * @param count Number of bytes to read
     * @param offset Offset in device memory/register
     * @return Number of bytes read, negative error code on failure
     */
    ssize_t (*read)(uint32_t device_id, void* buffer, size_t count, uint64_t offset);
    
    /**
     * Write to device
     * Write data to the device
     * @param device_id The device to write to
     * @param buffer Buffer containing data to write
     * @param count Number of bytes to write
     * @param offset Offset in device memory/register
     * @return Number of bytes written, negative error code on failure
     */
    ssize_t (*write)(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);
    
    /**
     * Device control
     * Perform device-specific control operations
     * @param device_id The device to control
     * @param request Control request code
     * @param arg Argument for the control request
     * @return Result of the control operation
     */
    int (*ioctl)(uint32_t device_id, uint32_t request, void* arg);
    
    /**
     * Interrupt handler
     * Called when the device generates an interrupt
     * @param device_id The device that generated the interrupt
     * @return 0 if interrupt was handled, IRQ_HANDLED or IRQ_NONE
     */
    int (*interrupt)(uint32_t device_id);
    
    /**
     * Suspend the device
     * Prepare device for system suspend
     * @param device_id The device to suspend
     * @return 0 on success, negative error code on failure
     */
    int (*suspend)(uint32_t device_id);
    
    /**
     * Resume the device
     * Restore device after system resume
     * @param device_id The device to resume
     * @return 0 on success, negative error code on failure
     */
    int (*resume)(uint32_t device_id);
    
    /**
     * Cleanup driver resources
     * Called when driver is being unloaded
     */
    void (*cleanup)(void);
} DriverOperations;

/**
 * Device Information Structure
 * Contains information about a detected device
 */
typedef struct device_info {
    uint32_t device_id;
    DriverType type;
    char name[128];
    char vendor[64];
    char model[64];
    char serial_number[64];
    uint32_t bus_type;
    uint32_t bus_address;
    uint32_t interrupt_line;
    uint64_t memory_address;
    uint64_t memory_size;
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t revision;
    uint8_t device_class;
    void* driver_data;
    struct device_info* next;
} DeviceInfo;

/**
 * Driver Structure
 * Core driver structure containing metadata and operations
 */
typedef struct driver {
    char name[64];
    char version[16];
    char author[64];
    char description[256];
    DriverType type;
    DriverStatus status;
    DriverOperations ops;
    LinkedList* devices;
    uint32_t major_number;
    uint32_t minor_count;
    void* private_data;
    struct driver* next;
} Driver;

/**
 * Driver Entry Point
 * Function signature for driver initialization
 */
typedef int (*driver_entry_t)(Driver* driver);

/**
 * IO Control Request Codes
 * Standard IOCTL codes for device operations
 */
#define IOCTL_BASE 'D'
#define IOCTL_GET_STATUS        _IO(IOCTL_BASE, 0x01)
#define IOCTL_RESET_DEVICE      _IO(IOCTL_BASE, 0x02)
#define IOCTL_GET_INFO          _IO(IOCTL_BASE, 0x03)
#define IOCTL_SET_POWER         _IO(IOCTL_BASE, 0x04)
#define IOCTL_GET_CONFIG        _IO(IOCTL_BASE, 0x05)
#define IOCTL_SET_CONFIG        _IO(IOCTL_BASE, 0x06)
#define IOCTL_ENABLE_IRQ        _IO(IOCTL_BASE, 0x07)
#define IOCTL_DISABLE_IRQ       _IO(IOCTL_BASE, 0x08)
#define IOCTL_TEST_CONNECTION   _IO(IOCTL_BASE, 0x09)
#define IOCTL_FIRMWARE_UPDATE   _IO(IOCTL_BASE, 0x0A)
#define IOCTL_GET_STATISTICS    _IO(IOCTL_BASE, 0x0B)
#define IOCTL_CLEAR_STATISTICS  _IO(IOCTL_BASE, 0x0C)

/**
 * Driver Management Functions
 */

/**
 * Register a driver with the kernel
 * @param driver Pointer to the driver structure
 * @return 0 on success, negative error code on failure
 */
int driver_register(Driver* driver);

/**
 * Unregister a driver from the kernel
 * @param driver_name Name of the driver to unregister
 * @return 0 on success, negative error code on failure
 */
int driver_unregister(const char* driver_name);

/**
 * Find a driver by name
 * @param driver_name Name of the driver to find
 * @return Pointer to the driver, NULL if not found
 */
Driver* driver_find(const char* driver_name);

/**
 * Find a driver by type
 * @param type The driver type to search for
 * @return Pointer to the first matching driver, NULL if not found
 */
Driver* driver_find_by_type(DriverType type);

/**
 * Load a driver module
 * @param module_path Path to the driver module
 * @return 0 on success, negative error code on failure
 */
int driver_load_module(const char* module_path);

/**
 * Unload a driver module
 * @param driver_name Name of the driver to unload
 * @return 0 on success, negative error code on failure
 */
int driver_unload_module(const char* driver_name);

/**
 * Device Management Functions
 */

/**
 * Register a device with the kernel
 * @param device Pointer to the device information structure
 * @return 0 on success, negative error code on failure
 */
int device_register(DeviceInfo* device);

/**
 * Unregister a device from the kernel
 * @param device_id ID of the device to unregister
 * @return 0 on success, negative error code on failure
 */
int device_unregister(uint32_t device_id);

/**
 * Find a device by ID
 * @param device_id ID of the device to find
 * @return Pointer to the device information, NULL if not found
 */
DeviceInfo* device_find(uint32_t device_id);

/**
 * Find a device by name
 * @param device_name Name of the device to find
 * @return Pointer to the device information, NULL if not found
 */
DeviceInfo* device_find_by_name(const char* device_name);

/**
 * Get all devices of a specific type
 * @param type The device type to filter by
 * @return Linked list of matching devices
 */
LinkedList* device_find_by_type(DriverType type);

/**
 * Get the next device in the system
 * @param current Pointer to the current device
 * @return Pointer to the next device, NULL if no more devices
 */
DeviceInfo* device_get_next(DeviceInfo* current);

/**
 * Device Communication Functions
 */

/**
 * Read from a device
 * @param device_id ID of the device
 * @param buffer Buffer to store read data
 * @param count Number of bytes to read
 * @param offset Offset in device
 * @return Number of bytes read, negative error code on failure
 */
ssize_t device_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset);

/**
 * Write to a device
 * @param device_id ID of the device
 * @param buffer Buffer containing data to write
 * @param count Number of bytes to write
 * @param offset Offset in device
 * @return Number of bytes written, negative error code on failure
 */
ssize_t device_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);

/**
 * Control a device
 * @param device_id ID of the device
 * @param request Control request code
 * @param arg Argument for the control request
 * @return Result of the control operation
 */
int device_ioctl(uint32_t device_id, uint32_t request, void* arg);

/**
 * Memory Mapping Functions
 */

/**
 * Map device memory to kernel space
 * @param device_id ID of the device
 * @param offset Offset in device memory
 * @param size Size of the memory region to map
 * @return Pointer to the mapped memory, NULL on failure
 */
void* device_map_memory(uint32_t device_id, uint64_t offset, size_t size);

/**
 * Unmap device memory
 * @param address Address returned by device_map_memory
 * @param size Size of the mapped region
 * @return 0 on success, negative error code on failure
 */
int device_unmap_memory(void* address, size_t size);

/**
 * Interrupt Management Functions
 */

/**
 * Request an interrupt line for a device
 * @param device_id ID of the device
 * @param irq_line The IRQ line to request
 * @return 0 on success, negative error code on failure
 */
int device_request_irq(uint32_t device_id, uint32_t irq_line);

/**
 * Free an interrupt line
 * @param device_id ID of the device
 * @param irq_line The IRQ line to free
 * @return 0 on success, negative error code on failure
 */
int device_free_irq(uint32_t device_id, uint32_t irq_line);

/**
 * Enable interrupts for a device
 * @param device_id ID of the device
 * @return 0 on success, negative error code on failure
 */
int device_enable_irq(uint32_t device_id);

/**
 * Disable interrupts for a device
 * @param device_id ID of the device
 * @return 0 on success, negative error code on failure
 */
int device_disable_irq(uint32_t device_id);

/**
 * Driver Utility Functions
 */

/**
 * Allocate a new device ID
 * @return New device ID
 */
uint32_t device_allocate_id(void);

/**
 * Get driver version string
 * @return Pointer to the version string
 */
const char* driver_get_version(void);

/**
 * Get kernel version string
 * @return Pointer to the kernel version string
 */
const char* kernel_get_version(void);

/**
 * Sleep for specified milliseconds
 * @param milliseconds Number of milliseconds to sleep
 */
void driver_sleep_ms(uint32_t milliseconds);

/**
 * Get current tick count
 * @return Current tick count in milliseconds
 */
uint64_t driver_get_tick_count(void);

/**
 * Memory Allocation Functions
 */

/**
 * Allocate kernel memory for driver use
 * @param size Number of bytes to allocate
 * @return Pointer to allocated memory, NULL on failure
 */
void* driver_kmalloc(size_t size);

/**
 * Free kernel memory allocated by driver
 * @param ptr Pointer to memory to free
 */
void driver_kfree(void* ptr);

/**
 * Allocate zero-initialized kernel memory
 * @param nmemb Number of elements
 * @param size Size of each element
 * @return Pointer to allocated memory, NULL on failure
 */
void* driver_kzalloc(size_t nmemb, size_t size);

/**
 * Reallocate kernel memory
 * @param ptr Pointer to existing memory
 * @param new_size New size in bytes
 * @return Pointer to reallocated memory, NULL on failure
 */
void* driver_krealloc(void* ptr, size_t new_size);

/**
 * Debug and Logging Functions
 */

/**
 * Print debug message
 * @param format Format string
 * @param ... Variable arguments
 */
void driver_debug(const char* format, ...);

/**
 * Print informational message
 * @param format Format string
 * @param ... Variable arguments
 */
void driver_info(const char* format, ...);

/**
 * Print warning message
 * @param format Format string
 * @param ... Variable arguments
 */
void driver_warn(const char* format, ...);

/**
 * Print error message
 * @param format Format string
 * @param ... Variable arguments
 */
void driver_error(const char* format, ...);

/**
 * Hex dump for debugging
 * @param data Pointer to data to dump
 * @param length Number of bytes to dump
 */
void driver_hex_dump(const void* data, size_t length);

/**
 * Error Code Definitions
 */
#define DRIVER_ERROR_NONE         0
#define DRIVER_ERROR_NO_MEMORY    -1
#define DRIVER_ERROR_NOT_FOUND    -2
#define DRIVER_ERROR_ALREADY_EXISTS -3
#define DRIVER_ERROR_INVALID_PARAM -4
#define DRIVER_ERROR_IO           -5
#define DRIVER_ERROR_TIMEOUT      -6
#define DRIVER_ERROR_BUSY         -7
#define DRIVER_ERROR_PERMISSION   -8
#define DRIVER_ERROR_NOT_SUPPORTED -9
#define DRIVER_ERROR_DEVICE_ERROR -10
#define DRIVER_ERROR_INIT_FAILED  -11
#define DRIVER_ERROR_PROBE_FAILED -12

/**
 * Macro to define driver module information
 */
#define MODULE_INFO(_name, _version, _author, _description, _type) \
    static const char driver_module_name[] = _name; \
    static const char driver_module_version[] = _version; \
    static const char driver_module_author[] = _author; \
    static const char driver_module_description[] = _description; \
    static const DriverType driver_module_type = _type

/**
 * Macro to register driver with the kernel
 */
#define REGISTER_DRIVER(_ops) \
    driver_register_with_ops(driver_module_name, driver_module_version, \
                             driver_module_author, driver_module_description, \
                             driver_module_type, &_ops)

/**
 * Common timeout values in milliseconds
 */
#define TIMEOUT_IMMEDIATE    0
#define TIMEOUT_SHORT        100
#define TIMEOUT_NORMAL       1000
#define TIMEOUT_LONG         5000
#define TIMEOUT_EXTENDED     30000

/**
 * DMA alignment requirements
 */
#define DMA_ALIGNMENT        16
#define DMA_MAX_SIZE         (4 * 1024 * 1024)

/**
 * Device Power States
 */
typedef enum {
    POWER_STATE_D0 = 0,  /* Fully on */
    POWER_STATE_D1,      /* Low power state 1 */
    POWER_STATE_D2,      /* Low power state 2 */
    POWER_STATE_D3       /* Suspend/off */
} PowerState;

#endif /* LUMINA_DRIVER_FRAMEWORK_H */
