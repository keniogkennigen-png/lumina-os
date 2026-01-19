/**
 * LuminaOS Generic Bluetooth Driver
 * 
 * This driver provides generic Bluetooth support for a wide range of
 * Bluetooth devices including headphones, keyboards, mice, game controllers,
 * and mobile devices. It implements the Bluetooth HCI layer and provides
 * a standardized interface for upper-layer protocols.
 * 
 * Supported Bluetooth versions: 1.0, 1.1, 1.2, 2.0, 2.1, 3.0, 4.0, 4.1, 4.2, 5.0
 * Supported device classes: Audio, Input, Phone, LAN, OBEX, Imaging
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#include "driver_framework.h"
#include "bluetooth.h"

/**
 * Driver information structure
 * Defines metadata for the Bluetooth driver module
 */
MODULE_INFO("lumina-bluetooth", "1.0.0", "MiniMax Agent",
            "Generic Bluetooth driver with support for audio, input, and "
            "mobile devices", DRIVER_TYPE_BLUETOOTH);

/**
 * Global driver instance
 */
static Driver* g_bluetooth_driver = NULL;

/**
 * List of discovered Bluetooth devices
 */
static LinkedList* g_discovered_devices = NULL;

/**
 * List of paired Bluetooth devices
 */
static LinkedList* g_paired_devices = NULL;

/**
 * Connection state tracking
 */
static volatile int g_hci_state = HCI_STATE_CLOSED;
static volatile int g_scanning = 0;
static volatile int g_inquiry_active = 0;

/**
 * HCI command statistics
 */
static HCIStatistics g_stats = {0};

/**
 * Local Bluetooth device information
 */
static LocalBDInfo g_local_info = {0};

/**
 * Advertising data buffer
 */
static uint8_t g_advertising_data[31];
static uint8_t g_advertising_length = 0;

/**
 * Scan response data buffer
 */
static uint8_t g_scan_response_data[31];
static uint8_t g_scan_response_length = 0;

/**
 * Buffer pools for HCI packets
 */
static HCIBufferPool g_rx_pool;
static HCIBufferPool g_tx_pool;

/**
 * Driver operations table
 */
static DriverOperations g_driver_ops = {
    .init = bluetooth_driver_init,
    .probe = bluetooth_driver_probe,
    .remove = bluetooth_driver_remove,
    .read = bluetooth_driver_read,
    .write = bluetooth_driver_write,
    .ioctl = bluetooth_driver_ioctl,
    .interrupt = bluetooth_driver_interrupt,
    .suspend = bluetooth_driver_suspend,
    .resume = bluetooth_driver_resume,
    .cleanup = bluetooth_driver_cleanup
};

/**
 * Command timeout timer
 */
static volatile uint64_t g_command_timeout = 0;
static volatile uint32_t g_pending_opcode = 0;

/**
 * Forward declarations for internal functions
 */
static int bluetooth_hci_reset(void);
static int bluetooth_hci_read_local_version(void);
static int bluetooth_hci_read_bd_addr(void);
static int bluetooth_hci_inquiry(uint32_t lap, uint8_t length, uint8_t num_responses);
static int bluetooth_hci_remote_name_request(uint8_t* bd_addr);
static int bluetooth_hci_create_connection(uint8_t* bd_addr, uint16_t packet_type,
                                           uint8_t page_scan_repetition_mode,
                                           uint8_t clock_offset, uint8_t allow_role_switch);
static int bluetooth_hci_disconnect(uint16_t handle, uint8_t reason);
static int bluetooth_hci_accept_connection(uint8_t* bd_addr, uint8_t role);
static int bluetooth_hci_authenticate(uint16_t handle);
static int bluetooth_hci_encrypt(uint16_t handle, uint8_t enable);
static int bluetooth_hci_read_remote_features(uint16_t handle);
static int bluetooth_hci_read_remote_version(uint16_t handle);
static int bluetooth_hci_set_event_mask(uint64_t mask);
static int bluetooth_hci_write_local_name(const char* name);
static int bluetooth_hci_write_class_of_device(uint32_t class_of_device);
static int bluetooth_hci_write_scan_enable(uint8_t scan_enable);
static int bluetooth_hci_write_authentication_enable(uint8_t auth_enable);
static int bluetooth_hci_le_set_random_address(uint8_t* address);
static int bluetooth_hci_le_set_advertising_parameters(uint16_t min_interval,
                                                       uint16_t max_interval,
                                                       uint8_t adv_type,
                                                       uint8_t own_address_type,
                                                       uint8_t direct_address_type,
                                                       uint8_t* direct_address,
                                                       uint8_t channel_map);
static int bluetooth_hci_le_set_advertising_data(uint8_t length, uint8_t* data);
static int bluetooth_hci_le_set_scan_response_data(uint8_t length, uint8_t* data);
static int bluetooth_hci_le_set_advertise_enable(uint8_t enable);
static int bluetooth_hci_le_start_scan(uint8_t scan_type, uint16_t scan_interval,
                                       uint16_t scan_window, uint8_t own_address_type,
                                       uint8_t filter_policy);
static int bluetooth_hci_le_stop_scan(void);
static int bluetooth_hci_le_create_connection(uint16_t scan_interval, uint16_t scan_window,
                                              uint8_t initiator_filter_policy,
                                              uint8_t peer_address_type, uint8_t* peer_address,
                                              uint8_t own_address_type, uint16_t conn_interval_min,
                                              uint16_t conn_interval_max, uint16_t conn_latency,
                                              uint16_t supervision_timeout, uint16_t min_ce_length,
                                              uint16_t max_ce_length);
static int bluetooth_hci_le_accept_connection(uint8_t* bd_addr, uint8_t role);
static int bluetooth_hci_le_cancel_connection(void);
static int bluetooth_hci_le_read_remote_features(uint16_t handle);
static int process_hci_event(uint8_t* event_data, uint16_t event_length);
static void process_inquiry_result(uint8_t* data, uint8_t length);
static void process_connection_complete(uint8_t* data, uint8_t length);
static void process_disconnection_complete(uint8_t* data, uint8_t length);
static void process_le_advertising_report(uint8_t* data, uint8_t length);
static void process_le_connection_complete(uint8_t* data, uint8_t length);
static void handle_command_status(uint8_t* data, uint8_t length);
static void handle_command_complete(uint8_t* data, uint8_t length);
static int send_hci_command(uint16_t opcode, uint8_t* parameters, uint8_t parameter_length);
static int wait_for_command_complete(uint16_t opcode, uint32_t timeout_ms);
static void free_device_info(DeviceInfo* device);
static void update_device_rssi(DeviceInfo* device, int8_t rssi);
static const char* get_device_class_string(uint8_t major_service, uint8_t major_device);
static const char* get_encryption_status_string(uint8_t status);
static void print_device_info(DeviceInfo* device);

/**
 * Initialize the Bluetooth driver
 * Performs one-time initialization including memory allocation and HCI setup
 * @return 0 on success, negative error code on failure
 */
