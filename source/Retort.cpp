// Retort.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Retort.h"
#include "Reader.h"
#include "Record.h"
#include "Utils.h"
#include "RetortESMUtils.h"

#include <windows.h>
#include <objidl.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <commctrl.h>

#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <cwctype>
#include <unordered_map>
#include <set>

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "Gdiplus.lib")

using namespace Gdiplus;

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

HWND hFilter = nullptr;
HWND hEffectsList = nullptr;
HWND hIngridientsList = nullptr;
HWND hSelectedIngridientList = nullptr;
HWND hCurrentPotionList = nullptr;
HWND hFilterCheckbox = nullptr;
HIMAGELIST hImageListMGEF = nullptr;
HIMAGELIST hImageListINGR = nullptr;


RecordsCollection records_map;
MagicEffectItems magic_effects_items;
IngedientsItems ingredients_items;
std::unordered_map<std::wstring, int> magic_effects_imageCache;
std::unordered_map<std::wstring, int> ingredients_imageCache;

static bool s_bIsFilterEnabled = false;


// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);


int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Read ESM from input
    int readSuccess = !ReadESM(records_map);
    if (!readSuccess)
        return FALSE;

    BuildSpellEffectsItems(records_map, magic_effects_items);
    BuildIngredients(records_map, ingredients_items);

    // TODO: Place code here.
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES;

    InitCommonControlsEx(&icc);

    // Initialize global strings
    int titleLength = LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    int classLength = LoadStringW(hInstance, IDC_PROJECT2, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Initialize GDI
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;

    GdiplusStartup(
        &gdiplusToken,
        &gdiplusStartupInput,
        nullptr
    );

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_PROJECT2));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    GdiplusShutdown(gdiplusToken);

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_PROJECT2));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_PROJECT2);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void UpdateList1()
{
    wchar_t buffer[256];

    GetWindowTextW(hFilter, buffer, 256);

    std::wstring filter = buffer;

    ListView_DeleteAllItems(hEffectsList);

    int row = 0;

    for (const auto& item : magic_effects_items)
    {
        // filtering logic
        if (!ContainsIgnoreCase(item.second.name, filter))
            continue;

        // icon idx
        int imageIndex = GetImageIndex(item.second.icon, hImageListMGEF, magic_effects_imageCache);

        // UI elements
        LVITEMW lv = {};
        lv.mask = LVIF_TEXT | LVIF_IMAGE;
        lv.iItem = row;
        lv.iImage = imageIndex;
        lv.pszText = (LPWSTR)L"";

        ListView_InsertItem(hEffectsList, &lv);

        // text fields
        ListView_SetItemText(
            hEffectsList, row, 1, (LPWSTR)item.second.name.c_str());

        ListView_SetItemText(
            hEffectsList, row, 2, (LPWSTR)item.second.description.c_str());

        std::wstring id = std::to_wstring(item.first);
        ListView_SetItemText(
            hEffectsList, row, 3, (LPWSTR)id.c_str());

        ++row;
    }
}

void UpdateList2(int effectID) // ingredients_items
{
    ListView_DeleteAllItems(hIngridientsList);

    int row = 0;

    for (const auto& item : ingredients_items)
    {
        // filtering logic
        if (s_bIsFilterEnabled) {
            std::wstring ingrID = item.first;
            ingrID.pop_back(); // remove '\0'
            if (unique_igr_IDs.find(ingrID) != unique_igr_IDs.end())
                continue;
        }

        bool hasEffect = (
            (effectID == effectID2Hash(item.second.effectId[0], item.second.attrId[0])) ||
            (effectID == effectID2Hash(item.second.effectId[1], item.second.attrId[1])) ||
            (effectID == effectID2Hash(item.second.effectId[2], item.second.attrId[2])) ||
            (effectID == effectID2Hash(item.second.effectId[3], item.second.attrId[3]))
        );

        if (!hasEffect)
            continue;

        // icon idx
        int imageIndex = GetImageIndex(item.second.icon, hImageListINGR, ingredients_imageCache);

        // UI elements
        LVITEMW lv = {};
        lv.mask = LVIF_TEXT | LVIF_IMAGE;
        lv.iItem = row;
        lv.iImage = imageIndex;
        lv.pszText = (LPWSTR)L"";

        // text fields
        ListView_InsertItem(hIngridientsList, &lv);

        ListView_SetItemText(
            hIngridientsList, row, 1, (LPWSTR)item.second.name.c_str());

        ListView_SetItemText(
            hIngridientsList, row, 2, (LPWSTR)item.first.c_str());

        ++row;
    }
}

