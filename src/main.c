#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "netshield_arch.h"

#define ID_PROGRAM_LIST 1001
#define ID_TRACE_LIST   1002
#define ID_REG_VIEW     1003
#define ID_ALU_A        1010
#define ID_ALU_B        1011
#define ID_ALU_OP       1012
#define ID_ALU_RESULT   1013
#define ID_ALU_CALC     1014
#define ID_MEM_ADDR     1020
#define ID_MEM_VALUE    1021
#define ID_MEM_READ     1022
#define ID_MEM_WRITE    1023
#define ID_MEM_RESET    1024
#define ID_MEM_STATS    1025
#define ID_RUN          1030
#define ID_STEP         1031
#define ID_RESET        1032
#define ID_STATUS       1033

static CPU g_cpu;
static MemorySystem g_memory;
static Instruction g_program[64];
static size_t g_program_count;

static const char *opcode_name(Opcode op) {
    static const char *names[] = {
        "NOP", "LDI", "LOAD", "STORE", "ADD", "SUB",
        "AND", "OR", "XOR", "NOT", "JMP", "JZ", "HALT"
    };
    return op <= OP_HALT ? names[op] : "UNKNOWN";
}

static void set_text(HWND parent, int id, const char *text) {
    SetWindowTextA(GetDlgItem(parent, id), text);
}

static void append_text(HWND control, const char *text) {
    SendMessageA(control, LB_ADDSTRING, 0, (LPARAM)text);
    int count = (int)SendMessageA(control, LB_GETCOUNT, 0, 0);
    if (count > 0)
        SendMessageA(control, LB_SETCURSEL, count - 1, 0);
}

static void clear_text(HWND control) {
    SendMessageA(control, LB_RESETCONTENT, 0, 0);
}

static void create_demo_program(void) {
    static const Instruction demo[] = {
        {OP_LDI, 12, "LDI"}, {OP_ADD, 7, "ADD"},
        {OP_STORE, 20, "STORE"}, {OP_LDI, 0, "LDI"},
        {OP_LOAD, 20, "LOAD"}, {OP_SUB, 4, "SUB"}, {OP_HALT, 0, "HALT"}
    };
    g_program_count = sizeof(demo) / sizeof(demo[0]);
    memcpy(g_program, demo, g_program_count * sizeof(Instruction));
}

static void reset_demo(HWND hwnd) {
    cpu_reset(&g_cpu);
    memory_reset(&g_memory);
    create_demo_program();

    HWND program = GetDlgItem(hwnd, ID_PROGRAM_LIST);
    clear_text(program);
    for (size_t i = 0; i < g_program_count; ++i) {
        char line[96];
        wsprintfA(line, "%02u  %-5s  %u", (unsigned)i,
                  opcode_name(g_program[i].opcode), g_program[i].operand);
        append_text(program, line);
    }

    HWND trace = GetDlgItem(hwnd, ID_TRACE_LIST);
    clear_text(trace);
    append_text(trace, "Simulation reset. Press Step or Run.");
    set_text(hwnd, ID_STATUS, "READY");
}

static void update_cpu_view(HWND hwnd) {
    char text[512];
    wsprintfA(text,
        "ACC  %3u  (0x%02X)\r\n"
        "R0   %3u    R1 %3u\r\n"
        "R2   %3u    R3 %3u\r\n"
        "PC   %3u    IR %3u\r\n"
        "MAR  %3u    MDR %3u\r\n"
        "FLAGS  Z=%d  C=%d  N=%d\r\n"
        "Cycles %I64u   State %s",
        g_cpu.acc, g_cpu.acc, g_cpu.r0, g_cpu.r1,
        g_cpu.r2, g_cpu.r3, g_cpu.pc, g_cpu.ir,
        g_cpu.mar, g_cpu.mdr, g_cpu.zero, g_cpu.carry,
        g_cpu.negative, g_cpu.cycles, g_cpu.halted ? "HALTED" : "READY");
    set_text(hwnd, ID_REG_VIEW, text);

    SendMessageA(GetDlgItem(hwnd, ID_PROGRAM_LIST), LB_SETCURSEL,
                 g_cpu.pc < g_program_count ? (WPARAM)g_cpu.pc : (WPARAM)-1, 0);

    char status[128];
    wsprintfA(status, g_cpu.halted ? "HALTED - ACC=%u" : "READY - ACC=%u", g_cpu.acc);
    set_text(hwnd, ID_STATUS, status);
}

static void update_memory_view(HWND hwnd) {
    char text[256];
    double hit_rate = g_memory.reads
        ? (100.0 * (double)g_memory.hits / (double)g_memory.reads) : 0.0;
    wsprintfA(text,
        "Reads %I64u   Writes %I64u\r\n"
        "Hits %I64u    Misses %I64u\r\n"
        "Hit rate: %.2f%%",
        g_memory.reads, g_memory.writes, g_memory.hits,
        g_memory.misses, hit_rate);
    set_text(hwnd, ID_MEM_STATS, text);
}