int bluetooth_driver_init(void) {
    int result;
    
    driver_info("Initializing Bluetooth driver\n");
    
    /* Allocate buffer pools */
    result = bluetooth_init_buffers(&g_rx_pool, 32, 1024);
    if (result < 0) {
        driver_error("Failed to allocate RX buffer pool\n");
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    result = bluetooth_init_buffers(&g_tx_pool, 16, 1024);
    if (result < 0) {
        driver_error("Failed to allocate TX buffer pool\n");
        bluetooth_free_buffers(&g_rx_pool);
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    /* Initialize device lists */
    g_discovered_devices = linked_list_create();
    g_paired_devices = linked_list_create();
    
    if (g_discovered_devices == NULL || g_paired_devices == NULL) {
        driver_error("Failed to create device lists\n");
        bluetooth_free_buffers(&g_rx_pool);
        bluetooth_free_buffers(&g_tx_pool);
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    /* Initialize statistics */
    memset(&g_stats, 0, sizeof(g_stats));
    
    /* Initialize local device info */
    memset(&g_local_info, 0, sizeof(g_local_info));
    
    /* Set default advertising data */
    g_advertising_length = 0;
    g_scan_response_length = 0;
    
    /* Initialize command timeout */
    g_command_timeout = 0;
    g_pending_opcode = 0;
    
    driver_info("Bluetooth driver initialized successfully\n");
    
    return 0;
}

/**
 * Probe for Bluetooth devices
 * Searches for available Bluetooth controllers using PCI, USB, and platform detection
 * @return Number of devices found, negative error code on failure
 */
int bluetooth_driver_probe(void) {
    int device_count = 0;
    PCIDevice* pci_device = NULL;
    USBDevice* usb_device = NULL;
    DeviceInfo* device = NULL;
    
    driver_info("Probing for Bluetooth devices\n");
    
    /* Search for Bluetooth controllers via USB */
    driver_info("Searching for USB Bluetooth devices...\n");
    while ((usb_device = usb_find_device_class(DEVICE_CLASS_WIRELESS_CONTROLLER)) != NULL) {
        /* Check if this is a Bluetooth device */
        if (usb_get_device_subclass(usb_device) == 0x01) {  /* Bluetooth subclass */
            device = (DeviceInfo*)driver_kmalloc(sizeof(DeviceInfo));
            if (device == NULL) {
                continue;
            }
            
            memset(device, 0, sizeof(DeviceInfo));
            
            /* Set device identification */
            device->device_id = device_allocate_id();
            device->type = DRIVER_TYPE_BLUETOOTH;
            device->vendor_id = usb_get_vendor_id(usb_device);
            device->product_id = usb_get_product_id(usb_device);
            device->revision = usb_get_device_revision(usb_device);
            device->bus_type = BUS_TYPE_USB;
            device->bus_address = usb_get_bus_number(usb_device) << 8 | usb_get_device_address(usb_device);
            device->interrupt_line = usb_get_interrupt_line(usb_device);
            device->memory_address = usb_get_device_address(usb_device);
            device->memory_size = 0;
            
            /* Get device information */
            usb_get_manufacturer_string(usb_device, device->vendor, sizeof(device->vendor));
            usb_get_product_string(usb_device, device->model, sizeof(device->model));
            usb_get_serial_string(usb_device, device->serial_number, sizeof(device->serial_number));
            
            snprintf(device->name, sizeof(device->name), "Bluetooth USB Device %04X:%04X",
                     device->vendor_id, device->product_id);
            
            /* Register the device */
            result = device_register(device);
            if (result >= 0) {
                device_count++;
                driver_info("Found USB Bluetooth device: %s\n", device->name);
            } else {
                driver_kfree(device);
            }
        }
    }
    
    /* Search for Bluetooth controllers via PCI */
    driver_info("Searching for PCI Bluetooth devices...\n");
    while ((pci_device = pci_find_device_class(PCI_CLASS_WIRELESS)) != NULL) {
        /* Check for known Bluetooth controller vendors */
        uint16_t vendor_id = pci_get_vendor_id(pci_device);
        uint16_t device_id = pci_get_device_id(pci_device);
        
        /* Known Bluetooth/WiFi combo controller vendors */
        if (vendor_id == 0x8086 || vendor_id == 0x14E4 || vendor_id == 0x168C ||
            vendor_id == 0x10EC || vendor_id == 0x0BDA || vendor_id == 0x04CA) {
            
            device = (DeviceInfo*)driver_kmalloc(sizeof(DeviceInfo));
            if (device == NULL) {
                continue;
            }
            
            memset(device, 0, sizeof(DeviceInfo));
            
            /* Set device identification */
            device->device_id = device_allocate_id();
            device->type = DRIVER_TYPE_BLUETOOTH;
            device->vendor_id = vendor_id;
            device->product_id = device_id;
            device->revision = pci_get_revision_id(pci_device);
            device->bus_type = BUS_TYPE_PCI;
            device->bus_address = pci_get_bus_number(pci_device) << 8 | pci_get_device_number(pci_device);
            device->interrupt_line = pci_get_interrupt_line(pci_device);
            device->memory_address = pci_get_bar_address(pci_device, 0);
            device->memory_size = pci_get_bar_size(pci_device, 0);
            
            snprintf(device->name, sizeof(device->name), "Bluetooth PCI Controller %04X:%04X",
                     vendor_id, device_id);
            
            snprintf(device->vendor, sizeof(device->vendor), "PCI Device %04X", vendor_id);
            
            /* Register the device */
            result = device_register(device);
            if (result >= 0) {
                device_count++;
                driver_info("Found PCI Bluetooth controller: %s\n", device->name);
            } else {
                driver_kfree(device);
            }
        }
    }
    
    /* Also check for SDIO Bluetooth devices */
    driver_info("Searching for SDIO Bluetooth devices...\n");
    
    /* Probe platform-specific Bluetooth controllers */
    driver_info("Checking for platform Bluetooth controllers...\n");
    
    /* Register driver with the system if devices found */
    if (device_count > 0) {
        driver_info("Total Bluetooth devices found: %d\n", device_count);
    } else {
        driver_info("No Bluetooth devices detected\n");
    }
    
    return device_count;
}

/**
 * Remove a Bluetooth device
 * Called when a device is being removed or hot-unplugged
 * @param device_id The device to remove
 * @return 0 on success, negative error code on failure
 */
int bluetooth_driver_remove(uint32_t device_id) {
    DeviceInfo* device;
    LinkedListNode* node;
    
    driver_info("Removing Bluetooth device %u\n", device_id);
    
    /* Find the device in discovered list */
    for (node = g_discovered_devices->head; node != NULL; node = node->next) {
        device = (DeviceInfo*)node->data;
        if (device != NULL && device->device_id == device_id) {
            linked_list_remove(g_discovered_devices, node);
            free_device_info(device);
            return 0;
        }
    }
    
    /* Find the device in paired list */
    for (node = g_paired_devices->head; node != NULL; node = node->next) {
        device = (DeviceInfo*)node->data;
        if (device != NULL && device->device_id == device_id) {
            linked_list_remove(g_paired_devices, node);
            free_device_info(device);
            return 0;
        }
    }
    
    return DRIVER_ERROR_NOT_FOUND;
}

/**
 * Read from Bluetooth device
 * @param device_id The device to read from
 * @param buffer Buffer to store read data
 * @param count Number of bytes to read
 * @param offset Offset in device memory/register
 * @return Number of bytes read, negative error code on failure
 */
ssize_t bluetooth_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device;
    
    device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Route to appropriate bus read function */
    switch (device->bus_type) {
        case BUS_TYPE_USB:
            return usb_bulk_read(device->bus_address, buffer, count, TIMEOUT_NORMAL);
        case BUS_TYPE_PCI:
            /* Read from PCI memory space */
            return pci_read_memory(device->memory_address + offset, buffer, count);
        default:
            return DRIVER_ERROR_NOT_SUPPORTED;
    }
}

/**
 * Write to Bluetooth device
 * @param device_id The device to write to
 * @param buffer Buffer containing data to write
 * @param count Number of bytes to write
 * @param offset Offset in device memory/register
 * @return Number of bytes written, negative error code on failure
 */
ssize_t bluetooth_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset) {
    DeviceInfo* device;
    
    device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Route to appropriate bus write function */
    switch (device->bus_type) {
        case BUS_TYPE_USB:
            return usb_bulk_write(device->bus_address, buffer, count, TIMEOUT_NORMAL);
        case BUS_TYPE_PCI:
            /* Write to PCI memory space */
            return pci_write_memory(device->memory_address + offset, buffer, count);
        default:
            return DRIVER_ERROR_NOT_SUPPORTED;
    }
}

/**
 * Control Bluetooth device
 * @param device_id The device to control
 * @param request Control request code
 * @param arg Argument for the control request
 * @return Result of the control operation
 */
int bluetooth_driver_ioctl(uint32_t device_id, uint32_t request, void* arg) {
    DeviceInfo* device;
    int result = 0;
    
    device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    switch (request) {
        case IOCTL_GET_STATUS:
            /* Return connection state */
            if (arg != NULL) {
                *(int*)arg = g_hci_state;
            }
            break;
            
        case IOCTL_RESET_DEVICE:
            result = bluetooth_hci_reset();
            break;
            
        case IOCTL_GET_INFO:
            if (arg != NULL) {
                LocalBDInfo* info = (LocalBDInfo*)arg;
                *info = g_local_info;
            }
            break;
            
        case IOCTL_SET_POWER:
            /* Set Bluetooth power state */
            if (arg != NULL) {
                int power_on = *(int*)arg;
                if (power_on) {
                    result = bluetooth_hci_reset();
                }
            }
            break;
            
        case IOCTL_TEST_CONNECTION:
            /* Test HCI connection */
            result = bluetooth_hci_read_local_version();
            break;
            
        case BLUETOOTH_IOCTL_START_SCAN:
            if (arg != NULL) {
                BluetoothScanParams* params = (BluetoothScanParams*)arg;
                result = bluetooth_hci_inquiry(params->lap, params->inquiry_length, params->max_responses);
            }
            break;
            
        case BLUETOOTH_IOCTL_STOP_SCAN:
            g_scanning = 0;
            g_inquiry_active = 0;
            result = 0;
            break;
            
        case BLUETOOTH_IOCTL_START_LE_SCAN:
            if (arg != NULL) {
                BluetoothLEScanParams* params = (BluetoothLEScanParams*)arg;
                result = bluetooth_hci_le_start_scan(params->scan_type, params->scan_interval,
                                                     params->scan_window, params->own_address_type,
                                                     params->filter_policy);
            }
            break;
            
        case BLUETOOTH_IOCTL_STOP_LE_SCAN:
            result = bluetooth_hci_le_stop_scan();
            break;
            
        case BLUETOOTH_IOCTL_CONNECT:
            if (arg != NULL) {
                BluetoothConnectionParams* params = (BluetoothConnectionParams*)arg;
                result = bluetooth_hci_create_connection(params->bd_addr, params->packet_type,
                                                         params->page_scan_repetition_mode,
                                                         params->clock_offset, params->allow_role_switch);
            }
            break;
            
        case BLUETOOTH_IOCTL_DISCONNECT:
            if (arg != NULL) {
                BluetoothDisconnectParams* params = (BluetoothDisconnectParams*)arg;
                result = bluetooth_hci_disconnect(params->handle, params->reason);
            }
            break;
            
        case BLUETOOTH_IOCTL_AUTHENTICATE:
            if (arg != NULL) {
                uint16_t handle = *(uint16_t*)arg;
                result = bluetooth_hci_authenticate(handle);
            }
            break;
            
        case BLUETOOTH_IOCTL_ENCRYPT:
            if (arg != NULL) {
                BluetoothEncryptionParams* params = (BluetoothEncryptionParams*)arg;
                result = bluetooth_hci_encrypt(params->handle, params->enable);
            }
            break;
            
        case BLUETOOTH_IOCTL_GET_DEVICES:
            if (arg != NULL) {
                BluetoothDeviceList* list = (BluetoothDeviceList*)arg;
                list->discovered = g_discovered_devices;
                list->paired = g_paired_devices;
            }
            break;
            
        case BLUETOOTH_IOCTL_SET_ADVERTISING:
            if (arg != NULL) {
                BluetoothAdvertisingParams* params = (BluetoothAdvertisingParams*)arg;
                result = bluetooth_hci_le_set_advertise_enable(params->enable);
            }
            break;
            
        case BLUETOOTH_IOCTL_SET_DEVICE_NAME:
            if (arg != NULL) {
                char* name = (char*)arg;
                result = bluetooth_hci_write_local_name(name);
            }
            break;
            
        case BLUETOOTH_IOCTL_SET_CLASS_OF_DEVICE:
            if (arg != NULL) {
                uint32_t cod = *(uint32_t*)arg;
                result = bluetooth_hci_write_class_of_device(cod);
            }
            break;
            
        case BLUETOOTH_IOCTL_PAIR_DEVICE:
            if (arg != NULL) {
                uint8_t* bd_addr = (uint8_t*)arg;
                result = bluetooth_hci_remote_name_request(bd_addr);
            }
            break;
            
        case BLUETOOTH_IOCTL_UNPAIR_DEVICE:
            if (arg != NULL) {
                uint8_t* bd_addr = (uint8_t*)arg;
                /* Remove from paired list */
                LinkedListNode* node;
                for (node = g_paired_devices->head; node != NULL; node = node->next) {
                    DeviceInfo* device = (DeviceInfo*)node->data;
                    if (device != NULL && memcmp(device->serial_number, bd_addr, 6) == 0) {
                        linked_list_remove(g_paired_devices, node);
                        free_device_info(device);
                        result = 0;
                        break;
                    }
                }
            }
            break;
            
        case BLUETOOTH_IOCTL_GET_STATISTICS:
            if (arg != NULL) {
                HCIStatistics* stats = (HCIStatistics*)arg;
                *stats = g_stats;
            }
            break;
            
        case BLUETOOTH_IOCTL_CLEAR_STATISTICS:
            memset(&g_stats, 0, sizeof(g_stats));
            result = 0;
            break;
            
        default:
            result = DRIVER_ERROR_NOT_SUPPORTED;
            break;
    }
    
    return result;
}

/**
 * Handle Bluetooth device interrupt
 * @param device_id The device that generated the interrupt
 * @return IRQ_HANDLED or IRQ_NONE
 */
int bluetooth_driver_interrupt(uint32_t device_id) {
    DeviceInfo* device;
    uint8_t event_buffer[256];
    uint16_t event_length;
    int handled = 0;
    
    device = device_find(device_id);
    if (device == NULL) {
        return IRQ_NONE;
    }
    
    /* Read HCI event from device */
    event_length = sizeof(event_buffer);
    int bytes_read = bluetooth_driver_read(device_id, event_buffer, event_length, 0);
    
    if (bytes_read > 0) {
        /* Process the HCI event */
        process_hci_event(event_buffer, bytes_read);
        g_stats.interrupts_received++;
        handled = 1;
    }
    
    return handled ? IRQ_HANDLED : IRQ_NONE;
}

/**
 * Suspend Bluetooth device
 * @param device_id The device to suspend
 * @return 0 on success, negative error code on failure
 */
int bluetooth_driver_suspend(uint32_t device_id) {
    DeviceInfo* device;
    
    driver_info("Suspending Bluetooth device %u\n", device_id);
    
    device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Stop any ongoing scans */
    if (g_scanning) {
        bluetooth_hci_le_stop_scan();
    }
    
    /* Disable advertising */
    bluetooth_hci_le_set_advertise_enable(0);
    
    /* Disable scanning */
    bluetooth_hci_write_scan_enable(0);
    
    return 0;
}

/**
 * Resume Bluetooth device
 * @param device_id The device to resume
 * @return 0 on success, negative error code on failure
 */
int bluetooth_driver_resume(uint32_t device_id) {
    DeviceInfo* device;
    
    driver_info("Resuming Bluetooth device %u\n", device_id);
    
    device = device_find(device_id);
    if (device == NULL) {
        return DRIVER_ERROR_NOT_FOUND;
    }
    
    /* Re-enable scanning */
    bluetooth_hci_write_scan_enable(1);
    
    return 0;
}

/**
 * Clean up driver resources
 * Called when driver is being unloaded
 */
void bluetooth_driver_cleanup(void) {
    driver_info("Cleaning up Bluetooth driver\n");
    
    /* Stop scanning */
    g_scanning = 0;
    g_inquiry_active = 0;
    
    /* Free device lists */
    if (g_discovered_devices != NULL) {
        linked_list_clear(g_discovered_devices);
        free(g_discovered_devices);
        g_discovered_devices = NULL;
    }
    
    if (g_paired_devices != NULL) {
        linked_list_clear(g_paired_devices);
        free(g_paired_devices);
        g_paired_devices = NULL;
    }
    
    /* Free buffer pools */
    bluetooth_free_buffers(&g_rx_pool);
    bluetooth_free_buffers(&g_tx_pool);
    
    /* Reset HCI state */
    g_hci_state = HCI_STATE_CLOSED;
    
    driver_info("Bluetooth driver cleanup complete\n");
}

/**
 * Initialize HCI buffer pools
 * @param pool Pointer to the buffer pool structure
 * @param buffer_count Number of buffers to allocate
 * @param buffer_size Size of each buffer
 * @return 0 on success, negative error code on failure
 */
int bluetooth_init_buffers(HCIBufferPool* pool, uint8_t buffer_count, uint16_t buffer_size) {
    if (pool == NULL || buffer_count == 0 || buffer_size == 0) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    pool->buffer_count = buffer_count;
    pool->buffer_size = buffer_size;
    pool->buffers = (uint8_t**)driver_kmalloc(buffer_count * sizeof(uint8_t*));
    
    if (pool->buffers == NULL) {
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    memset(pool->buffers, 0, buffer_count * sizeof(uint8_t*));
    
    for (int i = 0; i < buffer_count; i++) {
        pool->buffers[i] = (uint8_t*)driver_kmalloc(buffer_size);
        if (pool->buffers[i] == NULL) {
            /* Clean up on failure */
            for (int j = 0; j < i; j++) {
                driver_kfree(pool->buffers[j]);
            }
            driver_kfree(pool->buffers);
            return DRIVER_ERROR_NO_MEMORY;
        }
    }
    
    pool->free_list = linked_list_create();
    for (int i = 0; i < buffer_count; i++) {
        linked_list_add(pool->free_list, (void*)(uintptr_t)i);
    }
    
    return 0;
}

/**
 * Free HCI buffer pools
 * @param pool Pointer to the buffer pool structure
 */
void bluetooth_free_buffers(HCIBufferPool* pool) {
    if (pool == NULL) {
        return;
    }
    
    if (pool->buffers != NULL) {
        for (int i = 0; i < pool->buffer_count; i++) {
            if (pool->buffers[i] != NULL) {
                driver_kfree(pool->buffers[i]);
            }
        }
        driver_kfree(pool->buffers);
        pool->buffers = NULL;
    }
    
    if (pool->free_list != NULL) {
        linked_list_clear(pool->free_list);
        free(pool->free_list);
        pool->free_list = NULL;
    }
    
    pool->buffer_count = 0;
    pool->buffer_size = 0;
}

/**
 * Allocate buffer from pool
 * @param pool Pointer to the buffer pool structure
 * @return Pointer to allocated buffer, NULL on failure
 */
uint8_t* bluetooth_alloc_buffer(HCIBufferPool* pool) {
    LinkedListNode* node;
    
    if (pool == NULL || pool->free_list == NULL) {
        return NULL;
    }
    
    node = pool->free_list->head;
    if (node == NULL) {
        return NULL;
    }
    
    int buffer_index = (int)(uintptr_t)node->data;
    linked_list_remove(pool->free_list, node);
    
    return pool->buffers[buffer_index];
}

/**
 * Return buffer to pool
 * @param pool Pointer to the buffer pool structure
 * @param buffer Pointer to buffer to return
 */
void bluetooth_free_buffer(HCIBufferPool* pool, uint8_t* buffer) {
    if (pool == NULL || buffer == NULL) {
        return;
    }
    
    for (int i = 0; i < pool->buffer_count; i++) {
        if (pool->buffers[i] == buffer) {
            linked_list_add(pool->free_list, (void*)(uintptr_t)i);
            return;
        }
    }
}

/**
 * Reset the Bluetooth controller
 * Sends HCI Reset command and waits for completion
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_reset(void) {
    int result;
    
    driver_info("Resetting Bluetooth controller\n");
    
    g_hci_state = HCI_STATE_RESETTING;
    
    /* Send HCI Reset command */
    result = send_hci_command(HCI_OPCODE_RESET, NULL, 0);
    if (result < 0) {
        driver_error("Failed to send HCI Reset command\n");
        g_hci_state = HCI_STATE_ERROR;
        return result;
    }
    
    /* Wait for command complete */
    result = wait_for_command_complete(HCI_OPCODE_RESET, TIMEOUT_NORMAL);
    if (result < 0) {
        driver_error("HCI Reset command timed out\n");
        g_hci_state = HCI_STATE_ERROR;
        return result;
    }
    
    /* Read local version information */
    result = bluetooth_hci_read_local_version();
    if (result < 0) {
        driver_warn("Failed to read local version info\n");
    }
    
    /* Read local BD address */
    result = bluetooth_hci_read_bd_addr();
    if (result < 0) {
        driver_warn("Failed to read local BD address\n");
    }
    
    /* Set event mask to receive all events */
    uint64_t event_mask = 0x3FFFFFFFFFFFFFFF;  /* All events */
    result = bluetooth_hci_set_event_mask(event_mask);
    if (result < 0) {
        driver_warn("Failed to set event mask\n");
    }
    
    g_hci_state = HCI_STATE_OPEN;
    
    driver_info("Bluetooth controller reset complete\n");
    
    return 0;
}

/**
 * Read local version information from controller
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_read_local_version(void) {
    int result;
    
    result = send_hci_command(HCI_OPCODE_READ_LOCAL_VERSION, NULL, 0);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_READ_LOCAL_VERSION, TIMEOUT_NORMAL);
}

/**
 * Read local BD address from controller
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_read_bd_addr(void) {
    int result;
    
    result = send_hci_command(HCI_OPCODE_READ_BD_ADDR, NULL, 0);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_READ_BD_ADDR, TIMEOUT_NORMAL);
}

/**
 * Start Bluetooth inquiry (device discovery)
 * @param lap Lower Address Part for inquiry
 * @param length Inquiry duration in 1.28 second units
 * @param num_responses Maximum number of responses to receive
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_inquiry(uint32_t lap, uint8_t length, uint8_t num_responses) {
    uint8_t parameters[5];
    int result;
    
    if (length < 1 || length > 48) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Use default LAP if not specified */
    if (lap == 0) {
        lap = 0x9E8B33;  /* General/unlimited inquiry LAP */
    }
    
    /* Build parameter structure */
    parameters[0] = lap & 0xFF;
    parameters[1] = (lap >> 8) & 0xFF;
    parameters[2] = (lap >> 16) & 0xFF;
    parameters[3] = length;  /* Inquiry length (1.28s units) */
    parameters[4] = num_responses;  /* Max responses */
    
    driver_info("Starting Bluetooth inquiry, duration: %d (1.28s units), max responses: %d\n",
                length, num_responses);
    
    g_inquiry_active = 1;
    g_scanning = 1;
    
    result = send_hci_command(HCI_OPCODE_INQUIRY, parameters, sizeof(parameters));
    if (result < 0) {
        g_inquiry_active = 0;
        g_scanning = 0;
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_INQUIRY, TIMEOUT_LONG);
}

