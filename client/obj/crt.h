/* generated from: obj/CALC2PC.o */
#define HAS_INIT_ARRAY 0
#define HAS_FINI_ARRAY 0
#define HAS_CLOCK 0
#define HAS_ABORT 0
#define HAS_EXIT 0
#define HAS_C99__EXIT 0
#define HAS_RUN_PRGM 0
#define HAS_MAIN_ARGC_ARGV 0
#define HAS_ATEXIT 0
#ifdef __ASSEMBLER__
.macro LIBLOAD_LIBS
	.global __libload_library_USBDRVCE
	.type __libload_library_USBDRVCE, @object
__libload_library_USBDRVCE:
	.db 0xC0, "USBDRVCE", 0, 0
	.global _usb_Init
	.type _usb_Init, @function
_usb_Init:
	jp 0
	.global _usb_Cleanup
	.type _usb_Cleanup, @function
_usb_Cleanup:
	jp 3
	.global _usb_HandleEvents
	.type _usb_HandleEvents, @function
_usb_HandleEvents:
	jp 9
	.global _usb_RefDevice
	.type _usb_RefDevice, @function
_usb_RefDevice:
	jp 18
	.global _usb_UnrefDevice
	.type _usb_UnrefDevice, @function
_usb_UnrefDevice:
	jp 21
	.global _usb_ResetDevice
	.type _usb_ResetDevice, @function
_usb_ResetDevice:
	jp 39
	.global _usb_GetConfigurationDescriptorTotalLength
	.type _usb_GetConfigurationDescriptorTotalLength, @function
_usb_GetConfigurationDescriptorTotalLength:
	jp 51
	.global _usb_GetDescriptor
	.type _usb_GetDescriptor, @function
_usb_GetDescriptor:
	jp 54
	.global _usb_SetConfiguration
	.type _usb_SetConfiguration, @function
_usb_SetConfiguration:
	jp 69
	.global _usb_GetDeviceEndpoint
	.type _usb_GetDeviceEndpoint, @function
_usb_GetDeviceEndpoint:
	jp 84
	.global _usb_GetRole
	.type _usb_GetRole, @function
_usb_GetRole:
	jp 114
	.global _usb_Transfer
	.type _usb_Transfer, @function
_usb_Transfer:
	jp 123
	.global _usb_ScheduleTransfer
	.type _usb_ScheduleTransfer, @function
_usb_ScheduleTransfer:
	jp 129
.endm
#endif
#define HAS_LIBLOAD 1
