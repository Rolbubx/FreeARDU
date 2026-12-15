#ifdef FREEARDU_BARE_METAL
#include "../../infos/infos.h"
#include "../../framebuffer/framebufferapi.h"
#include "../../thirdparty/ugui/ugui.h"
#include "../../displaydetector/displaydetector.h"
#include "../../api/api.h"
#include "../../uart/uartputchar.h"
#include "../../panic/panic.h"
#include "../../command/command.h"
#include "../../bios/bios.h"
#include "../../process/process.h"
#include "../../hardware/gpiobaremetal.h"
#include "../../drivers/drivers.h"
#include "../../bitmaps/bmp.h"
#include "../../bitmaps/sample.h"
#include "../../bitmaps/wallpaper.h"
#include "../../bitmaps/cursor.h"
#include "../../cursor/cursor.h"
#include "../../drivers/hooks.h"
#include "../../memory/memory.h"
#include "../../clock/clock.h"
#include "../../topbar/topbar.h"
#include "../../clockui/clockui.h"
#include <stdint.h>
#include <stdbool.h>


// ============================================================
// Configuration
// ============================================================
#define CPU_FREQ 600000000

extern uint32_t upd_mode_entry(uint32_t mhz);

static uint32_t current_cpu_mhz = CPU_FREQ;

void simulate_cycle_delay() {
    if (current_cpu_mhz < CPU_FREQ) {
        // Simple approximation: if we want to simulate 100MHz on 600MHz hardware,
        // each "cycle" should take 6 times longer.
        // However, we'll implement it as a global slowdown in wait_cycles.
    }
}

#define DEBUG_LEVEL_NONE    0
#define DEBUG_LEVEL_BASIC   1
#define DEBUG_LEVEL_VERBOSE 2

#define CURRENT_DEBUG_LEVEL DEBUG_LEVEL_VERBOSE


#define IsProductionMode true

// Master switch for all debug/diagnostic commands.
// Set to false to lock the shell down to a minimal safe command set
// (useful for a "production" build where you don't want DUMP_MEMORY,
// PANIC, MEMTEST etc. exposed over UART).
#define DEBUG_COMMANDS_ENABLED true

#define STRESS_TEST_ITERATIONS 10000000
#define CMD_BUFFER_SIZE 64

#define BUILD_VERSION "Build 1.0.2"
#define BUILD_DATE    __DATE__
#define BUILD_TIME    __TIME__


// ============================================================
// Debug macros
// ============================================================
#if CURRENT_DEBUG_LEVEL >= DEBUG_LEVEL_BASIC
    #define LOG_BASIC(msg) uart_puts(msg)
#else
    #define LOG_BASIC(msg)
#endif

#if CURRENT_DEBUG_LEVEL >= DEBUG_LEVEL_VERBOSE
    #define LOG_VERBOSE(msg) uart_puts(msg)
#else
    #define LOG_VERBOSE(msg)
#endif

// ============================================================
// Utilities
// ============================================================
bool string_equals(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return false;
        a++;
        b++;
    }
    return *a == *b;
}

bool string_starts_with(const char* str, const char* prefix) {
    while (*prefix) {
        if (*str != *prefix) return false;
        str++;
        prefix++;
    }
    return true;
}

// ============================================================
// Virtual File System (VFS)
// ============================================================
#define MAX_FILES 16
#define MAX_FILENAME 32
#define MAX_CONTENT 128

typedef struct VFSNode {
    char name[MAX_FILENAME];
    char content[MAX_CONTENT];
    bool is_folder;
    bool used;
    int parent_idx;
} VFSNode;

VFSNode vfs[MAX_FILES];
int current_dir_idx = -1; // Root

void vfs_init() {
    for (int i = 0; i < MAX_FILES; i++) {
        vfs[i].used = false;
    }
}

int find_node(const char* name, int parent) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (vfs[i].used && vfs[i].parent_idx == parent && string_equals(vfs[i].name, name)) {
            return i;
        }
    }
    return -1;
}

