#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
// Windows Header Files
#include <windows.h>
#include <stdio.h>
#include <time.h>

//----------------------------------------------------------------------------------------------------

const char ORIGINAL_DLL[] = "original-M5_EmuHw.dll";
HMODULE h_originalDll = NULL;
static DWORD timeStamp = 0;
static char fileName[128];
CRITICAL_SECTION CriticalSection;

//----------------------------------------------------------------------------------------------------

void putToTextFile(char* dbgString);
void putToBinaryFile(char* prefix, BYTE* buffer, DWORD len);

//----------------------------------------------------------------------------------------------------
typedef void (*T_pf_func)(void);
#define EXPORTED_FUNCTION __declspec(dllexport, naked)

#define MAKE_POINTER_ONLY(NAME) T_pf_func pf_ ## NAME;

#define MAKE_ENTRY(NAME) T_pf_func pf_ ## NAME; \
EXPORTED_FUNCTION void NAME(void) { putToTextFile("  " ##  #NAME); __asm { jmp [ pf_ ## NAME ] } }; 

//----------------------------------------------------------------------------------------------------

#define IMPORT_ENTRY(NAME) pf_ ## NAME = (T_pf_func)GetProcAddress(h_originalDll, #NAME);

//----------------------------------------------------------------------------------------------------

MAKE_ENTRY(Hw_Initialize)
MAKE_ENTRY(Hw_Terminate)
MAKE_ENTRY(Hw_Generate)
MAKE_ENTRY(Hw_WriteStatusFlagReg)
MAKE_ENTRY(Hw_ReadStatusFlagReg)
MAKE_ENTRY(Hw_WriteDataReg)
MAKE_ENTRY(Hw_ReadDataReg)
MAKE_ENTRY(Hw_WaitValidData)
MAKE_ENTRY(Hw_WaitDelayedFifoEmpty)
MAKE_ENTRY(Hw_WaitImmediateFifoEmpty)
MAKE_ENTRY(Hw_GetInfo)

//----------------------------------------------------------------------------------------------------

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
#ifdef _DEBUG
      //OutputDebugStringA("[DBG]DLL_PROCESS_ATTACH\n");
#endif
      if (!InitializeCriticalSectionAndSpinCount(&CriticalSection, 0x00000400)) {
        return FALSE;
      }

      h_originalDll = LoadLibrary(ORIGINAL_DLL);

      if (h_originalDll == NULL)
      {
        return FALSE;
      }
      else
      {
        time_t timer;
        time(&timer);
        timeStamp = (DWORD) timer;
        //sprintf(fileName, "d:\\M5_EmuHw_%d.txt", timeStamp);
        sprintf(fileName, "d:\\MA5-dbg.txt");

        IMPORT_ENTRY(Hw_Initialize)
        IMPORT_ENTRY(Hw_Terminate)
        IMPORT_ENTRY(Hw_Generate)
        IMPORT_ENTRY(Hw_WriteStatusFlagReg)
        IMPORT_ENTRY(Hw_ReadStatusFlagReg)
        IMPORT_ENTRY(Hw_WriteDataReg)
        IMPORT_ENTRY(Hw_ReadDataReg)
        IMPORT_ENTRY(Hw_WaitValidData)
        IMPORT_ENTRY(Hw_WaitDelayedFifoEmpty)
        IMPORT_ENTRY(Hw_WaitImmediateFifoEmpty)
        IMPORT_ENTRY(Hw_GetInfo)
      }
      break;

    case DLL_THREAD_ATTACH:
      break;

    case DLL_THREAD_DETACH:
      break;

    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

//----------------------------------------------------------------------------------------------------

static char newLine[] = { "\n" };

void putToTextFile(char* dbgString)
{
  HANDLE hFile;
  DWORD dwBytesToWrite = (DWORD)strlen(dbgString);
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;

  EnterCriticalSection(&CriticalSection);

  hFile = CreateFile(fileName, // name of the write
    GENERIC_WRITE,          // open for writing
    0,                      // do not share
    NULL,                   // default security
    OPEN_ALWAYS,
    FILE_ATTRIBUTE_NORMAL,  // normal file
    NULL);                  // no attr. template

  if (hFile != INVALID_HANDLE_VALUE)
  {
    SetFilePointer(hFile, 0, NULL, FILE_END);

    /*bErrorFlag =*/ WriteFile(
      hFile,            // open file handle
      dbgString,        // start of data to write
      dwBytesToWrite,   // number of bytes to write
      &dwBytesWritten,  // number of bytes that were written
      NULL);            // no overlapped structure

    /*bErrorFlag =*/ WriteFile(
      hFile,
      newLine,
      1,
      &dwBytesWritten,
      NULL);

    CloseHandle(hFile);
  }

  LeaveCriticalSection(&CriticalSection);
}

void putToBinaryFile(char* prefix, BYTE* buffer, DWORD len)
{
  HANDLE hFile;
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;

  time_t timer;
  time(&timer);
  DWORD localTimeStamp = (DWORD)timer;

#if 1
  char fileName[32];
  sprintf_s(fileName, sizeof(fileName), "d:\\%s_%d.bin", prefix, localTimeStamp);

  hFile = CreateFile(fileName,
    GENERIC_WRITE,
    0,
    NULL,
    OPEN_ALWAYS,
    FILE_ATTRIBUTE_NORMAL,
    NULL);
#else
  hFile = CreateFile(prefix, // name of the write
    GENERIC_WRITE,          // open for writing
    0,                      // do not share
    NULL,                   // default security
    OPEN_ALWAYS,
    FILE_ATTRIBUTE_NORMAL,  // normal file
    NULL);                  // no attr. template
#endif

  if (hFile == INVALID_HANDLE_VALUE)
  {
    return;
  }

  bErrorFlag = WriteFile(
    hFile,
    buffer,
    len,
    &dwBytesWritten,
    NULL);

  CloseHandle(hFile);
}


