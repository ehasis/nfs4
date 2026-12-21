/* seg131: EA Network Play System (NPS / RaceNet) DLL loader: reference-counted LoadLibrary of the 6 NPS DLLs, export
   table (re)binding with "missing export"/"unloaded DLL" placeholder stubs, registry lookups (DLL paths, develop mode,
   server config, PBA launcher). */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---- Win32 imports (game's import table) ---- */
typedef void *(__stdcall *LoadLibraryA_fn)(const char *);
typedef void *(__stdcall *GetProcAddress_fn)(void *, const char *);
typedef int (__stdcall *FreeLibrary_fn)(void *);
typedef void (__stdcall *OutputDebugStringA_fn)(const char *);
typedef int (__stdcall *RegOpenKeyExA_fn)(unsigned int, const char *, unsigned int, unsigned int, void **);
typedef int (__stdcall *RegQueryValueExA_fn)(void *, const char *, unsigned int *, unsigned int *, unsigned char *, unsigned int *);
typedef int (__stdcall *RegCloseKey_fn)(void *);
typedef void (__stdcall *GetStartupInfoA_fn)(void *);
typedef int (__stdcall *CreateProcessA_fn)(const char *, char *, void *, void *, int, unsigned int, void *, const char *, void *, void *);

/* R03b D1: no RaceNet (EA NPS) in the SDL build. The Win32 calls of this file go to stand-ins of the same shape that
   fail as on a system without the NPS: no registry key, no DLL (so npsq_acquire_first_dll fails and the "racenet"
   button stays disabled), no client process; the debug text goes nowhere. */
static void *__stdcall nps_no_load(const char *p) { (void)p; return NULL; }
static void *__stdcall nps_no_proc(void *m, const char *n) { (void)m; (void)n; return NULL; }
static int __stdcall nps_no_free(void *m) { (void)m; return 0; }
static void __stdcall nps_no_debug(const char *t) { (void)t; }
static int __stdcall nps_no_key(unsigned int k, const char *n, unsigned int o, unsigned int a, void **r)
{
    (void)k; (void)n; (void)o; (void)a;
    *r = NULL;
    return 2;                                       /* ERROR_FILE_NOT_FOUND */
}
static int __stdcall nps_no_value(void *k, const char *n, unsigned int *r, unsigned int *t, unsigned char *d,
                                  unsigned int *l)
{
    (void)k; (void)n; (void)r; (void)t; (void)d; (void)l;
    return 2;
}
static int __stdcall nps_no_close(void *k) { (void)k; return 6; }  /* ERROR_INVALID_HANDLE */
static void __stdcall nps_no_startup(void *si) { memset(si, 0, 0x44); }  /* STARTUPINFOA */
static int __stdcall nps_no_process(const char *a, char *c, void *pa, void *ta, int i, unsigned int f, void *e,
                                    const char *d, void *si, void *pi)
{
    (void)a; (void)c; (void)pa; (void)ta; (void)i; (void)f; (void)e; (void)d; (void)si; (void)pi;
    return 0;
}
static void *nps_iat[] = {(void *)nps_no_load, (void *)nps_no_proc, (void *)nps_no_free, (void *)nps_no_debug,
                          (void *)nps_no_key, (void *)nps_no_value, (void *)nps_no_close, (void *)nps_no_startup,
                          (void *)nps_no_process};
#undef IAT_LoadLibraryA
#undef IAT_GetProcAddress
#undef IAT_FreeLibrary
#undef IAT_OutputDebugStringA
#undef IAT_RegOpenKeyExA
#undef IAT_RegQueryValueExA
#undef IAT_RegCloseKey
#undef IAT_GetStartupInfoA
#undef IAT_CreateProcessA
#define IAT_LoadLibraryA       nps_iat[0]
#define IAT_GetProcAddress     nps_iat[1]
#define IAT_FreeLibrary        nps_iat[2]
#define IAT_OutputDebugStringA nps_iat[3]
#define IAT_RegOpenKeyExA      nps_iat[4]
#define IAT_RegQueryValueExA   nps_iat[5]
#define IAT_RegCloseKey        nps_iat[6]
#define IAT_GetStartupInfoA    nps_iat[7]
#define IAT_CreateProcessA     nps_iat[8]

#define HKLM 0x80000002u
#define KEY_ALL_ACCESS_ 0xf003fu

/* ---- globals ---- */

#define STUB_MISSING  (uintptr_t)nps_stub_missing_export
#define STUB_UNLOADED (uintptr_t)nps_stub_unloaded_dll

/* placeholder bound to an export the DLL does not have */
/* 0x4f85c0 */
void nps_stub_missing_export(void)
{
    (*(OutputDebugStringA_fn *)&IAT_OutputDebugStringA)("You have called a function that does not exist within the DLL you loaded.\r\n");
}

/* placeholder bound to every export while the DLL is unloaded */
/* 0x4f85e0 */
void nps_stub_unloaded_dll(void)
{
    (*(OutputDebugStringA_fn *)&IAT_OutputDebugStringA)("You have called a function that in a DLL that has been unloaded.\r\n");
}

/* bind one export: unloaded stub for module -1, else GetProcAddress, missing stub if it returns NULL */
#define LOAD(slot, name) do { \
        if (module == (HMODULE)0xffffffff) { \
            slot = (void *)STUB_UNLOADED; \
        } else { \
            slot = (*(GetProcAddress_fn *)&IAT_GetProcAddress)(module, name); \
            if (slot == 0) slot = (void *)STUB_MISSING; \
        } \
    } while (0)

