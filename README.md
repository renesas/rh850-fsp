## Overview

Flexible Software Package (FSP) for Renesas RH850 MCU Family

FSP is the next generation MCU software package from Renesas, that enables secure devices and IoT connectivity through production ready peripheral drivers, FreeRTOS, and portable middleware stacks.
FSP includes best-in-class HAL drivers with high performance and low memory footprint. Middleware stacks with FreeRTOS integration are included to ease implementation of complex modules like communication and security.
The e² studio IDE provides support with intuitive configurators and intelligent code generation to make programming and debugging easier and faster.

FSP uses an open software ecosystem and provides flexibility in using your preferred RTOS, legacy code, and third-party ecosystem solutions.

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

#### If using Renesas Advanced Smart Configurator (RASC) with IAR Embedded Workbench or Green Hills MULTI

1. Download the RASC installer for your operating system from the Assets section of the [current release](https://github.com/renesas/rh850-fsp/releases/tag/v1.1.0).
2. Read the FSP documentation (`fsp_documentation_v1.1.0.zip` in the Assets section) for the module user's guides.

### Starting Development

1. Open e² studio and click File > New > C/C++ Project.
2. In the window that pops up, choose Renesas RH850 in the left pane.

### Related Links

FSP Releases : https://github.com/renesas/rh850-fsp/releases

FSP Documentation : https://renesas.github.io/rh850-fsp

RH850 Webpage: https://www.renesas.com/en/products/microcontrollers-microprocessors/rh850-automotive-mcus

RH850 Product Support Forum: https://community.renesas.com/mcu/rh850/

RH850 Product Information (FSP webpage): https://www.renesas.com/us/en/products/microcontrollers-microprocessors/rh850-automotive-mcus

e² studio : https://www.renesas.com/us/en/software-tool/e-studio

Knowledge Base: https://en-support.renesas.com/knowledgeBase/category/31407

Support: www.renesas.com/support