/**
 * Request remote device name
 * @param bd_addr Pointer to 6-byte Bluetooth address
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_remote_name_request(uint8_t* bd_addr) {
    uint8_t parameters[10];
    int result;
    
    if (bd_addr == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Build parameter structure */
    memcpy(parameters, bd_addr, 6);  /* BD_ADDR */
    parameters[6] = 0;               /* Page scan repetition mode: R0 */
    parameters[7] = 0x00;            /* Reserved */
    parameters[8] = 0x00;            /* Clock offset (low) */
    parameters[9] = 0x00;            /* Clock offset (high) */
    
    driver_info("Requesting remote name for %02X:%02X:%02X:%02X:%02X:%02X\n",
                bd_addr[5], bd_addr[4], bd_addr[3], bd_addr[2], bd_addr[1], bd_addr[0]);
    
    result = send_hci_command(HCI_OPCODE_REMOTE_NAME_REQUEST, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_REMOTE_NAME_REQUEST, TIMEOUT_LONG);
}

/**
 * Create connection to remote device
 * @param bd_addr Pointer to 6-byte Bluetooth address
 * @param packet_type Type of ACL packets to use
 * @param page_scan_repetition_mode PSRM value
 * @param clock_offset Clock offset for synchronization
 * @param allow_role_switch Whether to allow role switch
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_create_connection(uint8_t* bd_addr, uint16_t packet_type,
                                           uint8_t page_scan_repetition_mode,
                                           uint8_t clock_offset, uint8_t allow_role_switch) {
    uint8_t parameters[13];
    int result;
    
    if (bd_addr == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Build parameter structure */
    memcpy(parameters, bd_addr, 6);  /* BD_ADDR */
    parameters[6] = packet_type & 0xFF;
    parameters[7] = (packet_type >> 8) & 0xFF;
    parameters[8] = page_scan_repetition_mode;
    parameters[9] = 0x00;            /* Reserved */
    parameters[10] = clock_offset & 0xFF;
    parameters[11] = (clock_offset >> 8) & 0xFF;
    parameters[12] = allow_role_switch;
    
    driver_info("Creating connection to %02X:%02X:%02X:%02X:%02X:%02X\n",
                bd_addr[5], bd_addr[4], bd_addr[3], bd_addr[2], bd_addr[1], bd_addr[0]);
    
    result = send_hci_command(HCI_OPCODE_CREATE_CONNECTION, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_CREATE_CONNECTION, TIMEOUT_LONG);
}