void UpdateList3(std::wstring& igredientID)
{
    ListView_DeleteAllItems(hSelectedIngridientList);

    const auto item = ingredients_items.find(igredientID);
    if (item == ingredients_items.end())
        return;

    int row = 0;
    for (unsigned idx = 0; idx < 4; ++idx)
    {
        int effectID = effectID2Hash(item->second.effectId[idx], item->second.attrId[idx]);
        const auto effect_it = magic_effects_items.find(effectID);
        if (effect_it == magic_effects_items.end())
            continue;

        // icon idx
        int imageIndex = GetImageIndex(effect_it->second.icon, hImageListMGEF, magic_effects_imageCache);

        // UI elements
        LVITEMW lv = {};
        lv.mask = LVIF_TEXT | LVIF_IMAGE;
        lv.iItem = row;
        lv.iImage = imageIndex;
        lv.pszText = (LPWSTR)L"";

        int inserted = ListView_InsertItem(hSelectedIngridientList, &lv);
        assert(inserted != -1);

        // text fields
        ListView_SetItemText(
            hSelectedIngridientList, row, 1, (LPWSTR)effect_it->second.name.c_str());

        ListView_SetItemText(
            hSelectedIngridientList, row, 2, (LPWSTR)effect_it->second.description.c_str());

        std::wstring id = std::to_wstring(effect_it->first);
        ListView_SetItemText(
            hSelectedIngridientList, row, 3, (LPWSTR)id.c_str());

        row++;
    }
}

std::vector<std::wstring> selected_ingredients;

void UpdateList4()
{
// Table layout:
// - Ingredient Icon
// - Ingredient Name
// - Effect Icon
// - Effect Name
// - Ingredient Id

    ListView_DeleteAllItems(hCurrentPotionList);

    int row = 0;
    for (auto& id : selected_ingredients)
    {
        const auto item = ingredients_items.find(id);
        if (item == ingredients_items.end())
            return;

        // icon idx
        int imageIndex = GetImageIndex(item->second.icon, hImageListINGR, ingredients_imageCache);

        // push into table (first unused row)
        // UI elements
        LVITEMW lv = {};
        lv.mask = LVIF_TEXT | LVIF_IMAGE;
        lv.iItem = row;
        lv.iImage = imageIndex;
        lv.pszText = (LPWSTR)L"";

        int inserted = ListView_InsertItem(hCurrentPotionList, &lv);
        assert(inserted != -1);

        // text fields
        ListView_SetItemText(
            hCurrentPotionList, row, 1, (LPWSTR)item->second.name.c_str());

        ListView_SetItemText(
            hCurrentPotionList, row, 4, (LPWSTR)item->first.c_str());

        row++;
    }

    // potion effects
    std::set<int> igredientsEffects;
    std::set<int> potionEffects;
    for (const auto& item_id : selected_ingredients)
    {
        auto item = ingredients_items.find(item_id);
        if (item == ingredients_items.end())
            return;

        for (size_t idx = 0; idx < 4; ++idx)
        {
            int effectID = effectID2Hash(item->second.effectId[idx], item->second.attrId[idx]);
            auto it = igredientsEffects.find(effectID);
            if (it != igredientsEffects.end())
                potionEffects.emplace(effectID);

            igredientsEffects.emplace(effectID);
        }
    }

    int effect_row = 0;
    for (int effectID : potionEffects)
    {
        const auto item = magic_effects_items.find(effectID);
        if (item == magic_effects_items.end())
            return;

        if (effect_row >= row)
        {
            LVITEMW lv = {};
            lv.mask = LVIF_TEXT | LVIF_IMAGE;
            lv.iItem = effect_row;
            lv.iImage = -1;
            lv.pszText = (LPWSTR)L"";

            int inserted = ListView_InsertItem(hCurrentPotionList, &lv);
            assert(inserted != -1);
        }

        // push into table
        // - text field
        ListView_SetItemText(
            hCurrentPotionList,
            effect_row,
            3,
            (LPWSTR)item->second.name.c_str()
        );

        // - icon
        // - I did not knew that only 1 image list can be assigned to ListView when designing architecture;
        // - which is why I duplicate images; hacky lazy way to fix this issue
        int imageIndex = GetImageIndex(
            item->second.icon,
            hImageListINGR,
            ingredients_imageCache
        );

        LVITEMW lv = {};
        lv.mask = LVIF_IMAGE;
        lv.iItem = effect_row;
        lv.iSubItem = 2;
        lv.iImage = imageIndex;

        BOOL success = ListView_SetItem(hCurrentPotionList, &lv);
        assert(success);

        effect_row++;
    }
}