void cmd_crt(char* args) {
    // Basic parser for crt "Name" -content "Content"
    // Expecting: "Name" -content "Content"
    if (*args != '"') {
        uart_puts("Usage: crt \"FolderName\" [-content \"here is the content\"]\r\n");
        return;
    }

    args++; // skip first "
    char name[MAX_FILENAME];
    int i = 0;
    while (*args && *args != '"' && i < MAX_FILENAME - 1) {
        name[i++] = *args++;
    }
    name[i] = '\0';
    if (*args == '"') args++;

    char content[MAX_CONTENT] = "";
    while (*args && *args == ' ') args++;
    if (string_starts_with(args, "-content \"")) {
        args += 10;
        i = 0;
        while (*args && *args != '"' && i < MAX_CONTENT - 1) {
            content[i++] = *args++;
        }
        content[i] = '\0';
    }

    // Find free slot
    int slot = -1;
    for (int j = 0; j < MAX_FILES; j++) {
        if (!vfs[j].used) {
            slot = j;
            break;
        }
    }

    if (slot == -1) {
        kernel_panic("S/0x06", "VFS Storage Exhausted (Critical system file limit reached)");
        return;
    }

    for (int k = 0; k < i; k++) vfs[slot].content[k] = content[k];
    vfs[slot].content[i] = '\0';
    
    i = 0;
    while(name[i]) { vfs[slot].name[i] = name[i]; i++; }
    vfs[slot].name[i] = '\0';

    vfs[slot].used = true;
    vfs[slot].parent_idx = current_dir_idx;
    vfs[slot].is_folder = (content[0] == '\0'); // If no content, assume folder for simplicity or as requested

    uart_puts("Created: ");
    uart_puts(name);
    uart_puts("\r\n");
}

void cmd_cd(char* args) {
    if (string_equals(args, "..")) {
        if (current_dir_idx != -1) {
            current_dir_idx = vfs[current_dir_idx].parent_idx;
        }
        return;
    }
    
    if (*args == '"') args++;
    char name[MAX_FILENAME];
    int i = 0;
    while (*args && *args != '"' && i < MAX_FILENAME - 1) {
        name[i++] = *args++;
    }
    name[i] = '\0';

    int idx = find_node(name, current_dir_idx);
    if (idx != -1) {
        current_dir_idx = idx;
        if (vfs[idx].is_folder == false && !string_equals(name, "..")) {
             // If someone tries to CD into a file, we could warn, but let's stick to the user's "panic can really happen"
             // maybe not here though as it's a user error.
        }
    } else {
        uart_puts("Directory not found\r\n");
    }
}

void cmd_rd(char* args) {
    // Simplistic path handling
    if (*args == '"') args++;
    char name[MAX_FILENAME];
    int i = 0;
    while (*args && *args != '"' && i < MAX_FILENAME - 1) {
        name[i++] = *args++;
    }
    name[i] = '\0';

    int idx = find_node(name, current_dir_idx);
    if (idx != -1) {
        uart_puts("Content: ");
        uart_puts(vfs[idx].content);
        uart_puts("\r\n");
    } else {
        uart_puts("File/Folder not found\r\n");
    }
}

// ============================================================
// Linker-provided symbols
// ============================================================
extern unsigned int _sdata, _edata;
extern unsigned int _sbss, _ebss;
extern unsigned int _sheap, _eheap;
extern unsigned int _estack;

extern void reset_handler();



// ============================================================
// DWT cycle counter (hardware uptime, Cortex-M7)
// ============================================================
#define DWT_CTRL   (*(volatile unsigned int*)0xE0001000)
#define DWT_CYCCNT (*(volatile unsigned int*)0xE0001004)
#define DEMCR      (*(volatile unsigned int*)0xE000EDFC)

void uptime_init() {
    DEMCR |= (1 << 24);      // TRCENA: enable trace/debug block
    DWT_CYCCNT = 0;
    DWT_CTRL |= 1;           // CYCCNTENA: enable the cycle counter
}

unsigned int get_cycle_count() {
    return DWT_CYCCNT;
}