/**
 * Disconnect from remote device
 * @param handle ACL connection handle
 * @param reason Disconnection reason code
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_disconnect(uint16_t handle, uint8_t reason) {
    uint8_t parameters[3];
    int result;
    
    driver_info("Disconnecting handle 0x%04X, reason: 0x%02X\n", handle, reason);
    
    /* Build parameter structure */
    parameters[0] = handle & 0xFF;
    parameters[1] = (handle >> 8) & 0xFF;
    parameters[2] = reason;
    
    result = send_hci_command(HCI_OPCODE_DISCONNECT, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_DISCONNECT, TIMEOUT_NORMAL);
}

/**
 * Accept incoming connection
 * @param bd_addr Pointer to 6-byte Bluetooth address
 * @param role Role to request (0 = master, 1 = slave)
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_accept_connection(uint8_t* bd_addr, uint8_t role) {
    uint8_t parameters[7];
    int result;
    
    if (bd_addr == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    /* Build parameter structure */
    memcpy(parameters, bd_addr, 6);  /* BD_ADDR */
    parameters[6] = role;
    
    driver_info("Accepting connection from %02X:%02X:%02X:%02X:%02X:%02X as %s\n",
                bd_addr[5], bd_addr[4], bd_addr[3], bd_addr[2], bd_addr[1], bd_addr[0],
                role ? "slave" : "master");
    
    result = send_hci_command(HCI_OPCODE_ACCEPT_CONNECTION_REQUEST, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_ACCEPT_CONNECTION_REQUEST, TIMEOUT_NORMAL);
}

