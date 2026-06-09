#ifndef AMNI_EFI_H
#define AMNI_EFI_H
#include<stdint.h>
typedef uint16_t efi_char16_t;
typedef uint64_t efi_status_t;
typedef void* efi_handle_t;
typedef uint64_t efi_tpl_t;
typedef uint64_t efi_physical_address_t;
typedef uint64_t efi_virtual_address_t;
typedef void* efi_event_t;
typedef struct{uint32_t d1;uint16_t d2;uint16_t d3;uint8_t d4[8];}efi_guid_t;
#define EFI_SUCCESS 0
#define EFI_NOT_READY 0x8000000000000006ULL
#define EFI_NOT_FOUND 0x800000000000000EULL
#define EFI_BLACK 0x00
#define EFI_BLUE 0x01
#define EFI_GREEN 0x02
#define EFI_CYAN 0x03
#define EFI_RED 0x04
#define EFI_MAGENTA 0x05
#define EFI_BROWN 0x06
#define EFI_LGRAY 0x07
#define EFI_DGRAY 0x08
#define EFI_LBLUE 0x09
#define EFI_LGREEN 0x0A
#define EFI_LCYAN 0x0B
#define EFI_LRED 0x0C
#define EFI_LMAGENTA 0x0D
#define EFI_YELLOW 0x0E
#define EFI_WHITE 0x0F
#define EFI_BG_BLACK 0x00
#define EFI_BG_BLUE 0x10
#define EFI_BG_GREEN 0x20
#define EFI_BG_CYAN 0x30
#define EFI_ATTR(fg,bg) ((fg)|((bg)<<4))
#define SCAN_NULL 0x00
#define SCAN_UP 0x01
#define SCAN_DOWN 0x02
#define SCAN_RIGHT 0x03
#define SCAN_LEFT 0x04
#define SCAN_TAB 0x05
#define SCAN_ESC 0x17
#define SCAN_F1 0x0B
#define SCAN_F2 0x0C
#define SCAN_F3 0x0D
#define SCAN_F4 0x0E
#define SCAN_F5 0x0F
#define SCAN_F6 0x10
#define SCAN_F7 0x11
#define SCAN_F8 0x12
#define SCAN_F9 0x13
#define SCAN_F10 0x14
typedef struct{uint16_t scan_code;efi_char16_t unicode_char;}efi_input_key_t;
struct efi_simple_text_input_protocol{
efi_status_t(*reset)(struct efi_simple_text_input_protocol*,uint8_t);
efi_status_t(*read_key_stroke)(struct efi_simple_text_input_protocol*,efi_input_key_t*);
efi_event_t wait_for_key;
};
typedef struct{
uint8_t scan_code_raw;uint8_t _pad1;uint16_t scan_code;efi_char16_t unicode_char;
uint32_t shift_state;uint8_t toggle_state;uint8_t _pad2[3];
}efi_key_data_t;
typedef struct efi_simple_text_input_ex{
efi_status_t(*reset)(struct efi_simple_text_input_ex*,uint8_t);
efi_status_t(*read_key_stroke_ex)(struct efi_simple_text_input_ex*,efi_key_data_t*);
efi_event_t wait_for_key_ex;
void*set_state;void*register_key;void*unregister_key;
}efi_text_input_ex_t;
struct efi_simple_text_output_protocol{
void* reset;
efi_status_t(*output_string)(struct efi_simple_text_output_protocol*,efi_char16_t*);
void* test_string;void* query_mode;void* set_mode;
efi_status_t(*set_attribute)(struct efi_simple_text_output_protocol*,uint64_t);
efi_status_t(*clear_screen)(struct efi_simple_text_output_protocol*);
efi_status_t(*set_cursor_position)(struct efi_simple_text_output_protocol*,uint64_t,uint64_t);
efi_status_t(*enable_cursor)(struct efi_simple_text_output_protocol*,uint8_t);
void* mode;
};
typedef enum{EfiReservedMemoryType,EfiLoaderCode,EfiLoaderData,EfiBootServicesCode,EfiBootServicesData,EfiRuntimeServicesCode,EfiRuntimeServicesData,EfiConventionalMemory,EfiUnusableMemory,EfiACPIReclaimMemory,EfiACPIMemoryNVS,EfiMemoryMappedIO,EfiMemoryMappedIOPortSpace,EfiPalCode,EfiPersistentMemory,EfiMaxMemoryType}efi_memory_type_t;
typedef struct{uint32_t type;efi_physical_address_t phys_start;efi_virtual_address_t virt_start;uint64_t num_pages;uint64_t attribute;}efi_memory_descriptor_t;
#define EVT_TIMER 0x80000000
#define EVT_NOTIFY_WAIT 0x00000100
typedef enum{TimerCancel,TimerPeriodic,TimerRelative}efi_timer_delay_t;
typedef void(*efi_event_notify_t)(efi_event_t,void*);
typedef enum{EfiBltVideoFill,EfiBltVideoToBltBuffer,EfiBltBufferToVideo,EfiBltVideoToVideo}efi_gop_blt_op_t;
typedef enum{PixelRGBX,PixelBGRX,PixelBitMask,PixelBltOnly}efi_gop_pixel_format_t;
typedef struct{uint8_t b,g,r,a;}efi_gop_pixel_t;
typedef struct{uint32_t version;uint32_t w;uint32_t h;efi_gop_pixel_format_t fmt;uint32_t pix_mask[4];uint32_t stride;}efi_gop_mode_info_t;
typedef struct{uint32_t max_mode;uint32_t mode;efi_gop_mode_info_t* info;uint64_t info_sz;efi_physical_address_t fb_base;uint64_t fb_sz;}efi_gop_mode_t;
struct efi_gop{
efi_status_t(*query_mode)(struct efi_gop*,uint32_t,uint64_t*,efi_gop_mode_info_t**);
efi_status_t(*set_mode)(struct efi_gop*,uint32_t);
efi_status_t(*blt)(struct efi_gop*,efi_gop_pixel_t*,efi_gop_blt_op_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
efi_gop_mode_t* mode;
};
typedef struct{int32_t x;int32_t y;int32_t z;}efi_pointer_movement_t;
typedef struct{uint64_t res_x;uint64_t res_y;uint64_t res_z;uint8_t left;uint8_t right;}efi_pointer_mode_t;
typedef struct{int32_t rx;int32_t ry;int32_t rz;uint8_t left;uint8_t right;}efi_pointer_state_t;
struct efi_simple_pointer{
efi_status_t(*reset)(struct efi_simple_pointer*,uint8_t);
efi_status_t(*get_state)(struct efi_simple_pointer*,efi_pointer_state_t*);
efi_event_t wait_for_input;
efi_pointer_mode_t* mode;
};
typedef struct{uint64_t cur_x;uint64_t cur_y;uint64_t cur_z;uint32_t active_buttons;}efi_abs_pointer_state_t;
typedef struct{uint64_t min_x;uint64_t min_y;uint64_t min_z;uint64_t max_x;uint64_t max_y;uint64_t max_z;uint32_t attrs;}efi_abs_pointer_mode_t;
struct efi_absolute_pointer{
efi_status_t(*reset)(struct efi_absolute_pointer*,uint8_t);
efi_status_t(*get_state)(struct efi_absolute_pointer*,efi_abs_pointer_state_t*);
efi_event_t wait_for_input;
efi_abs_pointer_mode_t* mode;
};
typedef struct __attribute__((packed)){uint8_t request_type;uint8_t request;uint16_t value;uint16_t index;uint16_t length;}efi_usb_device_request_t;
typedef struct __attribute__((packed)){uint8_t length;uint8_t type;uint8_t iface_num;uint8_t alt;uint8_t num_ep;uint8_t iclass;uint8_t isubclass;uint8_t iproto;uint8_t istr;}efi_usb_iface_desc_t;
typedef struct __attribute__((packed)){uint8_t length;uint8_t type;uint8_t ep_addr;uint8_t attrs;uint16_t max_pkt;uint8_t interval;}efi_usb_ep_desc_t;
typedef efi_status_t(*efi_async_usb_xfer_cb)(void*,uint64_t,void*,uint32_t);
struct efi_usb_io{
efi_status_t(*control_transfer)(struct efi_usb_io*,efi_usb_device_request_t*,int,uint32_t,void*,uint64_t,uint32_t*);
void* bulk_transfer;
efi_status_t(*async_interrupt_transfer)(struct efi_usb_io*,uint8_t,uint8_t,uint64_t,uint64_t,efi_async_usb_xfer_cb,void*);
efi_status_t(*sync_interrupt_transfer)(struct efi_usb_io*,uint8_t,void*,uint64_t*,uint64_t,uint32_t*);
void* isochronous_transfer;
void* async_isochronous_transfer;
void* get_device_descriptor;
void* get_config_descriptor;
efi_status_t(*get_interface_descriptor)(struct efi_usb_io*,efi_usb_iface_desc_t*);
efi_status_t(*get_endpoint_descriptor)(struct efi_usb_io*,uint8_t,efi_usb_ep_desc_t*);
void* get_string_descriptor;
void* get_supported_languages;
void* port_reset;
};
typedef struct{uint16_t year;uint8_t month;uint8_t day;uint8_t hour;uint8_t minute;uint8_t second;uint8_t pad1;uint32_t nanosecond;int16_t timezone;uint8_t daylight;uint8_t pad2;}efi_time_t;
typedef enum{EfiResetCold=0,EfiResetWarm=1,EfiResetShutdown=2}efi_reset_type_t;
struct efi_runtime_services{
char hdr[24];
efi_status_t(*get_time)(efi_time_t*,void*);
void*set_time;void*get_wakeup_time;void*set_wakeup_time;
void*set_virtual_address_map;void*convert_pointer;
void*get_variable;void*get_next_variable_name;void*set_variable;
void*get_next_high_monotonic_count;
void(*reset_system)(efi_reset_type_t,efi_status_t,uint64_t,void*);
};
struct efi_boot_services{
char hdr[24];
efi_tpl_t(*raise_tpl)(efi_tpl_t);
void(*restore_tpl)(efi_tpl_t);
efi_status_t(*allocate_pages)(uint32_t,efi_memory_type_t,uint64_t,efi_physical_address_t*);
efi_status_t(*free_pages)(efi_physical_address_t,uint64_t);
efi_status_t(*get_memory_map)(uint64_t*,efi_memory_descriptor_t*,uint64_t*,uint64_t*,uint32_t*);
efi_status_t(*allocate_pool)(efi_memory_type_t,uint64_t,void**);
efi_status_t(*free_pool)(void*);
efi_status_t(*create_event)(uint32_t,efi_tpl_t,efi_event_notify_t,void*,efi_event_t*);
efi_status_t(*set_timer)(efi_event_t,efi_timer_delay_t,uint64_t);
efi_status_t(*wait_for_event)(uint64_t,efi_event_t*,uint64_t*);
void* signal_event;void* close_event;efi_status_t(*check_event)(efi_event_t);
void* install_protocol_interface;void* reinstall_protocol_interface;void* uninstall_protocol_interface;
efi_status_t(*handle_protocol)(efi_handle_t,efi_guid_t*,void**);void* reserved;void* register_protocol_notify;void* locate_handle;void* locate_device_path;void* install_configuration_table;
void* image_load;void* image_start;void* exit;void* image_unload;void* exit_boot_services;
void* get_next_monotonic_count;
efi_status_t(*stall)(uint64_t);
efi_status_t(*set_watchdog_timer)(uint64_t,uint64_t,uint64_t,efi_char16_t*);
efi_status_t(*connect_controller)(efi_handle_t,efi_handle_t*,void*,uint8_t);
void* disconnect_controller;
void* open_protocol;void* close_protocol;void* open_protocol_info;
void* protocols_per_handle;
efi_status_t(*locate_handle_buffer)(uint32_t,efi_guid_t*,void*,uint64_t*,efi_handle_t**);
efi_status_t(*locate_protocol)(efi_guid_t*,void*,void**);
};
struct efi_system_table{
char hdr[24];
efi_char16_t* fw_vendor;uint32_t fw_rev;void* con_in_handle;
struct efi_simple_text_input_protocol* con_in;
void* con_out_handle;
struct efi_simple_text_output_protocol* con_out;
void* std_err_handle;void* std_err;
struct efi_runtime_services* runtime_services;
struct efi_boot_services* boot_services;
uint64_t nr_table_entries;void* cfg_table;
};
#define EFI_GOP_GUID (efi_guid_t){0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}}
#define EFI_POINTER_GUID (efi_guid_t){0x31878c87,0x0b75,0x11d5,{0x9a,0x4f,0x00,0x90,0x27,0x3f,0xc1,0x4d}}
#define EFI_ABS_POINTER_GUID (efi_guid_t){0x8d59d32b,0xc655,0x4ae9,{0x9b,0x15,0xf2,0x59,0x04,0x99,0x2a,0x43}}
/* EFI Simple Network Protocol */
#define EFI_SNP_GUID (efi_guid_t){0xA19832B9,0xAC25,0x11D3,{0x9A,0x2D,0x00,0x90,0x27,0x3F,0xC1,0x4D}}
typedef struct{uint8_t addr[32];}efi_mac_addr_t;
typedef struct{uint8_t addr[4];}efi_ipv4_addr_t;
typedef struct{
uint32_t state;uint32_t hw_addr_size;uint32_t media_header_size;uint32_t max_packet_size;
uint32_t nv_ram_size;uint32_t nv_ram_access_size;
uint32_t receive_filter_mask;uint32_t receive_filter_setting;
uint32_t max_mcast_filter_count;uint32_t mcast_filter_count;
efi_mac_addr_t mcast_filter[16];
efi_mac_addr_t current_address;efi_mac_addr_t broadcast_address;efi_mac_addr_t permanent_address;
uint8_t if_type;uint8_t mac_addressable;uint8_t media_present;uint8_t media_present_supported;
}efi_snp_mode_t;
struct efi_snp{uint64_t revision;
efi_status_t(*start)(struct efi_snp*);
efi_status_t(*stop)(struct efi_snp*);
efi_status_t(*initialize)(struct efi_snp*,uint64_t,uint64_t);
efi_status_t(*reset)(struct efi_snp*,uint8_t);
efi_status_t(*shutdown)(struct efi_snp*);
efi_status_t(*receive_filters)(struct efi_snp*,uint32_t,uint32_t,uint8_t,uint64_t,efi_mac_addr_t*);
efi_status_t(*station_address)(struct efi_snp*,uint8_t,efi_mac_addr_t*);
efi_status_t(*statistics)(struct efi_snp*,uint8_t,uint64_t*,void*);
efi_status_t(*mcast_ip_to_mac)(struct efi_snp*,uint8_t,void*,efi_mac_addr_t*);
efi_status_t(*nv_data)(struct efi_snp*,uint8_t,uint64_t,uint64_t,void*);
efi_status_t(*get_status)(struct efi_snp*,uint32_t*,void**);
efi_status_t(*transmit)(struct efi_snp*,uint64_t,uint64_t,void*,efi_mac_addr_t*,efi_mac_addr_t*,uint16_t*);
efi_status_t(*receive)(struct efi_snp*,uint64_t*,uint64_t*,void*,efi_mac_addr_t*,efi_mac_addr_t*,uint16_t*);
efi_event_t wait_for_packet;
efi_snp_mode_t*mode;
};
#define EFI_SNP_RECEIVE_UNICAST 0x01
#define EFI_SNP_RECEIVE_MULTICAST 0x02
#define EFI_SNP_RECEIVE_BROADCAST 0x04
#define EFI_SNP_RECEIVE_PROMISCUOUS 0x08
#endif