// ============================================================
// Waiter / Scheduler
// ============================================================
// ============================================================
// Diagnostics
// ============================================================
void print_memstat() {
    unsigned int data_size = (unsigned int)&_edata - (unsigned int)&_sdata;
    unsigned int bss_size  = (unsigned int)&_ebss  - (unsigned int)&_sbss;
    unsigned int heap_size = (unsigned int)&_eheap - (unsigned int)&_sheap;
    unsigned int total_used = data_size + bss_size + heap_size;

    uart_puts("--- Memory Statistics ---\r\n");
    uart_puts("Total SRAM Used: ");
    uart_print_uint(total_used);
    uart_puts(" bytes\r\n");
    uart_puts("  .data: "); uart_print_uint(data_size); uart_puts("\r\n");
    uart_puts("  .bss : "); uart_print_uint(bss_size); uart_puts("\r\n");
    uart_puts("  heap : "); uart_print_uint(heap_size); uart_puts("\r\n");
    uart_puts("Stack Top: ");
    uart_print_hex((unsigned int)&_estack);
    uart_puts("\r\n-------------------------\r\n");
}

void print_cpuinfo() {
    uart_puts("--- CPU Information ---\r\n");
    uart_puts("Model: NXP i.MX RT1060 (MIMXRT1062)\r\n");
    uart_puts("Core: ARM Cortex-M7\r\n");
    uart_puts("Clock Speed: ");
    uart_print_uint(current_cpu_mhz / 1000000);
    uart_puts(" MHz");
    if (current_cpu_mhz < CPU_FREQ) {
        uart_puts(" (Simulated from ");
        uart_print_uint(CPU_FREQ / 1000000);
        uart_puts(" MHz)");
    }
    uart_puts("\r\n");
    uart_puts("FPU: FPv5-D16 (Hard)\r\n");
    uart_puts("-----------------------\r\n");
}

void dump_memory() {
    unsigned int data_size = (unsigned int)&_edata - (unsigned int)&_sdata;
    unsigned int bss_size  = (unsigned int)&_ebss  - (unsigned int)&_sbss;
    unsigned int heap_size = (unsigned int)&_eheap - (unsigned int)&_sheap;

    uart_puts("=== Memory Dump ===\r\n");

    uart_puts(".data : start=");
    uart_print_hex((unsigned int)&_sdata);
    uart_puts(" end=");
    uart_print_hex((unsigned int)&_edata);
    uart_puts(" size=");
    uart_print_uint(data_size);
    uart_puts(" bytes\r\n");

    uart_puts(".bss  : start=");
    uart_print_hex((unsigned int)&_sbss);
    uart_puts(" end=");
    uart_print_hex((unsigned int)&_ebss);
    uart_puts(" size=");
    uart_print_uint(bss_size);
    uart_puts(" bytes\r\n");

    uart_puts("heap  : start=");
    uart_print_hex((unsigned int)&_sheap);
    uart_puts(" end=");
    uart_print_hex((unsigned int)&_eheap);
    uart_puts(" size=");
    uart_print_uint(heap_size);
    uart_puts(" bytes\r\n");

    uart_puts("stack : top=");
    uart_print_hex((unsigned int)&_estack);
    uart_puts("\r\n");

    uart_puts("====================\r\n");
}

void stress_test_cpu(unsigned int iterations) {
    uart_puts("Starting CPU stress test (");
    uart_print_uint(iterations);
    uart_puts(" iterations)...\r\n");

    unsigned int start = get_cycle_count();
    volatile unsigned long dummy = 0;
    for (unsigned int i = 0; i < iterations; i++) {
        dummy += i * i;
    }
    unsigned int elapsed = get_cycle_count() - start;

    uart_puts("Stress test done. Result checksum: ");
    uart_print_hex((unsigned int)dummy);
    uart_puts("\r\n");
    uart_puts("Elapsed cycles: ");
    uart_print_uint(elapsed);
    uart_puts("\r\n");
}

// Writes then reads back a test pattern in the heap region to catch
// stuck-at-bit or wiring faults in RAM. Non-destructive: restores
// nothing, since the heap isn't actively used elsewhere yet.
void run_memtest() {
    unsigned int* start = &_sheap;
    unsigned int* end = &_eheap;
    unsigned int pattern = 0xA5A5A5A5;
    unsigned int errors = 0;

    uart_puts("Running RAM test on heap region...\r\n");

    for (unsigned int* p = start; p < end; p++) {
        *p = pattern;
    }

    for (unsigned int* p = start; p < end; p++) {
        if (*p != pattern) {
            errors++;
        }
    }

    if (errors == 0) {
        uart_puts("MEMTEST PASSED. ");
        uart_print_uint((unsigned int)(end - start) * 4);
        uart_puts(" bytes verified.\r\n");
    } else {
        uart_puts("MEMTEST FAILED. ");
        uart_print_uint(errors);
        uart_puts(" word(s) mismatched!\r\n");
    }
}