/* (re)binds the export pointers of DLL `idx` (0..5) from `module`; module -1 installs the "unloaded" stubs.
   Returns module (idx > 5: logs and returns -1). */
/* 0x4f8610 */
HMODULE nps_load_dlls(int idx, HMODULE module)
{
    switch (idx) {
    case 0:
        LOAD(p_NPSDLL_CheckVersionString, "NPSDLL_CheckVersionString");
        LOAD(p_NPSConnectToServer, "NPSConnectToServer");
        LOAD(p_NPSInitIdleCallback, "NPSInitIdleCallback");
        LOAD(p_NPSAddCommChannel, "NPSAddCommChannel");
        LOAD(p_NPSAddCommChannelAtSlot, "NPSAddCommChannelAtSlot");
        LOAD(p_NPSRequestSlotPosition, "NPSRequestSlotPosition");
        LOAD(p_NPSFreeSlotPosition, "NPSFreeSlotPosition");
        LOAD(p_NPSSetChannelClosed, "NPSSetChannelClosed");
        LOAD(p_NPSGetSlotList, "NPSGetSlotList");
        LOAD(p_NPSQueryCommChannel, "NPSQueryCommChannel");
        LOAD(p_NPSCloseCommChannel, "NPSCloseCommChannel");
        LOAD(p_NPSLogOffServer, "NPSLogOffServer");
        LOAD(p_NPSGetUserList, "NPSGetUserList");
        LOAD(p_NPSStartGame, "NPSStartGame");
        LOAD(p_NPSGetMyUserData, "NPSGetMyUserData");
        LOAD(p_NPSSetMyUserData, "NPSSetMyUserData");
        LOAD(p_NPSGetUserData, "NPSGetUserData");
        LOAD(p_NPSSendMessage, "NPSSendMessage");
        LOAD(p_NPSSendLoggedMessage, "NPSSendLoggedMessage");
        LOAD(p_NPSSendCommand, "NPSSendCommand");
        LOAD(p_NPSGetUserCount, "NPSGetUserCount");
        LOAD(p_NPSGetCommChannelCount, "NPSGetCommChannelCount");
        LOAD(p_NPSGetLastCommError, "NPSGetLastCommError");
        LOAD(p_NPSInitializeCommProfile, "NPSInitializeCommProfile");
        LOAD(p_NPSGetCommProfile, "NPSGetCommProfile");
        LOAD(p_NPSStartGameServer, "NPSStartGameServer");
        LOAD(p_NPSGetUsersOnServer, "NPSGetUsersOnServer");
        LOAD(p_NPSGetRIFFList, "NPSGetRIFFList");
        LOAD(p_NPSGetServerInfo, "NPSGetServerInfo");
        LOAD(p_NPSGetReadyList, "NPSGetReadyList");
        LOAD(p_NPSSetCommChannelFlags, "NPSSetCommChannelFlags");
        LOAD(p_NPSSetServerFlags, "NPSSetServerFlags");
        LOAD(p_NPSReadGameMessage, "NPSReadGameMessage");
        LOAD(p_NPSGetServerList, "NPSGetServerList");
        LOAD(p_NPSSetHeartbeatTimeout, "NPSSetHeartbeatTimeout");
        LOAD(p_NPSGetHeartbeatTimeout, "NPSGetHeartbeatTimeout");
        LOAD(p_NPSSetCommChannelData, "NPSSetCommChannelData");
        LOAD(p_NPSGetCommChannelData, "NPSGetCommChannelData");
        LOAD(p_NPSSendFileToPlugIn, "NPSSendFileToPlugIn");
        LOAD(p_NPSBootUserFromChannel, "NPSBootUserFromChannel");
        LOAD(p_NPSLocatePlayer, "NPSLocatePlayer");
        LOAD(p_NPSTerminateGameServer, "NPSTerminateGameServer");
        LOAD(p_NPSGetGameServersList, "NPSGetGameServersList");
        LOAD(p_NPSStartGameServerOnHost, "NPSStartGameServerOnHost");
        LOAD(p_NPSSetTimeoutRate, "NPSSetTimeoutRate");
        break;
    case 1:
        LOAD(p_NPSUserLogin, "NPSUserLogin");
        LOAD(p_NPSLogOutUser, "NPSLogOutUser");
        LOAD(p_NPSLogOutGameUser, "NPSLogOutGameUser");
        LOAD(p_NPSCreateEaAccount, "NPSCreateEaAccount");
        LOAD(p_NPSUpdateEaAccount, "NPSUpdateEaAccount");
        LOAD(p_NPSGetFirstGamePersona, "NPSGetFirstGamePersona");
        LOAD(p_NPSGetNextGamePersona, "NPSGetNextGamePersona");
        LOAD(p_NPSSelectGamePersona, "NPSSelectGamePersona");
        LOAD(p_NPSCreateGamePersona, "NPSCreateGamePersona");
        LOAD(p_NPSUpdateGamePersona, "NPSUpdateGamePersona");
        LOAD(p_NPSDeleteGamePersona, "NPSDeleteGamePersona");
        LOAD(p_NPSGetPersonaInfo, "NPSGetPersonaInfo");
        LOAD(p_NPSGetPersonaInfoByName, "NPSGetPersonaInfoByName");
        LOAD(p_NPSUpdateGameBlob, "NPSUpdateGameBlob");
        LOAD(p_NPSGetFirstBuddy, "NPSGetFirstBuddy");
        LOAD(p_NPSGetNextBuddy, "NPSGetNextBuddy");
        LOAD(p_NPSAddToBuddyList, "NPSAddToBuddyList");
        LOAD(p_NPSAddToBuddyListByName, "NPSAddToBuddyListByName");
        LOAD(p_NPSRemoveFromBuddyList, "NPSRemoveFromBuddyList");
        LOAD(p_NPSClearBuddyList, "NPSClearBuddyList");
        LOAD(p_NPSGetBuddyInfo, "NPSGetBuddyInfo");
        LOAD(p_NPSGetBuddyInfoByName, "NPSGetBuddyInfoByName");
        LOAD(p_NPSGetGameVersion, "NPSGetGameVersion");
        LOAD(p_NPSGetNextServer, "NPSGetNextServer");
        LOAD(p_NPSGetFirstServerData, "NPSGetFirstServerData");
        LOAD(p_NPSGetNextServerData, "NPSGetNextServerData");
        LOAD(p_NPSGetGenericHighScoreData, "NPSGetGenericHighScoreData");
        LOAD(p_NPSPutGenericHighScoreData, "NPSPutGenericHighScoreData");
        LOAD(p_NPSGetPlayerRank, "NPSGetPlayerRank");
        LOAD(p_NPSGetGenericFieldRanking, "NPSGetGenericFieldRanking");
        LOAD(p_NPSGetFirstTopPlayer, "NPSGetFirstTopPlayer");
        LOAD(p_NPSGetNextTopPlayer, "NPSGetNextTopPlayer");
        LOAD(p_NPSGetFirstLeaderBoard, "NPSGetFirstLeaderBoard");
        LOAD(p_NPSGetNextLeaderBoard, "NPSGetNextLeaderBoard");
        LOAD(p_NPSFileBugReport, "NPSFileBugReport");
        LOAD(p_NPSDeleteGenericHighScoreData, "NPSDeleteGenericHighScoreData");
        LOAD(p_NPSLOGINCLIENTDLL_CheckVersionString, "NPSLOGINCLIENTDLL_CheckVersionString");
        LOAD(p_NPSGetMail, "NPSGetMail");
        LOAD(p_NPSSendMail, "NPSSendMail");
        LOAD(p_NPSGetFirstMail, "NPSGetFirstMail");
        LOAD(p_NPSGetNextMail, "NPSGetNextMail");
        LOAD(p_NPSDeleteMail, "NPSDeleteMail");
        break;
    case 2:
        LOAD(p_AnalyzeInit, "AnalyzeInit");
        LOAD(p_AnalyzeClose, "AnalyzeClose");
        LOAD(p_AnalyzeSetInternals, "AnalyzeSetInternals");
        LOAD(p_AnalyzeSetProtocol, "AnalyzeSetProtocol");
        LOAD(p_AnalyzeProtocolInit, "AnalyzeProtocolInit");
        LOAD(p_AnalyzeProtocolClose, "AnalyzeProtocolClose");
        LOAD(p_AnalyzeProtocolPing, "AnalyzeProtocolPing");
        LOAD(p_AnalyzeLatency, "AnalyzeLatency");
        LOAD(p_AnalyzeThroughput, "AnalyzeThroughput");
        LOAD(p_AnalyzeHops, "AnalyzeHops");
        break;
    case 3:
        LOAD(p_SetVerboseMode, "SetVerboseMode");
        LOAD(p_SetLobbyMode, "SetLobbyMode");
        LOAD(p_GetLastNPSError, "GetLastNPSError");
        LOAD(p_GetErrorString, "GetErrorString");
        LOAD(p_ConnectToLobbyServer, "ConnectToLobbyServer");
        LOAD(p_DisconnectFromLobbyServer, "DisconnectFromLobbyServer");
        LOAD(p_ChangeUserInformation, "ChangeUserInformation");
        LOAD(p_GetLobbyUserInformation, "GetLobbyUserInformation");
        LOAD(p_SetLobbyUserInformation, "SetLobbyUserInformation");
        LOAD(p_RequestPingUpdate, "RequestPingUpdate");
        LOAD(p_FindLobbyCommID, "FindLobbyCommID");
        LOAD(p_ConnectToRoomServer, "ConnectToRoomServer");
        LOAD(p_SetRoomServerSleep, "SetRoomServerSleep");
        LOAD(p_SetRoomClosed, "SetRoomClosed");
        LOAD(p_SetLobbyServerSleep, "SetLobbyServerSleep");
        LOAD(p_DisconnectFromRoomServer, "DisconnectFromRoomServer");
        LOAD(p_ChangeToRoom, "ChangeToRoom");
        LOAD(p_ChangeToRoomAtSlot, "ChangeToRoomAtSlot");
        LOAD(p_ConnectToRoomLobby, "ConnectToRoomLobby");
        LOAD(p_ChangeToCreatedRoom, "ChangeToCreatedRoom");
        LOAD(p_ChangeToCreatedRoomAtSlot, "ChangeToCreatedRoomAtSlot");
        LOAD(p_ChangeRoomInformation, "ChangeRoomInformation");
        LOAD(p_BootUserFromRoom, "BootUserFromRoom");
        LOAD(p_LeaveRoom, "LeaveRoom");
        LOAD(p_SendChatToRoom, "SendChatToRoom");
        LOAD(p_SendChatToUserInRoom, "SendChatToUserInRoom");
        LOAD(p_SendChatToUsersInRoom, "SendChatToUsersInRoom");
        LOAD(p_SendChatToLobby, "SendChatToLobby");
        LOAD(p_SendChatToBuddy, "SendChatToBuddy");
        LOAD(p_SendLoggedChatToRoom, "SendLoggedChatToRoom");
        LOAD(p_SendLoggedChatToUserInRoom, "SendLoggedChatToUserInRoom");
        LOAD(p_SendLoggedChatToUsersInRoom, "SendLoggedChatToUsersInRoom");
        LOAD(p_SendLoggedChatToLobby, "SendLoggedChatToLobby");
        LOAD(p_SendLoggedChatToBuddy, "SendLoggedChatToBuddy");
        LOAD(p_RoomReadyPlayer, "RoomReadyPlayer");
        LOAD(p_StartGameServer, "StartGameServer");
        LOAD(p_GetGameServerInfo, "GetGameServerInfo");
        LOAD(p_RegisterChatCallbacks, "RegisterChatCallbacks");
        LOAD(p_RegisterListCallbacks, "RegisterListCallbacks");
        LOAD(p_RegisterStatusCallbacks, "RegisterStatusCallbacks");
        LOAD(p_RegisterFindCallbacks, "RegisterFindCallbacks");
        LOAD(p_GetCurrentRoomName, "GetCurrentRoomName");
        LOAD(p_GetLobbyUserCount, "GetLobbyUserCount");
        LOAD(p_GetRoomServerUserCount, "GetRoomServerUserCount");
        LOAD(p_GetRoomUserCount, "GetRoomUserCount");
        LOAD(p_GetFirstLobby, "GetFirstLobby");
        LOAD(p_ConnectToRoomLobby, "ConnectToRoomLobby");
        LOAD(p_StartSinglePlayerGame, "StartSinglePlayerGame");
        LOAD(p_KickUserOutOfSystem, "KickUserOutOfSystem");
        LOAD(p_KickUserOutOfRoom, "KickUserOutOfRoom");
        LOAD(p_SendSystemMessageToRoom, "SendSystemMessageToRoom");
        LOAD(p_SendChatToAllUsersLoggedIn, "SendChatToAllUsersLoggedIn");
        LOAD(p_SendLoggedChatToAllUsersLoggedIn, "SendLoggedChatToAllUsersLoggedIn");
        LOAD(p_ExitCommunicate, "ExitCommunicate");
        LOAD(p_InitCommunicate, "InitCommunicate");
        LOAD(p_NPSClientDLL_CheckVersionString, "NPSClientDLL_CheckVersionString");
        LOAD(p_GetRoomListFromPartialName, "GetRoomListFromPartialName");
        LOAD(p_GetLobbyListFromPartialName, "GetLobbyListFromPartialName");
        LOAD(p_GetUserListFromPartialName, "GetUserListFromPartialName");
        LOAD(p_UpdateLobbyList, "UpdateLobbyList");
        LOAD(p_UpdateRoomList, "UpdateRoomList");
        LOAD(p_UpdateRoomUserList, "UpdateRoomUserList");
        LOAD(p_GetRoomUpdate, "GetRoomUpdate");
        LOAD(p_SetAnalyzeConnectionRange, "SetAnalyzeConnectionRange");
        LOAD(p_UpdateRoomSlotList, "UpdateRoomSlotList");
        LOAD(p_RoomRequestSlot, "RoomRequestSlot");
        LOAD(p_RoomFreeSlot, "RoomFreeSlot");
        break;
    case 4:
        LOAD(p_NPSPush_EnQPatch, "NPSPush_EnQPatch");
        LOAD(p_NPSPush_EnQSystemPatch, "NPSPush_EnQSystemPatch");
        LOAD(p_NPSPush_DeQPatch, "NPSPush_DeQPatch");
        LOAD(p_NPSPush_StartUpdates, "NPSPush_StartUpdates");
        LOAD(p_NPSPush_GetStatus, "NPSPush_GetStatus");
        LOAD(p_NPSPush_GetUpdateStatus, "NPSPush_GetUpdateStatus");
        LOAD(p_NPSPush_GetPath_PBA, "NPSPush_GetPath_PBA");
        LOAD(p_NPSPush_Cancel, "NPSPush_Cancel");
        LOAD(p_NPSPush_Abort, "NPSPush_Abort");
        break;
    case 5:
        break;
    default:
        (*(OutputDebugStringA_fn *)&IAT_OutputDebugStringA)("LoadUnloadFunctions DLLType case not found\n");
        return (HMODULE)0xffffffff;
    }
    return module;
}

