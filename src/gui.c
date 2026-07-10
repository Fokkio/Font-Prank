#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commdlg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "ttf.h"
#include "editor.h"

#define APP_CLASS L"TtfPrankWindow"
#define ID_INPUT 101
#define ID_BROWSE 102
#define ID_INSPECT 103
#define ID_OUTPUT 104
#define ID_SAVE_AS 105
#define ID_CREATE 106
#define ID_STATUS 107
#define ID_CMAP_LIST 108
#define ID_SOURCE 109
#define ID_TARGET 110
#define ID_APPLY 111
#define ID_MAPPING_LIST 112

static HWND input_edit;
static HWND output_edit;
static HWND status_label;
static HWND cmap_list;
static HWND source_edit;
static HWND target_edit;
static HWND mapping_list;
static HFONT ui_font;
static EditorMapping mappings[64]={{0x0E01U,0x0E04U},{0x0E02U,0x0E04U},{0x0E07U,0x0E04U},{0x0E2AU,0x0E04U}};
static size_t mapping_count=4U;

static void set_status(const wchar_t *message)
{
    SetWindowTextW(status_label, message);
}

static int load_file(const wchar_t *path, uint8_t **bytes, size_t *length)
{
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    LARGE_INTEGER file_length;
    DWORD bytes_read;
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(file, &file_length) || file_length.QuadPart <= 0 ||
        file_length.QuadPart > (LONGLONG)SIZE_MAX || file_length.QuadPart > 0xFFFFFFFFLL) {
        CloseHandle(file);
        return 0;
    }
    *length = (size_t)file_length.QuadPart;
    *bytes = (uint8_t *)malloc(*length);
    if (*bytes == NULL || !ReadFile(file, *bytes, (DWORD)*length, &bytes_read, NULL) ||
        bytes_read != (DWORD)*length) {
        free(*bytes); *bytes = NULL; CloseHandle(file); return 0;
    }
    CloseHandle(file);
    return 1;
}

static void choose_input(HWND owner)
{
    wchar_t path[MAX_PATH] = L"";
    OPENFILENAMEW dialog = {0};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = L"TrueType fonts (*.ttf)\0*.ttf\0OpenType fonts (*.otf)\0*.otf\0All files\0*.*\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&dialog)) {
        SetWindowTextW(input_edit, path);
        SetWindowTextW(output_edit, L"");
        set_status(L"Font selected. Click Inspect Font.");
    }
}

static void choose_output(HWND owner)
{
    wchar_t path[MAX_PATH] = L"THSarabunPrank.ttf";
    OPENFILENAMEW dialog = {0};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = L"TrueType font (*.ttf)\0*.ttf\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = L"ttf";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&dialog)) SetWindowTextW(output_edit, path);
}

static void inspect_font(HWND owner)
{
    wchar_t path[MAX_PATH];
    wchar_t message[320];
    uint8_t *bytes = NULL;
    size_t length = 0U;
    TtfFont font;
    TtfTable cmap;
    TtfTable name;
    TtfStatus status;
    CmapEntry *entries=NULL;
    size_t entry_count=0U,index;

    if (GetWindowTextW(input_edit, path, MAX_PATH) == 0) {
        set_status(L"Select a TTF file first.");
        return;
    }
    if (!load_file(path, &bytes, &length)) {
        set_status(L"Could not read the selected file.");
        return;
    }
    status = ttf_parse(bytes, length, &font);
    if (status == TTF_OK) status = ttf_find_table(&font, ttf_tag('c','m','a','p'), &cmap);
    if (status == TTF_OK) status = ttf_find_table(&font, ttf_tag('n','a','m','e'), &name);
    if (status != TTF_OK) {
        wsprintfW(message, L"Invalid font (error code %d).", (int)status);
        set_status(message);
        free(bytes);
        return;
    }
    wsprintfW(message, L"Valid font: %u tables | %I64u bytes | cmap %u bytes | name %u bytes",
              (unsigned int)font.table_count, (unsigned long long)length,
              (unsigned int)cmap.length, (unsigned int)name.length);
    set_status(message);
    if(editor_list_cmap(bytes,length,NULL,0U,&entry_count)==EDIT_OK&&entry_count>0U){
        entries=(CmapEntry *)malloc(entry_count*sizeof(*entries));
        if(entries!=NULL&&editor_list_cmap(bytes,length,entries,entry_count,&entry_count)==EDIT_OK){
            SendMessageW(cmap_list,LB_RESETCONTENT,0,0);
            for(index=0U;index<entry_count;++index){int item;wsprintfW(message,L"%c    U+%04X    glyph %u",(wchar_t)entries[index].codepoint,(unsigned int)entries[index].codepoint,(unsigned int)entries[index].glyph_id);item=(int)SendMessageW(cmap_list,LB_ADDSTRING,0,(LPARAM)message);if(item>=0)SendMessageW(cmap_list,LB_SETITEMDATA,(WPARAM)item,(LPARAM)entries[index].codepoint);}
        }
        free(entries);
    }
    MessageBoxW(owner, L"The SFNT directory, cmap table, and name table are valid.",
                L"Inspection complete", MB_OK | MB_ICONINFORMATION);
    free(bytes);
}