void PushIntoList4(std::wstring& ingredientID)
{
    if (selected_ingredients.size() >= 4)
        return; // max 4 ingredients

    auto it = std::find(
        selected_ingredients.begin(),
        selected_ingredients.end(),
        ingredientID
    );

    if (it != selected_ingredients.end())
        return;

    selected_ingredients.push_back(ingredientID);

    UpdateList4();
}

void RemoveFromList4(std::wstring& ingredientID)
{
    auto it = std::find(
        selected_ingredients.begin(),
        selected_ingredients.end(),
        ingredientID
    );

    if (it == selected_ingredients.end())
        return;

    selected_ingredients.erase(it);

    UpdateList4();
}

void CreateMainControls(HWND hWnd)
{
    // Filter input
    hFilter = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        ES_AUTOHSCROLL,
        10, 10, 300, 26,
        hWnd,
        (HMENU)IDC_FILTER,
        hInst,
        nullptr
    );

    // Tables
    int rowHeight = 36;
    int headerHeight = 26;
    int maxRows = 6;
    int listHeight = headerHeight + (rowHeight * maxRows);
    int listWidth = 616;
    int listX1 = 10;
    int listX2 = listX1 + listWidth + 100;
    int listY = 46;
    int listY2 = listY + listHeight + 100;

    // - Checkbox
    hFilterCheckbox = CreateWindowExW(
        0,
        L"BUTTON",
        L"Hide Unique",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        BS_AUTOCHECKBOX,
        listX2, 10, 140, 26,
        hWnd,
        (HMENU)(INT_PTR)IDC_FILTER_CHECKBOX,
        hInst,
        nullptr
    );

    SendMessageW(
        hFilterCheckbox,
        WM_SETFONT,
        (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
        TRUE
    );

    // - Magic Effects View
    hEffectsList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        LVS_REPORT | LVS_SHOWSELALWAYS,
        listX1, listY,
        listWidth, listHeight,
        hWnd,
        (HMENU)(INT_PTR)IDC_LIST,
        hInst,
        nullptr
    );

    ListView_SetExtendedListViewStyle(
        hEffectsList,
        LVS_EX_FULLROWSELECT |
        LVS_EX_GRIDLINES |
        LVS_EX_DOUBLEBUFFER
    );

    LVCOLUMNW col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;

    col.pszText = (LPWSTR)L"";
    col.cx = 36;
    ListView_InsertColumn(hEffectsList, 0, &col);

    col.pszText = (LPWSTR)L"Name";
    col.cx = 160;
    ListView_InsertColumn(hEffectsList, 1, &col);

    col.pszText = (LPWSTR)L"Description";
    col.cx = 300;
    ListView_InsertColumn(hEffectsList, 2, &col);

    col.pszText = (LPWSTR)L"ID";
    col.cx = 50;
    ListView_InsertColumn(hEffectsList, 3, &col);

    // - Image list with Magic Effects
    hImageListMGEF = ImageList_Create(
        32, 32,
        ILC_COLOR32,
        256, 256
    );

    ListView_SetImageList(
        hEffectsList,
        hImageListMGEF,
        LVSIL_SMALL
    );

    // - Ingedients View
    hIngridientsList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        LVS_REPORT | LVS_SHOWSELALWAYS,
        listX2, listY,
        listWidth, listHeight,
        hWnd,
        (HMENU)(INT_PTR)(IDC_LIST + 1),
        hInst,
        nullptr
    );

    ListView_SetExtendedListViewStyle(
        hIngridientsList,
        LVS_EX_FULLROWSELECT |
        LVS_EX_GRIDLINES |
        LVS_EX_DOUBLEBUFFER
    );

    col.mask = LVCF_TEXT | LVCF_WIDTH;

    col.pszText = (LPWSTR)L"";
    col.cx = 36;
    ListView_InsertColumn(hIngridientsList, 0, &col);

    col.pszText = (LPWSTR)L"Name";
    col.cx = 160;
    ListView_InsertColumn(hIngridientsList, 1, &col);

    col.pszText = (LPWSTR)L"ID";
    col.cx = 100;
    ListView_InsertColumn(hIngridientsList, 2, &col);

    // - Image list with Ingredients
    hImageListINGR = ImageList_Create(
        32, 32,
        ILC_COLOR32,
        256, 256
    );

    ListView_SetImageList(
        hIngridientsList,
        hImageListINGR,
        LVSIL_SMALL
    );

    // - Selected Ingridient Table
    hSelectedIngridientList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        LVS_REPORT | LVS_SHOWSELALWAYS,
        listX2, listY2,
        listWidth, listHeight,
        hWnd,
        (HMENU)(INT_PTR)(IDC_LIST + 2),
        hInst,
        nullptr
    );

    col.mask = LVCF_TEXT | LVCF_WIDTH;

    col.pszText = (LPWSTR)L"";
    col.cx = 36;
    ListView_InsertColumn(hSelectedIngridientList, 0, &col);

    col.pszText = (LPWSTR)L"Name";
    col.cx = 160;
    ListView_InsertColumn(hSelectedIngridientList, 1, &col);

    col.pszText = (LPWSTR)L"Description";
    col.cx = 300;
    ListView_InsertColumn(hSelectedIngridientList, 2, &col);

    col.pszText = (LPWSTR)L"ID";
    col.cx = 50;
    ListView_InsertColumn(hSelectedIngridientList, 3, &col);

    ListView_SetImageList( // re-using effects image list because it's the same images
        hSelectedIngridientList,
        hImageListMGEF,
        LVSIL_SMALL
    );

    // - Potion in progress Table
    hCurrentPotionList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        LVS_REPORT | LVS_SHOWSELALWAYS,
        listX1, listY2,
        listWidth, listHeight,
        hWnd,
        (HMENU)(INT_PTR)(IDC_LIST + 3),
        hInst,
        nullptr
    );

    ListView_SetExtendedListViewStyle(
        hCurrentPotionList,
        LVS_EX_FULLROWSELECT |
        LVS_EX_GRIDLINES |
        LVS_EX_DOUBLEBUFFER |
        LVS_EX_SUBITEMIMAGES
    );

    col.pszText = (LPWSTR)L""; // Ingredient Icon
    col.cx = 36;
    ListView_InsertColumn(hCurrentPotionList, 0, &col);

    col.pszText = (LPWSTR)L"Ingredient";
    col.cx = 160;
    ListView_InsertColumn(hCurrentPotionList, 1, &col);

    col.pszText = (LPWSTR)L""; // Effect Icon
    col.cx = 36;
    ListView_InsertColumn(hCurrentPotionList, 2, &col);

    col.pszText = (LPWSTR)L"Effect";
    col.cx = 160;
    ListView_InsertColumn(hCurrentPotionList, 3, &col);

    col.pszText = (LPWSTR)L"ID";
    col.cx = 50;
    ListView_InsertColumn(hCurrentPotionList, 4, &col);

    ListView_SetImageList(
        hCurrentPotionList,
        hImageListINGR,
        LVSIL_SMALL
    );
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            if (LOWORD(wParam) == IDC_FILTER &&
                HIWORD(wParam) == EN_CHANGE)
            {
                UpdateList1();
                return 0;
            }
            else if (LOWORD(wParam) == IDC_FILTER_CHECKBOX &&
                HIWORD(wParam) == BN_CLICKED)
            {
                s_bIsFilterEnabled = (SendMessage(
                    hFilterCheckbox,
                    BM_GETCHECK,
                    0,
                    0
                ) == BST_CHECKED);

                return 0;
            }

            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_CREATE:
        {
            CreateMainControls(hWnd);
            UpdateList1();
            UpdateList2(-1);
            return 0;
        }
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // TODO: Add any drawing code that uses hdc here...
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_SIZE:
        {
            // Keep filter dimensions fixed
            MoveWindow(
                hFilter,
                10, 10,
                300, 26,
                TRUE
            );

            // Keep ListView dimensions fixed
            MoveWindow(
                hEffectsList,
                10, 46,
                640, 242,
                TRUE
            );

            break;
        }
    case WM_DESTROY:
        magic_effects_imageCache.clear();
        if (hImageListMGEF)
        {
            ImageList_Destroy(hImageListMGEF);
            hImageListMGEF = nullptr;
        }
        ingredients_imageCache.clear();
        if (hImageListINGR)
        {
            ImageList_Destroy(hImageListINGR);
            hImageListINGR = nullptr;
        }
        PostQuitMessage(0);
        break;
    case WM_NOTIFY:
        {
            LPNMHDR pnmh = (LPNMHDR)lParam;

            // Double-click on List1
            if (pnmh->hwndFrom == hEffectsList &&
                pnmh->code == NM_DBLCLK)
            {
                LPNMITEMACTIVATE pnmia =
                    (LPNMITEMACTIVATE)lParam;

                int selectedRow = pnmia->iItem;

                if (selectedRow != -1)
                {
                    // Get the ID from column 3
                    wchar_t buffer[256] = {};

                    ListView_GetItemText(
                        hEffectsList,
                        selectedRow,
                        3,
                        buffer,
                        256
                    );

                    int effectID = _wtoi(buffer);
                    UpdateList2(effectID);
                }
            }

            if (pnmh->hwndFrom == hIngridientsList &&
                pnmh->code == NM_CLICK)
            {
                LPNMITEMACTIVATE pnmia =
                    (LPNMITEMACTIVATE)lParam;

                int selectedRow = pnmia->iItem;

                if (selectedRow != -1)
                {
                    // Get the clicked item's text (example: column 0)
                    wchar_t buffer[256] = {};

                    ListView_GetItemText(
                        hIngridientsList,
                        selectedRow,
                        2,
                        buffer,
                        256
                    );

                    std::wstring ingredID(buffer); ingredID += L'\0';
                    UpdateList3(ingredID);
                }
            }

            if (pnmh->hwndFrom == hIngridientsList &&
                pnmh->code == NM_DBLCLK)
            {
                LPNMITEMACTIVATE pnmia =
                    (LPNMITEMACTIVATE)lParam;

                int selectedRow = pnmia->iItem;

                if (selectedRow != -1)
                {
                    // Get the clicked item's text (example: column 0)
                    wchar_t buffer[256] = {};

                    ListView_GetItemText(
                        hIngridientsList,
                        selectedRow,
                        2,
                        buffer,
                        256
                    );

                    std::wstring ingredID(buffer); ingredID += L'\0';
                    PushIntoList4(ingredID);
                }
            }
            
            if (pnmh->hwndFrom == hCurrentPotionList &&
                pnmh->code == NM_DBLCLK)
            {
                LPNMITEMACTIVATE pnmia =
                    (LPNMITEMACTIVATE)lParam;

                int selectedRow = pnmia->iItem;

                if (selectedRow != -1)
                {
                    // Get the clicked item's text (example: column 0)
                    wchar_t buffer[256] = {};

                    ListView_GetItemText(
                        hCurrentPotionList,
                        selectedRow,
                        4,
                        buffer,
                        256
                    );

                    std::wstring ingredID(buffer); ingredID += L'\0';
                    RemoveFromList4(ingredID);
                }
            }

            if (pnmh->hwndFrom == hCurrentPotionList &&
                pnmh->code == NM_CLICK)
            {
                LPNMITEMACTIVATE pnmia =
                    (LPNMITEMACTIVATE)lParam;

                int selectedRow = pnmia->iItem;

                if (selectedRow != -1)
                {
                    // Get the clicked item's text (example: column 0)
                    wchar_t buffer[256] = {};

                    ListView_GetItemText(
                        hCurrentPotionList,
                        selectedRow,
                        4,
                        buffer,
                        256
                    );

                    std::wstring ingredID(buffer); ingredID += L'\0';
                    UpdateList3(ingredID);
                }
            }
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