static BOOL parse_byte(HWND hwnd, int id, uint8_t *value) {
    char text[32];
    GetDlgItemTextA(hwnd, id, text, sizeof(text));
    char *end = NULL;
    long number = strtol(text, &end, 10);
    if (text[0] == '\0' || end == text || *end != '\0' || number < 0 || number > 255)
        return FALSE;
    *value = (uint8_t)number;
    return TRUE;
}

static void step_demo(HWND hwnd) {
    if (g_cpu.halted || g_cpu.pc >= g_program_count) {
        set_text(hwnd, ID_STATUS, "Program already halted");
        return;
    }

    unsigned int before_pc = g_cpu.pc;
    char line[160];
    wsprintfA(line, "Cycle %I64u | PC=%u | %s %u",
              g_cpu.cycles + 1, before_pc,
              opcode_name(g_program[before_pc].opcode),
              g_program[before_pc].operand);
    append_text(GetDlgItem(hwnd, ID_TRACE_LIST), line);

    cpu_step(&g_cpu, &g_memory, g_program, g_program_count);

    wsprintfA(line, "  -> ACC=%u PC=%u Z=%d C=%d N=%d",
              g_cpu.acc, g_cpu.pc, g_cpu.zero, g_cpu.carry, g_cpu.negative);
    append_text(GetDlgItem(hwnd, ID_TRACE_LIST), line);
    update_cpu_view(hwnd);
    update_memory_view(hwnd);
}

static void run_demo_gui(HWND hwnd) {
    while (!g_cpu.halted && g_cpu.pc < g_program_count)
        step_demo(hwnd);
}

static void calculate_alu(HWND hwnd) {
    uint8_t a, b;
    if (!parse_byte(hwnd, ID_ALU_A, &a) || !parse_byte(hwnd, ID_ALU_B, &b)) {
        set_text(hwnd, ID_ALU_RESULT, "Enter valid operands (0-255)");
        return;
    }

    char op_text[16] = "";
    int index = (int)SendDlgItemMessageA(hwnd, ID_ALU_OP, CB_GETCURSEL, 0, 0);
    char op = '+';
    if (index == 0) op = '+';
    else if (index == 1) op = '-';
    else if (index == 2) op = '&';
    else if (index == 3) op = '|';
    else if (index == 4) op = '^';
    else if (index == 5) op = '~';

    ALUResult result = alu_execute(a, b, op);
    char binary[10];
    binary[8] = '\0';
    for (int i = 7; i >= 0; --i)
        binary[7 - i] = ((result.result >> i) & 1U) ? '1' : '0';

    wsprintfA(op_text, "Result: %u (0x%02X, %s)\r\nZ=%d  C=%d  N=%d",
              result.result, result.result, binary,
              result.zero, result.carry, result.negative);
    set_text(hwnd, ID_ALU_RESULT, op_text);
}

static void create_label(HWND hwnd, const char *text, int x, int y, int w, int h) {
    CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE,
                    x, y, w, h, hwnd, NULL, GetModuleHandleA(NULL), NULL);
}

static void create_group(HWND hwnd, const char *text, int x, int y, int w, int h) {
    CreateWindowExA(0, "BUTTON", text, WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                    x, y, w, h, hwnd, NULL, GetModuleHandleA(NULL), NULL);
}

static void create_edit(HWND hwnd, int id, const char *text, int x, int y, int w, int h) {
    CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", text,
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                    x, y, w, h, hwnd, (HMENU)id, GetModuleHandleA(NULL), NULL);
}