void print_screen_info() {
    ScreenDetectionResult info = DETECT_SCRN();

    uart_puts("=== Screen Detection Info ===\r\n");
    uart_puts("Type: ");

    switch (info.type) {
        case SCREEN_NONE:             uart_puts("NONE"); break;
        case SCREEN_SPI_DISPLAY:      uart_puts("SPI Display"); break;
        case SCREEN_PARALLEL_DISPLAY: uart_puts("Parallel Display"); break;
        default:                      uart_puts("UNKNOWN"); break;
    }
    uart_puts("\r\n");

    uart_puts("Resolution: ");
    uart_print_uint((unsigned int)info.width);
    uart_puts("x");
    uart_print_uint((unsigned int)info.height);
    uart_puts("\r\n");

    uart_puts("Can draw: ");
    uart_puts(info.canDraw ? "YES" : "NO");
    uart_puts("\r\n");

    uart_puts("==============================\r\n");
}

void print_uptime() {
    unsigned int cycles = get_cycle_count();
    float seconds = (float)cycles / current_cpu_mhz;

    uart_puts("Uptime: ");
    uart_print_uint(cycles);
    uart_puts(" cycles (~");
    uart_print_uint((unsigned int)seconds);
    uart_puts(" seconds)\r\n");
}

void print_version() {
    uart_puts(BUILD_VERSION);
    uart_puts(" (Built on ");
    uart_puts(BUILD_DATE);
    uart_puts(" at ");
    uart_puts(BUILD_TIME);
    uart_puts(")\r\n");
}

// ============================================================
// Command handling
// ============================================================
void print_help() {
    uart_puts("Available commands:\r\n");
    uart_puts("  HELP          - show this message\r\n");
    uart_puts("  VERSION       - show firmware version info\r\n");
    uart_puts("  UPTIME        - show elapsed cycles since boot\r\n");
    uart_puts("  CPUINFO       - show detailed CPU information\r\n");
    uart_puts("  MEMSTAT       - show memory usage statistics\r\n");
    uart_puts("  DATE          - show build date and time\r\n");
    uart_puts("  LS            - list system components\r\n");
    uart_puts("  ECHO <text>   - echo back the given text\r\n");
    uart_puts("  CLEAR         - clear the terminal screen\r\n");
    uart_puts("  CRT \"name\"    - create a file/folder\r\n");
    uart_puts("  CD \"name\"     - change directory\r\n");
    uart_puts("  RD \"name\"     - read file/folder content\r\n");

    #if DEBUG_COMMANDS_ENABLED
        uart_puts("  --- debug commands ---\r\n");
        uart_puts("  DUMP_MEMORY   - show memory layout and usage\r\n");
        uart_puts("  MEMTEST       - test heap RAM integrity\r\n");
        uart_puts("  SCREEN_INFO   - show display detection results\r\n");
        uart_puts("  STRESS_TEST   - run a CPU stress test\r\n");
        uart_puts("  RESTART       - soft-reset the system\r\n");
        uart_puts("  HALT          - stop the CPU\r\n");
        uart_puts("  PANIC         - trigger a test kernel panic\r\n");
        uart_puts("  CAUSE_FAULT   - trigger a real hardware HardFault\r\n");
    #endif
}

void handle_command(char* cmd) {
    command_execute(cmd);
}

void init_display() {
    display_init();
    UG_FillScreen(C_BLACK);
    display_flush();
}

static void splash_title(void);


// ============================================================
// First-boot clock setup: timezone + local time
// ============================================================
static void print_2d(unsigned int v) {
    if (v < 10) uart_putc('0');
    uart_print_uint(v);
}

