# LuminaOS - Modern x86_64 Operating System

<p align="center">
  <img src="assets/logo.png" alt="LuminaOS Logo" width="200" height="200">
</p>

<p align="center">
  <strong>A modern x86_64 monolithic operating system written in C</strong><br>
  Featuring Windows 11 Fluent Design UI, sci-fi themed aesthetics, and comprehensive native applications
</p>

<p align="center">
  <a href="#license">License</a> •
  <a href="#features">Features</a> •
  <a href="#installation">Installation</a> •
  <a href="#building-from-source">Build</a> •
  <a href="#contributing">Contribute</a>
</p>

---

## Table of Contents

1. [Introduction](#introduction)
2. [Project Overview](#project-overview)
3. [Features](#features)
4. [Requirements](#requirements)
5. [Installation](#installation)
6. [Usage Guide](#usage-guide)
7. [Native Applications](#native-applications)
8. [Driver Support](#driver-support)
9. [Building from Source](#building-from-source)
10. [Contributing](#contributing)
11. [License](#license)
12. [Legal Disclaimer](#legal-disclaimer)

---

## Introduction

LuminaOS is an experimental x86_64 operating system written entirely in C, designed to demonstrate modern operating system concepts while providing a beautiful desktop experience inspired by Windows 11's Fluent Design system with sci-fi themed elements. The project serves as an educational platform for understanding operating system internals and as a foundation for custom OS development.

The project implements concepts from Silberschatz, Galvin, and Gagne's seminal work "Operating System Concepts" while maintaining practical usability for daily tasks. LuminaOS is designed with cross-platform compatibility in mind, supporting both UEFI and legacy BIOS systems, Intel and AMD processors, and a wide range of hardware configurations from various manufacturers. This operating system represents a significant undertaking in demonstrating how modern operating system components work together, from the lowest levels of kernel architecture to user-facing applications with polished graphical interfaces.

LuminaOS is not intended as a replacement for existing operating systems like Windows, macOS, or Linux. Rather, it serves as a learning tool and experimental platform for developers, students, and enthusiasts who want to understand how operating systems function at a fundamental level. The codebase provides concrete implementations of theoretical concepts taught in computer science curricula, making it an invaluable resource for educational purposes. By examining the LuminaOS source code, developers can gain insights into memory management, process scheduling, device drivers, file systems, and graphical user interface implementation.

---

## Project Overview

LuminaOS represents a comprehensive implementation of a modern operating system, featuring a monolithic kernel architecture optimized for x86_64 processors. The system combines educational value with practical application development, creating an environment where developers can explore operating system concepts while using functional desktop applications. The project emphasizes clean code architecture, comprehensive documentation, and modular design principles that facilitate learning and contribution.

The core philosophy behind LuminaOS centers on three fundamental principles. First, educational accessibility ensures that the codebase remains understandable for developers at various skill levels, with clear comments, logical organization, and comprehensive documentation. Second, practical functionality guarantees that the operating system provides genuine utility through its application suite, allowing users to perform real-world tasks within the LuminaOS environment. Third, extensibility enables developers to add new features, drivers, and applications without requiring deep modifications to the core system architecture.

The project structure reflects these principles through careful organization. The kernel directory contains core operating system components including memory management, scheduling, and device driver interfaces. The desktop directory houses the graphical user interface components, window compositor, and user interface rendering engines. The apps directory contains all native applications, each implemented as standalone modules that leverage the application framework. The drivers directory provides generic hardware drivers supporting a wide range of devices, while the include directory offers well-documented header files for developers who wish to extend the system.

LuminaOS implements numerous operating system features that demonstrate fundamental concepts in computer science. The memory management subsystem utilizes multi-level page tables and virtual memory techniques to provide each process with its own address space while preventing unauthorized memory access. The process scheduler implements a multi-level feedback queue algorithm that balances throughput and responsiveness, adapting dynamically to workload characteristics. The virtual file system provides a unified interface for various storage devices and filesystem formats, abstracting hardware details from applications and higher-level system components.

---

## Features

### Kernel Architecture

LuminaOS implements a monolithic kernel architecture where all core system components operate within a single privileged address space. This design choice maximizes performance by eliminating the overhead associated with inter-process communication between kernel components while providing direct access to hardware resources. The kernel handles critical functions including interrupt handling, process scheduling, memory management, device communication, and system call processing. Each component is designed to work independently while maintaining tight integration with other kernel subsystems, enabling efficient system operation without sacrificing modularity.

The x86_64 architecture support provides native 64-bit operation with access to extended addressing capabilities, larger register sets, and improved instruction efficiency. LuminaOS places the kernel at a higher-half virtual address (0xFFFFFFFF80000000), leaving the lower address space available for user applications and dynamic memory allocation. This layout follows modern operating system design practices and provides compatibility with existing x86_64 processor features including SYSENTER/SYSCALL instructions for efficient system calls and long mode operation with 4-level paging.

Memory management in LuminaOS utilizes a sophisticated 4-level paging system that supports both 4KB and 2MB page sizes. The physical memory manager tracks available and allocated memory pages, providing allocation and deallocation services to other kernel components. The virtual memory manager maintains page tables for each process, handling page faults, demand paging, and memory mapping operations. Copy-on-write optimization reduces memory overhead when spawning new processes by sharing unchanged pages until modification is required.

The scheduler implements a Multi-Level Feedback Queue (MLFQ) algorithm based on concepts from "Operating System Concepts" by Silberschatz, Galvin, and Gagne. This scheduling approach dynamically adjusts process priorities based on observed behavior, favoring interactive processes while ensuring CPU-bound tasks eventually receive service. The algorithm provides good response time for interactive applications while maintaining high CPU utilization and throughput for background tasks.

### Desktop Environment

The LuminaOS desktop environment brings together the Windows 11 Fluent Design aesthetic with unique sci-fi themed elements, creating an visually striking and functional user interface. The compositor handles window compositing using hardware acceleration when available, applying visual effects such as blur, transparency, and smooth animations that enhance the user experience while maintaining performance efficiency. The desktop environment provides familiar interface elements including a taskbar, start menu, window management capabilities, and system notification area.

The Acrylic material effect provides translucent window backgrounds with background blur, creating visual depth and hierarchy within the interface. This effect draws inspiration from Windows 11 while incorporating subtle sci-fi glow elements that differentiate LuminaOS from other operating systems. The Mica material integrates dynamic background colors into window surfaces, creating cohesive visual experiences that adapt to the user's chosen desktop background. Both effects are implemented with performance in mind, utilizing GPU acceleration where available to maintain smooth visual feedback during window operations.

Window management in LuminaOS supports all standard operations including dragging, resizing, minimizing, maximizing, and closing. Windows can be snapped to screen edges using keyboard shortcuts or mouse gestures, providing efficient screen space utilization. The compositor maintains proper window stacking order, handles modal dialogs correctly, and provides visual feedback during all window operations. Window animations are smooth and responsive, utilizing interpolation techniques to create natural motion effects.

The start menu presents a Windows 11-style layout with pinned applications and recently used programs, enabling quick access to frequently used software. The search functionality allows users to find applications, files, and system settings efficiently. The taskbar centers application icons and provides quick access to running applications, system notifications, and the clock. The system tray displays system status icons for network connectivity, battery level (on portable devices), volume control, and other system notifications.

### Security Features

LuminaOS incorporates security measures appropriate for an educational and experimental operating system. Process isolation ensures that each application runs in its own address space with appropriate memory protection, preventing unauthorized access to other processes' memory. The system call interface provides controlled access to kernel services, validating all parameters to prevent exploitation through malformed input. User and kernel mode separation ensures that application code cannot directly access hardware or critical system data structures.

The Tor Browser application provides anonymous browsing capabilities through the Tor network, routing traffic through multiple encrypted relays to protect user privacy. This feature demonstrates how security and privacy features can be integrated into an operating system, providing users with tools to protect their online identity. The VPN application offers secure tunneled connections for protecting network traffic on untrusted networks, implementing industry-standard encryption protocols.

### Network Capabilities

LuminaOS provides comprehensive network support through both built-in drivers and applications. The WiFi driver supports multiple encryption standards including WEP, WPA, WPA2, and WPA3, enabling connection to a wide range of wireless networks. The network stack implements TCP/IP protocols suitable for internet communication, enabling web browsing, file transfers, and network services. The Network Tester application provides diagnostic tools for troubleshooting connectivity issues and measuring network performance.

The VPN application creates secure encrypted tunnels between the local system and remote networks, protecting sensitive data from interception on public networks. This implementation demonstrates secure network communication principles and provides practical utility for users who require secure remote access. The Tor Browser application integrates with the Tor network to provide anonymous internet access, routing traffic through multiple volunteer-run relays to obscure user identity and location.

---

## Requirements

### Minimum Hardware Requirements

LuminaOS requires x86_64 processor architecture with support for long mode operation. The system requires a minimum of 8GB of RAM for comfortable operation, though 16GB or more is recommended for running multiple applications simultaneously. Storage requirements include at least 20GB of free space for the base system, with 50GB or more recommended for user applications and data. Graphics output requires VESA-compatible display support, though Intel, AMD, and NVIDIA GPUs provide enhanced performance and additional features.

| Component | Minimum | Recommended |
|-----------|---------|-------------|
| **Processor** | x86_64 CPU (Intel/AMD), 1 GHz | x86_64 CPU, 2+ GHz, multi-core |
| **Memory (RAM)** | **8 GB** | 16 GB or more |
| **Storage** | 20 GB free space | 50+ GB SSD |
| **Graphics** | VESA-compatible display | Intel/AMD/NVIDIA GPU, 4K support |
| **Display** | 1024x768 resolution | 1920x1080 or higher, 4K ready |

### GPU Requirements

**Intel GPU Support (4K Ready):** LuminaOS supports Intel HD Graphics from Ivy Bridge and newer processors, including UHD Graphics and Iris Graphics variants. These GPUs provide full OpenGL 4.6 and Vulkan 1.3 support through the Mesa drivers, enabling hardware-accelerated graphics rendering and compute operations. Display output support includes DisplayPort, HDMI, and embedded DisplayPort (eDP), with multi-monitor and variable refresh rate capabilities on supported hardware.

**NVIDIA GPU Support:** GeForce 600 series and newer GPUs are supported through the open-source Nouveau driver for basic functionality and the proprietary NVIDIA driver for full acceleration. The Nouveau driver provides display output and basic rendering capabilities, while the proprietary driver enables optimal 4K performance, CUDA compute support, and advanced graphics features. Users requiring maximum graphics performance should install the proprietary driver package.

**AMD GPU Support:** GPUs based on GCN architecture (HD 7000 series) and newer are fully supported through Mesa drivers with RADV Vulkan implementation. These drivers provide OpenGL 4.6, Vulkan 1.3, and FreeSync variable refresh rate support. AMD GPUs provide excellent performance-per-watt characteristics and broad software compatibility through open-source drivers.

### Memory Requirements Breakdown

Understanding memory usage helps users optimize their LuminaOS experience. The kernel and core services require approximately 256MB of memory for core operating system functions, memory management, and system services. The desktop compositor requires 64-128MB depending on resolution and enabled visual effects. Each application typically uses 32-256MB depending on complexity and feature set. The application framework requires approximately 128MB for shared libraries and runtime support. System reserved memory totals approximately 512MB for hardware requirements and system buffers. A base LuminaOS installation typically uses 1-2GB of memory with no user applications running.

---

## Installation

### Pre-Installation Preparation

Before installing LuminaOS, users should prepare their hardware and create the installation media. Download the latest LuminaOS ISO image from the official GitHub releases page. Verify the download integrity using the provided SHA-256 checksum to ensure the image has not been corrupted or tampered with. Prepare a USB flash drive with at least 4GB of storage capacity using a reliable USB creation tool.

Creating bootable USB media requires appropriate tools for the user's current operating system. On Linux systems, the dd command provides reliable USB creation capabilities:

```bash
sudo dd if=lumina-os-1.0.0.iso of=/dev/sdX bs=4M status=progress conv=fsync
```

Replace /dev/sdX with the appropriate device identifier for the USB drive (use lsblk to identify the correct device). On Windows systems, tools like Rufus, balenaEtcher, or the built-in disk imaging utility can create bootable USB media. Select the ISO file and write it to the USB drive using raw image mode for best results.

Configure the system BIOS or UEFI firmware to boot from the USB device. Access the firmware settings by pressing the appropriate key during boot (commonly F2, F12, Delete, or Escape depending on the manufacturer). Change the boot order to prioritize USB booting, or select the USB device from a boot menu. Save changes and restart the system with the LuminaOS USB media inserted.

### Installation Process

The LuminaOS installation wizard guides users through the setup process in a series of straightforward steps. The first step prompts users to select their preferred language for the installation process and operating system interface. The second step configures keyboard layout and input method preferences. The third step connects to available networks, with automatic DHCP configuration for wired Ethernet connections and manual configuration options for wireless networks.

Disk partitioning presents users with options for automatic and manual configuration. Automatic partitioning creates appropriate partitions for the EFI system partition, swap space, root filesystem, and home directory. Manual partitioning allows advanced users to customize partition sizes, filesystem types, and mount points according to their requirements. Users should ensure they have backed up important data before modifying disk partitions, as partitioning operations may destroy existing data.

User account creation establishes the primary user account with administrative privileges. Users provide their preferred username, full name, and password. The installer creates the user account, sets up home directory structure, and configures sudo access for administrative tasks. Select software packages during installation allows users to choose which applications and drivers to include in the initial installation.

### Post-Installation Configuration

After installation completes and the system restarts into the new operating system, users should perform initial configuration steps to optimize their experience. Update the system to receive the latest security patches, bug fixes, and feature improvements using the built-in update mechanism. Configure additional hardware drivers for graphics cards, wireless adapters, and other peripherals using the Settings application.

Installing additional applications expands LuminaOS functionality according to user needs. The application framework supports installation of new native applications packaged in the LuminaOS format. Users can explore available applications through the Settings interface or by visiting the LuminaOS application repository. Installing graphics drivers from Intel, NVIDIA, or AMD significantly improves visual performance and enables hardware acceleration for graphics-intensive applications.

---

## Usage Guide

### Desktop Navigation

The LuminaOS desktop provides an intuitive interface for accessing applications and managing files. The desktop displays wallpaper and icons for frequently accessed locations and files. Clicking the Start button (Windows key or clicking the centered LuminaOS logo) opens the start menu with pinned applications and recent items. Typing while the start menu is open activates search functionality for finding applications, files, and settings.

The taskbar displays running applications as icons with visual indicators showing active windows. Clicking a taskbar icon brings the corresponding application window to focus or cycles through multiple windows from the same application. Right-clicking taskbar icons provides context menu options for closing windows, pinning applications, or accessing application-specific features. The system tray at the right end of the taskbar displays status icons for network connectivity, volume, battery (on portable devices), and other system notifications.

Window management supports efficient multitasking through intuitive controls. Drag window title bars to move windows across the desktop. Drag window edges or corners to resize windows. Click the minimize button (underscore) to hide windows to the taskbar. Click the maximize button (square) to expand windows to full screen or restore previous size. Click the close button (X) to close windows and terminate applications. Window snap features allow quick arrangement by dragging windows to screen edges or corners.

### File Management

The LuminaOS file manager provides comprehensive file browsing and management capabilities. Navigate through the filesystem hierarchy using the sidebar navigation panel and main content area. The sidebar provides quick access to common locations including home directory, documents, downloads, and connected storage devices. The main view displays folder contents with optional detail view showing file size, modification date, and file type information.

File operations support copying, moving, renaming, and deleting files and folders. Select files by clicking individual items or using drag-box selection for multiple items. Right-clicking selected items opens context menus with available operations. Drag-and-drop operations provide intuitive file management when source and destination are both visible. The search functionality locates files by name, content, or metadata across the filesystem.

### Application Usage

Each LuminaOS application provides specialized functionality through a consistent user interface. The Text Editor offers syntax highlighting for programming languages, find and replace functionality, and multi-file editing through tabs. The Web Browser provides tabbed navigation, bookmark management, and responsive web content rendering. The Calculator offers scientific functions, unit conversions, and programmer mode for binary and hexadecimal operations.

The Office Suite provides word processing, spreadsheet, and presentation capabilities with file format compatibility for common document types. The PDF Reader displays PDF documents with zoom, navigation, and text selection capabilities. The Media Player handles audio and video playback with playlist support and visualization effects. The Image Viewer displays common image formats with zoom and pan capabilities.

The AI Assistant accepts natural language commands for system control and information queries. Users can open applications, adjust system settings, search the web, and perform various tasks using conversational input. The Assistant processes voice or text input and responds with appropriate actions or information. Privacy-conscious users can configure the Assistant to process commands locally without network communication.

The Terminal application provides command-line access to system functions and utilities. Advanced users can execute commands, run scripts, and manage system components through the terminal interface. The Command application (CMD) provides Windows-compatible command execution for batch scripts and legacy application support. Both terminals support command history, tab completion, and standard input/output redirection.

---

## Native Applications

### Productivity Applications

**LuminaEdit (Text Editor):** A powerful text editor featuring syntax highlighting for over 30 programming languages and markup formats. The editor supports multiple simultaneous files through tabbed interface, find and replace with regular expression support, auto-indentation, bracket matching, and Unicode character encoding. Syntax highlighting covers C, C++, Python, JavaScript, HTML, CSS, Shell, JSON, XML, and many other languages. The minimap provides overview navigation for large documents, while multiple cursors enable efficient simultaneous editing.

**Office Suite:** Full productivity suite integrating word processing, spreadsheet calculation, and presentation capabilities. The suite opens and creates documents in common formats including DOCX, XLSX, and PPTX, providing compatibility with Microsoft Office and other productivity suites. Templates and styles streamline document creation, while the intuitive interface reduces learning curve for new users.

**PDF Reader:** Native PDF document viewer with smooth rendering and comprehensive navigation features. The reader supports single-page and continuous scroll modes, page thumbnails for quick navigation, text selection and copying, zoom with smooth animations, bookmark management, and fullscreen presentation mode. The rendering engine accurately displays complex PDF content including embedded fonts, vector graphics, and images.

### Internet and Communication

**Web Browser:** Modern web browser with tabbed navigation supporting common web standards. The browser renders HTML5 content, supports CSS styling, and executes JavaScript for interactive web applications. Features include bookmark management, download manager, private browsing mode, and responsive design adaptation. The browser provides a familiar web browsing experience for everyday internet use.

**Tor Browser:** Privacy-focused web browser integrating with the Tor network for anonymous internet access. The browser routes traffic through multiple encrypted relays operated by volunteers worldwide, obscuring user identity and location from website servers and network observers. Built-in security settings protect against common web tracking techniques and fingerprinting attacks. The browser includes support for bridge relays for users in restricted network environments.

**VPN Client:** Secure virtual private network application for protecting network traffic on untrusted networks. The client creates encrypted tunnels between the local system and VPN servers, preventing network observers from intercepting sensitive data. Support for common VPN protocols enables connection to various VPN services and enterprise VPN infrastructure.

### System Utilities

**Terminal:** Command-line interface providing access to system functions and utilities. The terminal supports standard Unix-like command execution with command history, tab completion, and input/output redirection. Advanced users can execute shell scripts, compile programs, manage files, and configure system components through the terminal interface.

**CMD (Command Prompt):** Windows-compatible command interpreter for running batch files and executing Windows-style commands. The CMD application provides compatibility with Windows command-line syntax and batch script conventions, enabling users to run legacy scripts and commands familiar from Windows environments.

**Task Manager:** System monitoring application displaying running processes, resource utilization, and system performance metrics. The manager shows CPU usage per process, memory consumption, network activity, and disk I/O. Users can terminate unresponsive processes, monitor system performance over time, and identify resource-intensive applications.

**Device Manager:** Hardware management interface displaying connected devices and their properties. The manager shows device categories including processors, memory, storage, network adapters, and peripheral devices. Users can view device details, update drivers, and manage device settings through the intuitive interface.

**Registry Editor:** System configuration editor modeled after Windows Registry concepts. The editor provides hierarchical navigation through system configuration keys and values. Users can view, create, modify, and delete configuration entries to customize system behavior. Caution is advised when modifying registry entries, as incorrect changes can affect system stability.

**Network Tester:** Diagnostic application for measuring network connectivity and performance. The tester performs ping tests to measure latency and packet loss, bandwidth tests to measure connection speed, and DNS lookup tests to verify name resolution. Results display in real-time with historical comparison for tracking network performance over time.

### Multimedia Applications

**Media Player:** Multimedia player supporting audio and video playback. The player handles common formats including MP3, WAV, OGG, FLAC, M4A/AAC, MP4, MKV, and WebM. Features include playlist management, album art display, visualization effects, and smooth playback with audio/video synchronization.

**Image Viewer:** Image display application supporting common image formats including WebP, PNG, JPEG, GIF, and BMP. The viewer provides zoom and pan controls, slideshow mode for browsing image collections, and basic image information display. Hardware-accelerated rendering ensures smooth performance even with high-resolution images.

### AI and Assistance

**AI Assistant:** Natural language assistant for system control and user queries. The assistant accepts voice or text input for opening applications, adjusting system settings, searching the web, composing text, and answering questions. Local processing options provide privacy-conscious users with assistant functionality without network communication.

---

## Driver Support

### Graphics Drivers

**Intel GPU Support:** LuminaOS provides comprehensive support for Intel integrated graphics through the i915 kernel driver and Mesa userspace drivers. Supported GPUs include HD Graphics 4000 and newer (Ivy Bridge and later generations), UHD Graphics series, and Iris Graphics variants. Features include Kernel Mode Setting (KMS) for seamless display configuration, OpenGL 4.6 rendering, Vulkan 1.3 support through the ANV driver, hardware video decode acceleration, multi-monitor support with extended and mirrored configurations, and variable refresh rate on supported displays.

**NVIDIA GPU Support:** LuminaOS supports NVIDIA GPUs through two driver options. The open-source Nouveau driver provides basic display functionality and software rendering, suitable for systems where proprietary drivers cannot be installed. The proprietary NVIDIA driver delivers full hardware acceleration, optimal 4K performance, CUDA compute support, and power management features. Installation through the driver manager utility simplifies the proprietary driver installation process.

**AMD GPU Support:** AMD GPUs based on GCN architecture (HD 7000 series) and newer receive full support through the amdgpu kernel driver and Mesa userspace drivers. Features include Kernel Mode Setting, OpenGL 4.6 via Mesa, Vulkan 1.3 via the RADV driver, and FreeSync variable refresh rate support. AMD GPUs provide excellent open-source support with regular updates following new hardware releases.

### Storage Drivers

**AHCI/SATA Driver:** Advanced Host Controller Interface support enables connection to SATA storage devices with Native Command Queuing (NCQ) for optimal performance. The driver handles device detection, DMA transfer, hot-plug detection (on supported hardware), and power management. Standard ATA/ATAPI commands provide compatibility with a wide range of storage devices.

**NVMe Driver:** Non-Volatile Memory Express support enables connection to high-speed NVMe solid-state drives. The driver provides low-latency access to NVMe devices through optimized command submission and completion paths. Support includes multiple namespace management, hardware queue submission, and power state transitions.

**USB Storage Driver:** USB mass storage support enables connection of external storage devices including flash drives, external hard drives, and card readers. The driver implements the USB Bulk-Only Transport protocol with SCSI command translation. USB Attached SCSI (UAS) support on compatible devices provides improved performance through parallel command execution.

### Network Drivers

**Ethernet Driver:** LuminaOS supports common Ethernet controllers from major manufacturers. Intel i210, i211, i225, and i226 controllers receive native support through the igb driver. Realtek RTL8111, RTL8168, and RTL8125 controllers work through the r8169 driver. Broadcom NetXtreme controllers receive support through the tg3 driver. These drivers provide features including auto-negotiation, hardware checksum offload, VLAN tagging, and Wake-on-LAN.

**WiFi Driver:** Comprehensive WiFi support covers major adapter manufacturers and standards. Intel wireless adapters including AX200, AX201, and AX210 work through the iwlwifi driver with full WPA2/WPA3 encryption support. Realtek adapters including RTL8188, RTL8192, RTL8723, RTL8821, and RTL8822 series receive support through the rtw88 driver. MediaTek adapters including MT7601, MT7612, and MT7663 work through the mt76 driver. WiFi features include network scanning, WEP/WPA/WPA2/WPA3 authentication, enterprise authentication (802.1X), and access point mode.

### Input Device Drivers

**Keyboard and Mouse:** Standard PS/2 and USB keyboard and mouse devices receive automatic detection and configuration. The keyboard driver handles keycode translation, modifier state tracking, and keyboard layout support. The mouse driver processes absolute and relative pointer input with button state tracking and scroll wheel support. Additional features include multi-touch touchpad support on compatible laptops and programmable macro keys.

**Joystick Driver:** Game controller and joystick support enables gaming and interactive applications. The driver handles USB and Bluetooth-connected controllers with comprehensive gamepad layouts including standard gamepad, racing wheel, and flight stick configurations. Features include axis calibration, button mapping, force feedback (on supported devices), and hot-plug detection. The driver implements the Human Interface Device (HID) specification for broad compatibility.

### Bluetooth Driver

LuminaOS includes a complete Bluetooth stack supporting device pairing, data transfer, and audio connectivity. The driver implements the Host Controller Interface (HCI) for communication with Bluetooth hardware, Logical Link Control and Adaptation Protocol (L2CAP) for connection-oriented and connectionless data channels, Radio Frequency Communication (RFCOMM) for serial port emulation, and Service Discovery Protocol (SDP) for discovering available services. Supported devices include audio peripherals (headsets, speakers), input devices (keyboards, mice), file transfer devices, and BLE (Bluetooth Low Energy) IoT devices.

### Printer and Scanner Drivers

**Printer Driver:** Generic printer support enables connection to various printer types through standard printing protocols. The driver implements PostScript, PCL (Printer Command Language), and ESC/P (Epson Standard Code for Printers) support for broad compatibility. Features include print job queue management, status monitoring, duplex printing support, and paper handling configuration. CUPS integration provides additional driver support for common printer models.

**Scanner Driver:** TWAIN-compatible scanner support enables document and image scanning. The driver provides interface definitions for flatbed, sheet-fed, and handheld scanners with configurable resolution, color mode, and scan area settings. Image processing features include color correction, deskewing, and format conversion to common image formats. The scanner framework supports both local USB-connected and network scanners.

---

## Building from Source

### Development Environment Setup

Building LuminaOS from source requires a Linux development environment with appropriate build tools and cross-compilation support. The following instructions assume an Ubuntu or Debian-based distribution, though similar steps apply to other Linux distributions with appropriate package manager adjustments. Begin by installing the required development packages:

```bash
sudo apt update
sudo apt install build-essential gcc g++ make git \
    bison flex libgmp-dev libmpc-dev libisl-dev \
    wget xz-utils cpio nasm genisoimage grub-pc-bin \
    grub-efi-amd64-bin mtools
```

These packages provide the compiler toolchain, build utilities, filesystem tools, and boot loader components necessary for building LuminaOS. The build-essential package includes gcc, g++, and make. The remaining packages provide additional build tools, dependency libraries, and boot media creation utilities.

### Cross-Compiler Construction

LuminaOS requires a cross-compiler targeting x86_64-elf to avoid linking against the host system's C library and operating system. The LuminaOS project provides a pre-built cross-compiler toolchain, or users can build their own following the official documentation. The pre-built toolchain simplifies setup while providing a known-good compiler configuration:

```bash
git clone https://github.com/lumina-os/x86_64-elf-toolchain.git
cd x86_64-elf-toolchain
./build.sh
export PATH=$PATH:$HOME/x86_64-elf/bin
```

The cross-compiler installation script downloads required components (GCC, binutils, newlib), configures them for x86_64-elf target, and installs them to the user's home directory. Adding the installation directory to PATH makes the cross-compiler accessible from any terminal session.

### Build Process

With the development environment configured, clone the LuminaOS repository and initiate the build:

```bash
git clone https://github.com/lumina-os/lumina-os.git
cd lumina-os
make -j$(nproc)
```

The make command compiles all kernel components, user-space libraries, applications, and creates the final disk image. The -j flag enables parallel compilation using all available CPU cores, significantly reducing build time. Build progress displays with compilation status for each component.

### Testing and Debugging

Test the built system using QEMU emulator:

```bash
make qemu
```

This command launches QEMU with the LuminaOS disk image, displaying the boot sequence and desktop environment. QEMU provides a safe testing environment without requiring physical hardware. Users can interact with LuminaOS through the QEMU window, testing applications and verifying functionality.

For debugging, launch QEMU with GDB server support:

```bash
make debug
```

This command starts QEMU waiting for GDB connection on TCP port 1234. In a separate terminal, launch GDB with the LuminaOS kernel symbols:

```bash
$HOME/x86_64-elf/bin/x86_64-elf-gdb lumina-os/kernel.elf
(gdb) target remote localhost:1234
(gdb) break kernel_main
(gdb) continue
```

GDB debugging enables setting breakpoints, inspecting memory and registers, stepping through code, and diagnosing issues. The debugging setup proves invaluable for kernel development and driver debugging.

---

## Contributing

The LuminaOS project welcomes contributions from developers interested in operating system development. Contributions help improve the system, add new features, fix bugs, and expand documentation. Before contributing, review the contribution guidelines in the CONTRIBUTING.md file to understand coding standards, commit message conventions, and pull request procedures.

### Getting Started

Fork the LuminaOS repository on GitHub to create your personal copy. Clone your fork to your local development machine:

```bash
git clone https://github.com/YOUR-USERNAME/lumina-os.git
cd lumina-os
git remote add upstream https://github.com/lumina-os/lumina-os.git
```

Create a feature branch for your changes:

```bash
git checkout -b feature/your-feature-name
```

Make your changes following the coding conventions established in the codebase. Test your changes thoroughly before committing. Write clear commit messages describing your changes and their rationale. Push your branch to your fork and submit a pull request to the main repository.

### Areas for Contribution

Several areas welcome contribution from the community. Application development opportunities include new native applications, improvements to existing applications, and integration of additional libraries. Driver development covers adding support for new hardware devices, improving existing driver functionality, and implementing additional device classes. Documentation improvements include fixing errors, expanding explanations, and creating tutorials for new developers. Testing contributions involve writing test cases, testing on real hardware, and reporting bugs with detailed reproduction steps.

---

## License

LuminaOS is open source software licensed under the MIT License. See the LICENSE file for full license terms.

The MIT License permits use, modification, and distribution of the software and associated documentation for any purpose, including commercial use. The license requires preservation of the copyright notice and disclaimer. The license explicitly disclaims warranties and limits liability for damages arising from use of the software.

---

## Legal Disclaimer

**IMPORTANT: PLEASE READ THIS LEGAL DISCLAIMER CAREFULLY BEFORE USING LUMINAOS.**

### Disclaimer of Warranty

LUMINAOS IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, AND NON-INFRINGEMENT. THE DEVELOPERS AND CONTRIBUTORS MAKE NO REPRESENTATIONS OR WARRANTIES REGARDING THE SUITABILITY, RELIABILITY, OR ACCURACY OF LUMINAOS FOR ANY PURPOSE. THE ENTIRE RISK AS TO THE QUALITY AND PERFORMANCE OF LUMINAOS IS WITH THE USER.

Some jurisdictions do not allow the exclusion of implied warranties, so the above exclusion may not apply to you. In such jurisdictions, any implied warranties are limited in duration to ninety (90) days from the date of first use. This warranty gives you specific legal rights, and you may have other rights that vary from jurisdiction to jurisdiction.

### Limitation of Liability

IN NO EVENT SHALL THE DEVELOPERS, CONTRIBUTORS, OR COPYRIGHT HOLDERS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF LUMINAOS, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.

Some jurisdictions do not allow the limitation or exclusion of liability for incidental or consequential damages, so the above limitation may not apply to you. In such jurisdictions, the total liability of the developers and contributors shall be limited to the greatest extent permitted by applicable law.

### Educational Purpose Disclaimer

LuminaOS is primarily an educational project intended to demonstrate operating system concepts and provide a learning resource for students, developers, and enthusiasts. The software is not designed, tested, or certified for use in critical systems, safety-critical applications, medical devices, or environments where failure could cause harm, injury, or death. Users should not deploy LuminaOS in production environments, high-availability systems, or any application where reliability is essential.

### Third-Party Components

LuminaOS may incorporate or link to third-party software components, each subject to their respective licenses. Users are responsible for reviewing and complying with all applicable third-party licenses. The LuminaOS license applies only to components developed as part of this project and does not extend to third-party dependencies.

### Security Considerations

As an educational project, LuminaOS may not implement all security measures found in production operating systems. Users should not rely on LuminaOS for secure computing in threat environments. While LuminaOS includes security features such as process isolation and encrypted communication through Tor and VPN applications, the overall security posture has not been formally audited. Users with specific security requirements should use established operating systems with proven security implementations.

### Trademarks

LuminaOS and the LuminaOS logo are trademarks of the project maintainers. Use of these marks without permission in connection with derivative works, commercial products, or services is prohibited. References to third-party products and services are for informational purposes only and do not constitute endorsement or affiliation.

### General Provisions

This legal disclaimer constitutes the entire agreement between you and the LuminaOS project regarding your use of LuminaOS. If any provision of this disclaimer is found to be unenforceable, the remaining provisions shall remain in full force and effect. This disclaimer shall be governed by and construed in accordance with applicable law, without regard to conflict of law principles.

**BY USING LUMINAOS, YOU ACKNOWLEDGE THAT YOU HAVE READ THIS LEGAL DISCLAIMER, UNDERSTAND ITS TERMS, AND AGREE TO BE BOUND BY ITS CONDITIONS.**

---

<p align="center">
  <strong>LuminaOS - Illuminating Operating System Development</strong>
</p>

<p align="center">
  GitHub: https://github.com/lumina-os/lumina-os<br>
  Documentation: https://docs.lumina-os.dev
</p>