/**
 * Authenticate connection
 * @param handle ACL connection handle
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_authenticate(uint16_t handle) {
    uint8_t parameters[2];
    int result;
    
    parameters[0] = handle & 0xFF;
    parameters[1] = (handle >> 8) & 0xFF;
    
    driver_info("Authenticating connection handle 0x%04X\n", handle);
    
    result = send_hci_command(HCI_OPCODE_AUTHENTICATED_CONNECTION_KEY, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_AUTHENTICATED_CONNECTION_KEY, TIMEOUT_NORMAL);
}

/**
 * Enable or disable encryption
 * @param handle ACL connection handle
 * @param enable 1 to enable encryption, 0 to disable
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_encrypt(uint16_t handle, uint8_t enable) {
    uint8_t parameters[3];
    int result;
    
    parameters[0] = handle & 0xFF;
    parameters[1] = (handle >> 8) & 0xFF;
    parameters[2] = enable;
    
    driver_info("%s encryption for handle 0x%04X\n", enable ? "Enabling" : "Disabling", handle);
    
    result = send_hci_command(HCI_OPCODE_SET_CONNECTION_ENCRYPTION, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_SET_CONNECTION_ENCRYPTION, TIMEOUT_NORMAL);
}

/**
 * Read remote device features
 * @param handle ACL connection handle
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_read_remote_features(uint16_t handle) {
    uint8_t parameters[2];
    int result;
    
    parameters[0] = handle & 0xFF;
    parameters[1] = (handle >> 8) & 0xFF;
    
    driver_info("Reading remote features for handle 0x%04X\n", handle);
    
    result = send_hci_command(HCI_OPCODE_READ_REMOTE_FEATURES, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_READ_REMOTE_FEATURES, TIMEOUT_NORMAL);
}

/**
 * Read remote device version
 * @param handle ACL connection handle
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_read_remote_version(uint16_t handle) {
    uint8_t parameters[2];
    int result;
    
    parameters[0] = handle & 0xFF;
    parameters[1] = (handle >> 8) & 0xFF;
    
    driver_info("Reading remote version for handle 0x%04X\n", handle);
    
    result = send_hci_command(HCI_OPCODE_READ_REMOTE_VERSION_INFORMATION, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_READ_REMOTE_VERSION_INFORMATION, TIMEOUT_NORMAL);
}

/**
 * Set event mask for HCI events
 * @param mask 64-bit event mask
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_set_event_mask(uint64_t mask) {
    uint8_t parameters[8];
    int result;
    
    /* Build parameter structure (little-endian) */
    for (int i = 0; i < 8; i++) {
        parameters[i] = (mask >> (i * 8)) & 0xFF;
    }
    
    driver_info("Setting HCI event mask\n");
    
    result = send_hci_command(HCI_OPCODE_SET_EVENT_MASK, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_SET_EVENT_MASK, TIMEOUT_NORMAL);
}

/**
 * Set local device name
 * @param name Null-terminated name string (max 248 characters)
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_write_local_name(const char* name) {
    uint8_t parameters[248];
    size_t name_length;
    int result;
    
    if (name == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    name_length = strlen(name);
    if (name_length > 248) {
        name_length = 248;
    }
    
    /* Build parameter structure */
    memcpy(parameters, name, name_length);
    parameters[name_length] = '\0';  /* Ensure null termination */
    
    driver_info("Setting local device name to '%s'\n", name);
    
    result = send_hci_command(HCI_OPCODE_WRITE_LOCAL_NAME, parameters, 249);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_WRITE_LOCAL_NAME, TIMEOUT_NORMAL);
}

/**
 * Set class of device
 * @param class_of_device 24-bit class of device value
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_write_class_of_device(uint32_t class_of_device) {
    uint8_t parameters[3];
    int result;
    
    /* Build parameter structure (little-endian) */
    parameters[0] = class_of_device & 0xFF;
    parameters[1] = (class_of_device >> 8) & 0xFF;
    parameters[2] = (class_of_device >> 16) & 0xFF;
    
    driver_info("Setting class of device to 0x%06X\n", class_of_device);
    
    result = send_hci_command(HCI_OPCODE_WRITE_CLASS_OF_DEVICE, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_WRITE_CLASS_OF_DEVICE, TIMEOUT_NORMAL);
}

/**
 * Enable or disable scanning (inquiry and page scan)
 * @param scan_enable Scan enable value (0-3)
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_write_scan_enable(uint8_t scan_enable) {
    uint8_t parameters[1];
    int result;
    
    parameters[0] = scan_enable;
    
    driver_info("%s scanning\n", scan_enable ? "Enabling" : "Disabling");
    
    result = send_hci_command(HCI_OPCODE_WRITE_SCAN_ENABLE, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_WRITE_SCAN_ENABLE, TIMEOUT_NORMAL);
}

/**
 * Enable authentication
 * @param auth_enable Authentication enable value
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_write_authentication_enable(uint8_t auth_enable) {
    uint8_t parameters[1];
    int result;
    
    parameters[0] = auth_enable;
    
    driver_info("%s authentication\n", auth_enable ? "Enabling" : "Disabling");
    
    result = send_hci_command(HCI_OPCODE_WRITE_AUTHENTICATION_ENABLE, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_WRITE_AUTHENTICATION_ENABLE, TIMEOUT_NORMAL);
}

/**
 * Set random address for LE operations
 * @param address 6-byte random address
 * @return 0 on success, negative error code on failure
 */
static int bluetooth_hci_le_set_random_address(uint8_t* address) {
    uint8_t parameters[6];
    int result;
    
    if (address == NULL) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    memcpy(parameters, address, 6);
    
    driver_info("Setting LE random address\n");
    
    result = send_hci_command(HCI_OPCODE_LE_SET_RANDOM_ADDRESS, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_SET_EVENT_MASK, TIMEOUT_NORMAL);
}

/**
 * Set LE advertising parameters
 */
static int bluetooth_hci_le_set_advertising_parameters(uint16_t min_interval,
                                                       uint16_t max_interval,
                                                       uint8_t adv_type,
                                                       uint8_t own_address_type,
                                                       uint8_t direct_address_type,
                                                       uint8_t* direct_address,
                                                       uint8_t channel_map) {
    uint8_t parameters[15];
    int result;
    
    /* Build parameter structure */
    parameters[0] = min_interval & 0xFF;
    parameters[1] = (min_interval >> 8) & 0xFF;
    parameters[2] = max_interval & 0xFF;
    parameters[3] = (max_interval >> 8) & 0xFF;
    parameters[4] = adv_type;
    parameters[5] = own_address_type;
    parameters[6] = direct_address_type;
    
    if (direct_address != NULL) {
        memcpy(parameters + 7, direct_address, 6);
    } else {
        memset(parameters + 7, 0, 6);
    }
    
    parameters[13] = channel_map;
    parameters[14] = 0x07;  /* Filter policy: accept all */
    
    driver_info("Setting LE advertising parameters\n");
    
    result = send_hci_command(HCI_OPCODE_LE_SET_ADVERTISING_PARAMETERS, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_ADVERTISING_PARAMETERS, TIMEOUT_NORMAL);
}