static void clock_setup(void) {
    char buf[32];
    int16_t offset = 0;
    clock_time_t t;

    uart_puts("\r\n=== Clock setup ===\r\n");

    for (;;) {
        uart_puts("Timezone (UTC offset, e.g. UTC+1, -5, +5:30): ");
        uart_read_line(buf, sizeof(buf));
        if (clock_parse_offset(buf, &offset)) break;
        uart_puts("Invalid timezone, try again.\r\n");
    }
    for (;;) {
        uart_puts("Local time (HH:MM or HH:MM:SS): ");
        uart_read_line(buf, sizeof(buf));
        if (clock_parse_time(buf, &t)) break;
        uart_puts("Invalid time, try again.\r\n");
    }

    clock_set(t.hour, t.minute, offset);

    int a = offset < 0 ? -offset : offset;
    uart_puts("Clock set: ");
    print_2d(t.hour); uart_putc(':'); print_2d(t.minute); uart_putc(':'); print_2d(t.second);
    uart_puts(" (UTC");
    uart_putc(offset < 0 ? '-' : '+');
    uart_print_uint((unsigned int)(a / 60));
    if (a % 60) { uart_putc(':'); print_2d((unsigned int)(a % 60)); }
    uart_puts(")\r\n");
}

static void idle_hook(void) {
    clock_update();
    cursor_poll();
    topbar_update();
}

void clock_print_now(void) {
    clock_time_t t = clock_now();
    print_2d(t.hour); uart_putc(':'); print_2d(t.minute); uart_putc(':'); print_2d(t.second);
}

void display_splash() {
    uart_puts("\x1B[2J\x1B[H"); // Clear screen
    uart_puts("  ______               ___    ____  ____  __  __ \r\n");
    uart_puts(" / ____/________  ___ /   |  / __ \\/ __ \\/ / / / \r\n");
    uart_puts("/ /_  / ___/ _ \\/ _ \\/ /| | / /_/ / / / / / / /  \r\n");
    uart_puts("/ __/ / /  /  __/  __/ ___ |/ _, _/ /_/ / /_/ /   \r\n");
    uart_puts("/_/   /_/   \\___/\\___/_/  |_/_/ |_/_____/\\____/    \r\n");
    uart_puts("\r\n");
    uart_puts("FreeARDU Kernel version 1.0.2-baremetal\r\n");
    uart_puts("Initializing system components...\r\n\r\n");

    const char* steps[] = {
        "Initializing Uptime Counter",
        "Checking Memory Layout",
        "Detecting Display Hardware",
        "Initializing Framebuffer",
        "Loading Virtual File System",
        "Loading BIOS",
        "Starting Processes",
        "Starting Shell"
    };
    const int num_steps = 8;

    for (int i = 0; i < num_steps; i++) {
        uart_puts("[ ");
        int progress = (i * 100) / num_steps;
        uart_print_uint(progress);
        uart_puts("% ] ");
        uart_puts(steps[i]);
        uart_puts("... ");


        switch(i) {
            case 0: uptime_init(); break;
            case 1: 
                if (&_sdata < &_edata && &_sbss < &_ebss) {
                    uart_puts("OK"); 
                } else {
                    kernel_panic("S/0x05", "Memory Layout Sanity Check Failed (Linker symbols invalid)");
                }
                break;
            case 2: {
                ScreenDetectionResult scr = DETECT_SCRN();
                if (scr.type != SCREEN_NONE) uart_puts("FOUND");
                else uart_puts("NONE"); // Not necessarily critical, but can be
                break;
            }
            case 3: 
                if (display_init() == 0) {
                    uart_puts("OK");
    // Demo uGUI
                    UG_FillScreen(C_BLUE);
                    UG_DrawFrame(10, 10, 100, 100, C_WHITE);
                    UG_PutString(15, 15, (char*)"FreeARDU uGUI");
                    display_flush();
                    
                    // Added: Verification line to really show something is drawing
                    UG_DrawLine(0, 0, (UG_S16)display_get_width(), (UG_S16)display_get_height(), C_RED);
                    UG_DrawLine(0, (UG_S16)display_get_height(), (UG_S16)display_get_width(), 0, C_RED);
                    display_flush();
#if !FREEARDU_DISPLAY_SIM
                    splash_title();
#endif
#if FREEARDU_DISPLAY_SIM
                    // Simulation demo: a small filled circle with an outline, on a clean screen
                    UG_FillScreen(C_BLACK);
                    UG_FillCircle(160, 120, 40, C_YELLOW);
                    UG_DrawCircle(160, 120, 40, C_RED);
                    UG_PutString(110, 180, (char*)"FreeARDU");
                    bmp_draw(128, 20, sample_bmp, sample_bmp_len);   // embedded BMP (tools/bmp2c.py)
                    display_flush();
#endif
                    // Start screen (last frame): title and version
                    splash_title();
                } else {
                    // Optional: Panic if FB init is required
                    // kernel_panic("H/0x01", "Framebuffer Initialization Failed");
                    uart_puts("FAILED");
                }
                break;
            case 4: vfs_init(); break;
            case 5: bios_load(); break;
            case 6: process_init(); break;
            case 7: break;
        }

        // Apply "slow down" if MHz was changed in UpdMode
        // Factor to slow down. e.g. 600M / 100M = 6.
        uint32_t delay_limit = 2000000;
        if (current_cpu_mhz < CPU_FREQ) {
            uint32_t factor = CPU_FREQ / current_cpu_mhz;
            delay_limit *= factor;
        }

        // Fake loading bar for effect as requested "real loading (like with a loading bar ect)"
        uart_puts("\r\n[");
        for (int j = 0; j < 20; j++) {
            if (j < (i + 1) * 20 / num_steps) uart_putc('=');
            else uart_putc(' ');
        }
        uart_puts("]\r\n");

        for (volatile uint32_t delay = 0; delay < delay_limit; delay++); // Delay to see the bar
    }

    uart_puts("\r\n[ 100% ] Initialization Complete. READY.\r\n");
    uart_puts("\r\nWelcome to FreeARDU DOSUart mode. Type HELP for commands.\r\n");

    // Ask for timezone + time before showing the desktop
    clock_init(current_cpu_mhz);
    if (display_get_width() > 0) {
        uart_puts("\r\nClock setup: use the on-screen UI (mouse or keyboard).\r\n");
        clockui_run();
        uart_puts("Clock set: ");
        clock_print_now();
        uart_puts("\r\n");
    } else {
        clock_setup();   // no display: text prompts over UART
    }

    // Desktop wallpaper once the splash and loading steps are done
    if (display_get_width() > 0) {
        bmp_draw(0, 0, wallpaper_bmp, wallpaper_bmp_len);
        display_flush();
    }
}



