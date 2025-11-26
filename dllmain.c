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
void putToTextFileV2(char* dbgString, BYTE arg);
void putToTextFileV2A(char* dbgString, BYTE arg, char* comment);
void putToTextFileV3(char* dbgString, BYTE arg);
void putToBinaryFile(char* prefix, BYTE* buffer, DWORD len);
char* regName(BYTE arg);

//----------------------------------------------------------------------------------------------------
typedef void (*T_pf_func)(void);
typedef void (*T_pf_v2_func)(BYTE);
typedef BYTE (*T_pf_v3_func)(void);

#define EXPORTED_FUNCTION __declspec(dllexport, naked)
#define EXPORTED_V2_FUNCTION __declspec(dllexport)
#define EXPORTED_V3_FUNCTION __declspec(dllexport)

#define MAKE_ENTRY(NAME) T_pf_func pf_ ## NAME; \
EXPORTED_FUNCTION void NAME(void) { \
  putToTextFile("  " ##  #NAME); \
  __asm jmp [ pf_ ## NAME ] \
};

#define MAKE_V2_ENTRY(NAME) T_pf_v2_func pf_ ## NAME; \
EXPORTED_V2_FUNCTION void NAME(BYTE param) { \
  putToTextFileV2("  " ##  #NAME, param); \
  pf_ ## NAME (param); \
}; 

#define MAKE_V2A_ENTRY(NAME) T_pf_v2_func pf_ ## NAME; \
EXPORTED_V2_FUNCTION void NAME(BYTE param) { \
  char* comment = regName(param); \
  putToTextFileV2A("  " ##  #NAME, param, comment); \
  pf_ ## NAME (param); \
}; 


#define MAKE_V3_ENTRY(NAME) T_pf_v3_func pf_ ## NAME; \
EXPORTED_V3_FUNCTION BYTE NAME(void) { \
  BYTE out = pf_ ## NAME (); \
  putToTextFileV3("  " ##  #NAME, out); \
  return out; \
}; 

//----------------------------------------------------------------------------------------------------

#define IMPORT_ENTRY(NAME) pf_ ## NAME = (T_pf_func)GetProcAddress(h_originalDll, #NAME);
#define IMPORT_V2_ENTRY(NAME) pf_ ## NAME = (T_pf_v2_func)GetProcAddress(h_originalDll, #NAME);
#define IMPORT_V3_ENTRY(NAME) pf_ ## NAME = (T_pf_v3_func)GetProcAddress(h_originalDll, #NAME);

//----------------------------------------------------------------------------------------------------

char* regName(BYTE arg) {
  switch (arg) {
  default:
    return "???";
  case 42:
    return "WT VOL";
  case 51:
    return "TIM2 WR CNT";
  case 49:
    return "TIM1 WR CNT";
  case 47:
    return "TIM0 WR CNT";
  case 46:
    return "TIM MST";
  case 43:
    return "STM VOL";
  case 5:
    return "PWR MNG DIG";
  case 6:
    return "PWR MNG AN";
  case 31:
    return "PLL SET2";
  case 30:
    return "PLL SET1";
  case 14:
    return "MTR SET2";
  case 13:
    return "MTR SET1";
  case 40:
    return "MASTER VOLR";
  case 39:
    return "MASTER VOLL";
  case 12:
    return "LED SET2";
  case 11:
    return "LED SET1";
  case 16:
    return "IRQ FLAG2";
  case 0:
    return "IRQ FLAG1";
  case 18:
    return "IRQ CTRL2";
  case 17:
    return "IRQ CTRL1";
  case 2:
    return "IMM WR";
  case 3:
    return "IMM RD";
  case 44:
    return "HV VOL";
  case 41:
    return "FM VOL";
  case 1:
    return "DEL WR";
  case 4:
    return "BAS SET";
  case 10:
    return "AN SPVOL";
  case 9:
    return "AN HPVOLR";
  case 8:
    return "ANA HPVOLL";
  case 7:
    return "AN EQVOL";

  case 0x80:
    return "* IRQ EN";
  case 0x41:
    return "* STAT VALID R | RD BUF";
  }
}


//----------------------------------------------------------------------------------------------------

MAKE_ENTRY(Hw_Initialize)
MAKE_ENTRY(Hw_Terminate)
MAKE_ENTRY(Hw_Generate)
MAKE_V2A_ENTRY(Hw_WriteStatusFlagReg)
MAKE_V3_ENTRY(Hw_ReadStatusFlagReg)
MAKE_V2_ENTRY(Hw_WriteDataReg)
MAKE_V3_ENTRY(Hw_ReadDataReg)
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
        IMPORT_V2_ENTRY(Hw_WriteStatusFlagReg)
        IMPORT_V3_ENTRY(Hw_ReadStatusFlagReg)
        IMPORT_V2_ENTRY(Hw_WriteDataReg)
        IMPORT_V3_ENTRY(Hw_ReadDataReg)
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
  EnterCriticalSection(&CriticalSection);

  HANDLE hFile;
  DWORD dwBytesToWrite = (DWORD)strlen(dbgString);
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;
  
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

void putToTextFileV2(char* dbgString, BYTE arg) 
{
  EnterCriticalSection(&CriticalSection);

  HANDLE hFile;
  DWORD dwBytesToWrite = (DWORD)strlen(dbgString);
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;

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

    char buff[8];
    int len = sprintf(buff, ":%02X\n", arg);

    /*bErrorFlag =*/ WriteFile(
      hFile,
      buff,
      len,
      &dwBytesWritten,
      NULL);

    CloseHandle(hFile);
  }

  LeaveCriticalSection(&CriticalSection);
}

void putToTextFileV2A(char* dbgString, BYTE arg, char* comment)
{
  EnterCriticalSection(&CriticalSection);

  HANDLE hFile;
  DWORD dwBytesToWrite = (DWORD)strlen(dbgString);
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;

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

    char buff[64];
    int len = sprintf(buff, ":%02X %s\n", arg, comment);

    /*bErrorFlag =*/ WriteFile(
      hFile,
      buff,
      len,
      &dwBytesWritten,
      NULL);

    CloseHandle(hFile);
  }

  LeaveCriticalSection(&CriticalSection);
}


void putToTextFileV3(char* dbgString, BYTE arg)
{
  EnterCriticalSection(&CriticalSection);

  HANDLE hFile;
  DWORD dwBytesToWrite = (DWORD)strlen(dbgString);
  DWORD dwBytesWritten = 0;
  BOOL bErrorFlag = FALSE;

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

    char buff[8];
    int len = sprintf(buff, "=%02X\n", arg);

    /*bErrorFlag =*/ WriteFile(
      hFile,
      buff,
      len,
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
    return;

  bErrorFlag = WriteFile(
    hFile,
    buffer,
    len,
    &dwBytesWritten,
    NULL);

  CloseHandle(hFile);
}


