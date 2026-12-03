## Overview

The Renesas Flexible Software Package (FSP) for the RH850 U2x Family of microcontrollers provides a quick and versatile way to create software for secure connected devices for automotive and is specifically optimized for the architecture of the RH850 U2x microcontrollers. It features ready-to-use middleware stacks and protocols. A board Support Package (BSP) provides start-up and initialization code for the MCUs and the development kits from Renesas, and Hardware Abstraction Layer (HAL) drivers for all peripherals. These drivers are not only high performance but also have a very small memory footprint.

All drivers and middleware functions can be accessed through an easy-to-use Application Programming Interfaces (APIs), allowing for effortless interchangeability, and working with Real-Time Operating Systems (RTOS) as well as with bare metal implementations. The source code of FSP package is fully public and open but is limited to Renesas hardware.

In addition to the software mentioned above, the FSP also includes FreeRTOS™ from Amazon as a Real-Time Operating System. This integration provides a standard interface that enables the flexibility to use any RTOS while maintaining the benefits of the FSP.

### Current Release

[FSP v1.1.0](https://github.com/renesas/rh850-fsp/releases/tag/v1.1.0)

### Supported RH850 MCU

- RH850/U2Ax, U2Bx, U2Cx

### Supported Software Packaged with FSP

For a list of software modules packaged with FSP, see [Supported Software](SUPPORTED_SOFTWARE.md).

### Product Security Advisories

[Product Security Advisories](https://github.com/renesas/rh850-fsp/issues?q=label%3Aproduct_security_advisory) for FSP and third party software (where available) are tagged with the 'product_security_advisory' label. Please check these issues for information from the respective vendors for affected versions and a recommended workaround or patch upgrade.

### Known Issues

[Visit GitHub Issues for this project.](https://github.com/renesas/rh850-fsp/issues)

[Critical issues](https://github.com/renesas/rh850-fsp/issues?q=label%3Acritical+is%3Aclosed) that cause an MCU to operate out of the hardware manual documented specifications are tagged with the 'critical' label. Please check critical issues before going to production for a workaround or recommended patch upgrade.

### Setup Instructions

#### For existing users that are using FSP with e² studio

- FSP versions of v1.1.0 and later require a minimum e² studio version of 2026-10.1.

If you have already installed a previous FSP release that included e² studio then you can download the packs separately. These are available for download under the Assets section for each release. There is a zipped version, RH850_FSP_Packs_\<version\>.zip, that will work on any supported OS. There is also a self-extracting installer version, RH850_FSP_Packs_\<version\>.exe, that will work on Windows.

When using the zipped version of the packs the zip file should be extracted into the e² studio support area. This directory is typically found under the user's home directory with a path such as `~/.eclipse/com.renesas.platform_2047834950`. The number on the end of the path is unique to each e² studio installation. If you have two e² studio installations then you will have two directories with names of the format `~/.eclipse/com.renesas.platform_<unique_number>`. Please note that e² studio must have been run at least once for this directory to be created. You can find the support area for a particular e² studio installation by clicking `Help >> About e² studio`. In the window that pops up click `Installation Details` and choose the `Support Folders` tab. The e² studio support area path will be shown.

#### For new users that are using FSP with e² studio

1. Download the FSP with e² studio Installer from the Assets section of the [current release](https://github.com/renesas/rh850-fsp/releases/tag/v1.1.0).
2. Run the installer. This will install the e² studio tool, FSP packs and other tools included in the installer. Make sure a supported compiler is installed, see the release notes of the current release for the supported compilers and versions.

#### If using RH850 Smart Configurator with IAR Embedded Workbench or Green Hills MULTI and VS Code

1. Download the RH850 Smart Configurator installer for your operating system from the Assets section of the [current release](https://github.com/renesas/rh850-fsp/releases/tag/v1.1.0).
2. See Quick Start Guide (available from the RH850 Smart Configurator Help menu).

### Starting Development

1. Open e² studio and click File > New > C/C++ Project.
2. In the window that pops up, choose Renesas RH850 in the left pane.

### Related Links

FSP Releases : https://github.com/renesas/rh850-fsp/releases

FSP Documentation : https://renesas.github.io/rh850-fsp

RH850 Webpage: http://renesas.com/rh850-fsp (Under Construction)

RH850 Product Support Forum: https://community.renesas.com/mcu/rh850/

RH850 Product Information : https://www.renesas.com/us/en/products/microcontrollers-microprocessors/rh850-automotive-mcus

e² studio : https://www.renesas.com/us/en/software-tool/e-studio

Knowledge Base: https://en-support.renesas.com/knowledgeBase/category/31407

Support: www.renesas.com/support