static int parse_hex_control(HWND control,uint16_t *value)
{
    wchar_t text[16];unsigned long result=0U;int index=0,digit,seen=0;
    GetWindowTextW(control,text,16);if(text[0]==L'U'&&text[1]==L'+')index=2;
    for(;text[index]!=L'\0';++index){wchar_t ch=text[index];if(ch>=L'0'&&ch<=L'9')digit=ch-L'0';else if(ch>=L'A'&&ch<=L'F')digit=ch-L'A'+10;else if(ch>=L'a'&&ch<=L'f')digit=ch-L'a'+10;else return 0;result=result*16U+(unsigned long)digit;if(result>0xFFFFU)return 0;seen=1;}
    if(!seen)return 0;
    *value=(uint16_t)result;
    return 1;
}

static void refresh_mapping_list(void)
{
    size_t index;wchar_t text[80];SendMessageW(mapping_list,LB_RESETCONTENT,0,0);
    for(index=0U;index<mapping_count;++index){wsprintfW(text,L"U+%04X  ->  U+%04X",(unsigned int)mappings[index].source,(unsigned int)mappings[index].target);SendMessageW(mapping_list,LB_ADDSTRING,0,(LPARAM)text);}
}

static void apply_mapping(void)
{
    uint16_t source,target;size_t index;
    if(!parse_hex_control(source_edit,&source)||!parse_hex_control(target_edit,&target)){set_status(L"Enter Unicode as hexadecimal, for example 0E01.");return;}
    for(index=0U;index<mapping_count;++index)if(mappings[index].source==source){mappings[index].target=target;refresh_mapping_list();set_status(L"Mapping updated.");return;}
    if(mapping_count>=64U){set_status(L"The mapping list is full.");return;}
    mappings[mapping_count].source=source;mappings[mapping_count].target=target;++mapping_count;refresh_mapping_list();set_status(L"Mapping added.");
}

static int write_file(const wchar_t *path, const uint8_t *bytes, size_t length)
{
    HANDLE file;
    DWORD written;
    if (length > 0xFFFFFFFFU) return 0;
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (!WriteFile(file, bytes, (DWORD)length, &written, NULL) ||
        written != (DWORD)length) {
        CloseHandle(file);
        DeleteFileW(path);
        return 0;
    }
    CloseHandle(file);
    return 1;
}

static void create_prank_font(HWND owner)
{
    wchar_t input_path[MAX_PATH], output_path[MAX_PATH], message[320];
    uint8_t *input = NULL, *output = NULL;
    size_t input_length = 0U, output_length = 0U;
    EditStatus status;
    if (GetWindowTextW(input_edit, input_path, MAX_PATH) == 0 ||
        GetWindowTextW(output_edit, output_path, MAX_PATH) == 0) {
        set_status(L"Select both input and output paths."); return;
    }
    if (lstrcmpiW(input_path, output_path) == 0) {
        set_status(L"Output must be different from the input font."); return;
    }
    if (!load_file(input_path, &input, &input_length)) {
        set_status(L"Could not read the input font."); return;
    }
    status = editor_build_custom(input, input_length, mappings, mapping_count, &output, &output_length);
    free(input);
    if (status != EDIT_OK) {
        wsprintfW(message, L"Creation failed (editor error %d).", (int)status);
        set_status(message); free(output); return;
    }
    if (!write_file(output_path, output, output_length)) {
        set_status(L"Could not write the output file."); free(output); return;
    }
    free(output);
    wsprintfW(message, L"Created and verified: %I64u bytes", (unsigned long long)output_length);
    set_status(message);
    MessageBoxW(owner, L"TH Sarabun Prank was created successfully.\nThe input font was not modified.",
                L"Font created", MB_OK | MB_ICONINFORMATION);
}

static HWND add_control(HWND parent, const wchar_t *type, const wchar_t *text,
                        DWORD style, int x, int y, int width, int height, int id)
{
    HWND control = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
                                   x, y, width, height, parent, (HMENU)(INT_PTR)id,
                                   GetModuleHandleW(NULL), NULL);
    SendMessageW(control, WM_SETFONT, (WPARAM)ui_font, TRUE);
    return control;
}

