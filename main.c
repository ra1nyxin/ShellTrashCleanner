#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _WIN32_IE 0x0600
#define _WIN32_WINNT 0x0601 
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <objbase.h>
#include <stdio.h>
#include <conio.h>
SHSTDAPI SHEmptyRecycleBinW(HWND hwnd, LPCWSTR pszRootPath, DWORD dwFlags);
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#define CHECK_HR(hr, msg) if (FAILED(hr)) { wprintf(L"[-] %s. HRESULT: 0x%08X\n", msg, (unsigned int)hr); goto Cleanup; }
#ifndef SHERB_NOCONFIRMATION
#define SHERB_NOCONFIRMATION 0x00000001
#endif
#ifndef SHERB_NOPROGRESSUI
#define SHERB_NOPROGRESSUI   0x00000002
#endif
#ifndef SHERB_NOSOUND
#define SHERB_NOSOUND        0x00000004
#endif

// gcc -static -fdiagnostics-color=always main.c -o main.exe -lshlwapi -lshell32 -lole32 -luuid -luser32 -lkernel32

void SecureRecycleBinOperation() {
    HRESULT hr = S_OK;
    IShellFolder *pDesktop = NULL;
    IShellFolder *pRecycleBinFolder = NULL;
    IEnumIDList *pEnum = NULL;
    LPITEMIDLIST pidlBin = NULL;
    LPITEMIDLIST pidlItem = NULL;
    ULONG fetched = 0;
    int itemCount = 0;

    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr)) return;
    wprintf(L"[*] Initializing Shell Analysis Subsystem...\n");
    hr = SHGetDesktopFolder(&pDesktop);
    CHECK_HR(hr, L"Failed to get Desktop Folder");
    hr = SHGetSpecialFolderLocation(NULL, CSIDL_BITBUCKET, &pidlBin);
    CHECK_HR(hr, L"Failed to locate Recycle Bin PIDL");
    hr = IShellFolder_BindToObject(pDesktop, pidlBin, NULL, &IID_IShellFolder, (void**)&pRecycleBinFolder);
    CHECK_HR(hr, L"Failed to bind to Recycle Bin object");
    hr = IShellFolder_EnumObjects(pRecycleBinFolder, NULL, SHCONTF_FOLDERS | SHCONTF_NONFOLDERS | SHCONTF_INCLUDEHIDDEN, &pEnum);
    CHECK_HR(hr, L"Failed to enumerate objects");

    wprintf(L"[*] Scanning for deleted artifacts:\n");
    while (IEnumIDList_Next(pEnum, 1, &pidlItem, &fetched) == S_OK) {
        STRRET strRet;
        hr = IShellFolder_GetDisplayNameOf(pRecycleBinFolder, pidlItem, SHGDN_NORMAL, &strRet);
        if (SUCCEEDED(hr)) {
            PWSTR pszName = NULL;
            hr = StrRetToStrW(&strRet, pidlItem, &pszName);
            if (SUCCEEDED(hr)) {
                wprintf(L"  [ID:%03d] %ls\n", itemCount, pszName);
                CoTaskMemFree(pszName);
                itemCount++;
            }
        }
        CoTaskMemFree(pidlItem);
    }

    wprintf(L"[*] Found %d items in Recycle Bin.\n", itemCount);

    if (itemCount > 0) {
        wprintf(L"\n[!] ALERT: Are you sure you want to PERMANENTLY clear the Recycle Bin? (y/N): ");
        wint_t choice = _getwch();
        wprintf(L"%lc\n", choice);
        if (choice == L'y' || choice == L'Y') {
            wprintf(L"[*] Purging data buffers...\n");
            hr = SHEmptyRecycleBinW(NULL, NULL, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND);
            if (hr == S_OK) {
                wprintf(L"[+] All items successfully deallocated from the file system.\n");
            } else {
                CHECK_HR(hr, L"SHEmptyRecycleBinW failed to execute");
            }
        } else {
            wprintf(L"[*] Operation aborted by user. No data was modified.\n");
        }
    } else {
        wprintf(L"[*] System state: Clean. No items found.\n");
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);

Cleanup:
    if (pEnum) IEnumIDList_Release(pEnum);
    if (pRecycleBinFolder) IShellFolder_Release(pRecycleBinFolder);
    if (pidlBin) CoTaskMemFree(pidlBin);
    if (pDesktop) IShellFolder_Release(pDesktop);    
    CoUninitialize();
    wprintf(L"[*] Session closed.\n");
}

int main() {
    SecureRecycleBinOperation();
    return 0;
}