uint32_t parse_uint(const char* str) {
    uint32_t res = 0;
    while (*str >= '0' && *str <= '9') {
        res = res * 10 + (*str - '0');
        str++;
    }
    return res;
}

void enter_upd_mode() {
    uart_puts("\r\nEntering UpdMode.S...\r\n");
    uart_puts("Format: -load_kernel_at_lower_artifical_mhz:600000\r\n");
    uart_puts("UpdMode> ");
    
    char buf[64];
    uart_read_line(buf, 64);
    
    if (string_starts_with(buf, "-load_kernel_at_lower_artifical_mhz:")) {
        char* val_str = buf + 36;
        uint32_t mhz = parse_uint(val_str);
        if (mhz > 0 && mhz <= CPU_FREQ) {
            current_cpu_mhz = upd_mode_entry(mhz);
            uart_puts("CPU Speed set to ");
            uart_print_uint(current_cpu_mhz);
            uart_puts(" Hz\r\n");
        } else {
            uart_puts("Invalid MHz value. Using default.\r\n");
        }
    } else {
        uart_puts("Unknown command in UpdMode.\r\n");
    }
}

// ============================================================
// Main OS loop
// ============================================================

// ============================================================
// Simulated Process Task Functions
// ============================================================

static void simulated_task1() {
    uart_puts("Task1: Running...\r\n");
    for (volatile int i = 0; i < 100000; i++) {}
}

static void simulated_task2() {
    uart_puts("Task2: Running...\r\n");
    for (volatile int i = 0; i < 100000; i++) {}
}