static void create_controls(HWND window)
{
    ui_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    add_control(window, L"STATIC", L"TH Sarabun Prank", 0, 24, 18, 400, 30, 0);
    add_control(window, L"STATIC", L"Safe, educational SFNT inspector", 0, 24, 50, 400, 22, 0);
    add_control(window, L"STATIC", L"Input font (always work on a copy)", 0, 24, 92, 500, 22, 0);
    input_edit = add_control(window, L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL,
                             24, 118, 480, 30, ID_INPUT);
    add_control(window, L"BUTTON", L"Browse...", BS_PUSHBUTTON, 516, 117, 105, 32, ID_BROWSE);
    add_control(window, L"BUTTON", L"Inspect Font", BS_PUSHBUTTON, 24, 164, 140, 36, ID_INSPECT);

    add_control(window,L"STATIC",L"Characters in cmap (select one to edit)",0,24,216,350,22,0);
    cmap_list=add_control(window,L"LISTBOX",L"",WS_BORDER|WS_VSCROLL|LBS_NOTIFY,24,242,370,210,ID_CMAP_LIST);
    add_control(window,L"STATIC",L"Source Unicode (hex)",0,414,216,170,22,0);
    source_edit=add_control(window,L"EDIT",L"0E01",WS_BORDER|ES_AUTOHSCROLL,414,242,170,30,ID_SOURCE);
    add_control(window,L"STATIC",L"Target Unicode glyph (hex)",0,414,282,190,22,0);
    target_edit=add_control(window,L"EDIT",L"0E04",WS_BORDER|ES_AUTOHSCROLL,414,308,170,30,ID_TARGET);
    add_control(window,L"BUTTON",L"Add / Update Mapping",BS_PUSHBUTTON,414,350,190,34,ID_APPLY);
    mapping_list=add_control(window,L"LISTBOX",L"",WS_BORDER|WS_VSCROLL,414,394,300,100,ID_MAPPING_LIST);
    refresh_mapping_list();
    add_control(window, L"STATIC", L"Output font", 0, 24, 474, 220, 22, 0);
    output_edit = add_control(window, L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL,
                              24, 500, 560, 30, ID_OUTPUT);
    add_control(window, L"BUTTON", L"Save as...", BS_PUSHBUTTON, 596, 499, 118, 32, ID_SAVE_AS);
    add_control(window, L"BUTTON", L"Create Prank Font", BS_DEFPUSHBUTTON,
                24, 548, 180, 38, ID_CREATE);
    add_control(window, L"STATIC",
                L"Creates a new font; the selected input is never modified.",
                0, 218, 548, 496, 38, 0);
    status_label = add_control(window, L"STATIC", L"Ready. Select a copied TTF file.",
                               WS_BORDER | SS_CENTERIMAGE, 24, 610, 690, 42, ID_STATUS);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    (void)lparam;
    switch (message) {
    case WM_CREATE: create_controls(window); return 0;
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_BROWSE: choose_input(window); return 0;
        case ID_INSPECT: inspect_font(window); return 0;
        case ID_SAVE_AS: choose_output(window); return 0;
        case ID_CREATE: create_prank_font(window); return 0;
        case ID_APPLY: apply_mapping(); return 0;
        case ID_CMAP_LIST:
            if(HIWORD(wparam)==LBN_SELCHANGE){LRESULT selected=SendMessageW(cmap_list,LB_GETCURSEL,0,0);if(selected!=LB_ERR){wchar_t code[16];uint16_t value=(uint16_t)SendMessageW(cmap_list,LB_GETITEMDATA,(WPARAM)selected,0);wsprintfW(code,L"%04X",(unsigned int)value);SetWindowTextW(source_edit,code);}}
            return 0;
        default: return DefWindowProcW(window, message, wparam, lparam);
        }
    case WM_DESTROY:
        if (ui_font != NULL) DeleteObject(ui_font);
        PostQuitMessage(0);
        return 0;
    default: return DefWindowProcW(window, message, wparam, lparam);
    }
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    WNDCLASSW window_class = {0};
    HWND window;
    MSG message;
    (void)previous;
    (void)command_line;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = APP_CLASS;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&window_class)) return 1;
    window = CreateWindowExW(0, APP_CLASS, L"TH Sarabun Prank Font Tool",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             (int)CW_USEDEFAULT, (int)CW_USEDEFAULT, 765, 715,
                             NULL, NULL, instance, NULL);
    if (window == NULL) return 1;
    ShowWindow(window, show);
    UpdateWindow(window);
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}