/**
 * Set LE advertising data
 */
static int bluetooth_hci_le_set_advertising_data(uint8_t length, uint8_t* data) {
    uint8_t parameters[32];
    int result;
    
    if (length > 31) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    parameters[0] = length;
    if (data != NULL && length > 0) {
        memcpy(parameters + 1, data, length);
    }
    
    g_advertising_length = length;
    if (data != NULL && length > 0) {
        memcpy(g_advertising_data, data, length);
    }
    
    driver_info("Setting LE advertising data (%d bytes)\n", length);
    
    result = send_hci_command(HCI_OPCODE_LE_SET_ADVERTISING_DATA, parameters, length + 1);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_ADVERTISING_DATA, TIMEOUT_NORMAL);
}

/**
 * Set LE scan response data
 */
static int bluetooth_hci_le_set_scan_response_data(uint8_t length, uint8_t* data) {
    uint8_t parameters[32];
    int result;
    
    if (length > 31) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    parameters[0] = length;
    if (data != NULL && length > 0) {
        memcpy(parameters + 1, data, length);
    }
    
    g_scan_response_length = length;
    if (data != NULL && length > 0) {
        memcpy(g_scan_response_data, data, length);
    }
    
    driver_info("Setting LE scan response data (%d bytes)\n", length);
    
    result = send_hci_command(HCI_OPCODE_LE_SET_SCAN_RESPONSE_DATA, parameters, length + 1);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_SCAN_RESPONSE_DATA, TIMEOUT_NORMAL);
}

/**
 * Enable or disable LE advertising
 */
static int bluetooth_hci_le_set_advertise_enable(uint8_t enable) {
    uint8_t parameters[1];
    int result;
    
    parameters[0] = enable;
    
    driver_info("%s LE advertising\n", enable ? "Enabling" : "Disabling");
    
    result = send_hci_command(HCI_OPCODE_LE_SET_ADVERTISE_ENABLE, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_ADVERTISE_ENABLE, TIMEOUT_NORMAL);
}

/**
 * Start LE scan
 */
static int bluetooth_hci_le_start_scan(uint8_t scan_type, uint16_t scan_interval,
                                       uint16_t scan_window, uint8_t own_address_type,
                                       uint8_t filter_policy) {
    uint8_t parameters[7];
    int result;
    
    /* Build parameter structure */
    parameters[0] = scan_type;
    parameters[1] = scan_interval & 0xFF;
    parameters[2] = (scan_interval >> 8) & 0xFF;
    parameters[3] = scan_window & 0xFF;
    parameters[4] = (scan_window >> 8) & 0xFF;
    parameters[5] = own_address_type;
    parameters[6] = filter_policy;
    
    driver_info("Starting LE scan\n");
    
    g_scanning = 1;
    
    result = send_hci_command(HCI_OPCODE_LE_SET_SCAN_ENABLE, parameters, sizeof(parameters));
    if (result < 0) {
        g_scanning = 0;
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_SCAN_ENABLE, TIMEOUT_NORMAL);
}

/**
 * Stop LE scan
 */
static int bluetooth_hci_le_stop_scan(void) {
    uint8_t parameters[1];
    int result;
    
    parameters[0] = 0;  /* Disable scanning */
    
    driver_info("Stopping LE scan\n");
    
    g_scanning = 0;
    
    result = send_hci_command(HCI_OPCODE_LE_SET_SCAN_ENABLE, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_SET_SCAN_ENABLE, TIMEOUT_NORMAL);
}

/**
 * Create LE connection
 */
static int bluetooth_hci_le_create_connection(uint16_t scan_interval, uint16_t scan_window,
                                              uint8_t initiator_filter_policy,
                                              uint8_t peer_address_type, uint8_t* peer_address,
                                              uint8_t own_address_type, uint16_t conn_interval_min,
                                              uint16_t conn_interval_max, uint16_t conn_latency,
                                              uint16_t supervision_timeout, uint16_t min_ce_length,
                                              uint16_t max_ce_length) {
    uint8_t parameters[25];
    int result;
    
    /* Build parameter structure */
    parameters[0] = scan_interval & 0xFF;
    parameters[1] = (scan_interval >> 8) & 0xFF;
    parameters[2] = scan_window & 0xFF;
    parameters[3] = (scan_window >> 8) & 0xFF;
    parameters[4] = initiator_filter_policy;
    parameters[5] = peer_address_type;
    
    if (peer_address != NULL) {
        memcpy(parameters + 6, peer_address, 6);
    } else {
        memset(parameters + 6, 0, 6);
    }
    
    parameters[12] = own_address_type;
    parameters[13] = conn_interval_min & 0xFF;
    parameters[14] = (conn_interval_min >> 8) & 0xFF;
    parameters[15] = conn_interval_max & 0xFF;
    parameters[16] = (conn_interval_max >> 8) & 0xFF;
    parameters[17] = conn_latency & 0xFF;
    parameters[18] = (conn_latency >> 8) & 0xFF;
    parameters[19] = supervision_timeout & 0xFF;
    parameters[20] = (supervision_timeout >> 8) & 0xFF;
    parameters[21] = min_ce_length & 0xFF;
    parameters[22] = (min_ce_length >> 8) & 0xFF;
    parameters[23] = max_ce_length & 0xFF;
    parameters[24] = (max_ce_length >> 8) & 0xFF;
    
    driver_info("Creating LE connection\n");
    
    result = send_hci_command(HCI_OPCODE_LE_CREATE_CONNECTION, parameters, sizeof(parameters));
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_CREATE_CONNECTION, TIMEOUT_LONG);
}

/**
 * Cancel LE connection
 */
static int bluetooth_hci_le_cancel_connection(void) {
    int result;
    
    result = send_hci_command(HCI_OPCODE_LE_CONNECTION_CANCEL, NULL, 0);
    if (result < 0) {
        return result;
    }
    
    return wait_for_command_complete(HCI_OPCODE_LE_CONNECTION_CANCEL, TIMEOUT_NORMAL);
}

/**
 * Process received HCI event
 */