static void create_button(HWND hwnd, int id, const char *text, int x, int y, int w, int h) {
    CreateWindowExA(0, "BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    x, y, w, h, hwnd, (HMENU)id, GetModuleHandleA(NULL), NULL);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_CREATE: {
        create_label(hwnd, "NETSHIELD ARCHITECTURE SIMULATOR", 16, 10, 600, 25);

        create_group(hwnd, "Demo Program", 16, 38, 270, 300);
        CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
                        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
                        28, 58, 246, 220, hwnd, (HMENU)ID_PROGRAM_LIST,
                        GetModuleHandleA(NULL), NULL);
        create_button(hwnd, ID_RUN, "Run", 28, 286, 72, 36);
        create_button(hwnd, ID_STEP, "Step", 110, 286, 72, 36);
        create_button(hwnd, ID_RESET, "Reset", 192, 286, 82, 36);

        create_group(hwnd, "CPU State", 302, 38, 300, 300);
        CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY,
                        314, 58, 276, 266, hwnd, (HMENU)ID_REG_VIEW,
                        GetModuleHandleA(NULL), NULL);

        create_group(hwnd, "ALU Calculator", 618, 38, 350, 300);
        create_label(hwnd, "A", 632, 62, 20, 20);
        create_edit(hwnd, ID_ALU_A, "200", 652, 58, 70, 24);
        create_label(hwnd, "B", 732, 62, 20, 20);
        create_edit(hwnd, ID_ALU_B, "100", 752, 58, 70, 24);

        HWND combo = CreateWindowExA(0, "COMBOBOX", "",
                                     WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                     832, 58, 118, 120, hwnd, (HMENU)ID_ALU_OP,
                                     GetModuleHandleA(NULL), NULL);
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"ADD (+)");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"SUB (-)");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"AND (&)");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"OR (|)");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"XOR (^)");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"NOT (~)");
        SendMessageA(combo, CB_SETCURSEL, 0, 0);
        create_button(hwnd, ID_ALU_CALC, "Calculate", 632, 96, 318, 36);
        CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY,
                        632, 142, 318, 180, hwnd, (HMENU)ID_ALU_RESULT,
                        GetModuleHandleA(NULL), NULL);

        create_group(hwnd, "Execution Trace", 16, 352, 586, 250);
        CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
                        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL,
                        28, 372, 562, 216, hwnd, (HMENU)ID_TRACE_LIST,
                        GetModuleHandleA(NULL), NULL);

        create_group(hwnd, "Memory and Cache", 618, 352, 350, 250);
        create_label(hwnd, "Address", 632, 376, 55, 20);
        create_edit(hwnd, ID_MEM_ADDR, "20", 692, 372, 68, 24);
        create_label(hwnd, "Value", 772, 376, 40, 20);
        create_edit(hwnd, ID_MEM_VALUE, "77", 816, 372, 68, 24);
        create_button(hwnd, ID_MEM_READ, "Read", 632, 408, 92, 32);
        create_button(hwnd, ID_MEM_WRITE, "Write", 732, 408, 92, 32);
        create_button(hwnd, ID_MEM_RESET, "Reset Cache", 832, 408, 118, 32);
        CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY,
                        632, 452, 318, 132, hwnd, (HMENU)ID_MEM_STATS,
                        GetModuleHandleA(NULL), NULL);

        CreateWindowExA(0, "STATIC", "READY",
                        WS_CHILD | WS_VISIBLE | SS_SIMPLE,
                        16, 610, 952, 22, hwnd, (HMENU)ID_STATUS,
                        GetModuleHandleA(NULL), NULL);

        reset_demo(hwnd);
        update_cpu_view(hwnd);
        update_memory_view(hwnd);
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wparam);
        switch (id) {
        case ID_RUN: run_demo_gui(hwnd); break;
        case ID_STEP: step_demo(hwnd); break;
        case ID_RESET: reset_demo(hwnd); update_cpu_view(hwnd); update_memory_view(hwnd); break;
        case ID_ALU_CALC: calculate_alu(hwnd); break;
        case ID_MEM_READ: {
            uint8_t address;
            if (parse_byte(hwnd, ID_MEM_ADDR, &address)) {
                uint8_t value = memory_read(&g_memory, &g_cpu, address);
                char text[32];
                wsprintfA(text, "%u", value);
                set_text(hwnd, ID_MEM_VALUE, text);
                update_cpu_view(hwnd);
                update_memory_view(hwnd);
                char trace[96];
                wsprintfA(trace, "Memory read [%u] -> %u", address, value);
                append_text(GetDlgItem(hwnd, ID_TRACE_LIST), trace);
            } else set_text(hwnd, ID_STATUS, "Invalid memory address");
            break;
        }
        case ID_MEM_WRITE: {
            uint8_t address, value;
            if (parse_byte(hwnd, ID_MEM_ADDR, &address) &&
                parse_byte(hwnd, ID_MEM_VALUE, &value)) {
                memory_write(&g_memory, &g_cpu, address, value);
                update_cpu_view(hwnd);
                update_memory_view(hwnd);
                char trace[96];
                wsprintfA(trace, "Memory write [%u] <- %u", address, value);
                append_text(GetDlgItem(hwnd, ID_TRACE_LIST), trace);
            } else set_text(hwnd, ID_STATUS, "Invalid memory address or value");
            break;
        }
        case ID_MEM_RESET:
            memory_reset(&g_memory);
            update_memory_view(hwnd);
            append_text(GetDlgItem(hwnd, ID_TRACE_LIST), "Memory and cache reset.");
            break;
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show_command) {
    (void)previous;
    (void)command_line;

    WNDCLASSA window_class;
    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = "NetShieldArchitectureSimulator";

    if (!RegisterClassA(&window_class))
        return 1;

    HWND window = CreateWindowExA(
        0, window_class.lpszClassName, "NetShield - CPU Architecture Simulator",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1000, 680,
        NULL, NULL, instance, NULL);

    if (!window)
        return 1;

    ShowWindow(window, show_command);
    UpdateWindow(window);

    MSG message;
    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return (int)message.wParam;
}