/* LoadLibrary(path) and bind the exports of DLL idx; on failure logs "Error %d on LoadLibrary %s" (the %d is the
   NULL handle) and returns NULL */
/* 0x4faa80 */
HMODULE nps_load_dll(char *path, int idx)
{
    char msg[512];
    HMODULE h;

    h = (*(LoadLibraryA_fn *)&IAT_LoadLibraryA)(path);
    if (h != 0) {
        h = nps_load_dlls(idx, h);
    } else {
        sprintf(msg, "Error %d on LoadLibrary %s\n", h, path);
        (*(OutputDebugStringA_fn *)&IAT_OutputDebugStringA)(msg);
    }
    return h;
}

/* HKLM\SOFTWARE\Electronic Arts\Network Play System\DLL value DEVELOP_MODE is one of ON / 1 / on / yes / YES */
/* 0x4faaf0 */
int nps_is_develop_mode(void)
{
    void *key;
    unsigned int len;
    unsigned char val[64];

    if ((*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(HKLM, "SOFTWARE\\Electronic Arts\\Network Play System\\DLL", 0, KEY_ALL_ACCESS_, &key) == 0) {
        len = 0x40;
        if ((*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "DEVELOP_MODE", 0, 0, val, &len) == 0) {
            (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
            if (strcmp((char *)val, "ON") == 0) return 1;
            if (strcmp((char *)val, "1") == 0) return 1;
            if (strcmp((char *)val, "on") == 0) return 1;
            if (strcmp((char *)val, "yes") == 0) return 1;
            if (strcmp((char *)val, "YES") == 0) return 1;
        } else {
            (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
        }
    }
    return 0;
}

/* RegQueryValueExA(hkey, name) into buf, then every '/' becomes '\'; 1 on success */
/* 0x4fabf0 */
int nps_read_reg_path_value(void *hkey, char *name, unsigned char *buf, unsigned int *len)
{
    char *p;

    if ((*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(hkey, name, 0, 0, buf, len) != 0)
        return 0;
    while ((p = strchr((char *)buf, '/')) != 0)
        *p = '\\';
    return 1;
}

/* reads the path of DLL idx from the registry (name + "_DEVELOP" first in develop mode) into g_dll_path */
/* 0x4fac70 */
int nps_get_dll_path_from_registry(int idx)
{
    void *key;
    unsigned int len;
    int result;
    char name[128], dev_name[128];

    if ((*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(HKLM, "SOFTWARE\\Electronic Arts\\Network Play System\\DLL", 0, KEY_ALL_ACCESS_, &key) != 0)
        return 0;
    len = 0x80;
    result = 0;
    strcpy(name, (&g_dll_names)[idx]);
    if (nps_is_develop_mode() == 1) {
        strcpy(dev_name, name);
        strcat(dev_name, "_DEVELOP");
        if (nps_read_reg_path_value(key, dev_name, (unsigned char *)(&g_dll_path), &len) == 1) {
            (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
            return 1;
        }
    }
    result = nps_read_reg_path_value(key, name, (unsigned char *)(&g_dll_path), &len);
    (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
    return result;
}

/* takes a reference on DLL idx, loading it on first use (registry path, else the default name); DLL 4 needs DLL 5 */
/* 0x4fadb0 */
int __cdecl nps_acquire_dll(int idx)
{
    if (idx == 4 && nps_acquire_dll(5) == 0)
        return 0;
    if ((&g_dll_refcnt)[idx] == 0) {
        if (nps_get_dll_path_from_registry(idx) == 0)
            strcpy((&g_dll_path), (&g_dll_default)[idx]);
        (&g_dll_module)[idx] = nps_load_dll((&g_dll_path), idx);
        if ((&g_dll_module)[idx] == 0)
            return 0;
    }
    (&g_dll_refcnt)[idx] = (&g_dll_refcnt)[idx] + 1;
    return 1;
}

/* 1 if DLL idx has references */
/* 0x4fae50 */
int __cdecl nps_dll_is_loaded(int idx)
{
    if ((&g_dll_refcnt)[idx] > 0)
        return 1;
    return 0;
}

/* drops a reference on DLL idx; at zero FreeLibrary + unloaded stubs (releasing DLL 5 together with 4); 1 if freed */
/* 0x4fae70 */
int __cdecl nps_release_dll(int idx)
{
    if ((&g_dll_refcnt)[idx] != 0) {
        (&g_dll_refcnt)[idx] = (&g_dll_refcnt)[idx] - 1;
        if ((&g_dll_refcnt)[idx] == 0) {
            if ((&g_dll_module)[idx] != 0) {
                (*(FreeLibrary_fn *)&IAT_FreeLibrary)((&g_dll_module)[idx]);
                nps_load_dlls(idx, (HMODULE)0xffffffff);
                if (idx == 4 && (&g_dll_refcnt)[5] != 0) {
                    (&g_dll_refcnt)[5] = (&g_dll_refcnt)[5] - 1;
                    if ((&g_dll_refcnt)[5] == 0 && (&g_dll_module)[5] != 0) {
                        (*(FreeLibrary_fn *)&IAT_FreeLibrary)((&g_dll_module)[5]);
                        nps_load_dlls(5, (HMODULE)0xffffffff);
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

/* fills cfg (0x30c bytes: 3 x 256-byte IP strings, 3 int ports at 0x300) from HKLM\...\Network Play System\System\<subkey>
   first, then fills what is still empty from ...\System itself */
/* 0x4faf20 */
void __cdecl nps_read_server_config(char *subkey, NpsServerConfig *cfg)
{
    char sys_key[52] = "SOFTWARE\\Electronic Arts\\Network Play System\\System";
    char full[256];
    unsigned char num[256];
    unsigned char *c = (unsigned char *)cfg;
    void *key;
    unsigned int type, len;
    int r;

    if (cfg == 0)
        return;
    memset(cfg, 0, 0x30c);
    if (subkey != 0 && *subkey != '\0') {
        strcpy(full, sys_key);
        strcat(full, "\\");
        strcat(full, subkey);
        (*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(HKLM, full, 0, KEY_ALL_ACCESS_, &key);
        type = 1;
        len = 0x100;
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LoginServerIP", 0, &type, c, &len);
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LobbyServerIP", 0, &type, c + 0x100, &len);
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "PatchServerIP", 0, &type, c + 0x200, &len);
        len = 0x100;
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LoginServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x300) = atoi((char *)num);
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LobbyServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x304) = atoi((char *)num);
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "PatchServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x308) = atoi((char *)num);
        (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
    }
    (*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(HKLM, sys_key, 0, KEY_ALL_ACCESS_, &key);
    type = 1;
    len = 0x100;
    if (*c == '\0')
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LoginServerIP", 0, &type, c, &len);
    if (c[0x100] == '\0')
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LobbyServerIP", 0, &type, c + 0x100, &len);
    if (c[0x200] == '\0')
        (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "PatchServerIP", 0, &type, c + 0x200, &len);
    len = 0x100;
    if (*(int *)(c + 0x300) == 0) {
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LoginServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x300) = atoi((char *)num);
    }
    if (*(int *)(c + 0x304) == 0) {
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "LobbyServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x304) = atoi((char *)num);
    }
    if (*(int *)(c + 0x308) == 0) {
        r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "PatchServerPort", 0, &type, num, &len);
        if (r == 0) *(int *)(c + 0x308) = atoi((char *)num);
    }
    (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
}

/* reads the PBA.EXE path from HKLM\...\Network Play System\PBA into buf (len bytes); returns buf, or NULL on failure */
/* 0x4fb2f0 */
LPBYTE nps_read_pba_exe_path(LPBYTE buf, int len)
{
    char key_name[49] = "SOFTWARE\\Electronic Arts\\Network Play System\\PBA";
    void *key;
    unsigned int type;
    int r;

    if (buf == 0)
        return 0;
    if (len == 0)
        return 0;
    (*(RegOpenKeyExA_fn *)&IAT_RegOpenKeyExA)(HKLM, key_name, 0, KEY_ALL_ACCESS_, &key);
    type = 1;
    r = (*(RegQueryValueExA_fn *)&IAT_RegQueryValueExA)(key, "PBA.EXE", 0, &type, buf, (unsigned int *)&len);
    if (r != 0)
        return 0;
    (*(RegCloseKey_fn *)&IAT_RegCloseKey)(key);
    return buf;
}

/* starts PBA.EXE (path from the registry) with command line cmdline; 1 on success */
/* 0x4fb3a0 */
int __cdecl nps_launch_pba(char *cmdline)
{
    unsigned char si[0x44];          /* STARTUPINFOA */
    unsigned char pi[16];            /* PROCESS_INFORMATION */
    unsigned char path[256];
    int result;

    (*(GetStartupInfoA_fn *)&IAT_GetStartupInfoA)(si);
    result = 0;
    if (nps_read_pba_exe_path(path, 0x100) != 0) {
        if ((*(CreateProcessA_fn *)&IAT_CreateProcessA)((char *)path, cmdline, 0, 0, 0, 0x20, 0, 0, si, pi) != 0)
            result = 1;
    }
    return result;
}