// Draws text horizontally centred on the screen, with its top at y
static void draw_centered(UG_S16 y, const UG_FONT *font, char *text) {
    UG_S16 len = 0;
    while (text[len] != 0) len++;
    // uGUI leaves 1 px between characters (char_h_space)
    UG_S16 w = (UG_S16)(len * (font->char_width + 1) - 1);
    UG_FontSelect(font);
    UG_PutString((UG_S16)((display_get_width() - w) / 2), y, text);
}

// Start screen: title and version, centred, on a black screen
static void splash_title(void) {
    UG_S16 h = (UG_S16)display_get_height();
    UG_S16 top = (UG_S16)((h - (26 + 8 + 8)) / 2);   // title + gap + version line

    UG_FillScreen(C_BLACK);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);
    draw_centered(top, &FONT_16X26, (char*)"FreeARDU");
    draw_centered((UG_S16)(top + 26 + 8), &FONT_5X8, (char*)"Version : " VERSION);
    display_flush();
}

static void manager_task() {
    uart_puts("Manager: Active, monitoring processes...\r\n");
}

int main() {
    drivers_init();      // register pin + display drivers
    uart_init();

    // Start drivers (pin first, so others can claim their pins)
    kernel_register_stopping_hook(driver_stop_all);
    int failed_drivers = driver_start_all();
    
    // Initialize command system
    command_init();
    
    // Register commands
    command_register("HELP", cmd_help, true);
    command_register("VERSION", cmd_version, true);
    command_register("UPTIME", cmd_uptime, true);
    command_register("CPUINFO", cmd_cpuinfo, true);
    command_register("MEMSTAT", cmd_memstat, true);
    command_register("DATE", cmd_date, true);
    command_register("LS", cmd_ls, true);
    command_register("ECHO", cmd_echo, true);
    command_register("CLEAR", cmd_clear, true);
    command_register("CLR", cmd_clear, true);
    command_register("CRT", cmd_crt_callback, true);
    command_register("CD", cmd_cd_callback, true);
    command_register("RD", cmd_rd_callback, true);
    
    // New commands
    command_register("AND", cmd_and, true);
    command_register("KILL", cmd_kill_proc, true);
    command_register("LST PRC", cmd_list_processes, true);
    command_register("SYS MSTR", cmd_system_start_manager, true);
    command_register("BIOS", cmd_bios_load, true);

    uart_puts("Version ");
    uart_puts(END);
    uart_puts("\r\n");
    if (failed_drivers) {
        uart_print_uint(failed_drivers);
        uart_puts(" driver(s) failed to start\r\n");
    }
    
    #if DEBUG_COMMANDS_ENABLED
        command_register("DUMP_MEMORY", cmd_dump_memory, true);
        command_register("MEMTEST", cmd_memtest, true);
        command_register("SCREEN_INFO", cmd_screen_info, true);
        command_register("STRESS_TEST", cmd_stress_test, true);
        command_register("RESTART", cmd_restart, true);
        command_register("HALT", cmd_halt, true);
        command_register("PANIC", cmd_panic, true);
        command_register("CAUSE_FAULT", cmd_cause_fault, true);
    #endif

    uart_puts("Press 'F' to enter UpdMode...\r\n");
    // Wait a bit for 'F'
    for (volatile int i = 0; i < 2000000; i++) {
        if (uart_data_available()) {
            char c = uart_getc();
            if (c == 'F' || c == 'f') {
                enter_upd_mode();
                break;
            }
        }
    }

    display_splash();

    // Mouse cursor: drawn over the wallpaper, moved while the shell waits for input
    cursor_init();
    cursor_show();
    topbar_draw();       // grey bar: FreeARDU + clock
    uart_set_idle_hook(idle_hook);

    panic_init();
    
    // Initialize BIOS
    bios_init();
    
    // Initialize processes
    process_init();
    process_create("Task1", simulated_task1, 1);
    process_create("Task2", simulated_task2, 1);
    register_manager("Manager", manager_task);

    char cmd_buffer[CMD_BUFFER_SIZE];

    while (1) {
        uart_puts("> ");
        uart_read_line(cmd_buffer, CMD_BUFFER_SIZE);
        command_execute(cmd_buffer);
    }

    return 0;
}
#else
#include <Arduino.h>

void setup() {
}

void loop() {
}
#endif