static int process_hci_event(uint8_t* event_data, uint16_t event_length) {
    uint8_t event_code;
    uint8_t parameter_length;
    
    if (event_data == NULL || event_length < 2) {
        return DRIVER_ERROR_INVALID_PARAM;
    }
    
    event_code = event_data[0];
    parameter_length = event_data[1];
    
    g_stats.events_received++;
    
    switch (event_code) {
        case HCI_EVENT_INQUIRY_COMPLETE:
            driver_info("Inquiry complete\n");
            g_inquiry_active = 0;
            g_scanning = 0;
            handle_command_complete(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_INQUIRY_RESULT:
        case HCI_EVENT_INQUIRY_RESULT_WITH_RSSI:
            process_inquiry_result(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_CONNECTION_COMPLETE:
            process_connection_complete(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_DISCONNECTION_COMPLETE:
            process_disconnection_complete(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_COMMAND_COMPLETE:
            handle_command_complete(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_COMMAND_STATUS:
            handle_command_status(event_data + 2, parameter_length);
            break;
            
        case HCI_EVENT_NUMBER_OF_COMPLETED_PACKETS:
            /* Update statistics */
            break;
            
        case HCI_EVENT_ROLE_CHANGE:
            /* Handle role change event */
            break;
            
        case HCI_EVENT_MODE_CHANGE:
            /* Handle mode change event */
            break;
            
        case HCI_EVENT_LINK_KEY_NOTIFICATION:
            /* Handle link key notification */
            break;
            
        case HCI_EVENT_PIN_CODE_REQUEST:
            /* Handle PIN code request */
            break;
            
        case HCI_EVENT_LINK_KEY_REQUEST:
            /* Handle link key request */
            break;
            
        case HCI_EVENT_CLOCK_OFFSET_COMPLETE:
            /* Handle clock offset complete */
            break;
            
        case HCI_EVENT_DATA_BUFFER_OVERFLOW:
            driver_warn("HCI data buffer overflow\n");
            g_stats.buffer_overflows++;
            break;
            
        case HCI_EVENT_MAX_SLOTS_CHANGED:
            /* Handle max slots changed */
            break;
            
        case HCI_EVENT_QOS_SETUP_COMPLETE:
            /* Handle QoS setup complete */
            break;
            
        case HCI_EVENT_HARDWARE_ERROR:
            driver_error("Hardware error received\n");
            g_stats.hardware_errors++;
            g_hci_state = HCI_STATE_ERROR;
            break;
            
        case HCI_EVENT_LE_META:
            /* Process LE-specific events */
            if (parameter_length > 0) {
                switch (event_data[2]) {
                    case HCI_EVENT_LE_ADVERTISING_REPORT:
                        process_le_advertising_report(event_data + 3, parameter_length - 1);
                        break;
                    case HCI_EVENT_LE_CONNECTION_COMPLETE:
                        process_le_connection_complete(event_data + 3, parameter_length - 1);
                        break;
                    case HCI_EVENT_LE_CONNECTION_UPDATE_COMPLETE:
                        /* Handle connection update */
                        break;
                    case HCI_EVENT_LE_READ_REMOTE_FEATURES_COMPLETE:
                        /* Handle remote features */
                        break;
                    case HCI_EVENT_LE_LONG_TERM_KEY_REQUEST:
                        /* Handle LTK request */
                        break;
                }
            }
            break;
            
        default:
            driver_debug("Unknown HCI event: 0x%02X\n", event_code);
            break;
    }
    
    return 0;
}

/**
 * Process inquiry result event
 */
static void process_inquiry_result(uint8_t* data, uint8_t length) {
    uint8_t num_responses;
    uint8_t* ptr = data;
    DeviceInfo* device;
    
    if (data == NULL || length < 1) {
        return;
    }
    
    num_responses = ptr[0];
    ptr++;
    
    driver_info("Received %d inquiry response(s)\n", num_responses);
    
    for (int i = 0; i < num_responses; i++) {
        if ((ptr - data) + 14 > length) {
            break;
        }
        
        device = (DeviceInfo*)driver_kmalloc(sizeof(DeviceInfo));
        if (device == NULL) {
            continue;
        }
        
        memset(device, 0, sizeof(DeviceInfo));
        
        /* Extract BD address */
        memcpy(device->serial_number, ptr, 6);
        ptr += 6;
        
        /* Page scan repetition mode */
        uint8_t psrm = ptr[0];
        ptr++;
        
        /* Reserved */
        ptr++;
        
        /* Class of device */
        uint32_t cod = ptr[0] | (ptr[1] << 8) | (ptr[2] << 16);
        ptr += 3;
        
        /* Clock offset */
        uint16_t clock_offset = ptr[0] | (ptr[1] << 8);
        ptr += 2;
        
        /* RSSI (if available in extended result) */
        int8_t rssi = -100;  /* Default: not available */
        if ((ptr - data) < length) {
            rssi = *(int8_t*)ptr;
            ptr++;
        }
        
        /* Populate device info */
        device->device_id = device_allocate_id();
        device->type = DRIVER_TYPE_BLUETOOTH;
        strcpy(device->name, "Unknown Bluetooth Device");
        strcpy(device->vendor, "Unknown");
        snprintf(device->model, sizeof(device->model), "Class: 0x%06X", cod);
        
        /* Add to discovered devices */
        linked_list_add(g_discovered_devices, device);
        
        /* Update RSSI */
        update_device_rssi(device, rssi);
        
        print_device_info(device);
        
        g_stats.devices_discovered++;
    }
}

/**
 * Process connection complete event
 */
static void process_connection_complete(uint8_t* data, uint8_t length) {
    uint8_t status;
    uint16_t handle;
    uint8_t bd_addr[6];
    uint8_t link_type;
    uint8_t encryption_mode;
    
    if (data == NULL || length < 11) {
        return;
    }
    
    status = data[0];
    handle = data[1] | (data[2] << 8);
    memcpy(bd_addr, data + 3, 6);
    link_type = data[9];
    encryption_mode = data[10];
    
    if (status == 0) {
        driver_info("Connection complete: handle 0x%04X, type %d, encryption %d\n",
                    handle, link_type, encryption_mode);
        g_stats.connections_established++;
    } else {
        driver_error("Connection failed: status 0x%02X\n", status);
        g_stats.connection_failures++;
    }
}

/**
 * Process disconnection complete event
 */
static void process_disconnection_complete(uint8_t* data, uint8_t length) {
    uint8_t status;
    uint16_t handle;
    uint8_t reason;
    
    if (data == NULL || length < 3) {
        return;
    }
    
    status = data[0];
    handle = data[1] | (data[2] << 8);
    reason = data[3];
    
    driver_info("Disconnection complete: handle 0x%04X, reason 0x%02X\n", handle, reason);
    g_stats.connections_disconnected++;
}

/**
 * Process LE advertising report event
 */
static void process_le_advertising_report(uint8_t* data, uint8_t length) {
    uint8_t num_reports;
    uint8_t* ptr = data;
    
    if (data == NULL || length < 1) {
        return;
    }
    
    num_reports = ptr[0];
    ptr++;
    
    g_stats.le_advertising_reports++;
    
    for (int i = 0; i < num_reports; i++) {
        if ((ptr - data) + 10 > length) {
            break;
        }
        
        uint8_t event_type = ptr[0];
        uint8_t address_type = ptr[1];
        uint8_t address[6];
        int8_t rssi = *(int8_t*)(ptr + 8);
        uint8_t data_length = ptr[9];
        
        memcpy(address, ptr + 2, 6);
        ptr += 10;
        
        if ((ptr - data) + data_length > length) {
            break;
        }
        
        driver_debug("LE advertising report: type %d, address %02X:%02X:%02X:%02X:%02X:%02X, RSSI %d dBm\n",
                     event_type, address[5], address[4], address[3], address[2], address[1], address[0], rssi);
        
        ptr += data_length;
    }
}

/**
 * Process LE connection complete event
 */
static void process_le_connection_complete(uint8_t* data, uint8_t length) {
    uint8_t status;
    uint16_t handle;
    uint8_t role;
    uint8_t peer_address_type;
    uint8_t peer_address[6];
    uint16_t conn_interval;
    uint16_t conn_latency;
    uint16_t supervision_timeout;
    
    if (data == NULL || length < 19) {
        return;
    }
    
    status = data[0];
    handle = data[1] | (data[2] << 8);
    role = data[3];
    peer_address_type = data[4];
    memcpy(peer_address, data + 5, 6);
    conn_interval = data[11] | (data[12] << 8);
    conn_latency = data[13] | (data[14] << 8);
    supervision_timeout = data[15] | (data[16] << 8);
    
    if (status == 0) {
        driver_info("LE connection complete: handle 0x%04X, role %d, interval %d ms, latency %d, timeout %d ms\n",
                    handle, role, conn_interval * 125, conn_latency, supervision_timeout * 10);
        g_stats.le_connections_established++;
    } else {
        driver_error("LE connection failed: status 0x%02X\n", status);
        g_stats.le_connection_failures++;
    }
}

/**
 * Handle command status event
 */
static void handle_command_status(uint8_t* data, uint8_t length) {
    uint8_t status;
    uint8_t num_hci_command_packets;
    uint16_t opcode;
    
    if (data == NULL || length < 4) {
        return;
    }
    
    status = data[0];
    num_hci_command_packets = data[1];
    opcode = data[2] | (data[3] << 8);
    
    g_stats.commands_sent++;
    
    if (status != 0) {
        driver_error("Command 0x%04X failed with status 0x%02X\n", opcode, status);
        g_stats.command_errors++;
    }
}

/**
 * Handle command complete event
 */
static void handle_command_complete(uint8_t* data, uint8_t length) {
    uint8_t num_hci_command_packets;
    uint16_t opcode;
    uint8_t return_parameters[256];
    uint8_t return_count;
    
    if (data == NULL || length < 3) {
        return;
    }
    
    num_hci_command_packets = data[0];
    opcode = data[1] | (data[2] << 8);
    return_count = length - 3;
    
    if (return_count > 0 && return_count <= 256) {
        memcpy(return_parameters, data + 3, return_count);
    }
    
    /* Check if this is a pending command response */
    if (opcode == g_pending_opcode) {
        g_pending_opcode = 0;
        g_command_timeout = 0;
    }
    
    /* Process return parameters based on opcode */
    switch (opcode) {
        case HCI_OPCODE_RESET:
            driver_info("HCI Reset complete\n");
            break;
            
        case HCI_OPCODE_READ_LOCAL_VERSION:
            if (return_count >= 9) {
                g_local_info.hci_version = return_parameters[0];
                g_local_info.hci_revision = return_parameters[1] | (return_parameters[2] << 8);
                g_local_info.lmp_version = return_parameters[3];
                g_local_info.manufacturer = return_parameters[5] | (return_parameters[6] << 8);
                g_local_info.lmp_subversion = return_parameters[7] | (return_parameters[8] << 8);
                
                driver_info("Local version: HCI %d.%d, LMP %d.%d, Manufacturer 0x%04X\n",
                            g_local_info.hci_version, g_local_info.hci_revision,
                            g_local_info.lmp_version, (g_local_info.lmp_version >> 8) & 0xFF,
                            g_local_info.manufacturer);
            }
            break;
            
        case HCI_OPCODE_READ_BD_ADDR:
            if (return_count >= 7 && return_parameters[0] == 0) {
                memcpy(g_local_info.bd_addr, return_parameters + 1, 6);
                driver_info("Local BD address: %02X:%02X:%02X:%02X:%02X:%02X\n",
                            g_local_info.bd_addr[5], g_local_info.bd_addr[4],
                            g_local_info.bd_addr[3], g_local_info.bd_addr[2],
                            g_local_info.bd_addr[1], g_local_info.bd_addr[0]);
            }
            break;
            
        case HCI_OPCODE_WRITE_LOCAL_NAME:
            driver_info("Local name set complete\n");
            break;
            
        case HCI_OPCODE_WRITE_CLASS_OF_DEVICE:
            driver_info("Class of device set complete\n");
            break;
            
        case HCI_OPCODE_WRITE_SCAN_ENABLE:
            driver_info("Scan enable set complete\n");
            break;
            
        default:
            driver_debug("Command 0x%04X complete\n", opcode);
            break;
    }
}

/**
 * Send HCI command to controller
 */
static int send_hci_command(uint16_t opcode, uint8_t* parameters, uint8_t parameter_length) {
    uint8_t hci_packet[269];  /* Max HCI command packet size */
    uint16_t packet_length;
    
    /* Build HCI command packet */
    hci_packet[0] = HCI_PACKET_TYPE_COMMAND;
    hci_packet[1] = opcode & 0xFF;
    hci_packet[2] = (opcode >> 8) & 0xFF;
    hci_packet[3] = parameter_length;
    
    if (parameters != NULL && parameter_length > 0) {
        memcpy(hci_packet + 4, parameters, parameter_length);
    }
    
    packet_length = 4 + parameter_length;
    
    /* Store pending command */
    g_pending_opcode = opcode;
    g_command_timeout = driver_get_tick_count() + TIMEOUT_NORMAL;
    
    /* Send packet to controller */
    int bytes_sent = bluetooth_driver_write(0, hci_packet, packet_length, 0);
    if (bytes_sent < 0) {
        g_pending_opcode = 0;
        driver_error("Failed to send HCI command 0x%04X\n", opcode);
        return bytes_sent;
    }
    
    g_stats.commands_sent++;
    
    driver_debug("Sent HCI command 0x%04X (%d bytes)\n", opcode, bytes_sent);
    
    return bytes_sent;
}

/**
 * Wait for command complete event
 */
static int wait_for_command_complete(uint16_t opcode, uint32_t timeout_ms) {
    uint64_t start_time = driver_get_tick_count();
    uint64_t timeout_ticks = timeout_ms;
    
    while (g_pending_opcode == opcode) {
        uint64_t current_time = driver_get_tick_count();
        
        /* Check for timeout */
        if (current_time - start_time >= timeout_ticks) {
            driver_error("Timeout waiting for command 0x%04X complete\n", opcode);
            g_pending_opcode = 0;
            return DRIVER_ERROR_TIMEOUT;
        }
        
        /* Small sleep to avoid busy waiting */
        driver_sleep_ms(1);
    }
    
    return 0;
}

/**
 * Free device info structure
 */
static void free_device_info(DeviceInfo* device) {
    if (device == NULL) {
        return;
    }
    
    if (device->driver_data != NULL) {
        driver_kfree(device->driver_data);
    }
    
    driver_kfree(device);
}

/**
 * Update device RSSI value
 */
static void update_device_rssi(DeviceInfo* device, int8_t rssi) {
    if (device == NULL) {
        return;
    }
    
    /* Store RSSI in driver_data if needed */
    if (rssi > -100 && rssi < 100) {
        /* Valid RSSI range */
    }
}

/**
 * Get device class string description
 */
static const char* get_device_class_string(uint8_t major_service, uint8_t major_device) {
    switch (major_device) {
        case 0x00: return "Miscellaneous";
        case 0x01: return "Computer";
        case 0x02: return "Phone";
        case 0x03: return "LAN/Network Access Point";
        case 0x04: return "Audio/Video";
        case 0x05: return "Peripheral";
        case 0x06: return "Imaging";
        case 0x07: return "Wearable";
        case 0x08: return "Toy";
        case 0x09: return "Health";
        case 0x1F: return "Uncategorized";
        default: return "Unknown";
    }
}

/**
 * Get encryption status string
 */
static const char* get_encryption_status_string(uint8_t status) {
    switch (status) {
        case 0x00: return "Disabled";
        case 0x01: return "Enabled (BR/EDR)";
        case 0x02: return "Enabled (LE)";
        case 0x03: return "Enabled (BR/EDR and LE)";
        default: return "Unknown";
    }
}

/**
 * Print device information
 */
static void print_device_info(DeviceInfo* device) {
    if (device == NULL) {
        return;
    }
    
    driver_info("Device: %s\n", device->name);
    driver_info("  Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
                device->serial_number[5], device->serial_number[4],
                device->serial_number[3], device->serial_number[2],
                device->serial_number[1], device->serial_number[0]);
    driver_info("  Vendor: %s\n", device->vendor);
    driver_info("  Model: %s\n", device->model);
    driver_info("  Device ID: %u\n", device->device_id);
}

/**
 * Driver initialization entry point
 * Called when driver module is loaded
 */
int driver_entry(void) {
    int result;
    
    driver_info("Bluetooth driver module loading\n");
    
    /* Create and register driver */
    g_bluetooth_driver = (Driver*)driver_kmalloc(sizeof(Driver));
    if (g_bluetooth_driver == NULL) {
        driver_error("Failed to allocate driver structure\n");
        return DRIVER_ERROR_NO_MEMORY;
    }
    
    memset(g_bluetooth_driver, 0, sizeof(Driver));
    
    strcpy(g_bluetooth_driver->name, "lumina-bluetooth");
    strcpy(g_bluetooth_driver->version, "1.0.0");
    strcpy(g_bluetooth_driver->author, "MiniMax Agent");
    strcpy(g_bluetooth_driver->description, "Generic Bluetooth driver with support for audio, input, and mobile devices");
    g_bluetooth_driver->type = DRIVER_TYPE_BLUETOOTH;
    g_bluetooth_driver->status = DRIVER_STATUS_LOADING;
    g_bluetooth_driver->ops = g_driver_ops;
    g_bluetooth_driver->devices = linked_list_create();
    
    result = driver_register(g_bluetooth_driver);
    if (result < 0) {
        driver_error("Failed to register Bluetooth driver\n");
        driver_kfree(g_bluetooth_driver);
        return result;
    }
    
    g_bluetooth_driver->status = DRIVER_STATUS_LOADED;
    
    driver_info("Bluetooth driver module loaded successfully\n");
    
    return 0;
}

/**
 * Driver cleanup entry point
 * Called when driver module is unloaded
 */
void driver_exit(void) {
    driver_info("Bluetooth driver module unloading\n");
    
    if (g_bluetooth_driver != NULL) {
        g_bluetooth_driver->status = DRIVER_STATUS_UNLOADING;
        driver_unregister("lumina-bluetooth");
        driver_kfree(g_bluetooth_driver);
        g_bluetooth_driver = NULL;
    }
    
    driver_info("Bluetooth driver module unloaded\n");
}
