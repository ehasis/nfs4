/* nfs4_data_fields.h: the names of the data as fields of nfs4_data_org (static build, stage 3d-3b).
   Made by tools/gen_data.py gen; since spec R08a T05 a source file. Included at the end of nfs4_data.h: each name of
   nfs4_data.h / nfs4_globals.h is redefined to its field, read directly when the field has the type of the
   name, else through a cast of its address (the field is bytes, an array, or another type). */
#ifndef NFS4_DATA_FIELDS_H
#define NFS4_DATA_FIELDS_H

/* NFS4FC: through the address as a number, so the compiler does not see which field it is (the code comes
   out as with NFS4_VA; uintptr_t since spec R09a, the size of a pointer also in x86-64); NFS4FD: the field
   itself, for the names of the same type (only with NFS4_FIELDS_DIRECT: the compiler then knows the fields apart
   and orders the code differently) */
#define NFS4FC(T, f)  (*(T *)((uintptr_t)&nfs4_data_org.f))
/* NFS4FI: a name inside a typed global f, at offset o (the tail of a buffer, a field of a struct) */
#define NFS4FI(T, f, o)  (*(T *)((uintptr_t)&(f) + (o)))     /* f: the macro of the global */
#ifdef NFS4_FIELDS_DIRECT
#define NFS4FD(T, f)  (nfs4_data_org.f)
#else
#define NFS4FD(T, f)  NFS4FC(T, f)
#endif

#undef IAT_GetDeviceCaps
#undef IAT_GetStockObject
#undef IAT_RegCloseKey
#undef IAT_SetThreadExecutionState
#undef IAT_RegOpenKeyExA
#undef IAT_RegQueryValueExA
#undef IAT_RegSetValueExA
#undef IAT_ShellExecuteA
#undef IAT_DirectDrawCreate
#undef IAT_DirectDrawEnumerateA
#undef IAT_CloseHandle
#undef IAT_CreateDirectoryA
#undef IAT_CreateEventA
#undef IAT_CreateFileA
#undef IAT_CreateFileMappingA
#undef IAT_CreateMutexA
#undef IAT_CreateProcessA
#undef IAT_CreateThread
#undef IAT_DeleteCriticalSection
#undef IAT_DeleteFileA
#undef IAT_DuplicateHandle
#undef IAT_EnterCriticalSection
#undef IAT_EscapeCommFunction
#undef IAT_ExitThread
#undef IAT_FindClose
#undef IAT_FindFirstFileA
#undef IAT_FindNextFileA
#undef IAT_FreeLibrary
#undef IAT_GetCommModemStatus
#undef IAT_GetCommState
#undef DAT_0058f534
#undef IAT_GetCurrentDirectoryA
#undef IAT_GetCurrentProcess
#undef IAT_GetCurrentThreadId
#undef IAT_GetCurrentThread
#undef IAT_GetDiskFreeSpaceA
#undef IAT_GetFileAttributesA
#undef IAT_GetFileSize
#undef IAT_GetFullPathNameA
#undef IAT_GetLastError
#undef DAT_0058f574
#undef IAT_GetModuleFileNameA
#undef IAT_GetModuleHandleA
#undef IAT_GetOverlappedResult
#undef DAT_0058f594
#undef IAT_GetProcAddress
#undef IAT_GetStartupInfoA
#undef IAT_GetSystemInfo
#undef IAT_GetThreadPriority
#undef IAT_GetTickCount
#undef IAT_GetPrivateProfileIntA
#undef IAT_GetVersion
#undef IAT_GetPrivateProfileSectionA
#undef IAT_GlobalAlloc
#undef IAT_GlobalFree
#undef IAT_GlobalMemoryStatus
#undef IAT_InitializeCriticalSection
#undef IAT_LeaveCriticalSection
#undef IAT_LoadLibraryA
#undef IAT_MapViewOfFile
#undef IAT_OpenMutexA
#undef IAT_OutputDebugStringA
#undef IAT_PulseEvent
#undef IAT_PurgeComm
#undef DAT_0058f5f8
#undef IAT_ReadFile
#undef IAT_ResetEvent
#undef IAT_ResumeThread
#undef DAT_0058f60c
#undef IAT_SetCommState
#undef IAT_SetCommTimeouts
#undef DAT_0058f61c
#undef IAT_SetCurrentDirectoryA
#undef IAT_SetEndOfFile
#undef IAT_SetEnvironmentVariableA
#undef IAT_SetErrorMode
#undef IAT_SetEvent
#undef IAT_SetFilePointer
#undef IAT_SetLastError
#undef IAT_SetThreadPriority
#undef IAT_SleepEx
#undef IAT_TerminateThread
#undef IAT_UnhandledExceptionFilter
#undef IAT_UnmapViewOfFile
#undef IAT_VirtualAlloc
#undef IAT_VirtualFree
#undef IAT_WaitForMultipleObjectsEx
#undef DAT_0058f68c
#undef DAT_0058f690
#undef IAT_WriteFile
#undef IAT_mciSendStringA
#undef IAT_mixerGetControlDetailsA
#undef IAT_mixerGetLineControlsA
#undef IAT_mixerGetLineInfoA
#undef IAT_mixerGetNumDevs
#undef IAT_mixerSetControlDetails
#undef IAT_timeBeginPeriod
#undef IAT_timeEndPeriod
#undef IAT_timeGetDevCaps
#undef IAT_timeKillEvent
#undef IAT_timeSetEvent
#undef IAT_gethostname
#undef IAT_gethostbyname
#undef IAT_inet_addr
#undef IAT_ntohs
#undef IAT_listen
#undef IAT_shutdown
#undef IAT_connect
#undef IAT_accept
#undef IAT___WSAFDIsSet
#undef IAT_send
#undef IAT_WSAGetLastError
#undef IAT_recv
#undef IAT_ioctlsocket
#undef IAT_recvfrom
#undef IAT_select
#undef IAT_getsockname
#undef IAT_bind
#undef IAT_sendto
#undef IAT_htons
#undef IAT_setsockopt
#undef IAT_inet_ntoa
#undef IAT_WSACleanup
#undef IAT_closesocket
#undef IAT_socket
#undef IAT_WSAStartup
#undef IAT_AdjustWindowRect
#undef IAT_BeginPaint
#undef IAT_CallNextHookEx
#undef IAT_CharUpperA
#undef IAT_ClientToScreen
#undef IAT_CreateWindowExA
#undef IAT_DefWindowProcA
#undef IAT_DestroyWindow
#undef IAT_DispatchMessageA
#undef IAT_EndPaint
#undef IAT_FindWindowA
#undef IAT_GetAsyncKeyState
#undef IAT_GetClientRect
#undef IAT_GetDesktopWindow
#undef IAT_GetKeyboardType
#undef IAT_GetMessageA
#undef IAT_GetSystemMetrics
#undef IAT_GetWindowDC
#undef IAT_GetWindowLongA
#undef IAT_IsIconic
#undef IAT_LoadCursorA
#undef IAT_LoadIconA
#undef IAT_MessageBoxA
#undef IAT_PostMessageA
#undef IAT_PostQuitMessage
#undef IAT_RegisterClassA
#undef IAT_SendNotifyMessageA
#undef IAT_SetActiveWindow
#undef IAT_SetCursor
#undef IAT_SetCursorPos
#undef IAT_SetForegroundWindow
#undef IAT_SetWindowPos
#undef IAT_SetWindowsHookExA
#undef IAT_ShowCursor
#undef IAT_ShowWindow
#undef IAT_SwapMouseButton
#undef IAT_SystemParametersInfoA
#undef IAT_TranslateMessage
#undef IAT_UnhookWindowsHookEx
#undef IAT_UnregisterClassA
#undef IAT_DirectInputCreateA
#undef g_heap_name
#undef DAT_00591057
#undef DAT_0059105f
#undef DAT_00591067
#undef DAT_0059106f
#undef DAT_00591077
#undef DAT_0059107f
#undef DAT_00591087
#undef DAT_0059108f
#undef DAT_00591097
#undef DAT_0059109f
#undef DAT_005910a7
#undef DAT_005910af
#undef DAT_005910b7
#undef DAT_005910bf
#undef DAT_005910c7
#undef DAT_005910cf
#undef DAT_005910d3
#undef DAT_005910d7
#undef DAT_005910df
#undef DAT_005910e7
#undef DAT_005910ef
#undef DAT_005910f7
#undef DAT_005910ff
#undef DAT_00591107
#undef DAT_0059110f
#undef DAT_00591117
#undef DAT_0059111f
#undef DAT_00591127
#undef DAT_0059112f
#undef DAT_00591137
#undef DAT_0059113f
#undef DAT_00591147
#undef DAT_0059114f
#undef DAT_00591157
#undef DAT_0059115f
#undef DAT_00591167
#undef DAT_0059116f
#undef DAT_00591177
#undef DAT_0059117f
#undef DAT_00591187
#undef DAT_0059118f
#undef DAT_00591197
#undef DAT_0059119b
#undef DAT_0059119f
#undef DAT_005911a7
#undef DAT_005911af
#undef DAT_005911b7
#undef DAT_005911bf
#undef DAT_005911c7
#undef DAT_005911cf
#undef DAT_005911d7
#undef DAT_005911df
#undef DAT_005911e7
#undef DAT_005911ef
#undef DAT_005911f7
#undef DAT_005911ff
#undef DAT_00591207
#undef DAT_0059120f
#undef DAT_00591217
#undef DAT_0059121f
#undef DAT_00591227
#undef g_k_flare_a
#undef g_k_flare_b
#undef g_k_flare_c
#undef g_k_prop_a
#undef g_k_prop_c
#undef DAT_00591257
#undef DAT_0059125d
#undef DAT_00591263
#undef DAT_00591267
#undef DAT_00591269
#undef DAT_0059126d
#undef DAT_0059126f
#undef DAT_00591273
#undef DAT_00591277
#undef DAT_0059127f
#undef DAT_00591283
#undef DAT_00591287
#undef DAT_0059128f
#undef DAT_00591297
#undef DAT_0059129f
#undef DAT_005912a7
#undef DAT_005912af
#undef DAT_005914a0
#undef DAT_005914a8
#undef DAT_005914b0
#undef DAT_005914b8
#undef DAT_005914c0
#undef DAT_005914c8
#undef DAT_005914d0
#undef DAT_005914d8
#undef DAT_005914e0
#undef DAT_005914e8
#undef DAT_005914f0
#undef DAT_005914f8
#undef DAT_00591500
#undef DAT_00591508
#undef DAT_00591510
#undef DAT_00591518
#undef DAT_00591520
#undef DAT_00591528
#undef DAT_00591530
#undef DAT_00591538
#undef DAT_00591540
#undef DAT_00591544
#undef DAT_00591548
#undef DAT_00591550
#undef DAT_00591558
#undef DAT_00591560
#undef DAT_00591568
#undef DAT_0059156c
#undef DAT_00591570
#undef DAT_00591578
#undef DAT_00591580
#undef DAT_00591584
#undef DAT_00591588
#undef DAT_0059158c
#undef DAT_00591590
#undef DAT_00591594
#undef DAT_00591598
#undef DAT_0059159c
#undef DAT_005915a0
#undef DAT_005915a8
#undef DAT_005915b0
#undef DAT_005915b8
#undef DAT_005915bc
#undef DAT_005915c0
#undef DAT_005915c4
#undef DAT_005915c8
#undef DAT_005915d0
#undef DAT_005915d8
#undef DAT_005915e0
#undef DAT_005915e8
#undef DAT_005915f0
#undef DAT_005915f8
#undef DAT_005915fc
#undef DAT_00591600
#undef DAT_00591608
#undef DAT_00591610
#undef DAT_00591618
#undef DAT_00591620
#undef DAT_00591628
#undef DAT_00591630
#undef DAT_00591638
#undef DAT_00591640
#undef DAT_00591648
#undef DAT_00591658
#undef DAT_00591660
#undef DAT_00591664
#undef DAT_00591668
#undef DAT_0059166c
#undef DAT_00591670
#undef DAT_00591678
#undef DAT_0059167c
#undef DAT_00591680
#undef DAT_00591688
#undef DAT_00591690
#undef DAT_00591694
#undef DAT_005916a0
#undef DAT_005916a8
#undef DAT_005916b0
#undef DAT_005916b8
#undef DAT_005916bc
#undef DAT_005916c0
#undef DAT_005916c8
#undef DAT_005916d0
#undef DAT_005916d8
#undef DAT_005916e0
#undef DAT_005916e8
#undef DAT_005916f0
#undef DAT_005916f8
#undef DAT_00591700
#undef DAT_00591708
#undef DAT_00591710
#undef DAT_00591718
#undef DAT_00591720
#undef DAT_00591728
#undef DAT_00591730
#undef DAT_00591738
#undef DAT_00591740
#undef DAT_00591748
#undef DAT_00591750
#undef DAT_00591758
#undef DAT_00591760
#undef DAT_00591768
#undef DAT_00591770
#undef DAT_00591778
#undef DAT_00591780
#undef DAT_00591788
#undef DAT_00591790
#undef DAT_00591798
#undef DAT_005917a0
#undef DAT_005917a8
#undef DAT_005917b0
#undef DAT_005917b4
#undef DAT_005917b8
#undef DAT_005917bc
#undef DAT_005917c0
#undef DAT_005917c8
#undef DAT_005917d0
#undef DAT_005917d8
#undef DAT_005917e0
#undef DAT_005917e4
#undef DAT_005917e8
#undef DAT_005917f0
#undef DAT_005917f8
#undef DAT_005917fc
#undef DAT_00591800
#undef DAT_00591804
#undef DAT_00591808
#undef DAT_00591810
#undef DAT_00591818
#undef DAT_00591820
#undef DAT_00591828
#undef DAT_0059182c
#undef DAT_00591830
#undef DAT_00591838
#undef DAT_00591840
#undef DAT_00591844
#undef DAT_00591848
#undef DAT_00591850
#undef DAT_00591858
#undef DAT_00591860
#undef DAT_00591868
#undef DAT_00591870
#undef DAT_00591878
#undef DAT_00591880
#undef DAT_00591888
#undef DAT_00591890
#undef DAT_00591898
#undef DAT_005918a0
#undef DAT_005918a8
#undef DAT_005918b0
#undef DAT_005918b8
#undef DAT_00591915
#undef DAT_00591916
#undef DAT_0059192f
#undef DAT_00591930
#undef DAT_00591942
#undef DAT_00591970
#undef DAT_00591991
#undef DAT_005919a6
#undef DAT_005919bb
#undef DAT_005919d0
#undef DAT_00591a0d
#undef DAT_00591a22
#undef DAT_00591a37
#undef DAT_00591a4c
#undef DAT_00591a8c
#undef DAT_00591aa1
#undef DAT_00591ab6
#undef DAT_00591acb
#undef DAT_00591b0a
#undef DAT_00591b1f
#undef DAT_00591b34
#undef DAT_00591b49
#undef DAT_00591b86
#undef DAT_00591b9b
#undef DAT_00591bb0
#undef DAT_00591bc5
#undef DAT_00591c03
#undef DAT_00591c18
#undef DAT_00591c2d
#undef DAT_00591c42
#undef DAT_00591c7f
#undef DAT_00591c94
#undef DAT_00591ca9
#undef DAT_00591cbe
#undef DAT_00591cf9
#undef DAT_00591d0e
#undef DAT_00591d23
#undef DAT_00591d38
#undef DAT_00591d78
#undef DAT_00591d80
#undef DAT_00591d88
#undef DAT_00591d90
#undef DAT_00591d98
#undef DAT_00591d9c
#undef DAT_00591da8
#undef DAT_00591dac
#undef g_k_scale_a1
#undef g_k_scale_a2
#undef g_k_lag_a
#undef g_k_stop_b
#undef g_k_stop_b2
#undef g_k_scale_b1
#undef g_k_scale_b2
#undef g_k_stop_c
#undef g_k_small
#undef g_k_height
#undef g_k_stopped
#undef g_k_stuck
#undef g_k_state6
#undef g_k_step
#undef DAT_00591e28
#undef DAT_00591e30
#undef DAT_00591e38
#undef DAT_00591e40
#undef DAT_00591e48
#undef DAT_00591e50
#undef DAT_00591e58
#undef DAT_00591e60
#undef DAT_00591e68
#undef DAT_00591e70
#undef DAT_00591e74
#undef DAT_00591e78
#undef DAT_00591e80
#undef DAT_00591e84
#undef DAT_00591e88
#undef DAT_00591e90
#undef DAT_00591e98
#undef DAT_00591e9c
#undef DAT_00591ea0
#undef DAT_00591ea8
#undef DAT_00591eb0
#undef DAT_00591eb8
#undef DAT_00591ec0
#undef DAT_00591ec8
#undef DAT_00591ed0
#undef DAT_00591ed8
#undef DAT_00591ee0
#undef DAT_00591ee8
#undef DAT_00591ef0
#undef DAT_00591ef8
#undef DAT_00591efc
#undef DAT_00591f00
#undef DAT_00591f08
#undef DAT_00591f10
#undef DAT_00591f18
#undef DAT_00591f20
#undef DAT_00591f28
#undef DAT_00591f30
#undef DAT_00591f38
#undef DAT_00591f40
#undef DAT_00591f44
#undef DAT_00591f48
#undef DAT_00591f50
#undef DAT_00591f58
#undef DAT_00591f60
#undef DAT_00591f61
#undef DAT_00591f62
#undef DAT_00591f7f
#undef DAT_00591f89
#undef DAT_00591f98
#undef DAT_00591fa0
#undef DAT_00591fa4
#undef DAT_00591fa8
#undef DAT_00591fb0
#undef DAT_00591fb8
#undef DAT_00591fc0
#undef DAT_00591fc8
#undef DAT_00591fd0
#undef DAT_00591fd8
#undef DAT_00591fe0
#undef DAT_00591fe4
#undef DAT_00591fe8
#undef DAT_00591ff0
#undef DAT_00592010
#undef DAT_00592018
#undef DAT_00592020
#undef DAT_00592024
#undef DAT_00592028
#undef DAT_00592029
#undef DAT_00592036
#undef DAT_005920e8
#undef DAT_005920ed
#undef DAT_00592103
#undef DAT_0059220e
#undef DAT_00592255
#undef DAT_00592256
#undef DAT_00592257
#undef DAT_00592258
#undef DAT_00592259
#undef DAT_0059225a
#undef DAT_0059225b
#undef DAT_00592288
#undef DAT_00592289
#undef DAT_005922bd
#undef DAT_005922c1
#undef DAT_005922c5
#undef DAT_005922c9
#undef DAT_005922d1
#undef DAT_005922d9
#undef DAT_005922dd
#undef DAT_005922e1
#undef DAT_005922e5
#undef DAT_005922e9
#undef DAT_005922ed
#undef DAT_005922f1
#undef DAT_0059243d
#undef DAT_00592445
#undef DAT_0059244d
#undef DAT_00592455
#undef DAT_0059245d
#undef DAT_00592465
#undef DAT_0059246d
#undef DAT_00592475
#undef DAT_0059247d
#undef DAT_005924fd
#undef DAT_00592505
#undef DAT_0059250d
#undef DAT_00592515
#undef DAT_0059251d
#undef DAT_00592525
#undef DAT_0059252d
#undef DAT_00592535
#undef DAT_0059253d
#undef DAT_00592545
#undef DAT_005927a4
#undef DAT_005927ac
#undef DAT_005927b4
#undef DAT_005927b8
#undef DAT_005927bc
#undef DAT_005927c4
#undef DAT_005927cc
#undef DAT_005927d4
#undef DAT_005927dc
#undef DAT_005927e4
#undef DAT_005927ec
#undef DAT_005927f4
#undef DAT_005927fc
#undef DAT_00592804
#undef DAT_00592808
#undef DAT_0059280c
#undef DAT_00592814
#undef DAT_0059281c
#undef DAT_00592824
#undef DAT_0059282c
#undef DAT_00592834
#undef DAT_0059283c
#undef DAT_00592844
#undef DAT_00592848
#undef DAT_0059284d
#undef g_tag_data
#undef DAT_0059284f
#undef g_tag_image
#undef DAT_00592851
#undef DAT_00592856
#undef DAT_00592859
#undef DAT_00592861
#undef DAT_00592865
#undef g_k_65536
#undef DAT_0059286d
#undef DAT_0059288d
#undef DAT_00592895
#undef DAT_0059289d
#undef DAT_005928a5
#undef DAT_005928ad
#undef DAT_005928b5
#undef DAT_005928b9
#undef DAT_005928bd
#undef DAT_005928c1
#undef DAT_005928c5
#undef DAT_005928c9
#undef DAT_005928cd
#undef DAT_005928e3
#undef DAT_005928e4
#undef DAT_005928f2
#undef DAT_005928fd
#undef DAT_0059290b
#undef DAT_00592910
#undef DAT_00592915
#undef DAT_0059291d
#undef DAT_00592925
#undef DAT_0059292d
#undef DAT_00592939
#undef DAT_00592945
#undef DAT_0059295b
#undef DAT_00592971
#undef DAT_00592987
#undef DAT_00592996
#undef DAT_00592997
#undef DAT_005929ad
#undef DAT_005929c3
#undef DAT_005929d9
#undef DAT_005929fd
#undef DAT_00592a01
#undef DAT_00592a05
#undef DAT_00592a0d
#undef DAT_00592a15
#undef DAT_00592a19
#undef DAT_00592a1d
#undef DAT_00592a21
#undef DAT_00592a25
#undef DAT_00592a2d
#undef DAT_00592a35
#undef DAT_00592a3d
#undef DAT_00592a45
#undef DAT_00592a49
#undef DAT_00592a4d
#undef DAT_00592a5a
#undef DAT_00592a5e
#undef DAT_00592a62
#undef DAT_00592a66
#undef DAT_00592a6a
#undef DAT_00592a6e
#undef DAT_00592a72
#undef DAT_00592a7a
#undef DAT_00592a82
#undef DAT_00592a86
#undef DAT_00592a8a
#undef DAT_00592a8e
#undef DAT_00592a92
#undef DAT_00592a96
#undef DAT_00592a9a
#undef DAT_00592a9e
#undef DAT_00592aa2
#undef DAT_00592aa6
#undef DAT_00592aaa
#undef DAT_00592aae
#undef DAT_00592ab2
#undef DAT_00592ab6
#undef DAT_00592aba
#undef DAT_00592abe
#undef DAT_00592ac2
#undef DAT_00592ac6
#undef DAT_00592aca
#undef DAT_00592ace
#undef DAT_00592ad2
#undef DAT_00592ad6
#undef DAT_00592ada
#undef DAT_00592ae2
#undef DAT_00592ae6
#undef DAT_00592aea
#undef DAT_00592aee
#undef DAT_00592af2
#undef DAT_00592af6
#undef DAT_00592afa
#undef DAT_00592b02
#undef DAT_00592b0a
#undef DAT_00592b0e
#undef DAT_00592b12
#undef g_step_car
#undef g_step_traffic
#undef DAT_00592fcc
#undef DAT_00592fcd
#undef DAT_00592fd3
#undef DAT_00592fd7
#undef DAT_00592fde
#undef DAT_00592ff2
#undef DAT_0059300e
#undef DAT_0059301d
#undef DAT_00593025
#undef DAT_00593041
#undef DAT_00593055
#undef DAT_00593059
#undef DAT_0059305d
#undef DAT_00593061
#undef DAT_00593065
#undef DAT_0059306d
#undef DAT_00593075
#undef DAT_00593079
#undef DAT_0059307d
#undef DAT_00593081
#undef DAT_00593085
#undef DAT_00593089
#undef DAT_0059308d
#undef DAT_00593092
#undef DAT_00593097
#undef DAT_0059309c
#undef DAT_005930a0
#undef DAT_005930a4
#undef DAT_005930a9
#undef DAT_005930ae
#undef DAT_005930b4
#undef DAT_005930ba
#undef DAT_005930c0
#undef DAT_005930c6
#undef DAT_005930ca
#undef DAT_005930ce
#undef DAT_005930d5
#undef DAT_005930dd
#undef DAT_005930e1
#undef DAT_005930e6
#undef DAT_005930eb
#undef DAT_005930f0
#undef DAT_005930f5
#undef DAT_005930fa
#undef DAT_005930ff
#undef DAT_00593105
#undef DAT_00593109
#undef DAT_0059310d
#undef DAT_00593111
#undef DAT_00593115
#undef DAT_00593119
#undef DAT_0059311d
#undef DAT_00593125
#undef DAT_0059312d
#undef DAT_00593131
#undef DAT_00593135
#undef DAT_00593139
#undef DAT_0059313d
#undef DAT_00593145
#undef DAT_00593149
#undef DAT_0059314d
#undef DAT_00593155
#undef DAT_0059315d
#undef DAT_00593165
#undef DAT_0059316d
#undef DAT_00593175
#undef DAT_0059317d
#undef DAT_00593181
#undef DAT_00593185
#undef DAT_0059318d
#undef DAT_00593195
#undef DAT_0059319d
#undef DAT_005931a5
#undef DAT_005931ad
#undef DAT_005931b5
#undef DAT_005931bd
#undef DAT_005931c5
#undef DAT_005931cd
#undef DAT_005931d5
#undef DAT_005931dd
#undef DAT_0059320d
#undef DAT_00593215
#undef DAT_0059321d
#undef DAT_00593221
#undef DAT_00593225
#undef DAT_0059322d
#undef DAT_00593235
#undef DAT_0059323d
#undef DAT_00593245
#undef DAT_0059324d
#undef DAT_00593255
#undef DAT_0059325d
#undef DAT_00593265
#undef DAT_0059326d
#undef DAT_00593275
#undef DAT_00593279
#undef DAT_0059327d
#undef DAT_00593281
#undef DAT_00593285
#undef DAT_0059328d
#undef DAT_00593295
#undef DAT_0059329d
#undef DAT_005932a5
#undef DAT_005932ad
#undef DAT_005932b5
#undef DAT_005932bd
#undef DAT_005932c1
#undef DAT_005932c5
#undef DAT_005932cd
#undef DAT_005932d5
#undef DAT_005932dd
#undef DAT_005932e5
#undef DAT_00593301
#undef DAT_00593305
#undef DAT_00593309
#undef DAT_0059330d
#undef DAT_00593311
#undef DAT_00593315
#undef DAT_0059331d
#undef DAT_00593325
#undef DAT_0059332d
#undef DAT_00593335
#undef DAT_0059333d
#undef DAT_00593345
#undef DAT_0059334d
#undef DAT_00593355
#undef DAT_00593359
#undef DAT_0059335d
#undef DAT_00593365
#undef DAT_0059336d
#undef DAT_00593375
#undef DAT_0059337d
#undef DAT_00593385
#undef DAT_00593389
#undef DAT_0059338d
#undef DAT_00593391
#undef DAT_00593395
#undef DAT_0059339d
#undef DAT_005933a5
#undef DAT_005933ad
#undef DAT_005933b5
#undef DAT_005933bd
#undef DAT_005933c5
#undef DAT_005933dd
#undef DAT_005933e4
#undef DAT_005933fa
#undef DAT_00593410
#undef DAT_00593426
#undef DAT_00593435
#undef DAT_0059344b
#undef DAT_00593461
#undef DAT_00593477
#undef DAT_00593486
#undef DAT_00593491
#undef DAT_005934ce
#undef DAT_005934db
#undef DAT_005934e3
#undef DAT_005934eb
#undef DAT_005934f3
#undef DAT_005934fb
#undef DAT_00593503
#undef DAT_0059350b
#undef DAT_00593513
#undef DAT_0059351b
#undef DAT_00593553
#undef DAT_0059355b
#undef DAT_00593578
#undef DAT_0059357c
#undef DAT_00593588
#undef DAT_005935a0
#undef DAT_005935c0
#undef DAT_005935d8
#undef DAT_005935f8
#undef DAT_00593618
#undef DAT_00593638
#undef DAT_00593658
#undef DAT_00593678
#undef DAT_00593690
#undef DAT_005936ac
#undef DAT_005936c4
#undef DAT_005936e4
#undef DAT_005936fc
#undef DAT_0059371c
#undef DAT_00593734
#undef DAT_00593754
#undef DAT_00593778
#undef DAT_00593794
#undef DAT_005937ac
#undef DAT_005938c1
#undef DAT_005938c5
#undef DAT_005938c9
#undef DAT_005938cd
#undef DAT_005938d1
#undef DAT_005938d5
#undef DAT_005938dd
#undef DAT_005938e5
#undef DAT_005938ed
#undef DAT_005938f5
#undef DAT_005938f9
#undef DAT_005938fd
#undef DAT_00593901
#undef DAT_00593905
#undef DAT_0059390d
#undef DAT_00593915
#undef DAT_0059391d
#undef DAT_00593925
#undef DAT_00593929
#undef DAT_0059392d
#undef DAT_00593931
#undef DAT_00593935
#undef DAT_0059393d
#undef DAT_00593945
#undef DAT_00593949
#undef DAT_0059394d
#undef DAT_00593955
#undef DAT_0059395d
#undef DAT_00593965
#undef DAT_00593969
#undef DAT_0059396e
#undef DAT_00593973
#undef DAT_00593978
#undef DAT_0059397d
#undef DAT_00593982
#undef DAT_00593987
#undef DAT_0059398c
#undef DAT_00593991
#undef DAT_00593996
#undef DAT_0059399b
#undef DAT_005939a0
#undef DAT_005939a5
#undef DAT_005939aa
#undef DAT_005939af
#undef DAT_005939b4
#undef DAT_005939b9
#undef DAT_005939be
#undef DAT_005939c3
#undef DAT_005939c8
#undef DAT_005939cd
#undef DAT_00593a0a
#undef DAT_00593a0e
#undef DAT_00593a12
#undef DAT_00593a16
#undef DAT_00593a1a
#undef DAT_00593a1e
#undef DAT_00593a22
#undef DAT_00593a26
#undef DAT_00593a2a
#undef DAT_00593a2e
#undef DAT_00593a32
#undef DAT_00593a36
#undef DAT_00593a3a
#undef DAT_00593a3e
#undef DAT_00593a42
#undef DAT_00593a46
#undef DAT_00593a4a
#undef DAT_00593a4e
#undef DAT_00593a52
#undef DAT_00593a56
#undef DAT_00593a5a
#undef DAT_00593a5e
#undef DAT_00593a62
#undef DAT_00593a66
#undef DAT_00593a6a
#undef DAT_00593a6e
#undef DAT_00593a72
#undef DAT_00593a76
#undef DAT_00593a7a
#undef DAT_00593a7e
#undef DAT_00593a82
#undef DAT_00593a86
#undef DAT_00593a8a
#undef DAT_00593a8e
#undef DAT_00593a92
#undef DAT_00593a96
#undef DAT_00593a9a
#undef DAT_00593a9e
#undef DAT_00593aa2
#undef DAT_00593aa6
#undef DAT_00593add
#undef DAT_00593ae1
#undef DAT_00593b03
#undef DAT_00593b0b
#undef DAT_00593b0c
#undef DAT_00593b14
#undef DAT_00593b15
#undef DAT_00593b1f
#undef DAT_00593b33
#undef DAT_00593b47
#undef DAT_00593b5b
#undef DAT_00593b6d
#undef DAT_00593b75
#undef DAT_00593b7d
#undef DAT_00593b85
#undef DAT_00593b8d
#undef DAT_00593b92
#undef DAT_00593b97
#undef DAT_00593b9c
#undef DAT_00593ba3
#undef DAT_00593baa
#undef DAT_00593bb5
#undef DAT_00593bbd
#undef DAT_00593bc5
#undef DAT_00593bcd
#undef DAT_00593bd5
#undef DAT_00593bdd
#undef DAT_00593be5
#undef DAT_00593bed
#undef DAT_00593bf5
#undef DAT_00593bfd
#undef DAT_00593c05
#undef DAT_00593c0d
#undef DAT_00593c15
#undef DAT_00593c1d
#undef DAT_00593c25
#undef DAT_00593c4e
#undef DAT_00593ccc
#undef DAT_00593ce6
#undef DAT_00593d00
#undef DAT_00593d1a
#undef DAT_00593ecb
#undef DAT_0059415c
#undef DAT_0059416c
#undef g_k_depth_far
#undef g_k_depth_near
#undef g_k_half
#undef g_k_cursor_size
#undef DAT_005941a3
#undef DAT_005941aa
#undef DAT_005941af
#undef DAT_005941b8
#undef DAT_005941c1
#undef DAT_005941ca
#undef DAT_005941d3
#undef DAT_005941dd
#undef DAT_005941e6
#undef DAT_005941ef
#undef DAT_005941f8
#undef DAT_00594202
#undef DAT_0059420b
#undef DAT_00594214
#undef DAT_0059421d
#undef DAT_00594226
#undef DAT_00594230
#undef DAT_00594239
#undef DAT_00594242
#undef DAT_0059424b
#undef DAT_005942b4
#undef DAT_005942bc
#undef DAT_005942c4
#undef DAT_005942cc
#undef DAT_005942d4
#undef DAT_005942dc
#undef DAT_005942e4
#undef DAT_005942ec
#undef DAT_005942f4
#undef DAT_005942fc
#undef DAT_0059432a
#undef DAT_00594340
#undef DAT_00594356
#undef DAT_0059436c
#undef DAT_00594382
#undef DAT_00594396
#undef DAT_005943aa
#undef DAT_005943be
#undef DAT_005944d3
#undef DAT_005944d8
#undef DAT_005944dc
#undef DAT_005944e0
#undef DAT_005944e4
#undef g_str_empty_a
#undef g_str_empty_b
#undef DAT_005944f3
#undef g_mem_tag_rec
#undef g_mem_tag_data
#undef DAT_00594521
#undef DAT_00594682
#undef DAT_00594686
#undef DAT_005946a6
#undef DAT_005946ae
#undef DAT_005946b6
#undef DAT_0059470c
#undef DAT_0059470e
#undef DAT_00594710
#undef DAT_00594712
#undef DAT_00594714
#undef DAT_0059471a
#undef DAT_00594720
#undef DAT_00594726
#undef DAT_0059472c
#undef DAT_00594732
#undef DAT_00594736
#undef DAT_00594743
#undef DAT_00594749
#undef DAT_0059474e
#undef DAT_00594753
#undef DAT_0059475f
#undef DAT_00594764
#undef DAT_00594769
#undef DAT_0059476e
#undef DAT_00594773
#undef DAT_00594778
#undef DAT_0059477d
#undef DAT_00594782
#undef DAT_00594787
#undef DAT_0059478c
#undef DAT_00594792
#undef DAT_00594797
#undef DAT_0059479e
#undef DAT_005947ae
#undef DAT_005947bd
#undef DAT_005947cd
#undef DAT_005947d3
#undef DAT_005947e6
#undef DAT_005947f7
#undef DAT_0059484e
#undef DAT_00594853
#undef DAT_00594858
#undef DAT_0059485d
#undef DAT_00594862
#undef DAT_00594867
#undef DAT_0059486c
#undef DAT_0059486d
#undef DAT_0059489a
#undef DAT_0059492f
#undef DAT_00594a26
#undef DAT_00594a29
#undef DAT_00594a34
#undef DAT_00594a39
#undef DAT_00594a3e
#undef DAT_00594a49
#undef DAT_00594a64
#undef DAT_00594a68
#undef DAT_00594a73
#undef DAT_00594a7b
#undef DAT_00594a8b
#undef DAT_00594a93
#undef DAT_00594a9a
#undef DAT_00594aa7
#undef DAT_00594ab3
#undef DAT_00594ab9
#undef DAT_00594ac4
#undef DAT_00594aca
#undef DAT_00594ad5
#undef DAT_00594ae0
#undef DAT_00594ae5
#undef DAT_00594af0
#undef DAT_00594af5
#undef DAT_00594afb
#undef DAT_00595150
#undef DAT_00595157
#undef DAT_00595f92
#undef DAT_00595f96
#undef DAT_00595f9a
#undef DAT_00595f9e
#undef DAT_00595fa2
#undef DAT_00595fae
#undef DAT_00595fba
#undef DAT_00595fc6
#undef DAT_00595fd2
#undef DAT_00595fe1
#undef DAT_00595ff0
#undef DAT_00595fff
#undef DAT_0059600c
#undef DAT_00596019
#undef g_k_023
#undef g_k_027
#undef K_02b
#undef K_02f
#undef g_k_033
#undef g_k_037
#undef DAT_0059603b
#undef g_k_043
#undef g_k_047
#undef K_04b
#undef K_04f
#undef g_k_053
#undef g_k_057
#undef DAT_0059605b
#undef K_05f
#undef g_k_063
#undef DAT_0059606b
#undef DAT_00596073
#undef DAT_0059607b
#undef DAT_00596083
#undef DAT_00596087
#undef DAT_00596089
#undef DAT_0059608b
#undef DAT_00596093
#undef DAT_0059609b
#undef DAT_0059609f
#undef DAT_005960a3
#undef DAT_005960a7
#undef DAT_005960ab
#undef DAT_005960b3
#undef DAT_005960bb
#undef DAT_005960c3
#undef DAT_005960c7
#undef DAT_005960cb
#undef g_k_0cf
#undef g_k_0d3
#undef g_k_0d7
#undef g_k_0db
#undef g_k_0df
#undef g_k_0e3
#undef g_k_0e7
#undef g_k_0eb
#undef g_k_0ef
#undef DAT_005960f3
#undef DAT_005960f5
#undef DAT_005960fb
#undef DAT_0059610b
#undef DAT_0059610f
#undef DAT_00596113
#undef DAT_00596117
#undef DAT_0059611b
#undef DAT_0059611f
#undef DAT_00596123
#undef DAT_00596127
#undef DAT_0059612b
#undef DAT_0059612f
#undef DAT_00596133
#undef DAT_00596137
#undef DAT_0059613b
#undef DAT_0059613f
#undef DAT_00596143
#undef DAT_00596147
#undef DAT_0059614b
#undef DAT_0059614f
#undef DAT_00596153
#undef DAT_00596158
#undef DAT_0059615d
#undef DAT_00596162
#undef DAT_00596167
#undef DAT_0059616c
#undef DAT_00596171
#undef DAT_00596176
#undef DAT_0059617b
#undef DAT_00596180
#undef DAT_00596185
#undef DAT_0059618a
#undef DAT_0059618f
#undef DAT_00596194
#undef DAT_00596199
#undef DAT_0059619e
#undef DAT_005961a3
#undef DAT_0059620e
#undef DAT_0059620f
#undef DAT_0059622d
#undef DAT_0059624e
#undef DAT_0059624f
#undef DAT_0059626e
#undef DAT_0059628d
#undef DAT_0059629f
#undef DAT_005962b1
#undef DAT_005962b5
#undef DAT_005962b9
#undef DAT_005962bd
#undef DAT_005962cd
#undef DAT_005962d1
#undef DAT_005962d5
#undef DAT_005962d9
#undef DAT_005962f5
#undef DAT_005962f9
#undef DAT_005962fd
#undef DAT_00596301
#undef DAT_00596305
#undef DAT_00596315
#undef DAT_0059631f
#undef DAT_0059632f
#undef DAT_0059633b
#undef DAT_00596343
#undef DAT_00596347
#undef DAT_00596357
#undef g_flag_fmt
#undef g_k_master_scale
#undef g_k_anchor_mul
#undef g_k_anchor_add
#undef g_k_set1
#undef g_k_set0
#undef g_k_set2
#undef g_k_set3
#undef g_k_set4
#undef g_k_ref_m
#undef g_k_ref1
#undef g_k_ref0
#undef g_k_ref2
#undef g_k_ref3
#undef g_k_ref4
#undef DAT_00596478
#undef DAT_0059647d
#undef DAT_00596493
#undef DAT_005964a9
#undef DAT_005964bf
#undef DAT_005964fa
#undef DAT_00596512
#undef DAT_00596641
#undef DAT_00596642
#undef DAT_00596643
#undef DAT_00596644
#undef DAT_00596645
#undef DAT_00596646
#undef DAT_00596647
#undef DAT_00596648
#undef DAT_0059664a
#undef DAT_0059664c
#undef DAT_0059664d
#undef DAT_0059665a
#undef DAT_00596665
#undef DAT_00596672
#undef DAT_0059667f
#undef DAT_00596b98
#undef DAT_00596b9c
#undef DAT_00596bb0
#undef DAT_00596c54
#undef DAT_00596c58
#undef DAT_00596c6c
#undef DAT_00596e81
#undef DAT_00597027
#undef DAT_0059716b
#undef g_tick_scale
#undef g_tick_scale2
#undef g_fx_dt
#undef g_fx_ratio_scale
#undef DAT_0059746b
#undef DAT_0059746f
#undef DAT_00597473
#undef DAT_00597477
#undef DAT_0059747b
#undef DAT_0059748e
#undef DAT_005975c2
#undef DAT_005975c7
#undef DAT_005975cc
#undef DAT_005975e2
#undef DAT_005975e7
#undef DAT_005975ec
#undef DAT_005975f1
#undef DAT_005975fa
#undef g_cf_m7
#undef g_cf_p7
#undef g_cf_p6
#undef g_cf_m6
#undef g_cf_m2
#undef g_cf_m7b
#undef g_cf_m10
#undef g_cf_m14
#undef g_cf_m2b
#undef DAT_0059762c
#undef DAT_0059763c
#undef DAT_00597644
#undef DAT_00597650
#undef DAT_00597854
#undef DAT_0059785c
#undef DAT_00597864
#undef DAT_0059786c
#undef DAT_00597874
#undef DAT_00597879
#undef DAT_0059787e
#undef DAT_00597883
#undef DAT_0059788f
#undef DAT_0059789a
#undef DAT_005978a6
#undef DAT_005978b4
#undef DAT_005978c6
#undef DAT_005978d6
#undef DAT_005978e3
#undef DAT_005978f0
#undef DAT_0059792d
#undef DAT_00597935
#undef DAT_00597939
#undef DAT_0059793d
#undef DAT_00597945
#undef DAT_0059794d
#undef DAT_00597950
#undef DAT_00597955
#undef DAT_0059795d
#undef DAT_00597965
#undef DAT_00597969
#undef DAT_0059796d
#undef DAT_00597975
#undef DAT_0059797d
#undef DAT_00597985
#undef DAT_00597989
#undef DAT_0059798d
#undef DAT_00597995
#undef DAT_00597999
#undef DAT_0059799d
#undef DAT_005979a1
#undef DAT_005979a5
#undef DAT_005979aa
#undef DAT_005979ae
#undef DAT_005979b7
#undef DAT_005979c0
#undef DAT_005979c9
#undef DAT_005979d2
#undef DAT_005979d5
#undef DAT_005979d8
#undef DAT_005979df
#undef DAT_005979e8
#undef DAT_005979f0
#undef DAT_005979fc
#undef DAT_00597a04
#undef DAT_00597a0c
#undef DAT_00597a1a
#undef DAT_00597a24
#undef DAT_00597a2d
#undef DAT_00597a35
#undef DAT_00597a3d
#undef DAT_00597a45
#undef DAT_00597a4d
#undef DAT_00597a55
#undef DAT_00597a5d
#undef DAT_00597a65
#undef DAT_00597a6d
#undef DAT_00597a75
#undef DAT_00597a7d
#undef DAT_00597a87
#undef DAT_00597a89
#undef DAT_00597a8c
#undef DAT_00597aa9
#undef DAT_00597ab1
#undef DAT_00597bfb
#undef DAT_00597c00
#undef DAT_00597c0d
#undef DAT_00597c12
#undef DAT_00597c17
#undef DAT_00597c1c
#undef DAT_00597c27
#undef DAT_00597c2c
#undef DAT_00597c31
#undef DAT_00597c36
#undef DAT_00597c65
#undef DAT_00597c7e
#undef DAT_00597c83
#undef DAT_00597c88
#undef DAT_00597c8d
#undef DAT_00597c92
#undef DAT_00597c97
#undef DAT_00597c9c
#undef DAT_00597ca4
#undef DAT_00597cad
#undef DAT_00597cba
#undef DAT_00597cd0
#undef DAT_00597ced
#undef DAT_00597cf5
#undef DAT_00597cfd
#undef DAT_00597d01
#undef DAT_00597d05
#undef DAT_00597d0d
#undef DAT_00597d23
#undef DAT_00597d28
#undef DAT_00597d2d
#undef DAT_00597d32
#undef DAT_00597d6b
#undef DAT_00597d6f
#undef DAT_00597d78
#undef DAT_00597d83
#undef DAT_00597d87
#undef DAT_00597d93
#undef DAT_00597d98
#undef DAT_00597d9d
#undef DAT_00597da2
#undef g_fade_k0
#undef g_fade_k1
#undef g_fade_k2
#undef g_fade_k3
#undef g_fade_k4
#undef g_fade_k5
#undef g_fade_k6
#undef DAT_0059804a
#undef g_fixed_scale
#undef g_fixed_scale2
#undef g_fixed_unscale
#undef DAT_0059814f
#undef DAT_005982af
#undef DAT_005982b4
#undef DAT_00598330
#undef DAT_005986ff
#undef DAT_00598703
#undef DAT_0059870b
#undef DAT_00598713
#undef DAT_0059871b
#undef DAT_00598723
#undef DAT_00598727
#undef DAT_0059872a
#undef DAT_0059872f
#undef DAT_0059873e
#undef DAT_00598743
#undef DAT_00598748
#undef DAT_0059874d
#undef DAT_00598752
#undef DAT_00598772
#undef DAT_00598776
#undef DAT_0059877a
#undef DAT_00598782
#undef DAT_0059878a
#undef DAT_00598792
#undef DAT_0059879a
#undef DAT_005987a2
#undef DAT_005987a6
#undef DAT_005987aa
#undef DAT_005987ea
#undef DAT_005987f2
#undef DAT_005987fa
#undef DAT_00598802
#undef DAT_0059880a
#undef DAT_00598812
#undef DAT_0059881a
#undef DAT_0059885a
#undef DAT_0059885e
#undef DAT_00598862
#undef DAT_0059886a
#undef DAT_00598872
#undef DAT_0059887a
#undef DAT_0059887e
#undef DAT_00598882
#undef DAT_00598886
#undef DAT_0059888a
#undef DAT_0059888e
#undef DAT_00598892
#undef DAT_0059889a
#undef DAT_0059889e
#undef DAT_005988a2
#undef DAT_005988a6
#undef DAT_005988aa
#undef DAT_005988b2
#undef DAT_005988b6
#undef DAT_005988ba
#undef DAT_005988be
#undef DAT_005988c2
#undef DAT_005988c6
#undef DAT_005988cb
#undef DAT_005988d0
#undef DAT_005988d4
#undef DAT_005988d8
#undef DAT_005988de
#undef DAT_005988e4
#undef DAT_005988ea
#undef DAT_005988f0
#undef DAT_005988f4
#undef DAT_005988fa
#undef DAT_00598900
#undef DAT_00598906
#undef DAT_0059890c
#undef DAT_00598912
#undef DAT_0059891a
#undef DAT_00598922
#undef DAT_0059892a
#undef DAT_00598932
#undef DAT_0059893a
#undef DAT_00598942
#undef DAT_0059894a
#undef DAT_0059894e
#undef DAT_00598952
#undef DAT_0059895a
#undef DAT_00598962
#undef DAT_0059896a
#undef DAT_0059898d
#undef DAT_00598990
#undef DAT_00598995
#undef DAT_00598998
#undef DAT_0059899d
#undef DAT_005989a2
#undef DAT_005989b0
#undef DAT_005989c0
#undef DAT_005989c1
#undef DAT_005989c2
#undef DAT_005989c3
#undef DAT_005989c8
#undef DAT_005989ca
#undef DAT_00598a57
#undef DAT_00598a5f
#undef DAT_00598a67
#undef DAT_00598a6b
#undef DAT_00598a6f
#undef DAT_00598a73
#undef DAT_00598a77
#undef DAT_00598a83
#undef DAT_00598a87
#undef DAT_00598a8b
#undef DAT_00598a8f
#undef DAT_00598a93
#undef DAT_00598aab
#undef DAT_00598aaf
#undef DAT_00598ab3
#undef DAT_00598acb
#undef DAT_00598acf
#undef DAT_00598ad3
#undef DAT_00598bf8
#undef DAT_00598bfc
#undef DAT_00598c00
#undef DAT_00598c08
#undef DAT_00598c10
#undef DAT_00598c14
#undef DAT_00598c18
#undef DAT_00598c20
#undef DAT_00598c24
#undef DAT_00598c28
#undef DAT_00598c2c
#undef DAT_00598c30
#undef DAT_00598c34
#undef DAT_00598c38
#undef DAT_00598c3c
#undef DAT_00598c40
#undef DAT_00598c44
#undef DAT_00598c48
#undef DAT_00598c50
#undef DAT_00598c58
#undef DAT_00598c60
#undef DAT_00598c68
#undef DAT_00598c6c
#undef DAT_00598c6d
#undef DAT_00598c88
#undef DAT_00598c98
#undef DAT_00598c9d
#undef DAT_00598ca6
#undef DAT_00598cac
#undef DAT_00598cb8
#undef DAT_00598cbc
#undef DAT_00598cc0
#undef DAT_00598cc4
#undef DAT_00598ccc
#undef DAT_00598cd0
#undef DAT_00598cd4
#undef DAT_00598cdc
#undef DAT_00598cf4
#undef DAT_00598cfc
#undef DAT_00598d04
#undef DAT_00598d0c
#undef DAT_00598d14
#undef g_k_node_fix
#undef g_k_delta_fix
#undef g_k_mat_fix
#undef g_k_fix_to_f
#undef g_k_vel_scale
#undef DAT_005994c3
#undef DAT_005994f3
#undef DAT_005994f7
#undef DAT_005994fb
#undef DAT_00599503
#undef DAT_0059954f
#undef DAT_00599553
#undef DAT_00599557
#undef DAT_0059955b
#undef DAT_0059955f
#undef DAT_00599563
#undef DAT_0059956b
#undef DAT_00599573
#undef DAT_0059957b
#undef DAT_00599583
#undef DAT_0059958b
#undef DAT_00599593
#undef DAT_0059959b
#undef DAT_005995a3
#undef DAT_005995a7
#undef DAT_005995ab
#undef DAT_005995b3
#undef DAT_005995bb
#undef DAT_005995bf
#undef DAT_005995c3
#undef DAT_005995c7
#undef DAT_005995cb
#undef DAT_005995cf
#undef DAT_005995d3
#undef DAT_005995f3
#undef DAT_005995f7
#undef DAT_005995fb
#undef DAT_00599603
#undef DAT_0059960b
#undef DAT_00599613
#undef DAT_0059961b
#undef DAT_00599623
#undef DAT_0059962b
#undef DAT_00599633
#undef DAT_0059963b
#undef DAT_0059963f
#undef DAT_00599643
#undef DAT_0059964b
#undef DAT_00599653
#undef DAT_00599657
#undef DAT_0059965b
#undef DAT_0059965f
#undef DAT_00599663
#undef DAT_00599667
#undef DAT_0059966b
#undef DAT_00599673
#undef DAT_0059967b
#undef DAT_0059967f
#undef DAT_00599683
#undef DAT_00599687
#undef DAT_0059968b
#undef DAT_00599693
#undef DAT_0059969b
#undef DAT_005996a3
#undef DAT_005996ab
#undef DAT_005996af
#undef DAT_00599713
#undef DAT_00599787
#undef DAT_0059978b
#undef DAT_00599793
#undef DAT_0059979b
#undef DAT_0059979f
#undef DAT_005997a3
#undef DAT_005997a7
#undef DAT_005997ab
#undef DAT_005997af
#undef DAT_005997b3
#undef DAT_005997b7
#undef g_k_edge
#undef DAT_005997e8
#undef g_k_light_scale
#undef g_k_env_scale
#undef DAT_00599863
#undef DAT_00599865
#undef DAT_00599867
#undef DAT_00599869
#undef DAT_0059986b
#undef DAT_0059986d
#undef DAT_0059986f
#undef DAT_00599871
#undef DAT_00599877
#undef DAT_0059988a
#undef DAT_0059989f
#undef DAT_005998a3
#undef DAT_005998a7
#undef DAT_005998ab
#undef DAT_005998af
#undef DAT_005998b3
#undef DAT_005998b7
#undef DAT_005998bb
#undef DAT_005998bf
#undef DAT_005998c3
#undef DAT_005998c7
#undef DAT_005998cb
#undef DAT_005998cf
#undef DAT_005998d3
#undef DAT_005998d7
#undef DAT_005998db
#undef DAT_005998df
#undef DAT_005998e3
#undef DAT_005998e7
#undef DAT_005998eb
#undef DAT_005998ef
#undef DAT_005998f3
#undef DAT_005998f7
#undef DAT_005998fb
#undef DAT_005998ff
#undef DAT_00599903
#undef DAT_00599907
#undef DAT_0059990b
#undef DAT_0059990f
#undef DAT_00599913
#undef DAT_00599917
#undef DAT_0059991b
#undef DAT_0059991f
#undef DAT_00599923
#undef DAT_00599927
#undef DAT_0059992b
#undef DAT_0059992d
#undef DAT_0059992f
#undef DAT_00599935
#undef DAT_0059993b
#undef DAT_0059993f
#undef DAT_00599943
#undef DAT_00599947
#undef DAT_0059994b
#undef DAT_0059994f
#undef DAT_00599953
#undef DAT_00599957
#undef DAT_0059995b
#undef DAT_0059995f
#undef DAT_00599963
#undef DAT_00599967
#undef DAT_0059996b
#undef DAT_0059996f
#undef DAT_00599973
#undef DAT_00599977
#undef DAT_0059997b
#undef DAT_0059997f
#undef DAT_00599983
#undef DAT_00599987
#undef DAT_0059998b
#undef DAT_0059998f
#undef DAT_00599993
#undef DAT_00599997
#undef DAT_0059999b
#undef DAT_0059999f
#undef DAT_005999a3
#undef DAT_005999a7
#undef DAT_005999ab
#undef DAT_005999af
#undef DAT_005999b3
#undef DAT_005999b7
#undef DAT_005999bb
#undef DAT_005999bf
#undef DAT_005999c3
#undef DAT_005999c7
#undef DAT_00599a1f
#undef DAT_00599a23
#undef DAT_00599a2b
#undef DAT_00599a2f
#undef DAT_00599a33
#undef DAT_00599a3b
#undef DAT_00599a3f
#undef DAT_00599a43
#undef DAT_00599a47
#undef DAT_00599a4b
#undef DAT_00599a53
#undef DAT_00599a5b
#undef DAT_00599a5f
#undef DAT_00599a63
#undef DAT_00599a67
#undef DAT_00599a6b
#undef DAT_00599a6f
#undef DAT_00599a73
#undef DAT_00599a77
#undef DAT_00599a7a
#undef DAT_00599a7d
#undef DAT_00599a7f
#undef DAT_00599a84
#undef DAT_00599a87
#undef DAT_00599a8b
#undef DAT_00599a8f
#undef DAT_00599a93
#undef DAT_00599a97
#undef DAT_00599a9b
#undef DAT_00599a9f
#undef DAT_00599aa3
#undef DAT_00599aa7
#undef DAT_00599aab
#undef DAT_00599aaf
#undef DAT_00599ab3
#undef DAT_00599ab7
#undef DAT_00599abb
#undef DAT_00599abf
#undef DAT_00599ac3
#undef DAT_00599ac7
#undef DAT_00599ac9
#undef DAT_00599acb
#undef DAT_00599acf
#undef DAT_00599ad3
#undef DAT_00599ad7
#undef DAT_00599adb
#undef DAT_00599adf
#undef DAT_00599ae3
#undef DAT_00599ae7
#undef DAT_00599aef
#undef DAT_00599af3
#undef DAT_00599af7
#undef DAT_00599afb
#undef DAT_00599b03
#undef DAT_00599b0b
#undef DAT_00599b13
#undef DAT_00599b1b
#undef DAT_00599b1f
#undef DAT_00599b23
#undef DAT_00599b2b
#undef DAT_00599b33
#undef DAT_00599b3b
#undef DAT_00599b43
#undef DAT_00599b4b
#undef DAT_00599b53
#undef DAT_00599b57
#undef DAT_00599b5b
#undef DAT_00599b63
#undef DAT_00599b6b
#undef DAT_00599b73
#undef DAT_00599b7b
#undef DAT_00599b83
#undef DAT_00599b8b
#undef DAT_00599b93
#undef DAT_00599b9b
#undef DAT_00599ba3
#undef DAT_00599ba7
#undef DAT_00599bab
#undef DAT_00599baf
#undef DAT_00599bb3
#undef DAT_00599bb7
#undef DAT_00599bbb
#undef DAT_00599bbf
#undef DAT_00599bc3
#undef DAT_00599bc7
#undef DAT_00599bcf
#undef DAT_00599bd7
#undef DAT_00599bdf
#undef DAT_00599be7
#undef DAT_00599bef
#undef DAT_00599bf7
#undef DAT_00599bff
#undef DAT_00599c07
#undef DAT_00599c2f
#undef DAT_00599c31
#undef DAT_00599c37
#undef DAT_00599c3f
#undef DAT_00599c47
#undef DAT_00599c4f
#undef DAT_00599c57
#undef DAT_00599c5f
#undef DAT_00599c63
#undef DAT_00599c67
#undef DAT_00599c6b
#undef DAT_00599c73
#undef DAT_00599c77
#undef DAT_00599c7b
#undef DAT_00599c7f
#undef DAT_00599c83
#undef DAT_00599c8b
#undef DAT_00599c93
#undef DAT_00599c9b
#undef DAT_00599ca3
#undef DAT_00599cab
#undef DAT_00599cb3
#undef DAT_00599cbb
#undef DAT_00599cc3
#undef DAT_00599ccb
#undef DAT_00599ccf
#undef DAT_00599cd3
#undef DAT_00599cd7
#undef DAT_00599cdb
#undef DAT_00599cdf
#undef DAT_00599ce3
#undef DAT_00599ce7
#undef DAT_00599ceb
#undef DAT_00599cf3
#undef DAT_00599cfb
#undef DAT_00599d03
#undef DAT_00599d0b
#undef DAT_00599d13
#undef DAT_00599d1b
#undef DAT_00599d27
#undef DAT_00599d2c
#undef DAT_00599d2f
#undef DAT_00599d34
#undef DAT_00599d39
#undef DAT_00599d40
#undef DAT_00599d44
#undef g_tag_list
#undef g_tag_node
#undef g_tag_node2
#undef DAT_0059a02e
#undef DAT_0059a032
#undef DAT_0059a03a
#undef DAT_0059a042
#undef DAT_0059a04a
#undef DAT_0059a052
#undef DAT_0059a102
#undef DAT_0059a131
#undef DAT_0059a132
#undef DAT_0059a13a
#undef DAT_0059a13b
#undef DAT_0059a15a
#undef DAT_0059a15b
#undef DAT_0059a254
#undef DAT_0059a25c
#undef DAT_0059a26c
#undef DAT_0059a274
#undef DAT_0059a275
#undef DAT_0059a276
#undef DAT_0059a292
#undef DAT_0059a293
#undef DAT_0059a2ac
#undef DAT_0059a2b3
#undef DAT_0059a2bb
#undef DAT_0059a2cc
#undef DAT_0059a2d4
#undef DAT_0059a2dc
#undef DAT_0059a2e4
#undef DAT_0059a2ec
#undef DAT_0059a2ed
#undef DAT_0059a2ee
#undef DAT_0059a2ef
#undef DAT_0059a2f0
#undef DAT_0059a31a
#undef DAT_0059a321
#undef DAT_0059a32a
#undef DAT_0059a331
#undef DAT_0059a350
#undef DAT_0059a354
#undef DAT_0059a35c
#undef DAT_0059a360
#undef DAT_0059a364
#undef DAT_0059a36c
#undef DAT_0059a374
#undef DAT_0059a455
#undef DAT_0059a45d
#undef DAT_0059a465
#undef DAT_0059a46d
#undef DAT_0059a475
#undef DAT_0059a47d
#undef DAT_0059a485
#undef DAT_0059a48d
#undef DAT_0059a495
#undef DAT_0059a49d
#undef DAT_0059a4a5
#undef DAT_0059a4a9
#undef DAT_0059a4ad
#undef DAT_0059a4b1
#undef DAT_0059a4b5
#undef DAT_0059a4bd
#undef DAT_0059a4c5
#undef DAT_0059a4d5
#undef DAT_0059a4dd
#undef DAT_0059a4e5
#undef DAT_0059a4e9
#undef DAT_0059a4ed
#undef DAT_0059a4f5
#undef DAT_0059a4fd
#undef DAT_0059a505
#undef DAT_0059a50d
#undef DAT_0059a511
#undef DAT_0059a515
#undef DAT_0059a51d
#undef DAT_0059a525
#undef DAT_0059a52d
#undef DAT_0059a531
#undef DAT_0059a535
#undef DAT_0059a53d
#undef DAT_0059a545
#undef DAT_0059a54d
#undef DAT_0059a555
#undef DAT_0059a55d
#undef DAT_0059a561
#undef DAT_0059a565
#undef DAT_0059a56d
#undef DAT_0059a575
#undef DAT_0059a579
#undef DAT_0059a57d
#undef DAT_0059a581
#undef DAT_0059a585
#undef DAT_0059a58d
#undef DAT_0059a595
#undef DAT_0059a59d
#undef DAT_0059a59e
#undef DAT_0059a5a3
#undef DAT_0059a5a4
#undef DAT_0059a5a5
#undef DAT_0059a5a8
#undef DAT_0059a5bc
#undef DAT_0059a5dc
#undef DAT_0059a669
#undef DAT_0059a685
#undef DAT_0059a6a2
#undef DAT_0059a704
#undef g_ini_nfs4
#undef DAT_0059a718
#undef DAT_0059a724
#undef DAT_0059a730
#undef DAT_0059a744
#undef DAT_0059a758
#undef DAT_0059a768
#undef DAT_0059a770
#undef DAT_0059a780
#undef DAT_0059a784
#undef DAT_0059a790
#undef g_ini_thrash
#undef DAT_0059a7a4
#undef DAT_0059a7ac
#undef DAT_0059a7b4
#undef DAT_0059a7c0
#undef DAT_0059a7d4
#undef DAT_0059a7d8
#undef DAT_0059a7e4
#undef DAT_0059a7f8
#undef DAT_0059a808
#undef DAT_0059a820
#undef DAT_0059a9be
#undef DAT_0059a9cf
#undef DAT_0059b9bd
#undef DAT_0059b9d1
#undef DAT_0059b9e5
#undef DAT_0059b9f9
#undef DAT_0059bb70
#undef DAT_0059bb74
#undef DAT_0059bb78
#undef DAT_0059bb7c
#undef DAT_0059bb80
#undef DAT_0059bb84
#undef DAT_0059bb88
#undef DAT_0059bb8c
#undef DAT_0059bb90
#undef DAT_0059bb94
#undef DAT_0059bb98
#undef DAT_0059bb9c
#undef DAT_0059bba0
#undef DAT_0059bba4
#undef DAT_0059bba8
#undef DAT_0059bbac
#undef DAT_0059bbb0
#undef DAT_0059bbb4
#undef DAT_0059bbb8
#undef DAT_0059bbbc
#undef DAT_0059bbc0
#undef DAT_0059bbc4
#undef DAT_0059bbc8
#undef DAT_0059bbd0
#undef DAT_0059bbd8
#undef DAT_0059bbe0
#undef DAT_0059bbe8
#undef DAT_0059bbec
#undef DAT_0059bbf0
#undef DAT_0059bbf4
#undef DAT_0059bbf8
#undef DAT_0059bbfc
#undef DAT_0059bc00
#undef DAT_0059bc08
#undef DAT_0059bc10
#undef DAT_0059bc18
#undef DAT_0059bc20
#undef DAT_0059bc24
#undef DAT_0059bc28
#undef DAT_0059bc2c
#undef DAT_0059bc30
#undef DAT_0059bc34
#undef DAT_0059bc38
#undef DAT_0059bc3c
#undef DAT_0059bc40
#undef DAT_0059bc44
#undef DAT_0059bc48
#undef DAT_0059bc4c
#undef DAT_0059bc50
#undef DAT_0059bc54
#undef DAT_0059bc58
#undef DAT_0059bc5c
#undef DAT_0059bc60
#undef DAT_0059bc64
#undef DAT_0059bc68
#undef DAT_0059bc6c
#undef DAT_0059bc70
#undef DAT_0059bc74
#undef DAT_0059bc78
#undef DAT_0059bc7c
#undef DAT_0059bc80
#undef DAT_0059bc84
#undef DAT_0059bc88
#undef DAT_0059bc8c
#undef DAT_0059bc90
#undef DAT_0059bc94
#undef DAT_0059bc98
#undef DAT_0059bc9c
#undef DAT_0059bca0
#undef DAT_0059bca4
#undef DAT_0059bca8
#undef DAT_0059bcac
#undef DAT_0059bcb0
#undef DAT_0059bcb4
#undef DAT_0059bcb8
#undef DAT_0059bcbc
#undef DAT_0059bcc0
#undef DAT_0059bcc4
#undef DAT_0059bcc8
#undef DAT_0059bcd0
#undef DAT_0059bcd8
#undef DAT_0059bce0
#undef DAT_0059bce8
#undef DAT_0059bcec
#undef DAT_0059bcf0
#undef DAT_0059bcf4
#undef DAT_0059bcf8
#undef DAT_0059bcfc
#undef DAT_0059bd00
#undef DAT_0059bd04
#undef DAT_0059bd08
#undef DAT_0059bd0c
#undef DAT_0059bd10
#undef DAT_0059bd14
#undef DAT_0059bd18
#undef DAT_0059bd20
#undef DAT_0059bd28
#undef DAT_0059bd2c
#undef DAT_0059bd30
#undef DAT_0059bd34
#undef DAT_0059bd38
#undef DAT_0059bd40
#undef DAT_0059bd48
#undef DAT_0059bd50
#undef DAT_0059bd58
#undef DAT_0059bd5c
#undef DAT_0059bd60
#undef DAT_0059bd64
#undef DAT_0059bd68
#undef DAT_0059bd6c
#undef DAT_0059bd70
#undef DAT_0059bd74
#undef DAT_0059bd78
#undef DAT_0059bd7c
#undef DAT_0059bd80
#undef DAT_0059bd88
#undef DAT_0059bd90
#undef DAT_0059bd94
#undef DAT_0059bd98
#undef DAT_0059bd9c
#undef DAT_0059bda0
#undef DAT_0059bda8
#undef DAT_0059bdb0
#undef DAT_0059bdb8
#undef DAT_0059bdbc
#undef DAT_0059bdc0
#undef DAT_0059bdc4
#undef DAT_0059bdc8
#undef DAT_0059bdcc
#undef DAT_0059bdd0
#undef DAT_0059bdd4
#undef DAT_0059bdd8
#undef DAT_0059bddc
#undef DAT_0059bde0
#undef DAT_0059bde4
#undef DAT_0059bde8
#undef DAT_0059bdec
#undef DAT_0059bdf0
#undef DAT_0059bdf4
#undef DAT_0059bdf8
#undef DAT_0059bdfc
#undef DAT_0059be00
#undef DAT_0059be04
#undef DAT_0059be08
#undef DAT_0059be10
#undef DAT_0059be18
#undef DAT_0059be1c
#undef DAT_0059be20
#undef DAT_0059be28
#undef DAT_0059be30
#undef DAT_0059be34
#undef DAT_0059be38
#undef DAT_0059be3c
#undef DAT_0059be40
#undef DAT_0059be44
#undef DAT_0059be48
#undef DAT_0059be4c
#undef DAT_0059be50
#undef DAT_0059be54
#undef DAT_0059be58
#undef DAT_0059be5c
#undef DAT_0059be60
#undef DAT_0059be64
#undef DAT_0059be8b
#undef DAT_0059be95
#undef DAT_0059be98
#undef DAT_0059be9b
#undef DAT_0059be9d
#undef DAT_0059bea0
#undef DAT_0059bea2
#undef DAT_0059bea5
#undef DAT_0059bea7
#undef DAT_0059beab
#undef DAT_0059bead
#undef DAT_0059beb0
#undef DAT_0059beb2
#undef DAT_0059beb5
#undef DAT_0059beb7
#undef DAT_0059beba
#undef DAT_0059bebb
#undef DAT_0059bebc
#undef DAT_0059c662
#undef DAT_0059c663
#undef DAT_0059c664
#undef DAT_0059c665
#undef DAT_0059c67b
#undef DAT_0059c691
#undef DAT_0059c6a7
#undef DAT_0059c6b6
#undef DAT_0059c6b8
#undef DAT_0059c6c6
#undef DAT_0059c6dc
#undef DAT_0059c6f2
#undef DAT_0059c708
#undef DAT_0059c717
#undef DAT_0059c718
#undef DAT_0059c72e
#undef DAT_0059c744
#undef DAT_0059c75a
#undef DAT_0059c769
#undef DAT_0059c76c
#undef DAT_0059c846
#undef DAT_0059c887
#undef DAT_0059c88f
#undef DAT_0059c899
#undef DAT_0059c8aa
#undef DAT_0059c8ab
#undef DAT_0059c8bb
#undef DAT_0059c8bc
#undef DAT_0059c8d4
#undef DAT_0059c8d6
#undef DAT_0059c8e9
#undef DAT_0059c8eb
#undef DAT_0059c8f8
#undef DAT_0059c8fa
#undef DAT_0059c909
#undef DAT_0059c914
#undef DAT_0059c915
#undef DAT_0059c920
#undef DAT_0059c92d
#undef DAT_0059c92e
#undef DAT_0059c93b
#undef DAT_0059c946
#undef DAT_0059c947
#undef DAT_0059c952
#undef DAT_0059c95f
#undef DAT_0059c960
#undef DAT_0059c96d
#undef DAT_0059c978
#undef DAT_0059c979
#undef DAT_0059c984
#undef DAT_0059c991
#undef DAT_0059c992
#undef DAT_0059c99f
#undef DAT_0059c9aa
#undef DAT_0059c9ab
#undef DAT_0059c9b5
#undef DAT_0059c9c2
#undef DAT_0059c9c3
#undef DAT_0059c9cf
#undef DAT_0059c9d1
#undef DAT_0059c9eb
#undef DAT_0059c9ed
#undef DAT_0059e08e
#undef DAT_0059e093
#undef DAT_0059e0ff
#undef DAT_0059e158
#undef DAT_0059e16c
#undef DAT_0059e177
#undef DAT_0059e17b
#undef DAT_0059e17f
#undef DAT_0059e187
#undef DAT_0059e18f
#undef DAT_0059e19e
#undef DAT_0059e1a8
#undef DAT_0059e1b1
#undef DAT_0059e1b8
#undef DAT_0059e1c1
#undef DAT_0059e1d0
#undef DAT_0059e1d9
#undef DAT_0059e217
#undef DAT_0059e21f
#undef DAT_0059e227
#undef DAT_0059e22b
#undef DAT_0059e22f
#undef DAT_0059e233
#undef DAT_0059e237
#undef DAT_0059e23f
#undef DAT_0059e247
#undef DAT_0059e24f
#undef DAT_0059e257
#undef DAT_0059e25f
#undef DAT_0059e263
#undef DAT_0059e267
#undef DAT_0059e26f
#undef DAT_0059e277
#undef DAT_0059e27b
#undef DAT_0059e27f
#undef DAT_0059e287
#undef DAT_0059e28f
#undef DAT_0059e297
#undef DAT_0059e29b
#undef DAT_0059e29f
#undef DAT_0059e2a3
#undef DAT_0059e2a7
#undef DAT_0059e2af
#undef DAT_0059e2b7
#undef DAT_0059e2bf
#undef DAT_0059e2c7
#undef DAT_0059e2cb
#undef DAT_0059e2cf
#undef DAT_0059e2d7
#undef DAT_0059e2db
#undef DAT_0059e2df
#undef DAT_0059e2e7
#undef DAT_0059e2ef
#undef DAT_0059e2f7
#undef DAT_0059e2ff
#undef DAT_0059e307
#undef DAT_0059e30f
#undef DAT_0059e317
#undef DAT_0059e31b
#undef DAT_0059e31f
#undef DAT_0059e323
#undef DAT_0059e327
#undef DAT_0059e32f
#undef DAT_0059e337
#undef DAT_0059e33f
#undef DAT_0059e347
#undef DAT_0059e34f
#undef DAT_0059e353
#undef DAT_0059e357
#undef DAT_0059e35b
#undef DAT_0059e35f
#undef DAT_0059e367
#undef DAT_0059e36b
#undef DAT_0059e36f
#undef DAT_0059e3b3
#undef DAT_0059e3b7
#undef DAT_0059e3bf
#undef DAT_0059e3c7
#undef DAT_0059e3cb
#undef DAT_0059e3cf
#undef DAT_0059e3ef
#undef DAT_0059e3f7
#undef DAT_0059e3ff
#undef DAT_0059e407
#undef DAT_0059e40f
#undef DAT_0059e523
#undef DAT_0059e526
#undef DAT_0059e69b
#undef DAT_0059e69f
#undef DAT_0059e6cd
#undef g_s_ent_list
#undef g_s_lobbytag
#undef g_s_ent_btn
#undef g_s_pw_init
#undef g_s_ent_room
#undef g_s_pw_init2
#undef g_s_numfmt
#undef g_str_apppath1
#undef g_str_leave1
#undef g_str_create
#undef g_str_sep
#undef g_str_apppath2
#undef g_str_leave2
#undef g_cb_tag
#undef DAT_0059eac6
#undef DAT_0059eada
#undef DAT_0059eaee
#undef DAT_0059eb02
#undef DAT_0059eb11
#undef DAT_0059eb25
#undef DAT_0059eb39
#undef DAT_0059eb4d
#undef DAT_0059eb78
#undef DAT_0059eb7d
#undef DAT_0059eb82
#undef DAT_0059eb87
#undef DAT_0059eb8c
#undef DAT_0059eb91
#undef DAT_0059ec5a
#undef DAT_0059ec60
#undef DAT_0059ec64
#undef DAT_0059ec68
#undef DAT_0059ec71
#undef DAT_0059ec79
#undef DAT_0059ec81
#undef DAT_0059ec89
#undef DAT_0059ec91
#undef DAT_0059ec99
#undef DAT_0059eca1
#undef DAT_0059eca9
#undef DAT_0059ecb1
#undef DAT_0059ecb9
#undef DAT_0059ecc1
#undef DAT_0059ecc9
#undef DAT_0059ecd1
#undef DAT_0059ecf5
#undef DAT_0059ecf9
#undef DAT_0059ed01
#undef DAT_0059ed05
#undef DAT_0059ed09
#undef DAT_0059ed2d
#undef DAT_0059ed31
#undef DAT_0059ed39
#undef DAT_0059ed3d
#undef DAT_0059ed3e
#undef DAT_0059ed5e
#undef DAT_0059ed66
#undef DAT_0059ed6a
#undef DAT_0059ed6e
#undef g_k_quad_avg
#undef g_k_tri_avg
#undef g_k_range_num
#undef g_k_far_bias_scale
#undef DAT_0059ed82
#undef DAT_0059ed8a
#undef DAT_0059ed8e
#undef DAT_0059ed92
#undef DAT_0059ed9a
#undef DAT_0059eda2
#undef DAT_0059edaa
#undef DAT_0059edb2
#undef g_k_speed_scale
#undef g_k_speed_rev
#undef g_k_extrap
#undef g_k_pos_pack
#undef g_k_pos_unpack
#undef g_k_vel_pack
#undef g_k_vel_unpack
#undef g_k_quat_pack
#undef g_k_quat_unpack
#undef DAT_0059edeb
#undef g_k_lane_edge_r
#undef g_k_lane_edge_l
#undef g_k_lane_half
#undef g_k_half_width_scale
#undef g_k_edge_scale
#undef g_k_strip_scale
#undef g_k_height_offset
#undef g_k_blink_scale
#undef g_k_near_z
#undef g_k_hi
#undef g_k_lo
#undef DAT_0059eef5
#undef DAT_0059eefd
#undef DAT_0059ef05
#undef DAT_0059ef0d
#undef DAT_0059ef15
#undef DAT_0059ef1d
#undef DAT_0059ef25
#undef DAT_0059ef2d
#undef DAT_0059ef35
#undef DAT_0059ef3d
#undef DAT_0059ef45
#undef DAT_0059ef4d
#undef DAT_0059ef55
#undef DAT_0059ef5d
#undef DAT_0059ef61
#undef DAT_0059ef65
#undef DAT_0059ef6d
#undef DAT_0059ef71
#undef DAT_0059ef75
#undef DAT_0059ef7d
#undef DAT_0059ef85
#undef DAT_0059ef89
#undef DAT_0059ef9d
#undef DAT_0059efa5
#undef DAT_0059efcd
#undef DAT_0059eff1
#undef DAT_0059eff5
#undef DAT_0059f024
#undef DAT_0059f025
#undef DAT_0059f026
#undef DAT_0059f045
#undef DAT_0059f058
#undef DAT_0059f05c
#undef DAT_0059f060
#undef DAT_0059f064
#undef DAT_0059f068
#undef DAT_0059f070
#undef DAT_0059f088
#undef DAT_0059f08c
#undef DAT_0059f0a8
#undef DAT_0059f0b0
#undef DAT_0059f0df
#undef DAT_0059f105
#undef DAT_0059f128
#undef DAT_0059f14f
#undef DAT_0059f176
#undef DAT_0059f19e
#undef DAT_0059f1c5
#undef DAT_0059f1ee
#undef DAT_0059f225
#undef DAT_0059f248
#undef DAT_0059f273
#undef DAT_0059f29b
#undef DAT_0059f2c5
#undef DAT_0059f2ef
#undef DAT_0059f31c
#undef DAT_0059f343
#undef DAT_0059f379
#undef DAT_0059f3a1
#undef DAT_0059f3cd
#undef DAT_0059f3fc
#undef DAT_0059f42b
#undef DAT_0059f455
#undef DAT_0059f47c
#undef DAT_0059f4a3
#undef DAT_0059f4cd
#undef DAT_0059f4f6
#undef DAT_0059f524
#undef DAT_0059f549
#undef DAT_0059f56d
#undef DAT_0059f595
#undef DAT_0059f5d1
#undef DAT_0059f603
#undef DAT_0059f62c
#undef DAT_0059f652
#undef DAT_0059f680
#undef DAT_0059f6ab
#undef DAT_0059f6d7
#undef DAT_0059f704
#undef DAT_0059f8ba
#undef DAT_0059f8d2
#undef DAT_0059f8d6
#undef DAT_0059f8da
#undef DAT_0059f8de
#undef DAT_0059f8e2
#undef DAT_0059f8e6
#undef DAT_0059f8ea
#undef DAT_0059f8ee
#undef g_text_fmt
#undef g_empty_str
#undef DAT_005a9584
#undef DAT_005a9585
#undef DAT_005a9586
#undef DAT_005a9591
#undef DAT_005a959c
#undef DAT_005a95ad
#undef DAT_005a95b2
#undef DAT_005a95b7
#undef DAT_005a95bc
#undef DAT_005a95c1
#undef DAT_005a95c6
#undef DAT_005a95cb
#undef DAT_005a95d0
#undef DAT_005a95d5
#undef DAT_005a95da
#undef DAT_005a95df
#undef DAT_005a95e4
#undef DAT_005a95e9
#undef DAT_005a95ee
#undef DAT_005a95f3
#undef DAT_005a95f8
#undef DAT_005a95fd
#undef DAT_005a9602
#undef DAT_005a9607
#undef DAT_005a960c
#undef DAT_005a9611
#undef DAT_005a9616
#undef DAT_005a961b
#undef DAT_005a9620
#undef DAT_005a9625
#undef DAT_005a962c
#undef DAT_005a9634
#undef DAT_005a963c
#undef DAT_005a9644
#undef DAT_005a964c
#undef DAT_005a964d
#undef DAT_005a9671
#undef DAT_005a9672
#undef DAT_005a9673
#undef DAT_005a9674
#undef DAT_005a967d
#undef DAT_005a967e
#undef DAT_005a967f
#undef DAT_005a9699
#undef DAT_005a96b3
#undef DAT_005a96cd
#undef DAT_005a96ec
#undef DAT_005a96f4
#undef DAT_005a9704
#undef DAT_005a970c
#undef DAT_005a9710
#undef DAT_005a971c
#undef DAT_005a9724
#undef DAT_005a972c
#undef DAT_005a9734
#undef DAT_005a973c
#undef g_k_angle
#undef g_k_pos
#undef g_k_scale_a
#undef g_k_scale_b
#undef g_k_glow_a
#undef g_k_glow_b
#undef g_k_rand
#undef DAT_005a9770
#undef DAT_005a9774
#undef g_k0
#undef g_k1
#undef g_k2
#undef g_k3
#undef g_lens_k
#undef DAT_005a97a0
#undef DAT_005a97ab
#undef DAT_005a97b7
#undef DAT_005a97c5
#undef DAT_005a97d4
#undef DAT_005a97e2
#undef DAT_005a97f7
#undef DAT_005a9801
#undef DAT_005a9819
#undef DAT_005a982e
#undef DAT_005a9845
#undef DAT_005a985d
#undef DAT_005a9875
#undef DAT_005a9881
#undef DAT_005a988f
#undef DAT_005a989e
#undef DAT_005a98ac
#undef DAT_005a98bd
#undef DAT_005a98d2
#undef DAT_005a98e0
#undef DAT_005a98e4
#undef DAT_005a98e8
#undef DAT_005a98ec
#undef DAT_005a98f0
#undef DAT_005a98f8
#undef DAT_005a98fb
#undef DAT_005a98fe
#undef DAT_005a9901
#undef DAT_005a9904
#undef DAT_005a9907
#undef g_suffix
#undef DAT_005a9948
#undef DAT_005a994d
#undef DAT_005a9951
#undef DAT_005a9959
#undef DAT_005a995d
#undef DAT_005a995e
#undef DAT_005a995f
#undef DAT_005a9961
#undef DAT_005a9969
#undef DAT_005a9971
#undef DAT_005a9979
#undef DAT_005a9981
#undef DAT_005a9989
#undef DAT_005a99b3
#undef DAT_005a99fe
#undef DAT_005a9a4c
#undef DAT_005a9aa4
#undef DAT_005a9af6
#undef DAT_005a9b29
#undef DAT_005a9b6a
#undef DAT_005a9b6f
#undef DAT_005a9b7e
#undef DAT_005a9b91
#undef DAT_005a9ba4
#undef DAT_005a9bb7
#undef DAT_005a9bca
#undef DAT_005a9bdd
#undef DAT_005a9bf1
#undef DAT_005a9c05
#undef DAT_005a9c19
#undef DAT_005a9c39
#undef DAT_005a9c3e
#undef DAT_005a9c6e
#undef DAT_005a9c77
#undef DAT_005a9c78
#undef DAT_005a9c79
#undef DAT_005a9c7a
#undef DAT_005a9c7b
#undef DAT_005a9c84
#undef DAT_005a9c85
#undef DAT_005a9c86
#undef DAT_005a9c87
#undef DAT_005a9c88
#undef DAT_005a9c89
#undef DAT_005a9c8a
#undef DAT_005a9c8b
#undef DAT_005a9c8c
#undef DAT_005a9c8d
#undef DAT_005a9cba
#undef DAT_005a9cce
#undef DAT_005a9ccf
#undef DAT_005a9cd0
#undef DAT_005a9cd1
#undef DAT_005a9cd2
#undef DAT_005a9cd3
#undef DAT_005a9cd4
#undef DAT_005a9cd5
#undef DAT_005a9cd6
#undef DAT_005a9cd7
#undef DAT_005a9cd8
#undef DAT_005a9cd9
#undef DAT_005a9cda
#undef DAT_005a9cdb
#undef DAT_005a9cdc
#undef DAT_005a9cdd
#undef DAT_005a9cde
#undef DAT_005a9cdf
#undef DAT_005a9ce0
#undef DAT_005a9ce1
#undef DAT_005a9ce2
#undef DAT_005a9ce3
#undef DAT_005a9ce4
#undef DAT_005a9ce5
#undef DAT_005a9ce6
#undef DAT_005a9ce7
#undef DAT_005a9ce8
#undef DAT_005a9ce9
#undef DAT_005a9cea
#undef DAT_005a9ceb
#undef DAT_005a9cec
#undef DAT_005a9ced
#undef DAT_005a9cee
#undef DAT_005a9cef
#undef DAT_005a9cf0
#undef DAT_005a9cf1
#undef DAT_005a9cf2
#undef DAT_005a9cf3
#undef DAT_005a9cf4
#undef DAT_005a9d21
#undef DAT_005a9d26
#undef DAT_005a9d2b
#undef DAT_005a9d87
#undef DAT_005a9d8b
#undef DAT_005a9d8f
#undef DAT_005a9d93
#undef DAT_005a9d97
#undef DAT_005a9d9b
#undef DAT_005a9d9f
#undef DAT_005a9da3
#undef DAT_005a9dab
#undef DAT_005a9dcb
#undef DAT_005a9dd3
#undef DAT_005a9ddb
#undef DAT_005a9de3
#undef DAT_005a9deb
#undef DAT_005a9df3
#undef DAT_005a9dfb
#undef DAT_005a9e03
#undef g_turns_to_rad
#undef g_turns_to_rad_c
#undef g_rad_to_turns
#undef g_rad_to_turns_b
#undef g_float_magic
#undef DAT_005aa0f4
#undef DAT_005aa118
#undef DAT_005aa1a0
#undef k_scale
#undef k_65536
#undef g_tag_reader
#undef g_tag_file
#undef DAT_005aa270
#undef g_yuv_k1
#undef g_yuv_k2
#undef g_yuv_k3
#undef g_yuv_k4
#undef g_yuv_k0
#undef DAT_005aa2b0
#undef DAT_005aa2b8
#undef DAT_005aa4bc
#undef DAT_005aa4c0
#undef DAT_005aa4d0
#undef DAT_005aa4e8
#undef DAT_005aa4f8
#undef DAT_005aa50c
#undef DAT_005aa524
#undef DAT_005aa53c
#undef DAT_005aa550
#undef DAT_005aa56c
#undef DAT_005aa588
#undef DAT_005aa59c
#undef DAT_005aa5b4
#undef DAT_005aa5c8
#undef DAT_005aa5e0
#undef DAT_005aa5f8
#undef DAT_005aa610
#undef DAT_005aa628
#undef DAT_005aa638
#undef DAT_005aa648
#undef DAT_005aa660
#undef DAT_005aa674
#undef DAT_005aa688
#undef DAT_005aa69c
#undef DAT_005aa6b4
#undef DAT_005aa6c8
#undef DAT_005aa6e0
#undef DAT_005aa6f8
#undef DAT_005aa708
#undef DAT_005aa71c
#undef DAT_005aa730
#undef DAT_005aa744
#undef DAT_005aa75c
#undef DAT_005aa770
#undef DAT_005aa788
#undef DAT_005aa79c
#undef DAT_005aa7ac
#undef DAT_005aa7c0
#undef DAT_005aa7d4
#undef DAT_005aa7dc
#undef g_tail_magic
#undef DAT_005aa8f0
#undef DAT_005aa904
#undef DAT_005aa924
#undef DAT_005aa998
#undef DAT_005aaa44
#undef DAT_005aaa4c
#undef DAT_005aaa54
#undef DAT_005aaa5c
#undef DAT_005aaa64
#undef DAT_005aaa7c
#undef DAT_005aaa9c
#undef DAT_005aab20
#undef g_tag_ras
#undef g_tag_serialbuf
#undef g_float_a
#undef g_double_b
#undef DAT_005ab41c
#undef DAT_005ab424
#undef DAT_005ab42c
#undef DAT_005ab434
#undef DAT_005ab43c
#undef DAT_005ab444
#undef DAT_005ab44c
#undef DAT_005ab454
#undef DAT_005ab45c
#undef DAT_005ab464
#undef DAT_005ab46c
#undef DAT_005ab474
#undef DAT_005ab53c
#undef DAT_005ab544
#undef g_k_smooth0
#undef g_k_smooth1
#undef g_k_smooth2
#undef g_k_hdr_gain
#undef g_k_hdr_ratio0
#undef g_k_hdr_ratio1
#undef g_k_coef_step
#undef g_k_pitch_gain
#undef g_k_smooth_gain
#undef g_loc_file1
#undef g_loc_func1
#undef g_loc_line1
#undef g_loc_file2
#undef g_loc_func2
#undef g_loc_line2
#undef g_fatal_busy
#undef g_impact_sounds
#undef DAT_005abc2c
#undef DAT_005abc30
#undef DAT_005abc34
#undef g_ai_assets_a
#undef g_ai_assets_b
#undef g_ai_profiles
#undef DAT_005abc8c
#undef DAT_005abc90
#undef DAT_005ac580
#undef DAT_005ac5f0
#undef DAT_005ac940
#undef g_ar_voices_alt
#undef g_ar_voices_0
#undef g_ar_voices_1
#undef DAT_005ace20
#undef DAT_005ace24
#undef g_ar_colors
#undef g_ar_lang_a
#undef g_ar_lang_b
#undef g_jitter_tbl
#undef DAT_005acea0
#undef g_aicar_track_dir_sign
#undef g_aicar_track_flag
#undef DAT_005aceb8
#undef DAT_005acf88
#undef DAT_005ad058
#undef DAT_005ad108
#undef DAT_005ad188
#undef DAT_005ad228
#undef DAT_005ad2c8
#undef DAT_005ad378
#undef DAT_005ad428
#undef DAT_005ad4e8
#undef DAT_005ad648
#undef DAT_005ad778
#undef DAT_005ad868
#undef DAT_005ad988
#undef DAT_005ada78
#undef DAT_005adb38
#undef DAT_005adcd8
#undef DAT_005adce0
#undef g_audio_cur_state
#undef g_audio_cd_last_track
#undef g_audio_cd_cur_track
#undef g_racesnd_ambient_track_table
#undef zone_tables
#undef DAT_005ae5cc
#undef DAT_005ae5d0
#undef DAT_005ae5d4
#undef DAT_005ae5d8
#undef DAT_005ae5e0
#undef DAT_005ae910
#undef tbl_5ae92e
#undef DAT_005ae970
#undef pc_layer_fade
#undef rs_ambient_tbl
#undef rs_engine_tbl_a
#undef rs_engine_tbl_b
#undef DAT_005aeb54
#undef g_glow_mode
#undef g_alt_flag_f1
#undef g_alt_flag_f2
#undef ae_enabled
#undef g_audio_ok_b
#undef g_alt_vol_d00
#undef g_alt_vol_d04
#undef g_audio_flag_c04
#undef pc_layer_tables
#undef rs_cop_table
#undef rs_tram_table
#undef rs_lang_names
#undef g_dur_a
#undef g_dur_b
#undef ae_gain_tbl
#undef DAT_005aee04
#undef DAT_005aee94
#undef DAT_005aef24
#undef g_depth_near
#undef g_depth_far
#undef g_depth_min
#undef g_depth_recip
#undef g_depth_sign
#undef g_snd_phase
#undef g_detail_slots
#undef DAT_005af96c
#undef g_uv_table
#undef DAT_005b0370
#undef g_detail_tab_b
#undef g_detail_tab_a
#undef DAT_005b03ac
#undef g_mode_after_finish
#undef DAT_005b0434
#undef DAT_005b0454
#undef DAT_005b0460
#undef DAT_005b0480
#undef DAT_005b04a0
#undef DAT_005b04c0
#undef g_flag_5b04e0
#undef DAT_005b04e4
#undef DAT_005b04f0
#undef DAT_005b04f8
#undef g_col_table
#undef g_blend_tbl_a
#undef g_blend_tbl_b
#undef DAT_005b0528
#undef DAT_005b0538
#undef DAT_005b0590
#undef DAT_005b05a0
#undef DAT_005b05a4
#undef DAT_005b0634
#undef DAT_005b0654
#undef DAT_005b0674
#undef DAT_005b0690
#undef DAT_005b069c
#undef g_last_tier
#undef g_cdb_ext_cdb
#undef g_cdb_ext_dam
#undef g_cdb_table_keycount
#undef g_cdb_table_recsize
#undef g_cdb_table_magic
#undef g_cdb_table_file_ptrs
#undef DAT_005b0788
#undef DAT_005b0798
#undef g_cdb_table_buf_ptrs
#undef g_cdb_table_names
#undef DAT_005b07d8
#undef DAT_005b07e0
#undef g_fan_tab
#undef g_poly_tab
#undef g_chk_tab
#undef g_k_depth_scale
#undef g_k_depth_bias
#undef DAT_005b0838
#undef g_lens_x
#undef g_lens_y
#undef g_lens_scale_x
#undef g_lens_scale_y
#undef DAT_005b0974
#undef C_5b0978
#undef C_5b097c
#undef C_5b0980
#undef C_5b0984
#undef C_5b0988
#undef DAT_005b098c
#undef g_nearpt
#undef DAT_005b214c
#undef DAT_005b2150
#undef DAT_005b2154
#undef DAT_005b2158
#undef DAT_005b215c
#undef DAT_005b2160
#undef DAT_005b2164
#undef DAT_005b216c
#undef DAT_005b2170
#undef DAT_005b2174
#undef DAT_005b2178
#undef DAT_005b217c
#undef DAT_005b2180
#undef DAT_005b2184
#undef DAT_005b2188
#undef DAT_005b218c
#undef DAT_005b2190
#undef DAT_005b21ac
#undef g_tier_screen
#undef DAT_005b221c
#undef DAT_005b2238
#undef DAT_005b2254
#undef DAT_005b2270
#undef DAT_005b228c
#undef DAT_005b22a8
#undef DAT_005b22c4
#undef DAT_005b22e0
#undef DAT_005b22fc
#undef DAT_005b236c
#undef DAT_005b2414
#undef DAT_005b2430
#undef DAT_005b244c
#undef DAT_005b2484
#undef DAT_005b2490
#undef DAT_005b24c8
#undef DAT_005b24e4
#undef DAT_005b251c
#undef DAT_005b25a8
#undef DAT_005b25e0
#undef DAT_005b25fc
#undef DAT_005b2650
#undef DAT_005b266c
#undef DAT_005b26b4
#undef DAT_005b26c4
#undef g_round_ids
#undef g_round_enabled
#undef DAT_005b2708
#undef DAT_005b2740
#undef DAT_005b275c
#undef DAT_005b2778
#undef DAT_005b27b0
#undef DAT_005b27cc
#undef DAT_005b2938
#undef DAT_005b2948
#undef DAT_005b294c
#undef DAT_005b2950
#undef DAT_005b2958
#undef g_level_text
#undef g_level_flags
#undef DAT_005b2974
#undef DAT_005b29ac
#undef DAT_005b29c8
#undef DAT_005b29e4
#undef DAT_005b2a00
#undef DAT_005b2a1c
#undef DAT_005b2a38
#undef DAT_005b2a54
#undef DAT_005b2a70
#undef DAT_005b2a8c
#undef DAT_005b2aa8
#undef DAT_005b2ac4
#undef DAT_005b2ae0
#undef DAT_005b2afc
#undef DAT_005b2b18
#undef DAT_005b2b34
#undef g_level_prices
#undef g_bind_fns
#undef g_render_cache_texture
#undef g_render_cache_state_68
#undef g_render_cache_state_15
#undef g_render_cache_state_0d
#undef g_render_cache_state_04
#undef g_cache_0e
#undef g_cache_0f
#undef g_cache_6a
#undef DAT_005b2bb0
#undef g_mask_b
#undef g_mask_g
#undef g_mask_r
#undef g_shift_g
#undef DAT_005b2bc4
#undef g_effect_guids
#undef g_axis_obj_ofs
#undef g_axis_obj_ofs2
#undef g_lcg_state
#undef g_rand_mult
#undef g_item_table_a
#undef g_item_table_b
#undef g_item_table_c
#undef DAT_005b2d2c
#undef DAT_005b2d80
#undef DAT_005b2df0
#undef DAT_005b2e00
#undef DAT_005b2e14
#undef DAT_005b2e28
#undef DAT_005b2e2c
#undef g_cardb_enable_list2
#undef DAT_005b2ea8
#undef DAT_005b2f08
#undef g_row_color
#undef g_enable_list0
#undef DAT_005b3092
#undef DAT_005b3094
#undef DAT_005b3096
#undef DAT_005b3098
#undef g_cardb_enable_list1
#undef DAT_005b30fc
#undef DAT_005b3100
#undef DAT_005b3104
#undef DAT_005b3108
#undef DAT_005b310c
#undef DAT_005b3110
#undef DAT_005b31d4
#undef g_career_title
#undef g_entry_text
#undef DAT_005b3640
#undef DAT_005b373c
#undef DAT_005b3758
#undef DAT_005b3774
#undef DAT_005b3790
#undef DAT_005b37c8
#undef g_row_h
#undef DAT_005b37ec
#undef DAT_005b380c
#undef DAT_005b384c
#undef g_flagptr
#undef g_namebtns
#undef g_w3862
#undef g_tracktbl
#undef g_modetbl
#undef g_valtbl
#undef g_cr_scroll0
#undef g_cred
#undef DAT_005b3bd0
#undef DAT_005b3c00
#undef DAT_005b3c5c
#undef DAT_005b3c78
#undef DAT_005b3ca4
#undef g_mgl
#undef g_presets
#undef DAT_005b44e4
#undef DAT_005b44e6
#undef DAT_005b44fe
#undef DAT_005b4500
#undef DAT_005b4502
#undef DAT_005b4504
#undef DAT_005b4544
#undef DAT_005b4546
#undef DAT_005b4568
#undef DAT_005b456a
#undef DAT_005b456c
#undef DAT_005b4580
#undef g_s_slot_tbl
#undef DAT_005b45a2
#undef DAT_005b45a4
#undef DAT_005b462e
#undef DAT_005b4632
#undef DAT_005b4638
#undef DAT_005b463c
#undef DAT_005b4652
#undef DAT_005b465a
#undef DAT_005b46ae
#undef g_entry_enabled
#undef g_car_class_text_ids
#undef DAT_005b471a
#undef DAT_005b4728
#undef DAT_005b4742
#undef DAT_005b4748
#undef DAT_005b476a
#undef DAT_005b4792
#undef DAT_005b47c2
#undef DAT_005b4810
#undef g_multgrid
#undef g_ptr_table
#undef g_type_table
#undef DAT_005b64b8
#undef DAT_005b64bc
#undef DAT_005b6694
#undef DAT_005b6698
#undef DAT_005b669c
#undef DAT_005b66a0
#undef g_tip_hover
#undef DAT_005b7608
#undef DAT_005b760c
#undef g_ui_hover_row
#undef g_ui_selected_button
#undef g_ui_input_filter
#undef g_ui_sel_extra
#undef DAT_005b7620
#undef DAT_005b7630
#undef g_save_name
#undef g_slider_master
#undef g_slider_v0
#undef g_slider_v1
#undef g_slider_v2
#undef g_slider_v3
#undef g_slider_v4
#undef DAT_005b7734
#undef tile_x
#undef tile_y
#undef sprite_x
#undef sprite_y
#undef DAT_005b781c
#undef DAT_005b788c
#undef DAT_005b79c0
#undef DAT_005b79dc
#undef g_test_scrollbar
#undef DAT_005b7a18
#undef g_test_grid
#undef g_test_entry_b
#undef g_test_entry_a
#undef g_test_header
#undef DAT_005b7c64
#undef DAT_005b7c72
#undef DAT_005b7c7c
#undef DAT_005b7c8a
#undef DAT_005b7c94
#undef DAT_005b7e74
#undef g_entry_a
#undef g_entry_b
#undef g_flags_path
#undef DAT_005b8000
#undef DAT_005b8008
#undef g_ent_a
#undef DAT_005b80b0
#undef g_ent_b
#undef DAT_005b8190
#undef g_s_prev_d00
#undef g_s_prev_d04
#undef g_s_prev_bf4
#undef g_s_prev_b40
#undef g_s_prev_b94
#undef g_s_prev_b4c
#undef g_s_prev_ba0
#undef g_s_prev_cdc
#undef g_confirm_code
#undef DAT_005b81c0
#undef DAT_005b81c8
#undef DAT_005b81d0
#undef DAT_005b81d8
#undef DAT_005b81e0
#undef DAT_005b81e6
#undef DAT_005b81e8
#undef DAT_005b81fe
#undef DAT_005b8200
#undef g_sheet_titles
#undef DAT_005b8274
#undef DAT_005b8294
#undef DAT_005b82b4
#undef DAT_005b82d4
#undef g_pending_tier_a
#undef g_pending_tier_b
#undef DAT_005b82fc
#undef DAT_005b8308
#undef DAT_005b8314
#undef DAT_005b831c
#undef DAT_005b8328
#undef DAT_005b8360
#undef DAT_005b837c
#undef DAT_005b83b4
#undef DAT_005b83d0
#undef DAT_005b83ec
#undef DAT_005b8408
#undef DAT_005b8424
#undef DAT_005b8460
#undef g_text_alpha
#undef DAT_005b846c
#undef DAT_005b8470
#undef DAT_005b8474
#undef DAT_005b8478
#undef DAT_005b847c
#undef DAT_005b8480
#undef DAT_005b8484
#undef DAT_005b8560
#undef DAT_005b856c
#undef DAT_005b85c4
#undef DAT_005b861c
#undef DAT_005b8620
#undef DAT_005b8624
#undef DAT_005b8628
#undef DAT_005b866c
#undef DAT_005b86a4
#undef DAT_005b874c
#undef DAT_005b8754
#undef g_statidx
#undef DAT_005b876c
#undef DAT_005b87a4
#undef g_fe_racer_order
#undef DAT_005b87f8
#undef DAT_005b8808
#undef DAT_005b8868
#undef DAT_005b88c8
#undef DAT_005b8928
#undef DAT_005b8988
#undef DAT_005b89b4
#undef DAT_005b89d8
#undef DAT_005b89fc
#undef DAT_005b8a20
#undef DAT_005b8a44
#undef DAT_005b8a56
#undef DAT_005b8a68
#undef DAT_005b8af8
#undef DAT_005b8b88
#undef tbl_ax
#undef tbl_ay
#undef tbl_bx
#undef tbl_by
#undef DAT_005b8bf8
#undef DAT_005b8c00
#undef DAT_005b8c08
#undef DAT_005b8c10
#undef DAT_005b8c28
#undef g_slot_x
#undef g_anchor_x
#undef g_slot_alpha_y
#undef g_anchor_y
#undef DAT_005b9276
#undef DAT_005b9284
#undef DAT_005b92a4
#undef DAT_005b92c4
#undef DAT_005b92e4
#undef DAT_005b9304
#undef DAT_005b9308
#undef DAT_005b930c
#undef g_last_rand_car
#undef g_exh_mode_fmt
#undef DAT_005b9318
#undef DAT_005b935c
#undef DAT_005b93e8
#undef DAT_005b93f4
#undef DAT_005b9400
#undef DAT_005b9414
#undef g_part_count
#undef DAT_005b9680
#undef DAT_005b9920
#undef DAT_005b99c8
#undef DAT_005b9a00
#undef g_hdr_tbl
#undef g_drv
#undef g_ffb_lastgear
#undef DAT_005b9a50
#undef DAT_005b9a54
#undef DAT_005b9a58
#undef DAT_005b9a68
#undef DAT_005b9ac8
#undef DAT_005b9bc8
#undef DAT_005b9be0
#undef DAT_005b9bf4
#undef DAT_005b9c14
#undef DAT_005b9c28
#undef DAT_005b9c3c
#undef DAT_005b9c46
#undef DAT_005b9c50
#undef DAT_005b9c60
#undef DAT_005b9c68
#undef DAT_005b9c7c
#undef DAT_005b9c90
#undef DAT_005b9ca4
#undef DAT_005b9cb0
#undef DAT_005b9cbc
#undef DAT_005b9cc8
#undef DAT_005b9cd8
#undef DAT_005b9ce4
#undef DAT_005b9d00
#undef DAT_005b9d10
#undef DAT_005b9d18
#undef DAT_005b9d20
#undef DAT_005b9d28
#undef DAT_005b9d30
#undef DAT_005b9d38
#undef DAT_005b9d40
#undef DAT_005b9d48
#undef DAT_005b9d50
#undef DAT_005b9d58
#undef DAT_005b9d60
#undef DAT_005b9d68
#undef DAT_005b9d70
#undef DAT_005b9d78
#undef DAT_005b9d80
#undef g_ko_tab_a
#undef DAT_005b9d90
#undef DAT_005b9d94
#undef DAT_005b9d98
#undef DAT_005b9d9c
#undef DAT_005b9da0
#undef DAT_005b9da4
#undef g_ko_tab_cmp
#undef g_ko_tab_b
#undef DAT_005b9f88
#undef DAT_005b9f8c
#undef DAT_005b9f90
#undef DAT_005b9f94
#undef DAT_005b9f98
#undef DAT_005b9f9c
#undef g_hp_tab_b
#undef g_hp_tab_a
#undef g_slide_names
#undef g_track_dir_names
#undef g_default_data
#undef DAT_005ba26c
#undef DAT_005ba270
#undef DAT_005ba274
#undef DAT_005ba278
#undef DAT_005ba27c
#undef DAT_005ba280
#undef DAT_005ba284
#undef DAT_005ba288
#undef DAT_005ba28c
#undef DAT_005ba290
#undef DAT_005ba294
#undef DAT_005ba298
#undef DAT_005ba29c
#undef DAT_005ba2a0
#undef DAT_005ba2a4
#undef DAT_005ba2a8
#undef DAT_005ba2ac
#undef DAT_005ba2b0
#undef DAT_005ba2b4
#undef DAT_005ba2b8
#undef g_locale_strings
#undef DAT_005ba2d8
#undef DAT_005ba2dc
#undef DAT_005ba2e0
#undef DAT_005ba2e4
#undef DAT_005ba2e8
#undef DAT_005ba2ec
#undef DAT_005ba2f0
#undef DAT_005ba2f4
#undef DAT_005ba2f8
#undef g_light_vec
#undef DAT_005ba308
#undef DAT_005ba30c
#undef DAT_005ba334
#undef DAT_005ba338
#undef DAT_005ba354
#undef DAT_005ba358
#undef DAT_005ba374
#undef DAT_005ba378
#undef DAT_005ba394
#undef DAT_005ba398
#undef DAT_005ba3b4
#undef DAT_005ba3b8
#undef DAT_005ba3c4
#undef DAT_005ba3d4
#undef DAT_005ba3d8
#undef DAT_005ba3f4
#undef DAT_005ba3f8
#undef DAT_005ba414
#undef DAT_005ba418
#undef DAT_005ba434
#undef DAT_005ba438
#undef DAT_005ba454
#undef DAT_005ba458
#undef DAT_005ba474
#undef DAT_005ba478
#undef DAT_005ba494
#undef DAT_005ba498
#undef DAT_005ba4b4
#undef DAT_005ba4b8
#undef DAT_005ba4d4
#undef DAT_005ba4d8
#undef DAT_005ba4f4
#undef DAT_005ba4f8
#undef DAT_005ba504
#undef DAT_005ba514
#undef DAT_005ba518
#undef DAT_005ba534
#undef DAT_005ba538
#undef DAT_005ba554
#undef DAT_005ba558
#undef DAT_005ba574
#undef DAT_005ba578
#undef DAT_005ba594
#undef DAT_005ba598
#undef DAT_005ba5b4
#undef DAT_005ba5d4
#undef DAT_005ba654
#undef DAT_005ba658
#undef DAT_005ba664
#undef DAT_005ba674
#undef DAT_005ba678
#undef DAT_005ba684
#undef DAT_005ba694
#undef DAT_005ba698
#undef DAT_005ba6a4
#undef DAT_005ba6b4
#undef DAT_005ba6b8
#undef DAT_005ba6c4
#undef DAT_005ba6d4
#undef DAT_005ba6d8
#undef DAT_005ba6f4
#undef DAT_005ba6f8
#undef DAT_005ba714
#undef DAT_005ba718
#undef DAT_005ba734
#undef DAT_005ba738
#undef DAT_005ba754
#undef DAT_005ba758
#undef DAT_005ba774
#undef DAT_005ba778
#undef DAT_005ba794
#undef DAT_005ba798
#undef DAT_005ba7b4
#undef DAT_005ba7b8
#undef DAT_005ba7d4
#undef DAT_005ba7d8
#undef DAT_005ba7f4
#undef DAT_005ba7f8
#undef DAT_005ba814
#undef DAT_005ba818
#undef DAT_005ba834
#undef DAT_005ba838
#undef DAT_005ba854
#undef DAT_005ba858
#undef DAT_005ba874
#undef DAT_005ba878
#undef DAT_005ba894
#undef DAT_005ba898
#undef DAT_005ba8b4
#undef DAT_005ba8b8
#undef DAT_005ba8d4
#undef DAT_005ba8d8
#undef DAT_005ba8f4
#undef DAT_005ba8f8
#undef DAT_005ba914
#undef DAT_005ba918
#undef DAT_005ba934
#undef DAT_005ba938
#undef DAT_005ba954
#undef DAT_005ba958
#undef DAT_005ba974
#undef DAT_005ba978
#undef DAT_005ba994
#undef DAT_005ba998
#undef DAT_005ba9b4
#undef DAT_005ba9b8
#undef DAT_005ba9d4
#undef DAT_005ba9d8
#undef DAT_005ba9f4
#undef DAT_005ba9f8
#undef DAT_005baa14
#undef DAT_005baa18
#undef DAT_005baa34
#undef DAT_005baa38
#undef DAT_005baa54
#undef DAT_005baa58
#undef DAT_005baa74
#undef DAT_005baa78
#undef DAT_005baa94
#undef DAT_005baa98
#undef DAT_005baab4
#undef DAT_005baab8
#undef DAT_005baad4
#undef DAT_005baad8
#undef DAT_005baaf4
#undef DAT_005baaf8
#undef DAT_005bab14
#undef DAT_005bab18
#undef DAT_005bab34
#undef DAT_005bab38
#undef DAT_005bab54
#undef DAT_005bab58
#undef DAT_005bab74
#undef DAT_005bab78
#undef DAT_005bab94
#undef DAT_005bab98
#undef DAT_005babb4
#undef DAT_005babb8
#undef DAT_005babd4
#undef DAT_005babd8
#undef DAT_005babf4
#undef DAT_005babf8
#undef DAT_005bac14
#undef DAT_005bac18
#undef DAT_005bac34
#undef DAT_005bac38
#undef DAT_005bac54
#undef DAT_005bac94
#undef DAT_005bac98
#undef DAT_005baca4
#undef DAT_005bacb4
#undef DAT_005bacb8
#undef DAT_005bacc4
#undef DAT_005bacd4
#undef DAT_005bacd8
#undef DAT_005bace4
#undef DAT_005bacf4
#undef DAT_005bacf8
#undef DAT_005bad04
#undef DAT_005bad14
#undef DAT_005bad18
#undef DAT_005bad34
#undef DAT_005bad38
#undef DAT_005bad54
#undef DAT_005bad58
#undef DAT_005bad74
#undef DAT_005bad78
#undef DAT_005bad94
#undef DAT_005bad98
#undef DAT_005badb4
#undef DAT_005badb8
#undef DAT_005badd4
#undef DAT_005badd8
#undef DAT_005badf4
#undef DAT_005badf8
#undef DAT_005bae14
#undef DAT_005bae18
#undef DAT_005bae34
#undef DAT_005bae38
#undef DAT_005bae54
#undef DAT_005bae58
#undef DAT_005bae74
#undef DAT_005bae78
#undef DAT_005bae94
#undef DAT_005baec4
#undef DAT_005baee4
#undef DAT_005baee8
#undef DAT_005baefc
#undef DAT_005baf00
#undef DAT_005baf04
#undef DAT_005baf08
#undef DAT_005baf1c
#undef DAT_005baf20
#undef DAT_005baf24
#undef DAT_005baf28
#undef DAT_005baf3c
#undef DAT_005baf40
#undef DAT_005baf44
#undef DAT_005baf48
#undef DAT_005baf5c
#undef DAT_005baf60
#undef DAT_005baf64
#undef DAT_005bafc4
#undef DAT_005bafc8
#undef DAT_005bafe4
#undef DAT_005bafe8
#undef DAT_005bb004
#undef DAT_005bb008
#undef DAT_005bb024
#undef DAT_005bb028
#undef DAT_005bb044
#undef DAT_005bb0a4
#undef DAT_005bb0a8
#undef DAT_005bb0bc
#undef DAT_005bb0c0
#undef DAT_005bb0c4
#undef DAT_005bb0c8
#undef DAT_005bb0dc
#undef DAT_005bb0e0
#undef DAT_005bb0e4
#undef DAT_005bb0e8
#undef DAT_005bb0fc
#undef DAT_005bb100
#undef DAT_005bb104
#undef DAT_005bb108
#undef DAT_005bb11c
#undef DAT_005bb120
#undef DAT_005bb124
#undef DAT_005bb128
#undef DAT_005bb144
#undef DAT_005bb148
#undef DAT_005bb164
#undef DAT_005bb168
#undef DAT_005bb184
#undef DAT_005bb188
#undef DAT_005bb1a4
#undef DAT_005bb1a8
#undef DAT_005bb1c4
#undef DAT_005bb1c8
#undef DAT_005bb1e4
#undef DAT_005bb1e8
#undef DAT_005bb204
#undef DAT_005bb208
#undef DAT_005bb224
#undef DAT_005bb228
#undef DAT_005bb244
#undef DAT_005bb248
#undef DAT_005bb264
#undef DAT_005bb268
#undef DAT_005bb284
#undef DAT_005bb288
#undef DAT_005bb2a4
#undef DAT_005bb304
#undef DAT_005bb364
#undef DAT_005bb37c
#undef DAT_005bb380
#undef DAT_005bb38c
#undef DAT_005bb39c
#undef DAT_005bb3a0
#undef DAT_005bb3ac
#undef DAT_005bb3bc
#undef DAT_005bb3c0
#undef DAT_005bb3cc
#undef DAT_005bb3dc
#undef DAT_005bb3e0
#undef DAT_005bb3ec
#undef DAT_005bb3fc
#undef DAT_005bb400
#undef DAT_005bb40c
#undef DAT_005bb41c
#undef DAT_005bb420
#undef DAT_005bb43c
#undef DAT_005bb440
#undef DAT_005bb45c
#undef DAT_005bb460
#undef DAT_005bb47c
#undef DAT_005bb480
#undef DAT_005bb49c
#undef DAT_005bb4a0
#undef DAT_005bb4bc
#undef DAT_005bb4c0
#undef DAT_005bb4dc
#undef DAT_005bb4e0
#undef DAT_005bb4fc
#undef DAT_005bb500
#undef DAT_005bb51c
#undef DAT_005bb520
#undef DAT_005bb53c
#undef DAT_005bb540
#undef DAT_005bb54c
#undef DAT_005bb55c
#undef DAT_005bb560
#undef DAT_005bb57c
#undef DAT_005bb580
#undef DAT_005bb59c
#undef DAT_005bb5a0
#undef DAT_005bb5bc
#undef DAT_005bb5dc
#undef DAT_005bb5e0
#undef DAT_005bb5fc
#undef DAT_005bb600
#undef DAT_005bb61c
#undef DAT_005bb620
#undef DAT_005bb63c
#undef DAT_005bb640
#undef DAT_005bb65c
#undef DAT_005bb660
#undef DAT_005bb67c
#undef DAT_005bb680
#undef DAT_005bb69c
#undef DAT_005bb6a0
#undef DAT_005bb6bc
#undef DAT_005bb6c0
#undef DAT_005bb6dc
#undef DAT_005bb6e0
#undef DAT_005bb6fc
#undef DAT_005bb700
#undef DAT_005bb71c
#undef DAT_005bb720
#undef DAT_005bb73c
#undef DAT_005bb740
#undef DAT_005bb75c
#undef DAT_005bb760
#undef DAT_005bb77c
#undef DAT_005bb780
#undef DAT_005bb79c
#undef DAT_005bb7a0
#undef DAT_005bb7bc
#undef DAT_005bb7c0
#undef DAT_005bb7dc
#undef DAT_005bb7e0
#undef DAT_005bb7fc
#undef DAT_005bb800
#undef DAT_005bb81c
#undef DAT_005bb820
#undef DAT_005bb83c
#undef DAT_005bb840
#undef DAT_005bb85c
#undef DAT_005bb860
#undef DAT_005bb87c
#undef DAT_005bb880
#undef DAT_005bb89c
#undef DAT_005bb8a0
#undef DAT_005bb8bc
#undef DAT_005bb8c0
#undef DAT_005bb8dc
#undef DAT_005bb8e0
#undef DAT_005bb8fc
#undef DAT_005bb900
#undef DAT_005bb91c
#undef DAT_005bb920
#undef DAT_005bb93c
#undef DAT_005bb940
#undef DAT_005bb95c
#undef DAT_005bb960
#undef DAT_005bb97c
#undef DAT_005bb980
#undef DAT_005bb99c
#undef DAT_005bb9a0
#undef DAT_005bb9bc
#undef DAT_005bb9c0
#undef DAT_005bb9dc
#undef DAT_005bba1c
#undef DAT_005bba2c
#undef DAT_005bbc5c
#undef DAT_005bbc60
#undef DAT_005bbc7c
#undef DAT_005bbc80
#undef DAT_005bbc9c
#undef DAT_005bbca0
#undef DAT_005bbcbc
#undef DAT_005bbcc0
#undef DAT_005bbcdc
#undef DAT_005bbce0
#undef DAT_005bbcfc
#undef DAT_005bbd00
#undef DAT_005bbd1c
#undef DAT_005bbd20
#undef DAT_005bbd2c
#undef DAT_005bbd3c
#undef DAT_005bbd40
#undef DAT_005bbd4c
#undef DAT_005bbd5c
#undef DAT_005bbd60
#undef DAT_005bbd6c
#undef DAT_005bbd7c
#undef DAT_005bbd80
#undef DAT_005bbd8c
#undef DAT_005bbd9c
#undef DAT_005bbda0
#undef DAT_005bbdac
#undef DAT_005bbdbc
#undef DAT_005bbdc0
#undef DAT_005bbdcc
#undef DAT_005bbddc
#undef DAT_005bbe5c
#undef DAT_005bbe6c
#undef DAT_005bbe7c
#undef DAT_005bbe80
#undef DAT_005bbe9c
#undef DAT_005bbea0
#undef DAT_005bbebc
#undef DAT_005bbec0
#undef DAT_005bbedc
#undef DAT_005bbee0
#undef DAT_005bbefc
#undef DAT_005bbf00
#undef DAT_005bbf0c
#undef DAT_005bbf1c
#undef DAT_005bbf20
#undef DAT_005bbf2c
#undef DAT_005bbf3c
#undef DAT_005bbf40
#undef DAT_005bbf4c
#undef DAT_005bbf5c
#undef DAT_005bbf60
#undef DAT_005bbf6c
#undef DAT_005bbf7c
#undef DAT_005bbf80
#undef DAT_005bbf8c
#undef DAT_005bbf9c
#undef DAT_005bbfa0
#undef DAT_005bbfac
#undef DAT_005bbfbc
#undef DAT_005bbfc0
#undef DAT_005bbfcc
#undef DAT_005bbfdc
#undef DAT_005bbfe0
#undef DAT_005bbfec
#undef DAT_005bbffc
#undef DAT_005bc000
#undef DAT_005bc004
#undef DAT_005bc008
#undef DAT_005bc00c
#undef DAT_005bc01c
#undef DAT_005bc020
#undef DAT_005bc02c
#undef DAT_005bc03c
#undef DAT_005bc040
#undef DAT_005bc04c
#undef DAT_005bc05c
#undef DAT_005bc060
#undef DAT_005bc06c
#undef DAT_005bc07c
#undef DAT_005bc09c
#undef DAT_005bc0bc
#undef DAT_005bc0dc
#undef DAT_005bc0fc
#undef DAT_005bc100
#undef DAT_005bc11c
#undef DAT_005bc120
#undef DAT_005bc13c
#undef DAT_005bc140
#undef DAT_005bc15c
#undef DAT_005bc160
#undef DAT_005bc17c
#undef DAT_005bc1fc
#undef DAT_005bc27c
#undef DAT_005bc280
#undef DAT_005bc29c
#undef DAT_005bc2a0
#undef DAT_005bc2bc
#undef DAT_005bc2c0
#undef DAT_005bc2dc
#undef DAT_005bc2e0
#undef DAT_005bc2fc
#undef DAT_005bc37c
#undef DAT_005bc3fc
#undef DAT_005bc400
#undef DAT_005bc41c
#undef DAT_005bc420
#undef DAT_005bc43c
#undef DAT_005bc440
#undef DAT_005bc45c
#undef DAT_005bc460
#undef DAT_005bc47c
#undef DAT_005bc480
#undef DAT_005bc49c
#undef DAT_005bc4a0
#undef DAT_005bc4bc
#undef DAT_005bc4c0
#undef DAT_005bc4dc
#undef DAT_005bc4e0
#undef DAT_005bc4fc
#undef DAT_005bc55c
#undef DAT_005bc5bc
#undef DAT_005bc5cc
#undef DAT_005bc5f4
#undef DAT_005bc5f8
#undef DAT_005bc604
#undef DAT_005bc614
#undef DAT_005bc618
#undef DAT_005bc624
#undef DAT_005bc634
#undef DAT_005bc638
#undef DAT_005bc644
#undef DAT_005bc654
#undef DAT_005bc658
#undef DAT_005bc664
#undef DAT_005bc674
#undef DAT_005bc6a4
#undef DAT_005bc704
#undef DAT_005bc734
#undef DAT_005bc764
#undef DAT_005bc794
#undef mm_saved_zoom
#undef DAT_005bc898
#undef DAT_005bc89c
#undef DAT_005bc8b0
#undef DAT_005bc8b4
#undef DAT_005bc8b8
#undef DAT_005bc8bc
#undef DAT_005bc8d0
#undef DAT_005bc8d4
#undef DAT_005bc8d8
#undef DAT_005bc8dc
#undef DAT_005bc8f0
#undef DAT_005bc8f4
#undef DAT_005bc8f8
#undef DAT_005bc8fc
#undef DAT_005bc910
#undef DAT_005bc914
#undef g_named_tbl
#undef g_default_1p
#undef g_default_2p
#undef g_glow_defaults
#undef DAT_005bcdf8
#undef DAT_005bce48
#undef DAT_005bce98
#undef g_life_max
#undef g_len_scale
#undef DAT_005bcef0
#undef g_size_scale
#undef g_spread
#undef g_p0
#undef g_p1
#undef g_p2
#undef g_p3
#undef g_p4
#undef g_prog_base_5
#undef g_prog_scale
#undef DAT_005bcf18
#undef DAT_005bcf1c
#undef DAT_005bcf20
#undef DAT_005bcf24
#undef DAT_005bcf28
#undef DAT_005bcf2c
#undef DAT_005bcf30
#undef g_menucom_car_transfer
#undef g_wheel_enabled
#undef g_mrc_texture_mem_limit
#undef g_mrc_light_dir
#undef DAT_005bcfd0
#undef DAT_005bcfd4
#undef m_amb_r
#undef m_amb_g
#undef m_amb_b
#undef m_amb_max_r
#undef m_amb_max_g
#undef m_amb_max_b
#undef m_amb_rng_r
#undef m_amb_rng_g
#undef m_amb_rng_b
#undef m_env_color
#undef m_flat_color
#undef m_dark_color
#undef m_env_color_alt
#undef m_alpha_a
#undef m_alpha_b
#undef DAT_005bd014
#undef g_mrc_env_matrix
#undef DAT_005bd01c
#undef DAT_005bd020
#undef DAT_005bd024
#undef DAT_005bd028
#undef DAT_005bd02c
#undef DAT_005bd030
#undef DAT_005bd034
#undef DAT_005bd038
#undef DAT_005bd03c
#undef DAT_005bd04c
#undef DAT_005bd05c
#undef DAT_005bd05d
#undef DAT_005bd05e
#undef DAT_005bd060
#undef DAT_005bd064
#undef DAT_005bd070
#undef DAT_005bd084
#undef g_local_version
#undef DAT_005bd118
#undef DAT_005bd11c
#undef g_autoplay_changed
#undef g_autoplay_key
#undef g_autoplay_saved
#undef DAT_005bd160
#undef DAT_005bd198
#undef g_dll_names
#undef g_dll_default
#undef g_peer_version
#undef DAT_005bd284
#undef DAT_005bd2dc
#undef DAT_005bd35c
#undef DAT_005bd3dc
#undef g_cfg_elem_size
#undef g_cfg_tbl
#undef g_cfg_defaults1
#undef g_cfg_defaults
#undef DAT_005be7d8
#undef DAT_005be7f8
#undef DAT_005be810
#undef DAT_005be828
#undef DAT_005be840
#undef DAT_005be858
#undef DAT_005be870
#undef DAT_005be888
#undef DAT_005be8a0
#undef DAT_005be8b8
#undef DAT_005be8d0
#undef DAT_005be8e8
#undef DAT_005be92e
#undef g_ev_panel_x
#undef g_ev_panel_y
#undef DAT_005be934
#undef g_page_flags
#undef DAT_005be93a
#undef g_cache_tier
#undef g_cache_event
#undef g_cache_car
#undef g_pages
#undef DAT_005beb64
#undef DAT_005beb68
#undef DAT_005beb6c
#undef DAT_005beb70
#undef DAT_005beb74
#undef DAT_005beb78
#undef g_series_coef
#undef g_idx_fx
#undef g_idx_fl
#undef DAT_005bec68
#undef DAT_005bec69
#undef DAT_005bec6a
#undef DAT_005bec6b
#undef DAT_005bec6c
#undef DAT_005bec70
#undef DAT_005bec74
#undef DAT_005bec78
#undef DAT_005beccc
#undef DAT_005becd0
#undef DAT_005becfc
#undef DAT_005bed00
#undef DAT_005bed04
#undef DAT_005bed08
#undef DAT_005bed0c
#undef DAT_005bed10
#undef DAT_005bed11
#undef DAT_005bed14
#undef DAT_005bed24
#undef DAT_005bed34
#undef DAT_005bed44
#undef DAT_005bed54
#undef DAT_005bed64
#undef DAT_005bed74
#undef DAT_005bed84
#undef DAT_005bed94
#undef DAT_005beda4
#undef DAT_005bedb4
#undef DAT_005bedc4
#undef DAT_005bedd4
#undef DAT_005bede4
#undef DAT_005bedf4
#undef DAT_005bee04
#undef DAT_005bee14
#undef DAT_005bee24
#undef DAT_005bee34
#undef DAT_005bee44
#undef DAT_005bee54
#undef DAT_005bee58
#undef g_cam_tab_menu
#undef g_cam_tab_auto
#undef g_autologon_b
#undef DAT_005beee0
#undef DAT_005bef04
#undef npsq_handlers
#undef g_mode_cur
#undef DAT_005bef98
#undef DAT_005bef9c
#undef DAT_005befa0
#undef g_vmem
#undef DAT_005befa8
#undef DAT_005bf128
#undef DAT_005bf168
#undef DAT_005bf1e8
#undef g_idle_count
#undef g_no_send
#undef g_flag_5bf270
#undef g_prop_defs
#undef DAT_005bf2ac
#undef DAT_005bf2b0
#undef DAT_005bf2b4
#undef DAT_005bf2b8
#undef g_stream_names
#undef g_up_vec
#undef DAT_005bf300
#undef DAT_005bf310
#undef DAT_005bf4c0
#undef DAT_005bf4c4
#undef DAT_005bf700
#undef DAT_005bf750
#undef DAT_005bf751
#undef DAT_005bf752
#undef DAT_005bf753
#undef DAT_005bf754
#undef DAT_005bf755
#undef DAT_005bf756
#undef DAT_005bf757
#undef DAT_005bf790
#undef DAT_005bf820
#undef DAT_005bfa28
#undef DAT_005bfa29
#undef DAT_005bfa2a
#undef DAT_005bfa2b
#undef DAT_005bfb80
#undef g_sep1
#undef g_sep2
#undef g_surface_restitution
#undef DAT_005bfce0
#undef DAT_005bfe00
#undef DAT_005bfe0c
#undef DAT_005c0820
#undef g_grip_table
#undef g_font_color
#undef DAT_005c09a4
#undef DAT_005c09a8
#undef DAT_005c2e94
#undef g_tex_palette
#undef g_clut_ptr
#undef g_draw_f_a
#undef g_draw_f_b
#undef g_thrashed_quad_verts
#undef DAT_005c2f3c
#undef DAT_005c2fbc
#undef DAT_005c3244
#undef DAT_005c3245
#undef DAT_005c3246
#undef DAT_005c3247
#undef g_emitter_slots
#undef cl_tab_enabled
#undef cl_coltab
#undef DAT_005c34a0
#undef DAT_005c3568
#undef g_movie_names
#undef g_wall_movie_tbl
#undef g_wall_panel_idx
#undef DAT_005c375c
#undef DAT_005c3760
#undef DAT_005c3764
#undef DAT_005c3768
#undef DAT_005c376c
#undef DAT_005c3770
#undef DAT_005c3780
#undef DAT_005c3784
#undef DAT_005c3788
#undef DAT_005c378c
#undef DAT_005c3790
#undef DAT_005c37a0
#undef DAT_005c37a4
#undef DAT_005c37a8
#undef DAT_005c37ac
#undef DAT_005c37b0
#undef DAT_005c37c0
#undef DAT_005c37c4
#undef DAT_005c37c8
#undef DAT_005c37cc
#undef DAT_005c37d0
#undef g_wall_layout
#undef g_wall_rows
#undef g_wall_height
#undef g_wall_fade_on
#undef g_wall_mode
#undef g_cam_loaded1
#undef g_cam_loaded2
#undef g_cam_loaded3
#undef g_cam_loaded4
#undef DAT_005c3814
#undef DAT_005c3818
#undef DAT_005c3824
#undef DAT_005c3828
#undef DAT_005c3830
#undef DAT_005c383c
#undef g_heap_block
#undef g_vid_state
#undef DAT_005c390c
#undef DAT_005c3910
#undef DAT_005c3914
#undef DAT_005c3918
#undef g_disp_w
#undef g_disp_h
#undef g_default_bpp
#undef g_config
#undef g_num_pages
#undef DAT_005c393c
#undef g_clip_x
#undef g_clip_y
#undef g_view_w
#undef g_view_h
#undef g_fpu_flag
#undef g_cpu_family6
#undef g_mmx_flag
#undef g_cpu_3dnow
#undef g_cpu_tsc
#undef g_cpu_cmov
#undef g_cpu_is_intel
#undef g_cpu_is_cyrix
#undef g_cpu_is_amd
#undef g_timer_rate_hz
#undef g_page_surf
#undef g_commit_count
#undef DAT_005c398c
#undef DAT_005c3990
#undef g_dummy_surf
#undef g_heap_default_flags
#undef g_last_read_size
#undef g_dbg_output
#undef g_alloc_fail_cnt
#undef g_loc_info
#undef g_quiet_flag
#undef g_thrash_is_fx
#undef g_abort_filter
#undef g_abort_cb2
#undef g_abort_cb3
#undef g_abort_cb1
#undef g_proj_half_w
#undef g_proj_half_h
#undef g_proj_org_x
#undef g_proj_org_y
#undef DAT_005c39d8
#undef DAT_005c39dc
#undef g_proj_scale_x
#undef g_proj_scale_y
#undef DAT_005c39e8
#undef g_proj_hfov
#undef g_proj_vfov
#undef g_proj_aspect
#undef g_serial_flag
#undef g_mouse_cb0
#undef g_mouse_cb1
#undef g_mouse_cb2
#undef g_mouse_cb3
#undef g_mouse_cb
#undef g_thread_create_cs
#undef g_zero_vec
#undef DAT_005c3a34
#undef DAT_005c3a38
#undef g_identity3
#undef DAT_005c3a68
#undef g_late_ticks
#undef g_timer_pause_count
#undef g_cpu_vendor
#undef g_cpu_family
#undef g_cpu_model
#undef g_cpu_stepping
#undef g_audio_quality
#undef g_reg_busy
#undef DAT_005c3ab8
#undef g_find_handle
#undef DAT_005c3ac4
#undef g_esc_exits
#undef g_caps_lock
#undef g_key_state
#undef g_key_abort
#undef DAT_005c3ae9
#undef g_ctrl
#undef DAT_005c3af2
#undef g_shift_l
#undef DAT_005c3b06
#undef g_key_flag
#undef DAT_005c3b08
#undef DAT_005c3b50
#undef DAT_005c3bab
#undef DAT_005c3c06
#undef DAT_005c3c61
#undef DAT_005c3cbc
#undef g_thrash_dll
#undef g_thrash_slot
#undef DAT_005c3d20
#undef g_ctype_tbl
#undef DAT_005c4284
#undef DAT_005c4304
#undef DAT_005c4308
#undef DAT_005c430c
#undef DAT_005c4310
#undef g_recip_done
#undef g_msg_count
#undef DAT_005c4320
#undef g_quit_flag
#undef g_screensaver
#undef g_lowpower
#undef g_hook_handle
#undef g_hook_enabled
#undef g_hook_filter
#undef g_hook_cb
#undef DAT_005c4340
#undef DAT_005c4344
#undef g_activate_cb
#undef DAT_005c434c
#undef g_mouse_cs
#undef g_scan_remap
#undef DAT_005c435c
#undef g_mutex_name
#undef DAT_005c4364
#undef g_activated
#undef DAT_005c436c
#undef DAT_005c4374
#undef DAT_005c4375
#undef DAT_005c4378
#undef DAT_005c437c
#undef DAT_005c4380
#undef DAT_005c4384
#undef DAT_005c4388
#undef g_blitter_idx
#undef DAT_005c4420
#undef DAT_005c4430
#undef g_blit_hook
#undef g_blit_key
#undef g_poll_cb
#undef g_deadline
#undef DAT_005c445c
#undef g_sfont_index_count
#undef g_sfont_index_table
#undef g_sfont_batch_flag
#undef g_sfont_bound_texture
#undef g_vidwnd_main
#undef DAT_005c4474
#undef g_clip_y_org
#undef g_clip_left
#undef g_clip_top
#undef g_clip_right
#undef g_clip_bottom
#undef g_surface_bpp
#undef g_surface_flags
#undef g_fd_nofast
#undef g_fb_base
#undef g_fd_pitch
#undef g_fd_rowtab
#undef g_fd_coltab
#undef DAT_005c44a4
#undef g_vidwnd_static_a
#undef DAT_005c44ac
#undef DAT_005c44b0
#undef DAT_005c44c4
#undef DAT_005c44c5
#undef DAT_005c44d4
#undef DAT_005c44d8
#undef g_vidwnd_static_b
#undef g_tbl_a
#undef g_tbl_b
#undef g_async_next_id
#undef g_font_obj
#undef g_cs_pool_count
#undef g_cs_free_list
#undef g_invmap
#undef g_used_flags
#undef DAT_005c4858
#undef g_timer_quit
#undef g_event
#undef DAT_005c4884
#undef DAT_005c4e74
#undef g_mad_quant
#undef g_sess_member_tmo
#undef g_sess_keepalive
#undef g_nt_timeout
#undef g_ntrans_provider_count
#undef g_nt_init
#undef g_net_timeout
#undef g_nc_init
#undef g_nc_pollref
#undef g_nc_regcs
#undef g_nc_nreg
#undef DAT_005c57a4
#undef g_nc_scale
#undef DAT_005c57c4
#undef DAT_005c57e0
#undef DAT_005c57e4
#undef g_ptr_queue_send
#undef DAT_005c5824
#undef g_wsa_refs
#undef DAT_005c582c
#undef DAT_005c5844
#undef DAT_005c5890
#undef DAT_005c5894
#undef g_tcp_result
#undef g_tcp_registered
#undef g_vid_counter
#undef g_lock_flag
#undef g_mode2_handler
#undef g_exit_if_running
#undef g_th_curtex
#undef g_th_fmtcode
#undef g_th_fmtbits
#undef g_th_vramtab
#undef g_th_textab
#undef DAT_005c59f4
#undef DAT_005c5a18
#undef DAT_005c5a1c
#undef g_req_status
#undef g_req_error
#undef DAT_005c5a28
#undef g_state_init
#undef DAT_005c5d2c
#undef g_aio_quit
#undef g_tail_size
#undef g_strict
#undef g_sqrt_mul
#undef g_sqrt_add
#undef DAT_005c5ec0
#undef g_sel_dev
#undef g_conn_event
#undef g_rx_callback
#undef DAT_005c5ed8
#undef g_serial_ops_table
#undef g_span_hook_ok
#undef DAT_005c5f1c
#undef g_span_hook
#undef g_yuv_counter
#undef g_yuv_prev
#undef DAT_005c5f50
#undef DAT_005c5f54
#undef DAT_005c5f9c
#undef DAT_005c5fd0
#undef DAT_005c5fd8
#undef DAT_005c61c8
#undef DAT_005c61f8
#undef DAT_005c61fc
#undef g_voice_generation
#undef g_callback_done
#undef g_callback_event
#undef g_load_hook
#undef g_voice_serial
#undef DAT_005c6220
#undef DAT_005c6224
#undef DAT_005c6228
#undef DAT_005c622c
#undef DAT_005c6230
#undef DAT_005c6234
#undef g_fio_cs
#undef g_fio_nslots
#undef g_fio_tab
#undef DAT_005c6248
#undef g_ratio_frac_up
#undef g_ratio_frac_down
#undef g_mixer_mono_vol_scale
#undef g_atan_tbl
#undef g_hook_shutdown
#undef g_hook_set_mode
#undef g_hook_update
#undef g_hook_5c6868
#undef g_hook_5c686c
#undef g_sin_tbl
#undef g_rowtbl_pool_size
#undef g_rowtbl_pool
#undef g_bpp_tbl
#undef DAT_005c6d80
#undef DAT_005c6d88
#undef g_conv_tbl_alpha
#undef g_conv_tbl_plain
#undef g_compat_tbl
#undef DAT_005c70a0
#undef g_fd_mode
#undef g_fd_flag
#undef DAT_005c70c4
#undef g_fd_color
#undef g_fd_pal16
#undef g_fd_ramp
#undef g_fd_rampsize
#undef g_fd_blitfn
#undef g_fd_clr1
#undef g_fd_clr2
#undef g_fd_havepal
#undef g_page_size
#undef g_mad_dststride
#undef g_mad_dst
#undef g_mad_t68
#undef g_mad_t6c
#undef g_mad_t70
#undef g_mad_t74
#undef g_idct_mul
#undef g_idct_c1
#undef g_idct_c2
#undef g_idct_c3
#undef g_idct_magic
#undef g_idct_tmp
#undef g_idct_coef
#undef g_mad_scale
#undef g_mad_zigzag
#undef g_sess_seq
#undef g_sess_deadline
#undef g_sess_refs
#undef DAT_005c7644
#undef p_RasEnumConnectionsA
#undef p_RasGetProjectionInfoA
#undef DAT_005c7698
#undef crc16_table
#undef g_poll_ticks
#undef g_cmd_attn
#undef DAT_005c78a8
#undef g_echo_match
#undef g_last_msg
#undef g_result_count
#undef g_result_alt_used
#undef g_port_count
#undef g_wake_event
#undef g_serial_cs
#undef g_baud_tbl
#undef DAT_005c79f4
#undef g_serial_prov_a
#undef DAT_005c7a10
#undef g_serial_prov_b
#undef DAT_005c7ae8
#undef DAT_005c7af0
#undef g_mix_f32_vol_scale
#undef g_mix_nn32_last
#undef g_mix_nn64_esp_save
#undef g_mix_nn64_last_a
#undef g_mix_nn64_last_b
#undef DAT_005c7b30
#undef DAT_005c7b40
#undef g_adpcm_coef_a
#undef g_adpcm_coef_b
#undef DAT_005c7b74
#undef DAT_005c7b7c
#undef g_dl_gain
#undef DAT_005c7b84
#undef DAT_005c7b8c
#undef g_dl_gain_inv
#undef DAT_005c7b94
#undef DAT_005c7b9c
#undef DAT_005c7ba0
#undef DAT_005c7ba4
#undef DAT_005c7ba8
#undef DAT_005c7bac
#undef g_pal_idx_tbl
#undef DAT_005c8e54
#undef DAT_005c8e58
#undef g_thrash_running
#undef g_exit_registered
#undef g_locked_surf
#undef DAT_005c8e80
#undef DAT_005c8e84
#undef DAT_005c8ef8
#undef g_rs_f32s_one
#undef g_rs_f32s_frac_scale
#undef g_rs_f32s_frac
#undef DAT_005c8f0a
#undef g_rs_f32m_one
#undef g_rs_f32m_frac_scale
#undef g_rs_f32m_frac
#undef DAT_005c8f1a
#undef g_adpcm_refill
#undef g_bit_mask
#undef g_coef_tbl_a
#undef g_coef_tbl_b
#undef g_code_next
#undef g_code_row
#undef DAT_005c95b0
#undef DAT_005c95c0
#undef DAT_005c9690
#undef DAT_005c96a0
#undef DAT_005c96e0
#undef s_tapi32_dll
#undef DAT_005c974c
#undef s_tapi_lineAnswer
#undef DAT_005c97c4
#undef s_tapi_lineClose
#undef s_tapi_lineDeallocateCall
#undef s_tapi_lineDrop
#undef s_tapi_lineGetDevCaps
#undef s_tapi_lineGetDevConfig
#undef s_tapi_lineGetID
#undef s_tapi_lineGetLineDevStatus
#undef s_tapi_lineInitialize
#undef DAT_005c9e8c
#undef s_tapi_lineMakeCall
#undef s_tapi_lineNegotiateAPIVersion
#undef s_tapi_lineOpen
#undef s_tapi_lineSetDevConfig
#undef DAT_005ca224
#undef s_tapi_lineSetStatusMessages
#undef s_tapi_lineShutdown
#undef s_tapi_lineTranslateAddress
#undef DAT_005ca890
#undef DAT_005ca8a0
#undef DAT_005ca8c0
#undef DAT_005ca8ca
#undef DAT_005ca8d4
#undef DAT_005ca8d8
#undef DAT_005ca8dc
#undef DAT_005ca8e6
#undef DAT_005ca8f0
#undef DAT_005ca8fa
#undef DAT_005ca904
#undef DAT_005ca90e
#undef DAT_005ca918
#undef DAT_005caa44
#undef g_tapi_module
#undef DAT_005cab4c
#undef g_tapi_pfn_lineAnswer
#undef DAT_005cab68
#undef g_tapi_pfn_lineClose
#undef g_tapi_pfn_lineDeallocateCall
#undef g_tapi_pfn_lineDrop
#undef g_tapi_pfn_lineGetDevCaps
#undef g_tapi_pfn_lineGetDevConfig
#undef g_tapi_pfn_lineGetID
#undef g_tapi_pfn_lineGetLineDevStatus
#undef g_tapi_pfn_lineInitialize
#undef DAT_005cacd4
#undef g_tapi_pfn_lineMakeCall
#undef g_tapi_pfn_lineNegotiateAPIVersion
#undef g_tapi_pfn_lineOpen
#undef g_tapi_pfn_lineSetDevConfig
#undef DAT_005cad90
#undef g_tapi_pfn_lineSetStatusMessages
#undef g_tapi_pfn_lineShutdown
#undef g_tapi_pfn_lineTranslateAddress
#undef DAT_005cb010
#undef g_fatal_file
#undef DAT_005cb414
#undef DAT_005cb418
#undef DAT_005cb41c
#undef DAT_005cb420
#undef DAT_005cb424
#undef DAT_005cb428
#undef g_saved_orders
#undef g_prio_masks
#undef DAT_005cb588
#undef DAT_005cbc08
#undef DAT_005cbc0c
#undef DAT_005cbc14
#undef DAT_005cbc30
#undef DAT_005cbc34
#undef DAT_005cbc38
#undef DAT_005cbc3c
#undef DAT_005cbc40
#undef DAT_005cbc44
#undef DAT_005cbc50
#undef DAT_005cbc54
#undef DAT_005cbc58
#undef g_event_bit
#undef DAT_005cbc94
#undef DAT_005cbc98
#undef DAT_005cbc9c
#undef DAT_005cbca0
#undef DAT_005cbca4
#undef DAT_005cbca8
#undef DAT_005cbcbc
#undef DAT_005cbcc8
#undef DAT_005cbccc
#undef g_heli_event_bit
#undef g_racer_event_bit
#undef DAT_005cbd0c
#undef DAT_005cbd14
#undef DAT_005cbd1c
#undef g_owners
#undef g_ai_car_params
#undef DAT_005cc590
#undef g_pool_a_nodes
#undef g_pool_a_head
#undef g_pool_b_nodes
#undef g_pool_b_head
#undef g_leader
#undef DAT_005cca18
#undef DAT_005cca1c
#undef g_focus_cop
#undef g_focus_timer
#undef g_slot_pos0
#undef g_aicar_traffic_removed_count
#undef ai_dt
#undef ai_substeps
#undef DAT_005cca48
#undef DAT_005cca4c
#undef DAT_005cca50
#undef DAT_005cca54
#undef DAT_005cca58
#undef DAT_005cca5c
#undef DAT_005cca60
#undef DAT_005cca64
#undef DAT_005cca68
#undef DAT_005cca6c
#undef DAT_005cca70
#undef DAT_005cca74
#undef DAT_005cca7c
#undef DAT_005cca80
#undef DAT_005cca84
#undef DAT_005cca88
#undef DAT_005cca8c
#undef DAT_005cca90
#undef DAT_005cca94
#undef DAT_005cca9c
#undef DAT_005ccaa0
#undef DAT_005ccaa8
#undef DAT_005ccaac
#undef DAT_005ccab0
#undef DAT_005ccab4
#undef DAT_005ccab8
#undef DAT_005ccabc
#undef DAT_005ccac0
#undef DAT_005ccac8
#undef DAT_005ccacc
#undef DAT_005ccad4
#undef DAT_005ccad8
#undef DAT_005ccadc
#undef DAT_005ccae0
#undef DAT_005ccae4
#undef DAT_005ccae8
#undef DAT_005ccaec
#undef DAT_005ccaf4
#undef DAT_005ccaf8
#undef DAT_005ccb00
#undef DAT_005ccb04
#undef DAT_005ccb08
#undef DAT_005ccb0c
#undef DAT_005ccb10
#undef DAT_005ccb14
#undef DAT_005ccb18
#undef DAT_005ccb20
#undef DAT_005ccb24
#undef DAT_005ccb28
#undef ai_heading_cur
#undef ai_heading_err
#undef ai_heading_want
#undef ai_damp
#undef ai_force
#undef DAT_005ccb40
#undef DAT_005ccb44
#undef DAT_005ccb48
#undef g_behind_count
#undef g_ahead_count
#undef g_behind_list
#undef g_ahead_list
#undef g_cop_dist_min
#undef DAT_005ccb94
#undef DAT_005ccb98
#undef g_ar_voice
#undef DAT_005ccdf8
#undef DAT_005ccdfc
#undef g_ar_lastloc
#undef DAT_005cce20
#undef DAT_005cce22
#undef DAT_005cce24
#undef g_prev_sync_state
#undef g_aicar_lane_car_ahead
#undef g_ahead_mid
#undef g_aicar_lane_dist_ahead
#undef g_ahead_mid_dist
#undef g_aicar_lane_car_behind
#undef g_blocker_car
#undef DAT_005cce4c
#undef g_aicar_lane_dist_behind
#undef DAT_005cce54
#undef g_lane_ahead_flag
#undef g_lane_behind_flag
#undef g_aicar_target_lane
#undef g_lane_shift
#undef g_behind_is_cop
#undef g_aicar_lane_score_rows
#undef g_lane_pen_c
#undef DAT_005cce88
#undef DAT_005cce8c
#undef DAT_005cce94
#undef g_score_edge
#undef DAT_005cce9c
#undef DAT_005ccea0
#undef g_score_blocked
#undef g_score_hazard
#undef g_score_obstacle
#undef g_score_speed_opp
#undef g_score_speed_same
#undef g_lane_pen_ee0
#undef g_lane_pen_eec
#undef g_lane_pen_b
#undef g_blk_left
#undef g_blk_mid
#undef g_blk_right
#undef g_lane_pen_f10
#undef g_vote_b
#undef DAT_005ccf28
#undef g_aicar_flag_tracks_7_9
#undef g_cop_cmp_speed
#undef g_aicar_speedfile_disabled
#undef g_aicar_track_param_a
#undef g_aicar_track_param_b
#undef g_aicar_difficulty_scale
#undef g_aicar_start_segment
#undef g_aicar_recip_table
#undef g_aicar_speedfile_speed
#undef g_aicar_speedfile_lane
#undef g_aicar_speedfile_lateral
#undef g_aicar_section_table
#undef g_anim_files
#undef g_anim_inst
#undef g_audio_rnd_tab
#undef g_audio_rnd_left
#undef g_audio_rnd_ntracks
#undef g_audio_cd_poll_last
#undef g_audio_cd_open
#undef g_audio_cd_door_open
#undef g_audio_cd_nodrive
#undef g_audio_cd_flag68
#undef g_audio_cd_flag6c
#undef g_audio_music_src
#undef g_audio_3d_flag
#undef g_audio_cd_ntracks
#undef g_audio_stream_buf
#undef g_audio_stream_info
#undef g_audio_stream_name
#undef g_audio_stream
#undef g_audio_cd_tick_cnt
#undef g_audio_menu_str
#undef DAT_005cebb0
#undef DAT_005cebb4
#undef DAT_005cebb8s
#undef DAT_005cebbc_i
#undef g_amb
#undef DAT_005ceca0
#undef rs_ann_a
#undef rs_ann_b
#undef rs_ann_c
#undef zl_cnt
#undef zl_tgt
#undef DAT_005ced18
#undef DAT_005ced1c
#undef DAT_005ced20
#undef DAT_005ced30
#undef g_airpm
#undef DAT_005ced4c
#undef DAT_005ced9c
#undef DAT_005cedf0
#undef DAT_005cee04
#undef DAT_005cee08
#undef DAT_005cee58
#undef g_racesnd_listener
#undef DAT_005cef84
#undef DAT_005cef90
#undef g_racesnd_voice_state
#undef DAT_005cefc0
#undef pb_bridge_pitch
#undef pb_scrape_counter
#undef pb_last_speed
#undef pc_paused
#undef pb_engine_vol0
#undef pb_engine_vol1
#undef rs_engine_id_c
#undef pc_bank_gain
#undef rs_ann_lap
#undef rs_ann_gap
#undef rs_ann_time
#undef pb_throttle_smooth
#undef DAT_005cf060
#undef rs_slot_flag_cf087
#undef rs_ann_interval
#undef pc_cur_layer
#undef pc_play_count
#undef pb_layers_on
#undef g_racesnd_bank_table
#undef DAT_005cf0a0
#undef DAT_005cf0a4
#undef DAT_005cf0ac
#undef pb_engine_bank
#undef DAT_005cf0b8
#undef pc_bank_ambient
#undef DAT_005cf0c8
#undef g_siren_bank
#undef g_sfx_bank
#undef rs_ann_bank
#undef DAT_005cf0f8
#undef DAT_005cf110
#undef DAT_005cf140
#undef DAT_005cf1d0
#undef DAT_005cf1dc
#undef DAT_005cf1e8
#undef g_racesnd_voice_slots
#undef DAT_005cf1f8
#undef pb_loop_voice0
#undef DAT_005cf258
#undef pb_loop_voice1
#undef DAT_005cf260
#undef g_voice4
#undef g_voice5
#undef g_voice_n
#undef g_beep_handle
#undef g_beep_count
#undef g_beep_target
#undef g_siren_active
#undef g_siren_phase
#undef g_siren_ticks
#undef g_audioeng_state
#undef ae_tables
#undef g_flare_mrc
#undef g_flare_art
#undef g_dyn_bodies
#undef DAT_005cf58c
#undef DAT_005d4b90
#undef g_dyn_count
#undef g_sector_base
#undef DAT_005e05e0
#undef DAT_005e060c
#undef DAT_005e0624
#undef DAT_005e0628
#undef g_skid_first_pos
#undef g_skid_cells
#undef DAT_005e0b18
#undef DAT_005e0b20
#undef DAT_005e0b28
#undef DAT_005e0b30
#undef DAT_005e0b38
#undef DAT_005e0b54
#undef DAT_005e0b5c
#undef DAT_005e0b60
#undef DAT_005e0b64
#undef DAT_005e0b68
#undef DAT_005e0b6c
#undef DAT_005e0b70
#undef DAT_005e0b74
#undef DAT_005e0b78
#undef DAT_006300a8
#undef g_obj_tbl_count
#undef g_obj_tbl_entries
#undef g_prop_tbl_count
#undef g_prop_tbl_entries
#undef g_track_nodes
#undef g_moving_objs
#undef g_load_cursor
#undef g_track_blob
#undef g_quad_tex
#undef DAT_0064f1c0
#undef DAT_0064f2c0
#undef DAT_0064f3c0
#undef g_anim_slots
#undef g_qfs0
#undef g_tex_table
#undef DAT_0064f9d8
#undef g_world_flag
#undef g_view_magic
#undef DAT_00655a50
#undef DAT_00655a54
#undef DAT_00655a78
#undef DAT_00655a88
#undef DAT_00655a8c
#undef DAT_00655ac8
#undef DAT_00655ad8
#undef DAT_00655adc
#undef DAT_00655b94
#undef g_max_sector
#undef g_proj_buf
#undef g_xform_buf
#undef DAT_0065a9c0
#undef g_node_heights
#undef g_track_node_count
#undef g_cam_busy
#undef DAT_0065a9d8
#undef DAT_0065a9ec
#undef DAT_0065a9f0
#undef DAT_0065f810
#undef g_cam_objs
#undef DAT_00660e08
#undef g_cam_e30
#undef DAT_00660e40
#undef DAT_00660e78
#undef g_cam_e80
#undef g_cam_e88
#undef g_cam_e98
#undef g_cam_ec8
#undef g_mode_next
#undef g_cam_dirty
#undef DAT_00660f78
#undef g_fly_cnt
#undef DAT_00660f84
#undef g_fly_node
#undef DAT_00660f8c
#undef g_fly_seg
#undef DAT_00660f94
#undef DAT_00660f98
#undef DAT_00660f9c
#undef DAT_00660fa0
#undef DAT_00660fa4
#undef DAT_00660fa8
#undef DAT_00660fac
#undef DAT_00660fb0
#undef DAT_00660fb4
#undef DAT_00660fb8
#undef DAT_00660fbc
#undef DAT_0066183c
#undef DAT_00661848
#undef DAT_0066189c
#undef DAT_006618a8
#undef DAT_006618fc
#undef g_mode_iter
#undef g_cam_active
#undef g_cam_obj_a
#undef DAT_00661960
#undef DAT_00661964
#undef g_look_dir
#undef g_dbg_flag
#undef g_dbg_val
#undef DAT_00661978
#undef g_flag_66197c
#undef g_cfg_661980
#undef DAT_00661984
#undef DAT_00661988
#undef DAT_0066198c
#undef DAT_006619dc
#undef DAT_00661a04
#undef DAT_00661a08
#undef DAT_00661a0c
#undef DAT_00661a10
#undef DAT_00661a14
#undef DAT_00661a18
#undef DAT_00661a1c
#undef DAT_00661a20
#undef DAT_00661a24
#undef DAT_00661a28
#undef DAT_00661a2c
#undef DAT_00661a30
#undef DAT_00661a34
#undef DAT_00661a38
#undef DAT_00661a3c
#undef DAT_00661a40
#undef DAT_00661a44
#undef DAT_00661a48
#undef DAT_00661a4c
#undef DAT_00661a50
#undef DAT_00661a54
#undef DAT_00661a5c
#undef g_all_car_count
#undef g_661a64
#undef g_cops_a
#undef DAT_00661a6c
#undef g_ai_car_base
#undef g_ai_racer_count
#undef DAT_00661a78
#undef g_num_cops
#undef g_racers_active
#undef g_flag_661a84
#undef g_car_ptrs_all
#undef g_car_ptrs_racers
#undef g_car_ptrs_ai
#undef DAT_00661b48
#undef g_car_ptrs_setup_racers
#undef g_car_ptrs_ai_racers
#undef g_car_ptrs_traffic
#undef g_car_ptrs_cops
#undef g_car_ptrs_racers_nontraffic
#undef g_car_ptrs_cop_racers
#undef DAT_00661d08p
#undef DAT_00661d0c
#undef DAT_00661d10p
#undef DAT_00661d14
#undef g_car_ptrs_all_b
#undef g_car_ptrs_all_c
#undef g_cars
#undef g_carsetup_perf
#undef g_grid_slots
#undef g_start_pos
#undef DAT_00671184
#undef DAT_00671188
#undef DAT_0067118c
#undef DAT_00671190
#undef DAT_00671194
#undef DAT_00671198
#undef DAT_0067119c
#undef DAT_006711a0
#undef DAT_006711a4
#undef DAT_006711a8
#undef DAT_006711ac
#undef DAT_006711b0
#undef DAT_006711b4
#undef DAT_006711b8
#undef DAT_006711bc
#undef DAT_006711c0
#undef DAT_006711c4
#undef DAT_006711c8
#undef DAT_006711cc
#undef DAT_006711d0
#undef DAT_006711d4
#undef DAT_006711d8
#undef DAT_006711dc
#undef DAT_006711e0
#undef DAT_006711e4
#undef DAT_006711e8
#undef DAT_006711ec
#undef DAT_006711f0
#undef DAT_006711f4
#undef DAT_006723f4
#undef DAT_006753f4
#undef DAT_006756f4
#undef DAT_006759f4
#undef DAT_00675cf4
#undef g_lamp_color
#undef g_lamp_level
#undef g_cs_obj
#undef DAT_006760b8
#undef DAT_006760bc
#undef DAT_006760c0
#undef g_blend_a
#undef g_blend_b
#undef g_blend_idx
#undef DAT_006760e0
#undef g_seq_table
#undef g_seq_last
#undef g_seq_idx
#undef DAT_006760fc
#undef DAT_00676100
#undef DAT_00676104
#undef DAT_00676108
#undef DAT_0067610c
#undef DAT_00676110
#undef DAT_00676114
#undef DAT_00676118
#undef DAT_0067611c
#undef DAT_00676120
#undef DAT_00676124
#undef DAT_00676128
#undef g_spot_height
#undef DAT_00676130
#undef DAT_00676134
#undef DAT_00676138
#undef DAT_0067613c
#undef DAT_00676140
#undef DAT_00676144
#undef DAT_00676148
#undef g_chat_cursor_blink
#undef g_chat_pending_list
#undef g_chat_line_list
#undef DAT_00676160
#undef DAT_00676164
#undef g_chat_scroll_pos
#undef g_chat_follow_bottom
#undef g_cdb_pending_flag
#undef g_pend_circuit
#undef g_cdb_pending_178
#undef g_cdb_pending_17c
#undef g_cdb_pending_180
#undef g_cdb_pending_184
#undef g_cdb_pending_188
#undef g_cdb_pending_18c
#undef g_cdb_list_names
#undef g_cdb_list_ids
#undef g_cdb_list_flags
#undef g_cdb_list_colors
#undef g_garage_carids
#undef g_cdb_list_cars
#undef g_cdb_file_players
#undef g_cdb_hdr_buf
#undef g_cdb_path_buf
#undef g_cdb_car_cache
#undef g_cdb_mam_table
#undef g_cdb_man_lines
#undef g_cdb_man_text
#undef g_cdb_man_line_count
#undef g_exc_msg
#undef g_exc_name_buf
#undef DAT_0067f060
#undef DAT_0067f0cc
#undef DAT_0067f138
#undef DAT_0067f158
#undef DAT_0067f178
#undef DAT_0067f198
#undef g_clip_vptr
#undef DAT_0067f3c8
#undef DAT_0067fda0
#undef DAT_0067fdb4
#undef DAT_00680660
#undef g_clip_codes
#undef g_win_x0
#undef g_win_x1
#undef g_win_y0
#undef g_win_y1
#undef g_oc_xmin
#undef g_oc_xmax
#undef g_oc_ymin
#undef g_oc_ymax
#undef g_zfar
#undef g_znear
#undef g_izfar
#undef g_clip_zmax
#undef g_proj_ox
#undef g_proj_oy
#undef g_one
#undef g_recip_tab
#undef g_tick_count_a
#undef g_tick_b0
#undef g_tick_b4
#undef g_tick_active
#undef g_tick_total
#undef g_tick_event
#undef g_pt
#undef g_dots
#undef g_bext
#undef DAT_006813f8
#undef DAT_006813fc
#undef DAT_00681400
#undef DAT_00681404
#undef DAT_00681408
#undef DAT_0068140c
#undef DAT_00681410
#undef DAT_00681414
#undef g_aext
#undef DAT_0068141c
#undef DAT_00681420
#undef DAT_00681424
#undef DAT_00681428
#undef DAT_0068142c
#undef DAT_00681430
#undef DAT_00681434
#undef DAT_00681438
#undef g_rel_a
#undef g_rel_b
#undef g_normal
#undef g_contact
#undef DAT_0068146c
#undef DAT_006816d4
#undef g_blob_handle
#undef g_blob_hdr
#undef g_blob_version
#undef g_blob_size
#undef g_blob_field8
#undef g_anim_last
#undef g_notify_cur
#undef g_notify_base
#undef g_notify_flags
#undef g_spin_angle
#undef g_visible
#undef g_anim_dirty
#undef g_lobby_done
#undef g_xoff
#undef DAT_00681724
#undef DAT_00681726
#undef DAT_00681728
#undef DAT_0068172a
#undef DAT_0068172c
#undef DAT_0068172e
#undef DAT_00681730
#undef DAT_00681736
#undef DAT_00681738
#undef DAT_0068173a
#undef DAT_00681740
#undef DAT_00681742
#undef DAT_00681744
#undef DAT_0068174a
#undef DAT_0068174c
#undef DAT_00681754
#undef DAT_00681756
#undef DAT_0068175e
#undef DAT_00681760
#undef DAT_00681768
#undef DAT_0068176a
#undef DAT_00681772
#undef DAT_00681774
#undef DAT_0068177c
#undef DAT_0068177e
#undef DAT_00681786
#undef DAT_00681788
#undef DAT_00681792
#undef DAT_0068179a
#undef DAT_0068179c
#undef DAT_006817a0
#undef DAT_006817a4
#undef DAT_006817a6
#undef DAT_006817aa
#undef DAT_006817ae
#undef DAT_006817b0
#undef DAT_006817ba
#undef DAT_006817c2
#undef DAT_006817c4
#undef DAT_006817cc
#undef DAT_006817ce
#undef DAT_006817d8
#undef DAT_006817e0
#undef DAT_006817e2
#undef DAT_006817ea
#undef g_hover
#undef g_win_l
#undef g_win_t
#undef g_win_r
#undef g_win_b
#undef g_input_buf
#undef g_buttons
#undef g_version_str
#undef DAT_006818cc
#undef g_heli_cars
#undef g_copter_count
#undef g_copter_viv
#undef DAT_00681de0
#undef DAT_00681de4
#undef DAT_00681de8
#undef DAT_00681dec
#undef DAT_00681df0
#undef DAT_00681df8
#undef DAT_00681dfc
#undef DAT_00681e00
#undef DAT_00681e04
#undef DAT_00681e08
#undef DAT_00681e0c
#undef DAT_00681e10
#undef g_cash_buf
#undef g_msg_text
#undef DAT_00681ee8
#undef DAT_00681f68
#undef DAT_00681fe8
#undef DAT_00682068
#undef DAT_006820b8
#undef DAT_00682108
#undef g_speech_q
#undef g_msg_strs
#undef DAT_00682198
#undef g_value_text
#undef g_upgrade_text
#undef g_sell_text
#undef DAT_006822a0
#undef DAT_006822a4
#undef DAT_006822a8
#undef DAT_006822ac
#undef DAT_006822b0
#undef DAT_006822b8
#undef DAT_00682308
#undef DAT_0068230c
#undef DAT_00682310
#undef DAT_00682318
#undef g_crcirc_circdef
#undef g_sel_screen
#undef DAT_006824c0
#undef DAT_006824c4
#undef DAT_006824c8
#undef DAT_006824cc
#undef DAT_006824d0
#undef g_level
#undef DAT_00682528
#undef DAT_00682728
#undef DAT_00682b28
#undef g_nav_bits
#undef g_joy_state
#undef g_dev_list
#undef g_err_buf
#undef g_err_msgptr
#undef g_spinner_recs
#undef g_spinner_back
#undef DAT_00683628
#undef DAT_00683728
#undef DAT_00683828
#undef DAT_00683a28
#undef g_dlg_mode
#undef g_dlg_x
#undef g_dlg_y
#undef g_dlg_w
#undef g_dlg_h
#undef g_dlg_nitems
#undef g_dlg_focus
#undef g_dlg_caret
#undef g_dlg_hot
#undef DAT_00684a54
#undef g_draw_cb
#undef g_key_cb
#undef g_status_ptr
#undef g_done_cb
#undef g_open_dx
#undef g_open_dy
#undef g_t_start
#undef g_t_spin
#undef g_spin_frame
#undef g_patch_path
#undef g_restart_cmd
#undef g_start_pending
#undef g_backface
#undef g_snd_frame
#undef g_shade_dummy
#undef g_shade_tab_a
#undef g_shade_tab_b
#undef g_shade_ptr_b
#undef g_shade_ptr_g
#undef g_shade_ptr_r
#undef g_render_draw_handler_table
#undef g_sample_x
#undef g_sample_y
#undef g_render_sampled_pixel_rgb
#undef g_sample_pend
#undef g_sample_en
#undef g_sample_buf16a
#undef g_sample_buf16b
#undef g_sample_buf32
#undef g_joy_enumerated
#undef g_joy_prev_btn
#undef g_effect_table
#undef g_dinput
#undef g_mouse_dev
#undef g_kbd_dev
#undef g_joy_dev
#undef g_effect_obj
#undef g_mouse_minx
#undef g_mouse_miny
#undef g_mouse_maxx
#undef g_mouse_maxy
#undef DAT_00689510
#undef DAT_00689514
#undef DAT_00689518
#undef DAT_0068951c
#undef g_mouse_swapped
#undef g_mouse_event
#undef g_cursor_hook
#undef g_dev_table
#undef g_joy_count
#undef g_effect_count
#undef g_axes_scratch
#undef g_rand_prod
#undef g_saved_a
#undef g_saved_c
#undef g_saved_b
#undef g_focus_dd0
#undef g_focus_dd4
#undef g_focus_dd8
#undef g_focus_ddc
#undef g_focus_de0
#undef g_focus_de4
#undef g_music_restart_de8
#undef g_audiotest_active
#undef g_audiotest_voice
#undef g_audiotest_step
#undef g_preview_voice
#undef g_bak_music_b
#undef g_bak_music_a
#undef g_bak_music_d
#undef g_bak_music_c
#undef g_bak_out_mode
#undef g_bak_audiotest
#undef g_audio_cd_pref
#undef DAT_00689e18
#undef g_bak_alt_d04
#undef g_bak_alt_d00
#undef DAT_00689e6c
#undef DAT_00689e70
#undef DAT_00689e74
#undef g_bak_slot0
#undef g_bak_slot1
#undef g_bak_slot2
#undef g_bak_slot3
#undef g_plac_path
#undef rs_car_skip
#undef DAT_00689fc0
#undef DAT_00689fc4
#undef DAT_0068a022
#undef DAT_0068a024
#undef DAT_0068a026
#undef DAT_0068a028
#undef DAT_0068a02a
#undef DAT_0068a02c
#undef DAT_0068a02e
#undef g_cardb_car_count
#undef g_cardb_index_cache
#undef g_cardb_id_to_index
#undef g_cardb_car_list
#undef g_cardb_cur_car
#undef g_cardb_subdir_find_data
#undef g_subdir_name
#undef g_cardb_subdir_find_handle
#undef g_cardb_file_find_data
#undef g_file_name
#undef g_cardb_file_find_handle
#undef g_cardb_list_cursor
#undef g_cardb_dir_path_buf
#undef DAT_0068a5bc
#undef g_cardb_class_lists
#undef g_class_count
#undef g_entry_labels
#undef g_cur_garage_sel
#undef DAT_0068ab04
#undef g_cur_event_sel
#undef g_cardb_event_count
#undef g_cev_id_short
#undef g_cev_names
#undef g_cev_enabled
#undef g_cev_colors
#undef g_cardb_event_ids
#undef g_cash_text
#undef g_car_mode12
#undef g_cardb_opponent_table
#undef g_opp_seq_mode
#undef g_opp_seq_pos
#undef g_blink
#undef g_hover_init
#undef g_menu_strs
#undef DAT_0068c314
#undef DAT_0068c320
#undef DAT_0068c32c
#undef DAT_0068c32e
#undef DAT_0068c330
#undef DAT_0068c332
#undef DAT_0068c334
#undef DAT_0068c336
#undef DAT_0068c338
#undef DAT_0068c33a
#undef DAT_0068c33c
#undef g_ctrl_rows
#undef DAT_0068c344
#undef DAT_0068c3dc
#undef DAT_0068c3de
#undef DAT_0068c3e8
#undef DAT_0068c3ea
#undef g_cancelled
#undef g_axis_base
#undef g_col_x0
#undef g_col_x1
#undef g_col_x2
#undef g_cap_saved
#undef g_cap_key
#undef g_confirm_col
#undef DAT_0068c450
#undef g_hue_texture
#undef DAT_0068c480
#undef DAT_0068c4bc
#undef DAT_0068c4f8
#undef DAT_0068c534
#undef DAT_0068c538
#undef DAT_0068c53c
#undef DAT_0068c540
#undef DAT_0068c544
#undef DAT_0068c548
#undef DAT_0068c54c
#undef DAT_0068c550
#undef DAT_0068c554
#undef DAT_0068c558
#undef DAT_0068c55c
#undef DAT_0068c560
#undef DAT_0068c564
#undef DAT_0068c568
#undef DAT_0068c570
#undef DAT_0068c574
#undef DAT_0068c57c
#undef DAT_0068c580
#undef DAT_0068c584
#undef DAT_0068c588
#undef DAT_0068c590
#undef DAT_0068c5b0
#undef DAT_0068c5c4
#undef DAT_0068c5c8
#undef DAT_0068c5cc
#undef DAT_0068c5d0
#undef DAT_0068c5d8
#undef DAT_0068c5dc
#undef DAT_0068c5e0
#undef DAT_0068c5e4
#undef DAT_0068c5e8
#undef DAT_0068c5ec
#undef DAT_0068c5f0
#undef DAT_0068c5f4
#undef DAT_0068c5f8
#undef DAT_0068c600
#undef DAT_0068c60c
#undef DAT_0068c610
#undef DAT_0068c614
#undef DAT_0068c618
#undef DAT_0068c61c
#undef g_gamelist
#undef DAT_0068c624
#undef DAT_0068c628
#undef DAT_0068c62c
#undef DAT_0068c630
#undef g_sess_timer
#undef g_sess
#undef g_nmodems
#undef g_modemnames
#undef g_opt_mode
#undef g_track_prev
#undef DAT_0068c810
#undef g_opt_a
#undef g_opt_b
#undef g_mg_tick
#undef g_cr_timer
#undef g_cr_slot
#undef g_cr_xmul
#undef g_cr_ymul
#undef g_ui_minigame_state
#undef g_cr_click
#undef g_cr_clicks
#undef g_mg_active
#undef g_ui_minigame_level
#undef g_mg_score
#undef g_mg_high
#undef g_mg_lives
#undef g_mg_hits
#undef g_mg_hit
#undef g_mg_timer
#undef g_mg_px
#undef g_mg_py
#undef g_mg_missx
#undef g_mg_missy
#undef g_menu_screens
#undef g_menu_screen_count
#undef g_menu_entries
#undef g_cur_entry
#undef g_mnuload_string_pool
#undef g_pool_off
#undef g_sld
#undef DAT_007266e8
#undef g_joy_prev_dev
#undef DAT_0072672c
#undef DAT_00726730
#undef DAT_00726780
#undef DAT_007267b4
#undef DAT_007267b8
#undef g_joy_cancel
#undef g_ui_cursor_tick
#undef DAT_00726bc4
#undef DAT_00726bc8
#undef DAT_00726bcc
#undef g_tip_kind
#undef g_tip_lastx
#undef g_tip_lasty
#undef g_tip_x
#undef g_tip_y
#undef g_tip_w
#undef g_tip_h
#undef g_tip_delay
#undef g_tip_alpha
#undef g_ui_tip_text
#undef g_ui_input_fresh
#undef DAT_00726bfc
#undef DAT_00726c00
#undef DAT_00726c04
#undef DAT_00726c08
#undef DAT_00726c0c
#undef g_ui_active
#undef g_ui_mode
#undef g_ui_close_cb
#undef DAT_00726c1c
#undef g_ui_msg_count
#undef g_ui_msg_strs
#undef g_ui_button_disabled
#undef g_ui_rect
#undef DAT_00726c60
#undef DAT_00726c64
#undef DAT_00726c68
#undef DAT_00726c6c
#undef DAT_00726c70
#undef DAT_00726c74
#undef DAT_00726c78
#undef DAT_00726c7c
#undef DAT_00726c80
#undef DAT_00726c84
#undef DAT_00726c88
#undef DAT_00726c8c
#undef DAT_00726c90
#undef DAT_00726c94
#undef DAT_00726c98
#undef g_ui_alpha
#undef g_ui_button_rects
#undef g_ui_button_count
#undef g_ui_button_texts
#undef g_ui_tip_btns
#undef g_ui_col_cx
#undef DAT_00726d00
#undef DAT_00726d04
#undef DAT_00726d08
#undef g_ui_input_len
#undef g_ui_input_max
#undef g_ui_input_buffer
#undef g_ui_input_init
#undef g_ui_extra_button_rects
#undef DAT_00726e20
#undef g_ui_extra_button_count
#undef g_ui_extra_texts
#undef g_ui_extra_state
#undef g_ui_tip_extra
#undef g_list_sel
#undef g_list_count
#undef g_list_rows
#undef g_list_visible
#undef g_list_first
#undef g_list_last
#undef g_list_dragging
#undef g_e7c
#undef g_e80
#undef g_e84
#undef g_e88
#undef g_e8c
#undef g_e90
#undef DAT_00726e94
#undef g_e98
#undef g_list_rowcb
#undef DAT_00726ea0
#undef DAT_00726ea4
#undef g_list_phase
#undef DAT_00726eb0
#undef DAT_00726eb4
#undef DAT_00726eb8
#undef DAT_00726ebc
#undef DAT_00726ec0
#undef DAT_00726ec4
#undef DAT_00726ec8
#undef DAT_00726ecc
#undef DAT_00726ed0
#undef DAT_00726ed4
#undef DAT_00726ed8
#undef DAT_00726edc
#undef DAT_00726ee0
#undef DAT_00726ee4
#undef DAT_00726ee8
#undef DAT_00726eec
#undef g_info_line0
#undef g_info_line1
#undef g_info_line2
#undef g_info_line3
#undef g_ui_save_type
#undef g_save_type_shown
#undef g_ui_save_list
#undef g_save_path
#undef g_save_btn_delete
#undef g_save_btn_load
#undef g_save_fn_save
#undef g_save_fn_exists
#undef g_save_dlg_type
#undef g_saved
#undef g_saved_master
#undef DAT_007274dc
#undef DAT_007274e0
#undef DAT_007274e4
#undef DAT_007274e8
#undef DAT_007274ec
#undef g_gamma_applied
#undef g_mode_ids
#undef DAT_00727524
#undef DAT_00727528
#undef DAT_0072753c
#undef DAT_00728ab8
#undef g_test_sortable
#undef DAT_00728b08
#undef g_sort_grid
#undef dlg_player
#undef dlg_view
#undef dlg_flag0
#undef dlg_speedo
#undef dlg_tach
#undef dlg_rear
#undef dlg_map
#undef dlg_opp
#undef dlg_cop
#undef dlg_time
#undef dlg_damage
#undef bak_rec_a
#undef bak_rec_b
#undef dlg_copy
#undef DAT_00728c24
#undef DAT_00728c28
#undef DAT_00728c2c
#undef DAT_00728c30
#undef DAT_00728c34
#undef DAT_00728c38
#undef DAT_00728c3c
#undef DAT_00728c40
#undef DAT_00728c44
#undef DAT_00728c48
#undef DAT_00728c4c
#undef DAT_00728c50
#undef DAT_00728c54
#undef DAT_00728c58
#undef DAT_00728c5c
#undef DAT_00728c60
#undef DAT_00728c64
#undef DAT_00728c68
#undef DAT_00728c6c
#undef DAT_00728c70
#undef DAT_00728c74
#undef DAT_00728c78
#undef DAT_00728c7c
#undef DAT_00728c80
#undef DAT_00728c84
#undef DAT_00728c88
#undef DAT_00728c8c
#undef DAT_00728c90
#undef DAT_00728c94
#undef DAT_00728c98
#undef DAT_00728c9c
#undef DAT_00728ca0
#undef DAT_00728ca4
#undef DAT_00728ca8
#undef DAT_00728cac
#undef DAT_00728cb0
#undef DAT_00728cb4
#undef DAT_00728cb8
#undef DAT_00728cbc
#undef DAT_00728cc0
#undef g_lowres
#undef g_p1_has_cop
#undef g_p2_has_cop
#undef DAT_00728cd0
#undef g_seg
#undef g_playing
#undef g_last_playing
#undef DAT_00728ce0
#undef g_started
#undef DAT_00728cf0
#undef g_subtitle
#undef DAT_00729270
#undef DAT_0072927c
#undef DAT_00729280
#undef g_fe_alt_render_mode
#undef g_demo
#undef DAT_0072928c
#undef g_cached_qfs
#undef g_cached_file
#undef g_cached_name
#undef g_menu_result
#undef g_menu_current_screen
#undef g_menu_screen_stack
#undef g_pump_result
#undef g_escape_disabled
#undef g_return_target
#undef g_hint_x
#undef g_hint_y
#undef g_hint_w
#undef g_hint_h
#undef g_hint_delay
#undef g_hint_text
#undef g_hover_suspended
#undef g_quit_confirmed
#undef g_panel_arg
#undef g_fxpart_particles
#undef DAT_00729ce0
#undef DAT_00729ce4
#undef DAT_00729ce8
#undef DAT_00729cec
#undef DAT_00729cf0
#undef DAT_00729cf4
#undef DAT_00729cf8
#undef DAT_00729cfc
#undef DAT_00729d00
#undef DAT_00729d10
#undef DAT_00729d14
#undef DAT_00729d18
#undef g_ctrl_ok
#undef DAT_00729d38
#undef DAT_00729d3c
#undef DAT_00729d40
#undef DAT_00729d44
#undef DAT_00729d48
#undef DAT_00729d58
#undef DAT_00729d5c
#undef DAT_00729d60
#undef DAT_00729d64
#undef DAT_00729d68
#undef DAT_00729d78
#undef DAT_00729e78
#undef DAT_00729fc4
#undef g_img_bar_l
#undef g_img_bar_r
#undef g_img_bar_g
#undef g_img_fill_a
#undef g_img_fill_b
#undef g_img_frame
#undef g_img_edge_bot
#undef g_img_edge_top
#undef g_img_anim
#undef g_anim_frame
#undef g_bar_color2
#undef g_msg_ptrs
#undef DAT_0072ae04
#undef DAT_0072ae0c
#undef DAT_0072ae10
#undef DAT_0072ae18
#undef DAT_0072ae20
#undef g_results_flag10
#undef g_cur_sheet
#undef g_career_msg_ptr
#undef g_career_msg_end
#undef g_career_msg_buf
#undef g_sheet_summary
#undef g_sheet_toggle
#undef g_sheet_cascade
#undef g_sheet_hp
#undef g_sheet_records
#undef g_sheet_tourn
#undef g_sheet_cop
#undef g_sheet_perf
#undef g_speech_flags
#undef DAT_0072b3d8
#undef DAT_0072b3e0
#undef g_rec_file
#undef g_rec_table
#undef g_rec_best
#undef g_img_weel
#undef g_img_badg
#undef g_rec_rank
#undef g_rec_key
#undef g_rec_track
#undef g_rec_variant
#undef g_rec_delbtn
#undef DAT_0072b420
#undef DAT_0072b428
#undef DAT_0072b448
#undef DAT_0072b44c
#undef g_fe_repair_car_rec
#undef DAT_0072b4f8
#undef DAT_0072b508
#undef DAT_0072b548
#undef DAT_0072b54c
#undef DAT_0072b550
#undef DAT_0072b554
#undef DAT_0072b558
#undef DAT_0072b55c
#undef DAT_0072b560
#undef DAT_0072b564
#undef DAT_0072b568
#undef DAT_0072b56c
#undef DAT_0072b570
#undef DAT_0072b574
#undef DAT_0072b578
#undef DAT_0072b57c
#undef DAT_0072b580
#undef DAT_0072b584
#undef DAT_0072b588
#undef DAT_0072b58c
#undef DAT_0072b590
#undef DAT_0072b594
#undef DAT_0072b598
#undef DAT_0072b59c
#undef DAT_0072b5a0
#undef DAT_0072b5a4
#undef DAT_0072b5a8
#undef g_fe_last_scancode
#undef g_fe_last_ascii
#undef g_last_key
#undef g_gl_dblclick
#undef g_fe_cur_font
#undef DAT_0072b5c0
#undef DAT_0072b5c4
#undef DAT_0072b5c8
#undef DAT_0072b5cc
#undef DAT_0072b5d0
#undef g_fe_block_arrows
#undef DAT_0072b5d8
#undef DAT_0072b5dc
#undef DAT_0072b640
#undef DAT_0072b644
#undef DAT_0072b64c
#undef DAT_0072b650
#undef DAT_0072b654
#undef DAT_0072b65c
#undef DAT_0072b664
#undef DAT_0072b668
#undef DAT_0072b66c
#undef DAT_0072b670
#undef DAT_0072b674
#undef DAT_0072b678
#undef DAT_0072b680
#undef DAT_0072b684
#undef DAT_0072b68c
#undef DAT_0072b690
#undef DAT_0072b698
#undef DAT_0072b69c
#undef DAT_0072b6a4
#undef DAT_0072b6a8
#undef DAT_0072b6bc
#undef DAT_0072b6d0
#undef DAT_0072b6d4
#undef DAT_0072b6dc
#undef DAT_0072b6e0
#undef DAT_0072b6e4
#undef DAT_0072b6f0
#undef DAT_0072b6f4
#undef DAT_0072b6f8
#undef DAT_0072b6fc
#undef g_namebuf
#undef DAT_0072b800
#undef DAT_0072b810
#undef DAT_0072b814
#undef g_cmpclass
#undef DAT_0072b81c
#undef DAT_0072b820
#undef DAT_0072b824
#undef g_fe_scene_name
#undef g_scenecar
#undef g_scenecar2
#undef g_statpage
#undef DAT_0072b838
#undef DAT_0072b83c
#undef DAT_0072b844
#undef g_cmpcar1
#undef g_cmpcar2
#undef DAT_0072b850
#undef DAT_0072b854
#undef DAT_0072b858
#undef DAT_0072b85c
#undef DAT_0072b860
#undef DAT_0072b864
#undef DAT_0072b868
#undef DAT_0072b86c
#undef DAT_0072b870
#undef DAT_0072b874
#undef DAT_0072b878
#undef DAT_0072b880
#undef DAT_0072b900
#undef DAT_0072b980
#undef g_fe_racers
#undef g_fe_racer_count
#undef g_racer_count1
#undef g_hp_stage
#undef g_msg_id
#undef DAT_00741414
#undef DAT_00741418
#undef DAT_0074141c
#undef DAT_00741420
#undef DAT_00741424
#undef DAT_00741428
#undef g_angle
#undef g_pg_id
#undef g_pg_u
#undef g_pg_v
#undef g_pg_x1
#undef g_pg_y1
#undef g_img_slot
#undef g_flag_slot
#undef g_fade_val
#undef g_fade_state
#undef DAT_0074146c
#undef DAT_00741470
#undef g_event_shown
#undef DAT_00741478
#undef DAT_0074147c
#undef g_dpad_img_a
#undef g_dpad_img_b
#undef g_dpad_base
#undef g_dpad_active
#undef g_msgbuf
#undef g_trans_time
#undef g_pulse_next
#undef g_dd_lastscroll
#undef g_pd_lastscroll
#undef g_pl_opensel
#undef g_trans_state
#undef g_img_7419e8
#undef g_img_7419ea
#undef g_layout_flag
#undef g_focus_flag
#undef g_pulse_phase
#undef g_gl_lastclick
#undef g_gl_lastitem
#undef DAT_00741a00
#undef DAT_00741a04
#undef DAT_00741a08
#undef DAT_00741a40
#undef DAT_00741a44
#undef DAT_00741a48
#undef DAT_00741a4c
#undef DAT_00741a50
#undef DAT_00741a54
#undef DAT_00741a58
#undef g_name_go
#undef g_name_trk
#undef g_name_car
#undef g_sel_car
#undef DAT_00741b84
#undef DAT_00741b88
#undef DAT_00741b8c
#undef DAT_00741b90
#undef DAT_00741b94
#undef DAT_00741b98
#undef DAT_00741b9c
#undef g_car3d_tex_256
#undef g_car3d_car_tex
#undef DAT_00741bb0
#undef g_car3d_exhaust_tex
#undef g_glow_handle
#undef g_car3d_glow_tex
#undef DAT_00741bc0
#undef DAT_00741bc4
#undef DAT_00741bc8
#undef g_car3d_3dobj_archive
#undef g_bd0
#undef DAT_00741bd4
#undef DAT_00741bd8
#undef DAT_00741bdc
#undef DAT_00741be0
#undef DAT_00741bf0
#undef DAT_00741c10
#undef DAT_00741c30
#undef DAT_00741c70
#undef g_fog_amount
#undef g_fog_color
#undef g_ffb_kick_cd
#undef g_ffb_dev
#undef g_ffb_car
#undef g_ffb_airborne
#undef g_ffb_lowpoint
#undef DAT_00741cd4
#undef g_ffb_vib_active
#undef g_ffb_vib_type
#undef g_ffb_vib_mag
#undef g_ffb_jolt_timer
#undef g_ffb_cond_active
#undef g_ffb_surface
#undef g_ffb_kick_limit
#undef g_config_defaulted
#undef DAT_00741d74
#undef DAT_00741d78
#undef DAT_00741d7c
#undef DAT_00741d80
#undef DAT_00741d84
#undef g_used_tables
#undef DAT_00742188
#undef DAT_00742198
#undef DAT_007421a8
#undef g_rec_buf
#undef g_last_rec
#undef g_rec_array
#undef g_loaded_hdr
#undef g_loaded_count
#undef g_loaded_array
#undef g_loaded_flag
#undef g_backup_hdr
#undef DAT_007c3c08
#undef DAT_007c3c0c
#undef g_lang
#undef DAT_007c3c14
#undef g_islan
#undef DAT_007c3c1c
#undef g_password
#undef g_port
#undef g_modem
#undef g_phone
#undef g_addr
#undef g_cam_slot0
#undef g_cam_slot1
#undef g_cam_slot2
#undef g_cam_slot3
#undef g_cycle_modes
#undef DAT_007c3cac
#undef g_mode_enabled
#undef DAT_007c3cb4
#undef DAT_007c3cb8
#undef DAT_007c3cbc
#undef g_cr_paused
#undef g_cr_enabled
#undef g_cr_scroll
#undef g_ui_credits_index
#undef DAT_007c3cd0
#undef DAT_007c3cd8
#undef g_audio_opt_a
#undef g_audio_opt_b
#undef g_cd_mode
#undef g_audio_game_track
#undef g_audio_cd_track_game
#undef g_music_vol
#undef g_audio_menu_state
#undef g_audio_cd_track_menu
#undef g_audio_music_vol_b
#undef g_sfx_volume
#undef g_set_vol_d04
#undef g_set_vol_d08
#undef g_audio_out_mode
#undef g_cardb_audio_slot_a
#undef g_audio_slot_b
#undef g_audio_slot_c
#undef DAT_007c3d1c
#undef DAT_007c3d20
#undef g_sel_w
#undef g_sel_h
#undef DAT_007c3d2c
#undef DAT_007c3d30
#undef DAT_007c3d34
#undef g_flag_7c3d38
#undef g_cfg_7c3d3c
#undef DAT_007c3d40
#undef g_glow_disable
#undef g_cfg_7c3d48
#undef DAT_007c3d4c
#undef g_fov_mode
#undef g_buffers
#undef DAT_007c3d58
#undef g_fov_wide
#undef g_state_2e
#undef g_cfg_7c3d64
#undef g_hud_view_state
#undef g_hud_mode
#undef rs_cfg_3d70
#undef DAT_007c3d74
#undef DAT_007c3d78
#undef DAT_007c3d7c
#undef g_view_ok
#undef DAT_007c3d84
#undef DAT_007c3d88
#undef DAT_007c3db0
#undef DAT_007c3db4
#undef DAT_007c3db8
#undef rs_cam_cfg
#undef g_hud_p1
#undef DAT_007c3dcc
#undef DAT_007c3dd8
#undef DAT_007c3ddc
#undef DAT_007c3de4
#undef DAT_007c3de8
#undef DAT_007c3e10
#undef DAT_007c3e14
#undef DAT_007c3e20
#undef g_hud_p2
#undef DAT_007c3e2c
#undef DAT_007c3e38
#undef DAT_007c3e3c
#undef DAT_007c3e44
#undef DAT_007c3e48
#undef DAT_007c3e70
#undef DAT_007c3e74
#undef g_dev_base
#undef DAT_007c3e8c
#undef g_master_val
#undef g_ffb_set_kick
#undef g_ffb_set_surf
#undef g_ffb_set_rpm
#undef g_ffb_set_cond_a
#undef g_ffb_set_cond_b
#undef g_joy_ndev
#undef DAT_007c4720
#undef g_settings_1p
#undef g_settings_2p
#undef g_settings_2p_b
#undef g_final_unlock
#undef DAT_007c480c
#undef g_s_mask_4810
#undef g_s_mask_4818
#undef g_s_mask_4824
#undef g_hp_table
#undef g_best_lap
#undef g_gamename
#undef DAT_007c4b3c
#undef g_cur_caridx
#undef DAT_007c4b44
#undef cl_my_flag48
#undef g_s_val_b4c
#undef cl_my_col0
#undef cl_my_col1
#undef cl_my_col2
#undef cl_my_col3
#undef g_stat_a
#undef DAT_007c4b58
#undef DAT_007c4b5c
#undef g_confirm_a
#undef g_sel_data_p1
#undef g_player_id
#undef g_name2
#undef g_s_carsel2
#undef DAT_007c4b9c
#undef g_s_val_ba0
#undef DAT_007c4ba4
#undef DAT_007c4ba5
#undef DAT_007c4ba6
#undef DAT_007c4ba7
#undef g_stat_b
#undef DAT_007c4bac
#undef DAT_007c4bb0
#undef g_confirm_b
#undef g_sel_data_p2
#undef DAT_007c4bd8
#undef DAT_007c4bdc
#undef DAT_007c4be0
#undef g_net
#undef g_be8
#undef g_conntype
#undef g_rand_seed
#undef g_trackmode
#undef g_ko_ev_b
#undef g_t_bfa
#undef g_t_c1a
#undef g_ko_ev_a
#undef g_t_c3c
#undef g_t_c5c
#undef g_t_c7c
#undef g_opt_c9c
#undef g_lap_mode
#undef g_pursuit
#undef DAT_007c4ca8
#undef DAT_007c4cac
#undef DAT_007c4cb0
#undef DAT_007c4cb1
#undef g_net_byte
#undef DAT_007c4cb3
#undef g_cb4
#undef g_cb8
#undef g_cbc
#undef g_cc0
#undef g_cc4
#undef g_tune_nitro
#undef g_rbody_sim_flag
#undef DAT_007c4cd0
#undef g_damage_mode
#undef g_hp_mode
#undef g_cur_carid
#undef g_tier_id
#undef g_track
#undef g_opt_ce8
#undef g_lap_count
#undef g_reverse_dir
#undef g_mirror
#undef g_opt_mir
#undef g_opt_dir
#undef g_opt_d00
#undef g_opt_d04
#undef g_opt_d0c
#undef g_opt_d10
#undef g_mode_d14
#undef g_mode_d18
#undef g_level_min
#undef g_level_max
#undef g_local_slot
#undef g_local_slot2
#undef DAT_007c4d2c
#undef g_flags_d30
#undef DAT_007c4d34
#undef g_opt_d38
#undef g_d4d3c
#undef g_net_flag_7c4d40
#undef g_cdb_racer_count
#undef g_net_slots
#undef g_ai_car_limit
#undef DAT_007c4d50
#undef g_ai_car_count
#undef DAT_007c4d58
#undef g_num_traffic
#undef g_num_copters
#undef g_racer_setups
#undef g_start_order
#undef DAT_007c54a8
#undef DAT_007c54ac
#undef DAT_007c54b0
#undef DAT_007c54b4
#undef DAT_007c54b8
#undef DAT_007c54bc
#undef DAT_007c54c0
#undef DAT_007c5ae8
#undef DAT_007c6010
#undef DAT_007c60a0
#undef DAT_007c72a0
#undef DAT_007c84a0
#undef DAT_007c84a4
#undef DAT_007c84a8
#undef DAT_007c84ac
#undef DAT_007c84b0
#undef DAT_007c84b4
#undef DAT_007c84b8
#undef DAT_007c84bc
#undef DAT_007c84c0
#undef DAT_007c84c1
#undef DAT_007c84c2
#undef DAT_007c84c4
#undef DAT_007c84c5
#undef DAT_007c84c6
#undef DAT_007c84c8
#undef DAT_007c84c9
#undef DAT_007c84ca
#undef DAT_007c84cc
#undef DAT_007c84cd
#undef DAT_007c84ce
#undef DAT_007c84d0
#undef DAT_007c850c
#undef DAT_007c8510
#undef DAT_007c8511
#undef DAT_007c8512
#undef DAT_007c8514
#undef DAT_007c8515
#undef DAT_007c8516
#undef DAT_007c8518
#undef DAT_007c851c
#undef DAT_007c857c
#undef DAT_007c8580
#undef DAT_007c8584
#undef DAT_007c8588
#undef DAT_007c858c
#undef DAT_007c8590
#undef DAT_007c8594
#undef DAT_007c8598
#undef DAT_007c859c
#undef DAT_007c85a0
#undef DAT_007c85a4
#undef DAT_007c85a8
#undef DAT_007c85ac
#undef DAT_007c85b8
#undef DAT_007c85bc
#undef DAT_007c85c0
#undef DAT_007c85c4
#undef DAT_007c85c8
#undef DAT_007c85cc
#undef DAT_007c85d0
#undef DAT_007c85d4
#undef DAT_007c85d8
#undef DAT_007c85dc
#undef g_sky_lightning_chance
#undef g_sky_lightning_interval
#undef DAT_007c85e8
#undef DAT_007c85ec
#undef DAT_007c85ed
#undef DAT_007c85ee
#undef DAT_007c85f0
#undef DAT_007c85f4
#undef DAT_007c85f8
#undef g_sky_sun_loaded
#undef DAT_007c8a7c
#undef DAT_007c8a80
#undef DAT_007c8a84
#undef DAT_007c8a88
#undef DAT_007c8a8c
#undef DAT_007c8a90
#undef DAT_007c8a94
#undef DAT_007c8a98
#undef DAT_007c8a9c
#undef g_sky_sun_in_front
#undef DAT_007c8aa4
#undef DAT_007c8aa8
#undef DAT_007c8aac
#undef DAT_007c8ab0
#undef DAT_007c8ab4
#undef DAT_007c8ab8
#undef DAT_007c8abc
#undef DAT_007c8ac0
#undef DAT_007c8ac1
#undef DAT_007c8ac2
#undef DAT_007c8ac4
#undef DAT_007c8ad0
#undef DAT_007c8adc
#undef DAT_007c8b20
#undef g_bg_b
#undef g_bg_g
#undef g_bg_r
#undef DAT_007c8b67
#undef DAT_007c8b68
#undef DAT_007c9354
#undef DAT_007c9b40
#undef DAT_007cb060
#undef DAT_007cb064
#undef DAT_007cb068
#undef g_scale_title
#undef g_scale_a
#undef g_scale_b
#undef g_scale_msg
#undef mm_b07c
#undef mm_b080
#undef DAT_007cb084
#undef mm_b088
#undef mm_b08c
#undef DAT_007cb090
#undef DAT_007cb092
#undef g_tex_ui
#undef DAT_007cb09c
#undef g_tex_default
#undef DAT_007cb0a8
#undef g_tex_alt
#undef DAT_007cb0b4
#undef mm_b0b8
#undef g_hud_layout_pos
#undef g_hud_layout_rects
#undef g_clip_t_u
#undef g_clip_c
#undef g_rects
#undef g_dash_loaded
#undef g_dash_model
#undef DAT_007cbad4
#undef DAT_007cbad8
#undef g_dash_pix_off
#undef g_dash_pix_on
#undef DAT_0080badc
#undef DAT_0080bae0
#undef DAT_0080bae4
#undef DAT_0080bae8
#undef DAT_0080baf0
#undef DAT_0080baf4
#undef DAT_0080baf8
#undef DAT_0080bafc
#undef DAT_0080bb00
#undef DAT_0080bb04
#undef DAT_0080bb08
#undef DAT_0080bb0f
#undef DAT_0080bb10
#undef DAT_0080bb30
#undef DAT_0080e0b0
#undef DAT_00810630
#undef DAT_00810638
#undef DAT_00810648
#undef g_hud_standings_count
#undef DAT_008108bc
#undef DAT_008108d4
#undef g_target_setup
#undef g_target_unk
#undef DAT_00810abc
#undef DAT_00810ae0
#undef mm_pts
#undef mm_npts
#undef mm_norm_scale
#undef mm_off_x
#undef mm_off_z
#undef mm_rect
#undef mm_lines
#undef mm_sin
#undef mm_cos
#undef mm_cx
#undef mm_cy
#undef mm_scale
#undef g_car_colors
#undef mm_clip_flag
#undef mm_sz_5d8
#undef mm_sz_5dc
#undef mm_sz_5e0
#undef mm_sz_5e4
#undef mm_sz_5e8
#undef mm_sz_5ec
#undef mm_sz_5f0
#undef mm_sz_5f4
#undef mm_sz_5f8
#undef mm_sz_5fc
#undef mm_click_n
#undef mm_click
#undef mm_saved_mode
#undef mm_saved_enable
#undef g_repeat_count
#undef g_in_dword
#undef g_remote_in
#undef g_in_byte0
#undef g_in_byte1
#undef g_in_cmd
#undef g_nibble
#undef g_ring
#undef g_ring2
#undef g_in_a0
#undef g_in_a
#undef g_in_a8
#undef g_in_c
#undef g_in_b0
#undef g_in_e
#undef g_frame_timer
#undef g_accel
#undef DAT_0081aac0
#undef DAT_0081ab38
#undef DAT_0081ab3c
#undef g_snd_a
#undef g_snd_b
#undef g_snd_c
#undef DAT_0081ab54
#undef DAT_0081ab58
#undef DAT_0081ab5c
#undef DAT_0081ab64
#undef DAT_0081ab68
#undef DAT_0081ab6c
#undef DAT_0081ab70
#undef DAT_0081ab74
#undef DAT_0081ab78
#undef DAT_0081ab80
#undef DAT_0081ab88
#undef DAT_0081ab8c
#undef DAT_0081ac38
#undef g_key_latch
#undef g_pano_tex
#undef DAT_0081acc4
#undef g_glow_tbl
#undef DAT_0081b008
#undef DAT_0081b00c
#undef g_root
#undef g_loadscr_textw
#undef g_loadscr_redraw
#undef g_loadscr_barx
#undef g_slide_tiles
#undef g_idle_x
#undef g_idle_y
#undef g_vx
#undef g_vy
#undef g_vw
#undef DAT_0081eb40
#undef g_tex_mode
#undef g_nframes
#undef g_nqueued
#undef g_shown
#undef DAT_0081eb54
#undef DAT_0081eb58
#undef DAT_0081eb5c
#undef DAT_0081eb60
#undef g_tilesx
#undef g_tilesy
#undef DAT_0081ebe4
#undef DAT_008213e4
#undef DAT_00821524
#undef g_audio_handle
#undef g_audio_sync
#undef g_clock_base
#undef g_audio_pos
#undef g_drift
#undef g_frame_step
#undef g_mw
#undef g_mh
#undef g_nvideo
#undef g_nkeyskip
#undef g_neskip
#undef g_abort
#undef g_idle_since
#undef g_demo_next
#undef g_cw_cur
#undef g_cw_saved
#undef g_cs_options
#undef g_menucom_session_options
#undef g_menucom_player_info
#undef g_menucom_local_player_pkt
#undef g_menucom_car_attrs
#undef g_slot_flags
#undef g_xfer_path
#undef g_xfer_car_id
#undef g_xfer_name
#undef g_xfer_flags
#undef g_xfer_3b9
#undef g_xfer_class
#undef g_viv_header
#undef cl_mouse_x
#undef cl_mouse_y
#undef g_mouse_evt
#undef g_mouse_path
#undef g_mouse_poll_btn
#undef DAT_00821c48
#undef g_mouse_fsh
#undef g_mrc_header_template
#undef g_mrc_backface_flip
#undef g_mrc_texture_alloc_hook
#undef m_show_flagged
#undef g_mrc_draw_list_head
#undef g_mrc_draw_list_tail
#undef g_mrc_lighting_mode
#undef m_amb_base_r
#undef m_amb_base_g
#undef m_amb_base_b
#undef m_override_tex
#undef DAT_00823cb0
#undef DAT_00823d14
#undef g_net_sess_opt
#undef DAT_00823d48
#undef DAT_00823d6c
#undef g_net_waitflag
#undef g_net_prov_count
#undef g_net_provider
#undef g_net_tcp_ok
#undef g_net_providers
#undef g_net_sess_count
#undef g_net_session_list
#undef g_net_cs
#undef g_net_queue
#undef g_net_peer_addrs
#undef g_net_paused
#undef g_net_deadline
#undef DAT_008244e0
#undef DAT_008244f0
#undef DAT_00824500
#undef DAT_00824650
#undef g_ras_conn
#undef p_RasDialA
#undef g_pRasEnumConnA
#undef p_RasEnumEntriesA
#undef p_RasGetConnectStatusA
#undef p_RasHangUpA
#undef g_pRasProjInfoA
#undef g_pRasErrorStringA
#undef g_ras_entry_count
#undef g_ras_entries
#undef g_switch_flags
#undef g_mad_disabled
#undef DAT_00825d4c
#undef g_demo_blocked
#undef g_quit_type
#undef g_net_done
#undef g_edit_align
#undef DAT_00825d88
#undef DAT_00825d9c
#undef DAT_00825da0
#undef DAT_00825dac
#undef DAT_00825db0
#undef DAT_00825db4
#undef p_NPSDLL_CheckVersionString
#undef p_NPSConnectToServer
#undef p_NPSInitIdleCallback
#undef p_NPSAddCommChannel
#undef p_NPSAddCommChannelAtSlot
#undef p_NPSRequestSlotPosition
#undef p_NPSFreeSlotPosition
#undef p_NPSSetChannelClosed
#undef p_NPSGetSlotList
#undef p_NPSQueryCommChannel
#undef p_NPSCloseCommChannel
#undef p_NPSLogOffServer
#undef p_NPSGetUserList
#undef p_NPSStartGame
#undef p_NPSStartGameServer
#undef p_NPSGetMyUserData
#undef p_NPSSetMyUserData
#undef p_NPSSendMessage
#undef p_NPSSendLoggedMessage
#undef p_NPSSendCommand
#undef p_NPSGetUserCount
#undef p_NPSGetCommChannelCount
#undef p_NPSGetUserData
#undef p_NPSGetLastCommError
#undef p_NPSGetUsersOnServer
#undef p_NPSInitializeCommProfile
#undef p_NPSGetCommProfile
#undef p_NPSGetReadyList
#undef p_NPSReadGameMessage
#undef p_NPSGetServerList
#undef p_NPSSetHeartbeatTimeout
#undef p_NPSGetHeartbeatTimeout
#undef p_NPSSetCommChannelData
#undef p_NPSGetCommChannelData
#undef p_NPSSendFileToPlugIn
#undef p_NPSBootUserFromChannel
#undef p_NPSLocatePlayer
#undef p_NPSTerminateGameServer
#undef p_NPSGetGameServersList
#undef p_NPSStartGameServerOnHost
#undef p_NPSGetRIFFList
#undef p_NPSGetServerInfo
#undef p_NPSSetCommChannelFlags
#undef p_NPSSetServerFlags
#undef p_NPSSetTimeoutRate
#undef p_NPSUserLogin
#undef p_NPSLogOutUser
#undef p_NPSLogOutGameUser
#undef p_NPSCreateEaAccount
#undef p_NPSUpdateEaAccount
#undef p_NPSGetFirstGamePersona
#undef p_NPSGetNextGamePersona
#undef p_NPSSelectGamePersona
#undef p_NPSCreateGamePersona
#undef p_NPSUpdateGamePersona
#undef p_NPSDeleteGamePersona
#undef p_NPSGetPersonaInfo
#undef p_NPSGetPersonaInfoByName
#undef p_NPSUpdateGameBlob
#undef p_NPSGetFirstBuddy
#undef p_NPSGetNextBuddy
#undef p_NPSAddToBuddyList
#undef p_NPSAddToBuddyListByName
#undef p_NPSRemoveFromBuddyList
#undef p_NPSClearBuddyList
#undef p_NPSGetBuddyInfo
#undef p_NPSGetBuddyInfoByName
#undef p_NPSGetGameVersion
#undef p_NPSGetNextServer
#undef p_NPSGetGenericHighScoreData
#undef p_NPSPutGenericHighScoreData
#undef p_NPSDeleteGenericHighScoreData
#undef p_NPSGetFirstServerData
#undef p_NPSGetNextServerData
#undef p_NPSGetPlayerRank
#undef p_NPSGetGenericFieldRanking
#undef p_NPSGetFirstTopPlayer
#undef p_NPSGetNextTopPlayer
#undef p_NPSGetFirstLeaderBoard
#undef p_NPSGetNextLeaderBoard
#undef p_NPSFileBugReport
#undef p_NPSLOGINCLIENTDLL_CheckVersionString
#undef p_NPSGetMail
#undef p_NPSSendMail
#undef p_NPSGetFirstMail
#undef p_NPSGetNextMail
#undef p_NPSDeleteMail
#undef p_AnalyzeInit
#undef p_AnalyzeClose
#undef p_AnalyzeSetInternals
#undef p_AnalyzeSetProtocol
#undef p_AnalyzeProtocolInit
#undef p_AnalyzeProtocolClose
#undef p_AnalyzeProtocolPing
#undef p_AnalyzeLatency
#undef p_AnalyzeThroughput
#undef p_AnalyzeHops
#undef p_SetVerboseMode
#undef p_SetLobbyMode
#undef p_GetLastNPSError
#undef p_GetErrorString
#undef p_ConnectToLobbyServer
#undef p_DisconnectFromLobbyServer
#undef p_ChangeUserInformation
#undef p_GetLobbyUserInformation
#undef p_SetLobbyUserInformation
#undef p_RequestPingUpdate
#undef p_FindLobbyCommID
#undef p_ConnectToRoomServer
#undef p_SetRoomServerSleep
#undef p_SetRoomClosed
#undef p_SetLobbyServerSleep
#undef p_DisconnectFromRoomServer
#undef p_ChangeToRoom
#undef p_ChangeToRoomAtSlot
#undef p_ConnectToRoomLobby
#undef p_ChangeToCreatedRoom
#undef p_ChangeToCreatedRoomAtSlot
#undef p_ChangeRoomInformation
#undef p_BootUserFromRoom
#undef p_LeaveRoom
#undef p_SendChatToRoom
#undef p_SendChatToUserInRoom
#undef p_SendChatToUsersInRoom
#undef p_SendChatToLobby
#undef p_SendChatToBuddy
#undef p_SendLoggedChatToRoom
#undef p_SendLoggedChatToUserInRoom
#undef p_SendLoggedChatToUsersInRoom
#undef p_SendLoggedChatToLobby
#undef p_SendLoggedChatToBuddy
#undef p_RoomReadyPlayer
#undef p_StartGameServer
#undef p_GetGameServerInfo
#undef p_RegisterChatCallbacks
#undef p_RegisterListCallbacks
#undef p_RegisterStatusCallbacks
#undef p_RegisterFindCallbacks
#undef p_GetCurrentRoomName
#undef p_GetLobbyUserCount
#undef p_GetRoomServerUserCount
#undef p_GetRoomUserCount
#undef p_GetFirstLobby
#undef p_StartSinglePlayerGame
#undef p_KickUserOutOfSystem
#undef p_KickUserOutOfRoom
#undef p_SendSystemMessageToRoom
#undef p_SendChatToAllUsersLoggedIn
#undef p_SendLoggedChatToAllUsersLoggedIn
#undef p_ExitCommunicate
#undef p_InitCommunicate
#undef p_NPSClientDLL_CheckVersionString
#undef p_GetRoomListFromPartialName
#undef p_GetLobbyListFromPartialName
#undef p_GetUserListFromPartialName
#undef p_UpdateLobbyList
#undef p_UpdateRoomList
#undef p_UpdateRoomUserList
#undef p_GetRoomUpdate
#undef p_SetAnalyzeConnectionRange
#undef p_UpdateRoomSlotList
#undef p_RoomRequestSlot
#undef p_RoomFreeSlot
#undef p_NPSPush_EnQPatch
#undef p_NPSPush_EnQSystemPatch
#undef p_NPSPush_DeQPatch
#undef p_NPSPush_StartUpdates
#undef p_NPSPush_GetStatus
#undef p_NPSPush_GetUpdateStatus
#undef p_NPSPush_GetPath_PBA
#undef p_NPSPush_Cancel
#undef p_NPSPush_Abort
#undef g_dll_refcnt
#undef g_dll_module
#undef g_dll_path
#undef g_packet_conns
#undef g_pkt_tbl_c0
#undef g_net_conns_dirty
#undef g_dirty_options
#undef g_dirty_players
#undef g_hs_flag_ce
#undef g_peer_reply
#undef g_dirty_8264da
#undef g_peer_slots
#undef g_net_pending
#undef g_is_host
#undef g_net_abort
#undef g_latency
#undef g_net_abort2
#undef g_flag_6514
#undef g_d6518
#undef g_d651c
#undef g_packet_peer_conns
#undef g_packet_session_info
#undef g_crit_sect
#undef g_ack_lock
#undef g_driver_path
#undef g_tmp_828610
#undef DAT_00828614
#undef DAT_00828618
#undef DAT_0082861c
#undef g_cfg_line_count
#undef g_cfg_keybuf
#undef DAT_00828690
#undef g_variant
#undef DAT_0082879c
#undef DAT_008287a0
#undef DAT_008287a4
#undef g_language
#undef DAT_008287bc
#undef g_render_flags
#undef DAT_008287c4
#undef g_render_mode
#undef g_gfx_zbuf
#undef g_render_ready
#undef g_gfx_fog
#undef DAT_008287d8
#undef g_fpu_skip
#undef DAT_008287e0
#undef DAT_008287e4
#undef DAT_008287e8
#undef g_driver_dir
#undef DAT_00828820
#undef g_event_text
#undef g_cash_target
#undef g_cash_pending
#undef g_cash_running
#undef g_cash_step
#undef g_slide_anim
#undef DAT_008288c2
#undef g_slide_flag
#undef g_cur_page
#undef g_header_text
#undef g_trophy_title
#undef g_event_title
#undef g_repair_total
#undef g_sfx_handle
#undef DAT_00828e54
#undef g_cardraw_player_mrc
#undef g_last_frame
#undef DAT_00828f5c
#undef DAT_00828f5e
#undef DAT_00828f60
#undef DAT_00828f68
#undef DAT_00828f6c
#undef DAT_00828f70
#undef DAT_00828f74
#undef DAT_00828f78
#undef DAT_00828f7c
#undef DAT_00828f80
#undef DAT_00828f84
#undef DAT_00828f88
#undef DAT_00828fc8
#undef DAT_00828fcc
#undef g_node_base
#undef g_node_limit
#undef g_arena_cursor
#undef mm_hud_flag2
#undef g_list_head
#undef g_list_tail
#undef g_view_id
#undef g_view_arg
#undef g_cur_list
#undef g_empty_list
#undef g_cursor_timer
#undef DAT_00829064
#undef DAT_00829068
#undef g_mouse_btn
#undef DAT_00829070
#undef g_wr_pos
#undef g_cur_blk
#undef DAT_0082907c
#undef g_end_time
#undef g_playback_mode
#undef DAT_008290a8
#undef g_ui_toggle
#undef g_playback_speed
#undef DAT_008290b4
#undef g_ui_cam
#undef g_playback_evt
#undef g_ui_cam_dirty
#undef g_ui_cam_req
#undef g_ui_sel
#undef DAT_008290cc
#undef DAT_008294cc
#undef DAT_008294d0
#undef DAT_008294d4
#undef DAT_008294d8
#undef DAT_008294dc
#undef DAT_008295ec
#undef DAT_0082a5cc
#undef DAT_0082a72c
#undef DAT_0082ae90
#undef DAT_0082ae94
#undef g_rle_buf
#undef DAT_00848e98
#undef g_out_enc
#undef g_out_dec
#undef DAT_008524f8
#undef g_replay_path
#undef DAT_00852640
#undef DAT_00852644
#undef DAT_00852648
#undef DAT_00852650
#undef DAT_008526a0
#undef DAT_008526a4
#undef DAT_008526a8
#undef g_psel
#undef DAT_008526b0
#undef g_pbuf
#undef DAT_008526b8
#undef g_lbuf
#undef g_lsel
#undef DAT_008526d0
#undef DAT_008526d4
#undef DAT_008526d8
#undef DAT_008526dc
#undef DAT_008526e0
#undef DAT_008526e4
#undef DAT_008526e8
#undef g_shifttxt
#undef DAT_00852754
#undef g_list
#undef g_selentry
#undef g_versions
#undef g_opt_27c4
#undef g_title
#undef g_saved_track
#undef g_settings_cur
#undef npsq_err_buf
#undef npsq_err_ptr
#undef npsq_analyzed
#undef npsq_menu_str
#undef npsq_wait_buf
#undef g_prec
#undef g_pname
#undef cl_my_stat0
#undef cl_my_stat1
#undef g_pid
#undef DAT_00852e34
#undef DAT_00852e3c
#undef DAT_00852e40
#undef DAT_00852e44
#undef DAT_00852e48
#undef DAT_00852e4c
#undef DAT_00852e50
#undef DAT_00852e54
#undef DAT_00852e58
#undef DAT_00852e5c
#undef DAT_00852e60
#undef DAT_00852e64
#undef DAT_00852e68
#undef DAT_00852e6c
#undef DAT_00852e70
#undef DAT_00852e98
#undef g_2edc
#undef g_ready
#undef cl_my_ping
#undef g_lobbyname
#undef g_roomname
#undef g_roompass
#undef g_row_pwflag
#undef g_settings_rx
#undef DAT_00853261
#undef g_row_state
#undef g_err
#undef g_payload
#undef g_payname
#undef g_req_password
#undef g_settings_tx
#undef g_8535ac
#undef DAT_008535bc
#undef npsq_thread
#undef npsq_started
#undef npsq_busy
#undef npsq_dll_ok
#undef DAT_008535e0
#undef npsq_login_id
#undef npsq_persona_id
#undef npsq_server_hnd
#undef npsq_server_port
#undef npsq_server_name
#undef npsq_has_conn
#undef npsq_persona_nm
#undef npsq_room_name
#undef npsq_flag_7c
#undef DAT_00853680
#undef DAT_00853698
#undef npsq_cfg_f798
#undef npsq_cfg_f99c
#undef g_surf_w
#undef g_surf_h
#undef DAT_008539ac
#undef g_stepcnt
#undef DAT_008539d0
#undef g_bx
#undef g_by
#undef g_bw
#undef g_bh
#undef g_cx
#undef g_cy
#undef g_cw
#undef g_ch
#undef DAT_00853a10
#undef g_a20
#undef g_a24
#undef g_a28
#undef g_a2c
#undef DAT_00853a30
#undef g_a40
#undef g_a48
#undef DAT_00853a50
#undef DAT_00853a70
#undef g_screen_rect
#undef g_scr_w
#undef g_scr_h
#undef DAT_00853ab0
#undef DAT_00853ad0
#undef g_sim_split_y
#undef g_msg_text_a
#undef g_msg_text_b
#undef g_peer_info
#undef g_peer_time
#undef g_peer_name
#undef g_sim_mouse_x
#undef g_sim_mouse_y
#undef g_sim_minimap_sv
#undef g_sim_restart
#undef g_race_over
#undef g_sim_quit
#undef g_nav_enable_a
#undef g_sim_pause_until
#undef g_sim_audio_off
#undef g_sim_target_tick
#undef g_net_time
#undef g_853b38
#undef g_sim_net_quit
#undef g_853b40
#undef g_sim_clk_prev
#undef g_sim_tick_prev
#undef g_sim_clk_now
#undef g_sim_clk_delta
#undef g_sim_tick_delta
#undef g_net_sync_on
#undef g_frame_tick
#undef g_race_end_time
#undef g_frame_start
#undef g_sim_input_frame
#undef g_slide
#undef g_menu_active
#undef g_ovlpanel
#undef g_sim_flag78
#undef g_sim_skip_draw
#undef g_sim_shot_n
#undef g_sim_mouse_xx
#undef g_sim_mouse_yy
#undef g_sim_mouse_btn
#undef g_cblist
#undef g_sim_cblist_a
#undef g_sim_slow
#undef g_sim_settings
#undef g_ns_key_repeat
#undef g_ns_last_key
#undef g_ns_in_type
#undef g_ns_in_lag
#undef g_ns_in_state
#undef g_ns_lock
#undef g_ns_pause_flag
#undef g_ns_resume_flag
#undef g_ns_lead_frames
#undef g_ns_frame_limit
#undef g_ns_active
#undef g_ns_chunk_off
#undef g_ns_chunk_buf
#undef g_click_prev
#undef g_slide_prev_time
#undef g_layout
#undef g_peek_flag
#undef g_slide_x
#undef g_sync_current
#undef DAT_008554d0
#undef DAT_008564d0
#undef g_sync_consumed
#undef g_sync_queued
#undef g_sync_thr_a
#undef g_sync_thr_b
#undef g_sync_thr_c
#undef g_sync_peak_lag
#undef g_skid_outverts
#undef g_skid_bufs
#undef g_skid_tmpverts
#undef g_prop_pool
#undef g_prop_table
#undef g_prop_count
#undef g_overlay_zref
#undef DAT_0086fa90
#undef DAT_0086fa94
#undef DAT_0086fa98
#undef DAT_0086fa9c
#undef g_prim_zref0
#undef g_prim_zref2
#undef g_prim_zref1
#undef g_prim_zref3
#undef g_zdepth_bias
#undef DAT_0086fab4
#undef g_overlay_list
#undef g_far_buckets
#undef g_near_buckets
#undef g_sort_buckets
#undef g_netsync_state
#undef g_clear_3c
#undef g_clear_40
#undef g_snd_handle
#undef g_snd_handle2
#undef g_snd_dist_handle
#undef g_snd_impact_handle
#undef g_snd_active
#undef DAT_0087ee60
#undef DAT_0087ee64
#undef DAT_0087ee68
#undef g_snd_type
#undef g_snd_qcount
#undef DAT_0087ee7c
#undef DAT_0087ee80
#undef g_snd_impact_flag
#undef g_snd_impact_vol
#undef g_snd_queue0
#undef g_snd_queue1
#undef g_snd_dist_id
#undef g_snd_dist_on
#undef g_snd_impact_on
#undef DAT_0087f334
#undef DAT_0087f338
#undef DAT_0087f33c
#undef DAT_0087f340
#undef DAT_0087f344
#undef DAT_0087f348
#undef DAT_0087f34c
#undef DAT_0087f354
#undef DAT_0087f358
#undef g_spike_slots
#undef DAT_0087f398
#undef DAT_0087f39c
#undef DAT_0087f3b0
#undef DAT_0087f5e4
#undef DAT_0087f5ec
#undef DAT_0087f6ac
#undef DAT_0087f76c
#undef DAT_0087f7e0
#undef DAT_0087f7e1
#undef DAT_0089236c
#undef DAT_0089812c
#undef DAT_008981ac
#undef DAT_008981b8
#undef DAT_008981c4
#undef DAT_00898acc
#undef DAT_00898ad4
#undef g_ranked_count
#undef g_stream_request_generation
#undef g_dropdown_tick
#undef g_dropdown_prev
#undef g_font_no_draw
#undef g_font_scale
#undef g_font_is_320
#undef g_font_scale_saved
#undef g_font_scale_requested
#undef g_font_queued_text
#undef g_font_queued_count
#undef g_font_object
#undef g_font_data
#undef DAT_0089a344
#undef DAT_0089a346
#undef DAT_0089a348
#undef g_text_table
#undef g_tex_index
#undef DAT_008aa354
#undef DAT_008aa358
#undef DAT_008aa360
#undef DAT_008aa36c
#undef g_skid_palette
#undef DAT_008aa384
#undef DAT_008aa390
#undef DAT_008aa39c
#undef DAT_008aa3a0
#undef DAT_008aa3a8
#undef DAT_008aa3ac
#undef DAT_008aa3b8
#undef DAT_008aa3c4
#undef DAT_008aa3c8
#undef DAT_008aa3cc
#undef DAT_008aa3d0
#undef DAT_008aa3d8
#undef DAT_008aa3dc
#undef DAT_008aa3e8
#undef DAT_008aa3f4
#undef DAT_008aa400
#undef DAT_008aa404
#undef DAT_008aa460
#undef DAT_008aa46c
#undef DAT_008aa470
#undef DAT_008aa478
#undef DAT_008aa484
#undef g_thrashed_atlas_grid
#undef g_last_frame_tick
#undef g_thrashed_tile_table
#undef g_atlas_next_tile
#undef g_thrashed_image_slots
#undef g_thrashed_image_count
#undef g_cursor_enabled
#undef g_thrashed_clear_guard
#undef g_thrashed_cursor_textures
#undef g_thrashed_cursor_type
#undef g_cursor_prev
#undef g_cursor_tick
#undef g_thrashed_cursor_frame
#undef g_thrashed_cursor_hotspots
#undef DAT_008adc08
#undef g_sector_tbl
#undef g_skid_wheels
#undef cl_poll_time
#undef cl_tab_index
#undef g_chatlist_tab_ptr
#undef g_chatlist_players
#undef cl_area
#undef cl_hdr_rect
#undef DAT_008af420
#undef cl_unk_4e0
#undef g_chatlist_xoff
#undef cl_sel
#undef cl_hover_x
#undef cl_hover_y
#undef cl_hover_on
#undef cl_hover_timer
#undef cl_hover_id
#undef cl_hover_entry
#undef g_chatlist_selected_count
#undef cl_sel_ids
#undef DAT_008af960
#undef g_carspec_table_p1
#undef g_carspec_table_p2
#undef g_path_buf
#undef g_wall_rand_sel
#undef g_wall_movie_on
#undef g_wall_timer
#undef g_wall_alpha
#undef DAT_008b0f88
#undef g_wall_movie_sel
#undef DAT_008b0f94
#undef DAT_008b0f98
#undef g_wall_variant4
#undef g_wall_fill_flag
#undef g_wall_row_base
#undef DAT_008b0fa8
#undef g_wall_tile_tbl
#undef g_tex_corner
#undef g_tex_edge
#undef g_wall_still_only
#undef w_view_state
#undef w_coverage
#undef g_weather_id
#undef g_weather_pct
#undef w_zone_a
#undef w_zone_b
#undef w_zone_c
#undef w_fade_a
#undef w_fade_b
#undef w_fade_c
#undef w_fade_d
#undef g_weather_kind
#undef w_p_size
#undef w_max_count
#undef w_color
#undef w_zone_start
#undef w_zone_end
#undef w_zone_ramp
#undef w_wind_off
#undef w_fade_base
#undef w_far
#undef w_inv_far
#undef w_box_top
#undef w_box_bottom_neg
#undef w_box_half
#undef w_box_ymin
#undef w_box_ymax
#undef w_box_yrange
#undef w_velocity
#undef w_splash_count
#undef w_splash_life
#undef w_splash_size
#undef w_splash_alpha
#undef w_last_update
#undef DAT_008b1c30
#undef DAT_008b1c3c
#undef w_pstate
#undef w_ppos
#undef w_proj
#undef w_splash
#undef g_ddo_vidcnt
#undef g_ddo_createcnt
#undef g_ddo_x
#undef g_ddo_y
#undef g_ddo_width
#undef g_ddo_height
#undef g_ddo_doubled
#undef g_ddovl_mode
#undef g_ddovl_surface
#undef g_heap_arena_table
#undef g_heap_arena_copy
#undef g_thread_main_handle
#undef g_thread_main_id
#undef g_main_info_done
#undef DAT_009e6cb4
#undef g_tickreg
#undef g_period16
#undef g_resolution
#undef g_next_time
#undef g_timer_user_callback
#undef g_timer_event
#undef g_cbthread
#undef g_timer_mm_id
#undef g_frac
#undef g_cb_event
#undef g_running
#undef g_pit_accum
#undef g_timer_thread
#undef g_ms_count
#undef g_ticks
#undef g_snd_timer_armed
#undef g_snd_activate_set
#undef g_snd_exit_registered
#undef g_snd_thread_flag
#undef g_snd_drv_flags
#undef g_snd_thread_result
#undef g_snd_start_arg
#undef g_mix_rate
#undef g_snd_word_9e6d72
#undef p_iSNDdirectcaps
#undef p_iSNDdirectstart
#undef p_iSNDdirectstop
#undef p_iSNDdirectmixlatency
#undef p_iSNDdirectrecordstart
#undef p_iSNDdirectrecordpacket
#undef p_iSNDdirectrecordstop
#undef p_iSNDdirectfxinit
#undef p_iSNDdirectserve
#undef p_iSNDdirectcreate3dbuf
#undef p_iSNDdirectremovebuf
#undef p_iSNDdirectplay3d
#undef p_iSNDdirectpos3d
#undef p_iSNDdirectvol
#undef p_iSNDdirectfxlevel
#undef p_iSNDdirectrate
#undef p_iSNDdirectstopbuf
#undef g_snd_pre_start_cb
#undef DAT_009e6dc0
#undef DAT_009e6dc5
#undef g_snd_driver_module
#undef DAT_009e6fc4
#undef DAT_009e7041
#undef g_stream_owner
#undef DAT_009e7064
#undef g_dir_len
#undef g_dir_buf
#undef g_full_path
#undef DAT_009e7390
#undef DAT_009e7790
#undef DAT_009e7f90
#undef g_mix_flag
#undef DAT_009e7f98
#undef p_THRASH_drawpointmesh
#undef p_THRASH_drawpointstrip
#undef p_THRASH_drawlinestrip
#undef p_THRASH_drawlinemesh
#undef p_THRASH_drawpoint
#undef p_THRASH_writerect
#undef p_THRASH_treset
#undef p_THRASH_drawtristrip
#undef p_THRASH_readrect
#undef p_THRASH_drawtrimesh
#undef p_THRASH_drawline
#undef p_THRASH_clip
#undef p_THRASH_drawquadmesh
#undef p_THRASH_restore
#undef p_THRASH_settexture
#undef p_THRASH_window
#undef p_THRASH_pageflip
#undef p_THRASH_selectdisplay
#undef p_THRASH_sync
#undef p_THRASH_drawquad
#undef p_THRASH_flushwindow
#undef p_THRASH_lockwindow
#undef p_THRASH_setvideomode
#undef p_THRASH_unlockwindow
#undef p_THRASH_drawtrifan
#undef p_THRASH_tupdate
#undef p_THRASH_talloc
#undef p_THRASH_setstate
#undef p_THRASH_clearwindow
#undef p_THRASH_drawtri
#undef p_THRASH_init
#undef p_THRASH_about
#undef p_THRASH_is
#undef g_recip_tbl
#undef g_kbd_queue
#undef g_msg_table
#undef DAT_009e94b0
#undef g_kbd_head
#undef DAT_009e94c8
#undef g_kbd_tail
#undef g_kbd_size
#undef g_kbd_raw_mode
#undef g_kbd_scan
#undef DAT_009e94e0
#undef DAT_009e94f0
#undef DAT_009e94f4
#undef DAT_009e94f8
#undef DAT_009e9500
#undef g_async_reader
#undef g_thread_rec
#undef g_yuv_b
#undef g_yuv_g
#undef g_yuv_r
#undef g_yuv_t3
#undef g_yuv_t5
#undef g_yuv_t7
#undef g_yuv_bpp_cached
#undef g_timer_callbacks
#undef g_thread
#undef g_timer_cs
#undef g_mad_dcscale
#undef g_mad_clamp
#undef DAT_009eabe8
#undef DAT_009eace8
#undef g_mad_vlc
#undef g_mad_tab1
#undef g_mad_tab2
#undef g_mad_tab0
#undef DAT_009ebee8
#undef g_mad_ready
#undef g_mad_bitbuf
#undef g_mad_flag
#undef g_mad_bitcnt
#undef g_mad_ptr
#undef g_ntrans_providers
#undef g_nt_ent
#undef g_ntrans_session_list
#undef g_conn_list_closing
#undef g_conn_list_open
#undef DAT_009ec390
#undef g_adv_thread
#undef g_adv_done
#undef g_adv_running
#undef g_adv_socket
#undef g_adv_value
#undef g_adv_sockaddr
#undef g_adv_pkt
#undef g_adv_pkt_name
#undef g_adv_pkt_addr
#undef g_adv_pkt_tail
#undef DAT_009ed410
#undef g_tcp_mtu
#undef g_exit_fns
#undef g_exit_count
#undef DAT_009ed630
#undef DAT_009ed634
#undef DAT_009ed638
#undef g_argv
#undef g_mutex
#undef DAT_009ed648
#undef g_app_active
#undef g_com_obj
#undef DAT_009ed658
#undef DAT_009ed65c
#undef g_mode_table
#undef DAT_009ed664
#undef DAT_009ed668
#undef g_cur_bpp
#undef DAT_009ed670
#undef DAT_009eda84
#undef DAT_009eda85
#undef DAT_009eda86
#undef DAT_009eda87
#undef g_ddraw_locked
#undef g_flag_eda94
#undef DAT_009eda98
#undef DAT_009edaa0
#undef DAT_009edaa4
#undef g_hwnd
#undef g_bpp_byte
#undef g_fullscreen
#undef DAT_009edab2
#undef g_flag_ab3
#undef DAT_009edab4
#undef g_flag_ab6
#undef DAT_009edab7
#undef DAT_009edab8
#undef DAT_009edabc
#undef g_com_count
#undef DAT_009edad0
#undef DAT_009edad4
#undef g_mouse_max_y
#undef g_mouse_max_x
#undef g_mouse_zero
#undef g_mouse_min_x
#undef g_mouse_min_y
#undef g_mouse_extra
#undef g_aio_channels
#undef g_aio_reqpool
#undef g_aio_cache_list
#undef g_aio_cs
#undef g_aio_cache_seq
#undef g_aio_free_list
#undef DAT_009edb40
#undef DAT_009edb74
#undef g_t_thread_handle
#undef g_t_thread_id
#undef g_t_hlineapp
#undef g_t_props
#undef g_t_incoming
#undef g_t_hline
#undef g_t_ndevs
#undef g_t_link
#undef g_t_devcaps
#undef g_t_apiver
#undef g_t_hcall
#undef g_t_numdevs
#undef g_t_commh
#undef g_t_devtab
#undef g_t_flag
#undef g_t_state
#undef g_t_log
#undef g_serial_rx_cb
#undef s_crinc
#undef s_cbinc
#undef s_cginc
#undef s_rdp
#undef s_cdp
#undef s_cindex
#undef s_crgbp
#undef s_gcenter
#undef DAT_009eecb0
#undef s_bcenter
#undef s_colormax
#undef s_xsqr
#undef s_gdp
#undef s_cdist
#undef s_rcenter
#undef s_rdist
#undef s_rrgbp
#undef s_grgbp
#undef s_gdist
#undef s_gstride
#undef s_rstride
#undef s_rxx
#undef s_g0
#undef s_gmin
#undef s_gmax
#undef s_gxx0
#undef s_gxx
#undef s_gcdist
#undef s_gcdp
#undef s_gcrgbp
#undef s_b0
#undef s_bmin
#undef s_bmax
#undef s_bxx0
#undef g_fill_color
#undef DAT_009eed3c
#undef snd_ready_flag
#undef g_snd_master_vol
#undef g_snd_byte_9ef372
#undef g_snd_tick8
#undef g_snd_lock_depth
#undef g_snd_ncb
#undef g_snd_dword_9ef378
#undef g_snd_dword_9ef37c
#undef g_snd_cs
#undef g_snd_update_cb
#undef g_snd_cbtab
#undef g_snd_hook_a0
#undef g_snd_hook_a4
#undef g_snd_hook_a8
#undef g_snd_hook_ac
#undef g_snd_hook_b0
#undef g_snd_hook_b4
#undef g_voice_base
#undef g_banks
#undef DAT_009f0040
#undef DAT_009f0338
#undef DAT_009f033c
#undef DAT_009f0340
#undef DAT_009f0344
#undef g_sndeng_callback
#undef g_pick_list
#undef DAT_009f034f
#undef g_mx_frame_bytes
#undef g_mx_stereo
#undef g_mx_stereo_copy
#undef g_mx_clear_fn
#undef g_mx_post_init_fn
#undef g_mx_chan_hook_fn
#undef g_mx_pre_out_fn
#undef g_convert_fn_a
#undef g_convert_fn_b
#undef g_mix_fn
#undef g_fn_c
#undef g_mx_kern_d4
#undef g_mx_kern_d8
#undef g_mx_kern_dc
#undef g_mx_kern_e0
#undef g_mx_kern_e4
#undef g_mx_kern_e8
#undef g_mx_kern_ec
#undef g_mx_kern_f0
#undef g_mx_kern_f4
#undef g_mx_kern_f8
#undef g_mx_kern_fc
#undef g_mx_kern_400
#undef g_mx_conv_404
#undef g_mx_conv_408
#undef g_mx_conv_40c
#undef g_mx_conv_410
#undef g_mx_callback
#undef g_mx_out_fn
#undef g_lpc_hook
#undef DAT_009f0420
#undef DAT_009f0c28
#undef DAT_009f4d90
#undef g_mx_buf_a
#undef g_mx_buf_b
#undef g_mx_buf_c
#undef g_mx_chans
#undef g_sndeng_streams
#undef g_drive_cs
#undef g_rowtbl_pool_end
#undef DAT_00a11334
#undef DAT_00a11338
#undef g_palette
#undef DAT_00a1173a
#undef g_pal16
#undef g_map_hi
#undef g_hook_table
#undef g_map_lo
#undef DAT_00a11e40
#undef g_echo_buf
#undef g_ports
#undef g_io_thread
#undef g_shift_float_tbl
#undef g_shift_int_tbl
#undef g_s8_to_float
#undef g_dl_ptr_a
#undef DAT_00a133b4
#undef DAT_00a133b8
#undef DAT_00a133bc
#undef g_dl_buffer
#undef g_dl_ptr_b
#undef DAT_00a1e2c4
#undef DAT_00a1e2c8
#undef DAT_00a1e2cc
#undef g_dl_ptr_c
#undef DAT_00a1e2d4
#undef DAT_00a1e2d8
#undef DAT_00a1e2dc
#undef g_dl_ptr_d
#undef g_dl_zero
#undef DAT_00a1e2f4
#undef DAT_00a1e2f8
#undef DAT_00a1e2fc
#undef g_dl_ptr_e
#undef DAT_00a1e304
#undef DAT_00a1e308
#undef DAT_00a1e30c
#undef g_pe_out
#undef g_pe_left
#undef g_pe_src
#undef g_pe_right
#undef g_pe_kind
#undef DAT_00a1e340
#undef DAT_00a1e344
#undef g_locked_desc
#undef DAT_00a1e370
#undef DAT_00a1e374
#undef DAT_00a1e378
#undef DAT_0072b4b4
#undef DAT_0072b4b8
#undef DAT_0072b4bc
#undef DAT_0072b4c0
#undef DAT_0072b4c4
#undef DAT_0072b4c8
#undef DAT_0072b4cc
#undef DAT_0072b4d0
#undef DAT_0072b4d4
#undef DAT_0072b4d8
#undef DAT_007c4d8c
#undef DAT_007c4d8d
#undef DAT_007c4d8e
#undef DAT_007c4d90
#undef DAT_007c4dc8
#undef DAT_00825710
#undef g_main_thread_h
#undef g_dbg_break
#undef g_load_abort
#undef g_exit_url_choice
#undef DAT_00825830
#undef g_cd_mixer_volume
#undef g_usage_buf
#undef g_sesscount
#undef g_session_slot_word
#undef g_rank_tbl
#undef DAT_0082905c

#include "nfs4_data_struct.h"

/* nfs4_data.c (NFS4_DATA_NO_NAMES) only needs the struct */
#ifndef NFS4_DATA_NO_NAMES
#define IAT_GetDeviceCaps NFS4FC(char, IAT_GetDeviceCaps)
#define IAT_GetStockObject NFS4FC(char, IAT_GetStockObject)
#define IAT_RegCloseKey NFS4FC(char, IAT_RegCloseKey)
#define IAT_SetThreadExecutionState NFS4FC(char, IAT_SetThreadExecutionState)
#define IAT_RegOpenKeyExA NFS4FC(char, IAT_RegOpenKeyExA)
#define IAT_RegQueryValueExA NFS4FC(char, IAT_RegQueryValueExA)
#define IAT_RegSetValueExA NFS4FC(char, IAT_RegSetValueExA)
#define IAT_ShellExecuteA NFS4FC(char, IAT_ShellExecuteA)
#define IAT_DirectDrawCreate NFS4FC(char, IAT_DirectDrawCreate)
#define IAT_DirectDrawEnumerateA NFS4FC(char, IAT_DirectDrawEnumerateA)
#define IAT_CloseHandle NFS4FC(char, IAT_CloseHandle)
#define IAT_CreateDirectoryA NFS4FC(char, IAT_CreateDirectoryA)
#define IAT_CreateEventA NFS4FC(char, IAT_CreateEventA)
#define IAT_CreateFileA NFS4FC(char, IAT_CreateFileA)
#define IAT_CreateFileMappingA NFS4FC(char, IAT_CreateFileMappingA)
#define IAT_CreateMutexA NFS4FC(char, IAT_CreateMutexA)
#define IAT_CreateProcessA NFS4FC(char, IAT_CreateProcessA)
#define IAT_CreateThread NFS4FC(char, IAT_CreateThread)
#define IAT_DeleteCriticalSection NFS4FC(char, IAT_DeleteCriticalSection)
#define IAT_DeleteFileA NFS4FC(char, IAT_DeleteFileA)
#define IAT_DuplicateHandle NFS4FC(char, IAT_DuplicateHandle)
#define IAT_EnterCriticalSection NFS4FC(char, IAT_EnterCriticalSection)
#define IAT_EscapeCommFunction NFS4FC(char, IAT_EscapeCommFunction)
#define IAT_ExitThread NFS4FC(char, IAT_ExitThread)
#define IAT_FindClose NFS4FC(char, IAT_FindClose)
#define IAT_FindFirstFileA NFS4FC(char, IAT_FindFirstFileA)
#define IAT_FindNextFileA NFS4FC(char, IAT_FindNextFileA)
#define IAT_FreeLibrary NFS4FC(char, IAT_FreeLibrary)
#define IAT_GetCommModemStatus NFS4FC(char, IAT_GetCommModemStatus)
#define IAT_GetCommState NFS4FC(char, IAT_GetCommState)
#define DAT_0058f534 NFS4FC(char, DAT_0058f534)
#define IAT_GetCurrentDirectoryA NFS4FC(char, IAT_GetCurrentDirectoryA)
#define IAT_GetCurrentProcess NFS4FC(char, IAT_GetCurrentProcess)
#define IAT_GetCurrentThreadId NFS4FC(char, IAT_GetCurrentThreadId)
#define IAT_GetCurrentThread NFS4FC(char, IAT_GetCurrentThread)
#define IAT_GetDiskFreeSpaceA NFS4FC(char, IAT_GetDiskFreeSpaceA)
#define IAT_GetFileAttributesA NFS4FC(char, IAT_GetFileAttributesA)
#define IAT_GetFileSize NFS4FC(char, IAT_GetFileSize)
#define IAT_GetFullPathNameA NFS4FC(char, IAT_GetFullPathNameA)
#define IAT_GetLastError NFS4FC(char, IAT_GetLastError)
#define DAT_0058f574 NFS4FC(char, DAT_0058f574)
#define IAT_GetModuleFileNameA NFS4FC(char, IAT_GetModuleFileNameA)
#define IAT_GetModuleHandleA NFS4FC(char, IAT_GetModuleHandleA)
#define IAT_GetOverlappedResult NFS4FC(char, IAT_GetOverlappedResult)
#define DAT_0058f594 NFS4FC(char, DAT_0058f594)
#define IAT_GetProcAddress NFS4FC(char, IAT_GetProcAddress)
#define IAT_GetStartupInfoA NFS4FC(char, IAT_GetStartupInfoA)
#define IAT_GetSystemInfo NFS4FC(char, IAT_GetSystemInfo)
#define IAT_GetThreadPriority NFS4FC(char, IAT_GetThreadPriority)
#define IAT_GetTickCount NFS4FC(char, IAT_GetTickCount)
#define IAT_GetPrivateProfileIntA NFS4FC(char, IAT_GetPrivateProfileIntA)
#define IAT_GetVersion NFS4FC(char, IAT_GetVersion)
#define IAT_GetPrivateProfileSectionA NFS4FC(char, IAT_GetPrivateProfileSectionA)
#define IAT_GlobalAlloc NFS4FC(char, IAT_GlobalAlloc)
#define IAT_GlobalFree NFS4FC(char, IAT_GlobalFree)
#define IAT_GlobalMemoryStatus NFS4FC(char, IAT_GlobalMemoryStatus)
#define IAT_InitializeCriticalSection NFS4FC(char, IAT_InitializeCriticalSection)
#define IAT_LeaveCriticalSection NFS4FC(char, IAT_LeaveCriticalSection)
#define IAT_LoadLibraryA NFS4FC(char, IAT_LoadLibraryA)
#define IAT_MapViewOfFile NFS4FC(char, IAT_MapViewOfFile)
#define IAT_OpenMutexA NFS4FC(char, IAT_OpenMutexA)
#define IAT_OutputDebugStringA NFS4FC(char, IAT_OutputDebugStringA)
#define IAT_PulseEvent NFS4FC(char, IAT_PulseEvent)
#define IAT_PurgeComm NFS4FC(char, IAT_PurgeComm)
#define DAT_0058f5f8 NFS4FC(char, DAT_0058f5f8)
#define IAT_ReadFile NFS4FC(char, IAT_ReadFile)
#define IAT_ResetEvent NFS4FC(char, IAT_ResetEvent)
#define IAT_ResumeThread NFS4FC(char, IAT_ResumeThread)
#define DAT_0058f60c NFS4FC(char, DAT_0058f60c)
#define IAT_SetCommState NFS4FC(char, IAT_SetCommState)
#define IAT_SetCommTimeouts NFS4FC(char, IAT_SetCommTimeouts)
#define DAT_0058f61c NFS4FC(char, DAT_0058f61c)
#define IAT_SetCurrentDirectoryA NFS4FC(char, IAT_SetCurrentDirectoryA)
#define IAT_SetEndOfFile NFS4FC(char, IAT_SetEndOfFile)
#define IAT_SetEnvironmentVariableA NFS4FC(char, IAT_SetEnvironmentVariableA)
#define IAT_SetErrorMode NFS4FC(char, IAT_SetErrorMode)
#define IAT_SetEvent NFS4FC(char, IAT_SetEvent)
#define IAT_SetFilePointer NFS4FC(char, IAT_SetFilePointer)
#define IAT_SetLastError NFS4FC(char, IAT_SetLastError)
#define IAT_SetThreadPriority NFS4FC(char, IAT_SetThreadPriority)
#define IAT_SleepEx NFS4FC(char, IAT_SleepEx)
#define IAT_TerminateThread NFS4FC(char, IAT_TerminateThread)
#define IAT_UnhandledExceptionFilter NFS4FC(char, IAT_UnhandledExceptionFilter)
#define IAT_UnmapViewOfFile NFS4FC(char, IAT_UnmapViewOfFile)
#define IAT_VirtualAlloc NFS4FC(char, IAT_VirtualAlloc)
#define IAT_VirtualFree NFS4FC(char, IAT_VirtualFree)
#define IAT_WaitForMultipleObjectsEx NFS4FC(char, IAT_WaitForMultipleObjectsEx)
#define DAT_0058f68c NFS4FC(char, DAT_0058f68c)
#define DAT_0058f690 NFS4FC(char, DAT_0058f690)
#define IAT_WriteFile NFS4FC(char, IAT_WriteFile)
#define IAT_mciSendStringA NFS4FC(char, IAT_mciSendStringA)
#define IAT_mixerGetControlDetailsA NFS4FC(char, IAT_mixerGetControlDetailsA)
#define IAT_mixerGetLineControlsA NFS4FC(char, IAT_mixerGetLineControlsA)
#define IAT_mixerGetLineInfoA NFS4FC(char, IAT_mixerGetLineInfoA)
#define IAT_mixerGetNumDevs NFS4FC(char, IAT_mixerGetNumDevs)
#define IAT_mixerSetControlDetails NFS4FC(char, IAT_mixerSetControlDetails)
#define IAT_timeBeginPeriod NFS4FC(char, IAT_timeBeginPeriod)
#define IAT_timeEndPeriod NFS4FC(char, IAT_timeEndPeriod)
#define IAT_timeGetDevCaps NFS4FC(char, IAT_timeGetDevCaps)
#define IAT_timeKillEvent NFS4FC(char, IAT_timeKillEvent)
#define IAT_timeSetEvent NFS4FC(char, IAT_timeSetEvent)
#define IAT_gethostname NFS4FC(char, IAT_gethostname)
#define IAT_gethostbyname NFS4FC(char, IAT_gethostbyname)
#define IAT_inet_addr NFS4FC(char, IAT_inet_addr)
#define IAT_ntohs NFS4FC(char, IAT_ntohs)
#define IAT_listen NFS4FC(char, IAT_listen)
#define IAT_shutdown NFS4FC(char, IAT_shutdown)
#define IAT_connect NFS4FC(char, IAT_connect)
#define IAT_accept NFS4FC(char, IAT_accept)
#define IAT___WSAFDIsSet NFS4FC(char, IAT___WSAFDIsSet)
#define IAT_send NFS4FC(char, IAT_send)
#define IAT_WSAGetLastError NFS4FC(char, IAT_WSAGetLastError)
#define IAT_recv NFS4FC(char, IAT_recv)
#define IAT_ioctlsocket NFS4FC(char, IAT_ioctlsocket)
#define IAT_recvfrom NFS4FC(char, IAT_recvfrom)
#define IAT_select NFS4FC(char, IAT_select)
#define IAT_getsockname NFS4FC(char, IAT_getsockname)
#define IAT_bind NFS4FC(char, IAT_bind)
#define IAT_sendto NFS4FC(char, IAT_sendto)
#define IAT_htons NFS4FC(char, IAT_htons)
#define IAT_setsockopt NFS4FC(char, IAT_setsockopt)
#define IAT_inet_ntoa NFS4FC(char, IAT_inet_ntoa)
#define IAT_WSACleanup NFS4FC(char, IAT_WSACleanup)
#define IAT_closesocket NFS4FC(char, IAT_closesocket)
#define IAT_socket NFS4FC(char, IAT_socket)
#define IAT_WSAStartup NFS4FC(char, IAT_WSAStartup)
#define IAT_AdjustWindowRect NFS4FC(char, IAT_AdjustWindowRect)
#define IAT_BeginPaint NFS4FC(char, IAT_BeginPaint)
#define IAT_CallNextHookEx NFS4FC(char, IAT_CallNextHookEx)
#define IAT_CharUpperA NFS4FC(char, IAT_CharUpperA)
#define IAT_ClientToScreen NFS4FC(char, IAT_ClientToScreen)
#define IAT_CreateWindowExA NFS4FC(char, IAT_CreateWindowExA)
#define IAT_DefWindowProcA NFS4FC(char, IAT_DefWindowProcA)
#define IAT_DestroyWindow NFS4FC(char, IAT_DestroyWindow)
#define IAT_DispatchMessageA NFS4FC(char, IAT_DispatchMessageA)
#define IAT_EndPaint NFS4FC(char, IAT_EndPaint)
#define IAT_FindWindowA NFS4FC(char, IAT_FindWindowA)
#define IAT_GetAsyncKeyState NFS4FC(char, IAT_GetAsyncKeyState)
#define IAT_GetClientRect NFS4FC(char, IAT_GetClientRect)
#define IAT_GetDesktopWindow NFS4FC(char, IAT_GetDesktopWindow)
#define IAT_GetKeyboardType NFS4FC(char, IAT_GetKeyboardType)
#define IAT_GetMessageA NFS4FC(char, IAT_GetMessageA)
#define IAT_GetSystemMetrics NFS4FC(char, IAT_GetSystemMetrics)
#define IAT_GetWindowDC NFS4FC(char, IAT_GetWindowDC)
#define IAT_GetWindowLongA NFS4FC(char, IAT_GetWindowLongA)
#define IAT_IsIconic NFS4FC(char, IAT_IsIconic)
#define IAT_LoadCursorA NFS4FC(char, IAT_LoadCursorA)
#define IAT_LoadIconA NFS4FC(char, IAT_LoadIconA)
#define IAT_MessageBoxA NFS4FC(char, IAT_MessageBoxA)
#define IAT_PostMessageA NFS4FC(char, IAT_PostMessageA)
#define IAT_PostQuitMessage NFS4FC(char, IAT_PostQuitMessage)
#define IAT_RegisterClassA NFS4FC(char, IAT_RegisterClassA)
#define IAT_SendNotifyMessageA NFS4FC(char, IAT_SendNotifyMessageA)
#define IAT_SetActiveWindow NFS4FC(char, IAT_SetActiveWindow)
#define IAT_SetCursor NFS4FC(char, IAT_SetCursor)
#define IAT_SetCursorPos NFS4FC(char, IAT_SetCursorPos)
#define IAT_SetForegroundWindow NFS4FC(char, IAT_SetForegroundWindow)
#define IAT_SetWindowPos NFS4FC(char, IAT_SetWindowPos)
#define IAT_SetWindowsHookExA NFS4FC(char, IAT_SetWindowsHookExA)
#define IAT_ShowCursor NFS4FC(char, IAT_ShowCursor)
#define IAT_ShowWindow NFS4FC(char, IAT_ShowWindow)
#define IAT_SwapMouseButton NFS4FC(char, IAT_SwapMouseButton)
#define IAT_SystemParametersInfoA NFS4FC(char, IAT_SystemParametersInfoA)
#define IAT_TranslateMessage NFS4FC(char, IAT_TranslateMessage)
#define IAT_UnhookWindowsHookEx NFS4FC(char, IAT_UnhookWindowsHookEx)
#define IAT_UnregisterClassA NFS4FC(char, IAT_UnregisterClassA)
#define IAT_DirectInputCreateA NFS4FC(char, IAT_DirectInputCreateA)
#define g_heap_name NFS4FC(char, g_heap_name)
#define DAT_00591057 NFS4FD(double, DAT_00591057)
#define DAT_0059105f NFS4FD(double, DAT_0059105f)
#define DAT_00591067 NFS4FD(double, DAT_00591067)
#define DAT_0059106f NFS4FD(double, DAT_0059106f)
#define DAT_00591077 NFS4FD(double, DAT_00591077)
#define DAT_0059107f NFS4FD(double, DAT_0059107f)
#define DAT_00591087 NFS4FD(double, DAT_00591087)
#define DAT_0059108f NFS4FD(double, DAT_0059108f)
#define DAT_00591097 NFS4FD(double, DAT_00591097)
#define DAT_0059109f NFS4FC(float, DAT_0059109f)
#define DAT_005910a7 NFS4FD(double, DAT_005910a7)
#define DAT_005910af NFS4FD(double, DAT_005910af)
#define DAT_005910b7 NFS4FD(double, DAT_005910b7)
#define DAT_005910bf NFS4FD(double, DAT_005910bf)
#define DAT_005910c7 NFS4FD(double, DAT_005910c7)
#define DAT_005910cf NFS4FD(float, DAT_005910cf)
#define DAT_005910d3 NFS4FD(float, DAT_005910d3)
#define DAT_005910d7 NFS4FD(double, DAT_005910d7)
#define DAT_005910df NFS4FD(double, DAT_005910df)
#define DAT_005910e7 NFS4FD(double, DAT_005910e7)
#define DAT_005910ef NFS4FD(double, DAT_005910ef)
#define DAT_005910f7 NFS4FD(double, DAT_005910f7)
#define DAT_005910ff NFS4FD(double, DAT_005910ff)
#define DAT_00591107 NFS4FD(double, DAT_00591107)
#define DAT_0059110f NFS4FD(double, DAT_0059110f)
#define DAT_00591117 NFS4FD(double, DAT_00591117)
#define DAT_0059111f NFS4FD(double, DAT_0059111f)
#define DAT_00591127 NFS4FD(double, DAT_00591127)
#define DAT_0059112f NFS4FD(double, DAT_0059112f)
#define DAT_00591137 NFS4FD(double, DAT_00591137)
#define DAT_0059113f NFS4FD(double, DAT_0059113f)
#define DAT_00591147 NFS4FD(double, DAT_00591147)
#define DAT_0059114f NFS4FD(double, DAT_0059114f)
#define DAT_00591157 NFS4FC(float, DAT_00591157)
#define DAT_0059115f NFS4FD(double, DAT_0059115f)
#define DAT_00591167 NFS4FD(double, DAT_00591167)
#define DAT_0059116f NFS4FD(double, DAT_0059116f)
#define DAT_00591177 NFS4FD(double, DAT_00591177)
#define DAT_0059117f NFS4FD(double, DAT_0059117f)
#define DAT_00591187 NFS4FD(double, DAT_00591187)
#define DAT_0059118f NFS4FD(double, DAT_0059118f)
#define DAT_00591197 NFS4FD(float, DAT_00591197)
#define DAT_0059119b NFS4FD(float, DAT_0059119b)
#define DAT_0059119f NFS4FD(double, DAT_0059119f)
#define DAT_005911a7 NFS4FD(double, DAT_005911a7)
#define DAT_005911af NFS4FD(double, DAT_005911af)
#define DAT_005911b7 NFS4FD(double, DAT_005911b7)
#define DAT_005911bf NFS4FD(double, DAT_005911bf)
#define DAT_005911c7 NFS4FD(double, DAT_005911c7)
#define DAT_005911cf NFS4FD(double, DAT_005911cf)
#define DAT_005911d7 NFS4FD(double, DAT_005911d7)
#define DAT_005911df NFS4FD(double, DAT_005911df)
#define DAT_005911e7 NFS4FD(double, DAT_005911e7)
#define DAT_005911ef NFS4FD(double, DAT_005911ef)
#define DAT_005911f7 NFS4FD(double, DAT_005911f7)
#define DAT_005911ff NFS4FD(double, DAT_005911ff)
#define DAT_00591207 NFS4FC(float, DAT_00591207)
#define DAT_0059120f NFS4FD(double, DAT_0059120f)
#define DAT_00591217 NFS4FD(double, DAT_00591217)
#define DAT_0059121f NFS4FD(double, DAT_0059121f)
#define DAT_00591227 NFS4FD(double, DAT_00591227)
#define g_k_flare_a NFS4FD(double, g_k_flare_a)
#define g_k_flare_b NFS4FD(double, g_k_flare_b)
#define g_k_flare_c NFS4FD(double, g_k_flare_c)
#define g_k_prop_a NFS4FD(double, g_k_prop_a)
#define g_k_prop_c NFS4FD(double, g_k_prop_c)
#define DAT_00591257 NFS4FC(char, DAT_00591257)
#define DAT_0059125d NFS4FC(char, DAT_0059125d)
#define DAT_00591263 NFS4FC(char, DAT_00591263)
#define DAT_00591267 NFS4FC(char, DAT_00591267)
#define DAT_00591269 NFS4FC(char, DAT_00591269)
#define DAT_0059126d NFS4FC(char, DAT_0059126d)
#define DAT_0059126f NFS4FC(char, DAT_0059126f)
#define DAT_00591273 NFS4FC(char, DAT_00591273)
#define DAT_00591277 NFS4FD(double, DAT_00591277)
#define DAT_0059127f NFS4FD(float, DAT_0059127f)
#define DAT_00591283 NFS4FD(float, DAT_00591283)
#define DAT_00591287 NFS4FD(double, DAT_00591287)
#define DAT_0059128f NFS4FD(double, DAT_0059128f)
#define DAT_00591297 NFS4FC(float, DAT_00591297)
#define DAT_0059129f NFS4FD(double, DAT_0059129f)
#define DAT_005912a7 NFS4FC(float, DAT_005912a7)
#define DAT_005912af NFS4FD(double, DAT_005912af)
#define DAT_005914a0 NFS4FD(double, DAT_005914a0)
#define DAT_005914a8 NFS4FD(double, DAT_005914a8)
#define DAT_005914b0 NFS4FD(double, DAT_005914b0)
#define DAT_005914b8 NFS4FD(double, DAT_005914b8)
#define DAT_005914c0 NFS4FD(double, DAT_005914c0)
#define DAT_005914c8 NFS4FD(double, DAT_005914c8)
#define DAT_005914d0 NFS4FD(double, DAT_005914d0)
#define DAT_005914d8 NFS4FD(double, DAT_005914d8)
#define DAT_005914e0 NFS4FD(double, DAT_005914e0)
#define DAT_005914e8 NFS4FD(double, DAT_005914e8)
#define DAT_005914f0 NFS4FD(double, DAT_005914f0)
#define DAT_005914f8 NFS4FD(double, DAT_005914f8)
#define DAT_00591500 NFS4FD(double, DAT_00591500)
#define DAT_00591508 NFS4FD(double, DAT_00591508)
#define DAT_00591510 NFS4FD(double, DAT_00591510)
#define DAT_00591518 NFS4FD(double, DAT_00591518)
#define DAT_00591520 NFS4FD(double, DAT_00591520)
#define DAT_00591528 NFS4FD(double, DAT_00591528)
#define DAT_00591530 NFS4FD(double, DAT_00591530)
#define DAT_00591538 NFS4FD(double, DAT_00591538)
#define DAT_00591540 NFS4FD(float, DAT_00591540)
#define DAT_00591544 NFS4FD(float, DAT_00591544)
#define DAT_00591548 NFS4FC(float, DAT_00591548)
#define DAT_00591550 NFS4FD(double, DAT_00591550)
#define DAT_00591558 NFS4FC(float, DAT_00591558)
#define DAT_00591560 NFS4FD(double, DAT_00591560)
#define DAT_00591568 NFS4FD(float, DAT_00591568)
#define DAT_0059156c NFS4FD(float, DAT_0059156c)
#define DAT_00591570 NFS4FD(double, DAT_00591570)
#define DAT_00591578 NFS4FD(double, DAT_00591578)
#define DAT_00591580 NFS4FD(float, DAT_00591580)
#define DAT_00591584 NFS4FD(float, DAT_00591584)
#define DAT_00591588 NFS4FD(float, DAT_00591588)
#define DAT_0059158c NFS4FD(float, DAT_0059158c)
#define DAT_00591590 NFS4FD(float, DAT_00591590)
#define DAT_00591594 NFS4FD(float, DAT_00591594)
#define DAT_00591598 NFS4FD(float, DAT_00591598)
#define DAT_0059159c NFS4FD(float, DAT_0059159c)
#define DAT_005915a0 NFS4FD(double, DAT_005915a0)
#define DAT_005915a8 NFS4FD(double, DAT_005915a8)
#define DAT_005915b0 NFS4FD(double, DAT_005915b0)
#define DAT_005915b8 NFS4FD(float, DAT_005915b8)
#define DAT_005915bc NFS4FD(float, DAT_005915bc)
#define DAT_005915c0 NFS4FD(float, DAT_005915c0)
#define DAT_005915c4 NFS4FD(float, DAT_005915c4)
#define DAT_005915c8 NFS4FD(double, DAT_005915c8)
#define DAT_005915d0 NFS4FD(double, DAT_005915d0)
#define DAT_005915d8 NFS4FD(double, DAT_005915d8)
#define DAT_005915e0 NFS4FD(double, DAT_005915e0)
#define DAT_005915e8 NFS4FD(double, DAT_005915e8)
#define DAT_005915f0 NFS4FD(double, DAT_005915f0)
#define DAT_005915f8 NFS4FD(float, DAT_005915f8)
#define DAT_005915fc NFS4FD(float, DAT_005915fc)
#define DAT_00591600 NFS4FD(double, DAT_00591600)
#define DAT_00591608 NFS4FD(double, DAT_00591608)
#define DAT_00591610 NFS4FD(double, DAT_00591610)
#define DAT_00591618 NFS4FD(double, DAT_00591618)
#define DAT_00591620 NFS4FD(double, DAT_00591620)
#define DAT_00591628 NFS4FD(double, DAT_00591628)
#define DAT_00591630 NFS4FD(double, DAT_00591630)
#define DAT_00591638 NFS4FD(double, DAT_00591638)
#define DAT_00591640 NFS4FD(double, DAT_00591640)
#define DAT_00591648 NFS4FC(char, DAT_00591648)
#define DAT_00591658 NFS4FD(double, DAT_00591658)
#define DAT_00591660 NFS4FD(float, DAT_00591660)
#define DAT_00591664 NFS4FD(float, DAT_00591664)
#define DAT_00591668 NFS4FD(float, DAT_00591668)
#define DAT_0059166c NFS4FD(float, DAT_0059166c)
#define DAT_00591670 NFS4FD(double, DAT_00591670)
#define DAT_00591678 NFS4FD(float, DAT_00591678)
#define DAT_0059167c NFS4FD(float, DAT_0059167c)
#define DAT_00591680 NFS4FD(double, DAT_00591680)
#define DAT_00591688 NFS4FD(double, DAT_00591688)
#define DAT_00591690 NFS4FD(float, DAT_00591690)
#define DAT_00591694 NFS4FC(char, DAT_00591694)
#define DAT_005916a0 NFS4FD(double, DAT_005916a0)
#define DAT_005916a8 NFS4FD(double, DAT_005916a8)
#define DAT_005916b0 NFS4FD(double, DAT_005916b0)
#define DAT_005916b8 NFS4FD(float, DAT_005916b8)
#define DAT_005916bc NFS4FD(float, DAT_005916bc)
#define DAT_005916c0 NFS4FC(float, DAT_005916c0)
#define DAT_005916c8 NFS4FD(double, DAT_005916c8)
#define DAT_005916d0 NFS4FD(double, DAT_005916d0)
#define DAT_005916d8 NFS4FC(float, DAT_005916d8)
#define DAT_005916e0 NFS4FD(double, DAT_005916e0)
#define DAT_005916e8 NFS4FC(float, DAT_005916e8)
#define DAT_005916f0 NFS4FD(double, DAT_005916f0)
#define DAT_005916f8 NFS4FD(double, DAT_005916f8)
#define DAT_00591700 NFS4FD(double, DAT_00591700)
#define DAT_00591708 NFS4FD(double, DAT_00591708)
#define DAT_00591710 NFS4FD(double, DAT_00591710)
#define DAT_00591718 NFS4FD(double, DAT_00591718)
#define DAT_00591720 NFS4FD(double, DAT_00591720)
#define DAT_00591728 NFS4FC(float, DAT_00591728)
#define DAT_00591730 NFS4FD(double, DAT_00591730)
#define DAT_00591738 NFS4FC(float, DAT_00591738)
#define DAT_00591740 NFS4FD(double, DAT_00591740)
#define DAT_00591748 NFS4FD(double, DAT_00591748)
#define DAT_00591750 NFS4FD(double, DAT_00591750)
#define DAT_00591758 NFS4FD(double, DAT_00591758)
#define DAT_00591760 NFS4FD(double, DAT_00591760)
#define DAT_00591768 NFS4FD(double, DAT_00591768)
#define DAT_00591770 NFS4FD(double, DAT_00591770)
#define DAT_00591778 NFS4FC(float, DAT_00591778)
#define DAT_00591780 NFS4FD(double, DAT_00591780)
#define DAT_00591788 NFS4FC(float, DAT_00591788)
#define DAT_00591790 NFS4FD(double, DAT_00591790)
#define DAT_00591798 NFS4FD(double, DAT_00591798)
#define DAT_005917a0 NFS4FC(float, DAT_005917a0)
#define DAT_005917a8 NFS4FD(double, DAT_005917a8)
#define DAT_005917b0 NFS4FD(float, DAT_005917b0)
#define DAT_005917b4 NFS4FD(float, DAT_005917b4)
#define DAT_005917b8 NFS4FD(float, DAT_005917b8)
#define DAT_005917bc NFS4FD(float, DAT_005917bc)
#define DAT_005917c0 NFS4FC(float, DAT_005917c0)
#define DAT_005917c8 NFS4FD(double, DAT_005917c8)
#define DAT_005917d0 NFS4FD(double, DAT_005917d0)
#define DAT_005917d8 NFS4FD(double, DAT_005917d8)
#define DAT_005917e0 NFS4FD(float, DAT_005917e0)
#define DAT_005917e4 NFS4FD(float, DAT_005917e4)
#define DAT_005917e8 NFS4FC(float, DAT_005917e8)
#define DAT_005917f0 NFS4FD(double, DAT_005917f0)
#define DAT_005917f8 NFS4FD(float, DAT_005917f8)
#define DAT_005917fc NFS4FD(float, DAT_005917fc)
#define DAT_00591800 NFS4FD(float, DAT_00591800)
#define DAT_00591804 NFS4FD(float, DAT_00591804)
#define DAT_00591808 NFS4FD(double, DAT_00591808)
#define DAT_00591810 NFS4FD(double, DAT_00591810)
#define DAT_00591818 NFS4FC(float, DAT_00591818)
#define DAT_00591820 NFS4FD(double, DAT_00591820)
#define DAT_00591828 NFS4FD(float, DAT_00591828)
#define DAT_0059182c NFS4FD(float, DAT_0059182c)
#define DAT_00591830 NFS4FD(double, DAT_00591830)
#define DAT_00591838 NFS4FD(double, DAT_00591838)
#define DAT_00591840 NFS4FD(float, DAT_00591840)
#define DAT_00591844 NFS4FD(float, DAT_00591844)
#define DAT_00591848 NFS4FD(double, DAT_00591848)
#define DAT_00591850 NFS4FC(float, DAT_00591850)
#define DAT_00591858 NFS4FD(double, DAT_00591858)
#define DAT_00591860 NFS4FD(double, DAT_00591860)
#define DAT_00591868 NFS4FD(double, DAT_00591868)
#define DAT_00591870 NFS4FD(double, DAT_00591870)
#define DAT_00591878 NFS4FD(double, DAT_00591878)
#define DAT_00591880 NFS4FD(double, DAT_00591880)
#define DAT_00591888 NFS4FD(double, DAT_00591888)
#define DAT_00591890 NFS4FD(double, DAT_00591890)
#define DAT_00591898 NFS4FD(double, DAT_00591898)
#define DAT_005918a0 NFS4FD(double, DAT_005918a0)
#define DAT_005918a8 NFS4FD(double, DAT_005918a8)
#define DAT_005918b0 NFS4FD(double, DAT_005918b0)
#define DAT_005918b8 NFS4FD(double, DAT_005918b8)
#define DAT_00591915 NFS4FD(char, DAT_00591915)
#define DAT_00591916 NFS4FC(char, DAT_00591916)
#define DAT_0059192f NFS4FD(char, DAT_0059192f)
#define DAT_00591930 NFS4FC(char, DAT_00591930)
#define DAT_00591942 NFS4FC(char, DAT_00591942)
#define DAT_00591970 NFS4FC(char, DAT_00591970)
#define DAT_00591991 NFS4FC(char, DAT_00591991)
#define DAT_005919a6 NFS4FC(char, DAT_005919a6)
#define DAT_005919bb NFS4FC(char, DAT_005919bb)
#define DAT_005919d0 NFS4FC(char, DAT_005919d0)
#define DAT_00591a0d NFS4FC(char, DAT_00591a0d)
#define DAT_00591a22 NFS4FC(char, DAT_00591a22)
#define DAT_00591a37 NFS4FC(char, DAT_00591a37)
#define DAT_00591a4c NFS4FC(char, DAT_00591a4c)
#define DAT_00591a8c NFS4FC(char, DAT_00591a8c)
#define DAT_00591aa1 NFS4FC(char, DAT_00591aa1)
#define DAT_00591ab6 NFS4FC(char, DAT_00591ab6)
#define DAT_00591acb NFS4FC(char, DAT_00591acb)
#define DAT_00591b0a NFS4FC(char, DAT_00591b0a)
#define DAT_00591b1f NFS4FC(char, DAT_00591b1f)
#define DAT_00591b34 NFS4FC(char, DAT_00591b34)
#define DAT_00591b49 NFS4FC(char, DAT_00591b49)
#define DAT_00591b86 NFS4FC(char, DAT_00591b86)
#define DAT_00591b9b NFS4FC(char, DAT_00591b9b)
#define DAT_00591bb0 NFS4FC(char, DAT_00591bb0)
#define DAT_00591bc5 NFS4FC(char, DAT_00591bc5)
#define DAT_00591c03 NFS4FC(char, DAT_00591c03)
#define DAT_00591c18 NFS4FC(char, DAT_00591c18)
#define DAT_00591c2d NFS4FC(char, DAT_00591c2d)
#define DAT_00591c42 NFS4FC(char, DAT_00591c42)
#define DAT_00591c7f NFS4FC(char, DAT_00591c7f)
#define DAT_00591c94 NFS4FC(char, DAT_00591c94)
#define DAT_00591ca9 NFS4FC(char, DAT_00591ca9)
#define DAT_00591cbe NFS4FC(char, DAT_00591cbe)
#define DAT_00591cf9 NFS4FC(char, DAT_00591cf9)
#define DAT_00591d0e NFS4FC(char, DAT_00591d0e)
#define DAT_00591d23 NFS4FC(char, DAT_00591d23)
#define DAT_00591d38 NFS4FC(char, DAT_00591d38)
#define DAT_00591d78 NFS4FD(double, DAT_00591d78)
#define DAT_00591d80 NFS4FD(double, DAT_00591d80)
#define DAT_00591d88 NFS4FD(double, DAT_00591d88)
#define DAT_00591d90 NFS4FD(double, DAT_00591d90)
#define DAT_00591d98 NFS4FD(float, DAT_00591d98)
#define DAT_00591d9c NFS4FC(float, DAT_00591d9c)
#define DAT_00591da8 NFS4FD(float, DAT_00591da8)
#define DAT_00591dac NFS4FC(float, DAT_00591dac)
#define g_k_scale_a1 NFS4FD(float, g_k_scale_a1)
#define g_k_scale_a2 NFS4FD(float, g_k_scale_a2)
#define g_k_lag_a NFS4FD(float, g_k_lag_a)
#define g_k_stop_b NFS4FD(float, g_k_stop_b)
#define g_k_stop_b2 NFS4FD(float, g_k_stop_b2)
#define g_k_scale_b1 NFS4FD(float, g_k_scale_b1)
#define g_k_scale_b2 NFS4FD(float, g_k_scale_b2)
#define g_k_stop_c NFS4FD(float, g_k_stop_c)
#define g_k_small NFS4FD(float, g_k_small)
#define g_k_height NFS4FD(float, g_k_height)
#define g_k_stopped NFS4FD(float, g_k_stopped)
#define g_k_stuck NFS4FD(float, g_k_stuck)
#define g_k_state6 NFS4FD(float, g_k_state6)
#define g_k_step NFS4FD(float, g_k_step)
#define DAT_00591e28 NFS4FD(double, DAT_00591e28)
#define DAT_00591e30 NFS4FC(float, DAT_00591e30)
#define DAT_00591e38 NFS4FD(double, DAT_00591e38)
#define DAT_00591e40 NFS4FC(float, DAT_00591e40)
#define DAT_00591e48 NFS4FD(double, DAT_00591e48)
#define DAT_00591e50 NFS4FD(double, DAT_00591e50)
#define DAT_00591e58 NFS4FD(double, DAT_00591e58)
#define DAT_00591e60 NFS4FD(double, DAT_00591e60)
#define DAT_00591e68 NFS4FD(double, DAT_00591e68)
#define DAT_00591e70 NFS4FD(float, DAT_00591e70)
#define DAT_00591e74 NFS4FD(float, DAT_00591e74)
#define DAT_00591e78 NFS4FD(double, DAT_00591e78)
#define DAT_00591e80 NFS4FD(float, DAT_00591e80)
#define DAT_00591e84 NFS4FC(char, DAT_00591e84)
#define DAT_00591e88 NFS4FD(double, DAT_00591e88)
#define DAT_00591e90 NFS4FD(double, DAT_00591e90)
#define DAT_00591e98 NFS4FD(float, DAT_00591e98)
#define DAT_00591e9c NFS4FD(float, DAT_00591e9c)
#define DAT_00591ea0 NFS4FC(float, DAT_00591ea0)
#define DAT_00591ea8 NFS4FD(double, DAT_00591ea8)
#define DAT_00591eb0 NFS4FD(double, DAT_00591eb0)
#define DAT_00591eb8 NFS4FD(double, DAT_00591eb8)
#define DAT_00591ec0 NFS4FD(double, DAT_00591ec0)
#define DAT_00591ec8 NFS4FC(float, DAT_00591ec8)
#define DAT_00591ed0 NFS4FD(double, DAT_00591ed0)
#define DAT_00591ed8 NFS4FD(double, DAT_00591ed8)
#define DAT_00591ee0 NFS4FD(double, DAT_00591ee0)
#define DAT_00591ee8 NFS4FD(double, DAT_00591ee8)
#define DAT_00591ef0 NFS4FD(double, DAT_00591ef0)
#define DAT_00591ef8 NFS4FD(float, DAT_00591ef8)
#define DAT_00591efc NFS4FD(float, DAT_00591efc)
#define DAT_00591f00 NFS4FD(double, DAT_00591f00)
#define DAT_00591f08 NFS4FD(double, DAT_00591f08)
#define DAT_00591f10 NFS4FC(float, DAT_00591f10)
#define DAT_00591f18 NFS4FD(double, DAT_00591f18)
#define DAT_00591f20 NFS4FD(double, DAT_00591f20)
#define DAT_00591f28 NFS4FD(double, DAT_00591f28)
#define DAT_00591f30 NFS4FD(double, DAT_00591f30)
#define DAT_00591f38 NFS4FD(double, DAT_00591f38)
#define DAT_00591f40 NFS4FD(float, DAT_00591f40)
#define DAT_00591f44 NFS4FD(float, DAT_00591f44)
#define DAT_00591f48 NFS4FD(double, DAT_00591f48)
#define DAT_00591f50 NFS4FD(double, DAT_00591f50)
#define DAT_00591f58 NFS4FD(double, DAT_00591f58)
#define DAT_00591f60 NFS4FD(char, DAT_00591f60)
#define DAT_00591f61 NFS4FD(char, DAT_00591f61)
#define DAT_00591f62 NFS4FC(char, DAT_00591f62)
#define DAT_00591f7f NFS4FC(char, DAT_00591f7f)
#define DAT_00591f89 NFS4FC(char, DAT_00591f89)
#define DAT_00591f98 NFS4FD(double, DAT_00591f98)
#define DAT_00591fa0 NFS4FD(float, DAT_00591fa0)
#define DAT_00591fa4 NFS4FD(float, DAT_00591fa4)
#define DAT_00591fa8 NFS4FC(char, DAT_00591fa8)
#define DAT_00591fb0 NFS4FD(double, DAT_00591fb0)
#define DAT_00591fb8 NFS4FD(double, DAT_00591fb8)
#define DAT_00591fc0 NFS4FC(float, DAT_00591fc0)
#define DAT_00591fc8 NFS4FD(double, DAT_00591fc8)
#define DAT_00591fd0 NFS4FC(float, DAT_00591fd0)
#define DAT_00591fd8 NFS4FD(double, DAT_00591fd8)
#define DAT_00591fe0 NFS4FD(float, DAT_00591fe0)
#define DAT_00591fe4 NFS4FD(float, DAT_00591fe4)
#define DAT_00591fe8 NFS4FD(double, DAT_00591fe8)
#define DAT_00591ff0 NFS4FC(double, DAT_00591ff0)
#define DAT_00592010 NFS4FC(float, DAT_00592010)
#define DAT_00592018 NFS4FD(double, DAT_00592018)
#define DAT_00592020 NFS4FD(float, DAT_00592020)
#define DAT_00592024 NFS4FD(float, DAT_00592024)
#define DAT_00592028 NFS4FD(char, DAT_00592028)
#define DAT_00592029 NFS4FC(char, DAT_00592029)
#define DAT_00592036 NFS4FC(char, DAT_00592036)
#define DAT_005920e8 NFS4FC(char, DAT_005920e8)
#define DAT_005920ed NFS4FC(char, DAT_005920ed)
#define DAT_00592103 NFS4FC(char, DAT_00592103)
#define DAT_0059220e NFS4FC(char, DAT_0059220e)
#define DAT_00592255 NFS4FD(char, DAT_00592255)
#define DAT_00592256 NFS4FD(char, DAT_00592256)
#define DAT_00592257 NFS4FD(char, DAT_00592257)
#define DAT_00592258 NFS4FD(char, DAT_00592258)
#define DAT_00592259 NFS4FD(char, DAT_00592259)
#define DAT_0059225a NFS4FD(char, DAT_0059225a)
#define DAT_0059225b NFS4FC(char, DAT_0059225b)
#define DAT_00592288 NFS4FD(char, DAT_00592288)
#define DAT_00592289 NFS4FC(char, DAT_00592289)
#define DAT_005922bd NFS4FD(float, DAT_005922bd)
#define DAT_005922c1 NFS4FD(float, DAT_005922c1)
#define DAT_005922c5 NFS4FD(float, DAT_005922c5)
#define DAT_005922c9 NFS4FC(float, DAT_005922c9)
#define DAT_005922d1 NFS4FD(double, DAT_005922d1)
#define DAT_005922d9 NFS4FD(float, DAT_005922d9)
#define DAT_005922dd NFS4FD(float, DAT_005922dd)
#define DAT_005922e1 NFS4FD(float, DAT_005922e1)
#define DAT_005922e5 NFS4FD(float, DAT_005922e5)
#define DAT_005922e9 NFS4FD(float, DAT_005922e9)
#define DAT_005922ed NFS4FD(float, DAT_005922ed)
#define DAT_005922f1 NFS4FC(float, DAT_005922f1)
#define DAT_0059243d NFS4FD(double, DAT_0059243d)
#define DAT_00592445 NFS4FD(double, DAT_00592445)
#define DAT_0059244d NFS4FD(double, DAT_0059244d)
#define DAT_00592455 NFS4FD(double, DAT_00592455)
#define DAT_0059245d NFS4FD(double, DAT_0059245d)
#define DAT_00592465 NFS4FD(double, DAT_00592465)
#define DAT_0059246d NFS4FD(double, DAT_0059246d)
#define DAT_00592475 NFS4FD(double, DAT_00592475)
#define DAT_0059247d NFS4FC(double, DAT_0059247d)
#define DAT_005924fd NFS4FD(double, DAT_005924fd)
#define DAT_00592505 NFS4FD(double, DAT_00592505)
#define DAT_0059250d NFS4FD(double, DAT_0059250d)
#define DAT_00592515 NFS4FD(double, DAT_00592515)
#define DAT_0059251d NFS4FD(double, DAT_0059251d)
#define DAT_00592525 NFS4FD(double, DAT_00592525)
#define DAT_0059252d NFS4FD(double, DAT_0059252d)
#define DAT_00592535 NFS4FD(double, DAT_00592535)
#define DAT_0059253d NFS4FD(double, DAT_0059253d)
#define DAT_00592545 NFS4FD(double, DAT_00592545)
#define DAT_005927a4 NFS4FC(float, DAT_005927a4)
#define DAT_005927ac NFS4FD(double, DAT_005927ac)
#define DAT_005927b4 NFS4FD(float, DAT_005927b4)
#define DAT_005927b8 NFS4FD(float, DAT_005927b8)
#define DAT_005927bc NFS4FD(double, DAT_005927bc)
#define DAT_005927c4 NFS4FD(double, DAT_005927c4)
#define DAT_005927cc NFS4FD(double, DAT_005927cc)
#define DAT_005927d4 NFS4FD(double, DAT_005927d4)
#define DAT_005927dc NFS4FC(float, DAT_005927dc)
#define DAT_005927e4 NFS4FD(double, DAT_005927e4)
#define DAT_005927ec NFS4FC(float, DAT_005927ec)
#define DAT_005927f4 NFS4FD(double, DAT_005927f4)
#define DAT_005927fc NFS4FD(double, DAT_005927fc)
#define DAT_00592804 NFS4FD(float, DAT_00592804)
#define DAT_00592808 NFS4FD(float, DAT_00592808)
#define DAT_0059280c NFS4FD(double, DAT_0059280c)
#define DAT_00592814 NFS4FD(double, DAT_00592814)
#define DAT_0059281c NFS4FD(double, DAT_0059281c)
#define DAT_00592824 NFS4FD(double, DAT_00592824)
#define DAT_0059282c NFS4FD(double, DAT_0059282c)
#define DAT_00592834 NFS4FD(double, DAT_00592834)
#define DAT_0059283c NFS4FD(double, DAT_0059283c)
#define DAT_00592844 NFS4FD(float, DAT_00592844)
#define DAT_00592848 NFS4FC(char, DAT_00592848)
#define DAT_0059284d NFS4FD(char, DAT_0059284d)
#define g_tag_data NFS4FD(char, g_tag_data)
#define DAT_0059284f NFS4FD(char, DAT_0059284f)
#define g_tag_image NFS4FD(char, g_tag_image)
#define DAT_00592851 NFS4FC(char, DAT_00592851)
#define DAT_00592856 NFS4FC(char, DAT_00592856)
#define DAT_00592859 NFS4FD(double, DAT_00592859)
#define DAT_00592861 NFS4FC(char, DAT_00592861)
#define DAT_00592865 NFS4FD(float, DAT_00592865)
#define g_k_65536 NFS4FD(float, g_k_65536)
#define DAT_0059286d NFS4FC(char, DAT_0059286d)
#define DAT_0059288d NFS4FD(double, DAT_0059288d)
#define DAT_00592895 NFS4FD(double, DAT_00592895)
#define DAT_0059289d NFS4FC(float, DAT_0059289d)
#define DAT_005928a5 NFS4FD(double, DAT_005928a5)
#define DAT_005928ad NFS4FD(double, DAT_005928ad)
#define DAT_005928b5 NFS4FD(float, DAT_005928b5)
#define DAT_005928b9 NFS4FD(float, DAT_005928b9)
#define DAT_005928bd NFS4FD(float, DAT_005928bd)
#define DAT_005928c1 NFS4FD(float, DAT_005928c1)
#define DAT_005928c5 NFS4FD(float, DAT_005928c5)
#define DAT_005928c9 NFS4FD(float, DAT_005928c9)
#define DAT_005928cd NFS4FD(float, DAT_005928cd)
#define DAT_005928e3 NFS4FD(char, DAT_005928e3)
#define DAT_005928e4 NFS4FC(char, DAT_005928e4)
#define DAT_005928f2 NFS4FC(char, DAT_005928f2)
#define DAT_005928fd NFS4FC(char, DAT_005928fd)
#define DAT_0059290b NFS4FC(char, DAT_0059290b)
#define DAT_00592910 NFS4FC(char, DAT_00592910)
#define DAT_00592915 NFS4FD(double, DAT_00592915)
#define DAT_0059291d NFS4FD(double, DAT_0059291d)
#define DAT_00592925 NFS4FC(char, DAT_00592925)
#define DAT_0059292d NFS4FC(float, DAT_0059292d)
#define DAT_00592939 NFS4FC(char, DAT_00592939)
#define DAT_00592945 NFS4FC(char, DAT_00592945)
#define DAT_0059295b NFS4FC(char, DAT_0059295b)
#define DAT_00592971 NFS4FC(char, DAT_00592971)
#define DAT_00592987 NFS4FC(char, DAT_00592987)
#define DAT_00592996 NFS4FD(char, DAT_00592996)
#define DAT_00592997 NFS4FC(char, DAT_00592997)
#define DAT_005929ad NFS4FC(char, DAT_005929ad)
#define DAT_005929c3 NFS4FC(char, DAT_005929c3)
#define DAT_005929d9 NFS4FC(char, DAT_005929d9)
#define DAT_005929fd NFS4FD(float, DAT_005929fd)
#define DAT_00592a01 NFS4FD(float, DAT_00592a01)
#define DAT_00592a05 NFS4FC(float, DAT_00592a05)
#define DAT_00592a0d NFS4FD(double, DAT_00592a0d)
#define DAT_00592a15 NFS4FD(float, DAT_00592a15)
#define DAT_00592a19 NFS4FD(float, DAT_00592a19)
#define DAT_00592a1d NFS4FD(float, DAT_00592a1d)
#define DAT_00592a21 NFS4FD(float, DAT_00592a21)
#define DAT_00592a25 NFS4FD(double, DAT_00592a25)
#define DAT_00592a2d NFS4FC(float, DAT_00592a2d)
#define DAT_00592a35 NFS4FD(double, DAT_00592a35)
#define DAT_00592a3d NFS4FD(double, DAT_00592a3d)
#define DAT_00592a45 NFS4FD(float, DAT_00592a45)
#define DAT_00592a49 NFS4FD(float, DAT_00592a49)
#define DAT_00592a4d NFS4FD(double, DAT_00592a4d)
#define DAT_00592a5a NFS4FD(float, DAT_00592a5a)
#define DAT_00592a5e NFS4FD(float, DAT_00592a5e)
#define DAT_00592a62 NFS4FD(float, DAT_00592a62)
#define DAT_00592a66 NFS4FD(float, DAT_00592a66)
#define DAT_00592a6a NFS4FD(float, DAT_00592a6a)
#define DAT_00592a6e NFS4FD(float, DAT_00592a6e)
#define DAT_00592a72 NFS4FC(float, DAT_00592a72)
#define DAT_00592a7a NFS4FD(double, DAT_00592a7a)
#define DAT_00592a82 NFS4FD(float, DAT_00592a82)
#define DAT_00592a86 NFS4FD(float, DAT_00592a86)
#define DAT_00592a8a NFS4FD(float, DAT_00592a8a)
#define DAT_00592a8e NFS4FD(float, DAT_00592a8e)
#define DAT_00592a92 NFS4FD(float, DAT_00592a92)
#define DAT_00592a96 NFS4FD(float, DAT_00592a96)
#define DAT_00592a9a NFS4FD(float, DAT_00592a9a)
#define DAT_00592a9e NFS4FD(float, DAT_00592a9e)
#define DAT_00592aa2 NFS4FD(float, DAT_00592aa2)
#define DAT_00592aa6 NFS4FD(float, DAT_00592aa6)
#define DAT_00592aaa NFS4FD(float, DAT_00592aaa)
#define DAT_00592aae NFS4FD(float, DAT_00592aae)
#define DAT_00592ab2 NFS4FD(float, DAT_00592ab2)
#define DAT_00592ab6 NFS4FD(float, DAT_00592ab6)
#define DAT_00592aba NFS4FD(float, DAT_00592aba)
#define DAT_00592abe NFS4FD(float, DAT_00592abe)
#define DAT_00592ac2 NFS4FD(float, DAT_00592ac2)
#define DAT_00592ac6 NFS4FD(float, DAT_00592ac6)
#define DAT_00592aca NFS4FD(float, DAT_00592aca)
#define DAT_00592ace NFS4FD(float, DAT_00592ace)
#define DAT_00592ad2 NFS4FD(float, DAT_00592ad2)
#define DAT_00592ad6 NFS4FD(float, DAT_00592ad6)
#define DAT_00592ada NFS4FC(char, DAT_00592ada)
#define DAT_00592ae2 NFS4FD(float, DAT_00592ae2)
#define DAT_00592ae6 NFS4FD(float, DAT_00592ae6)
#define DAT_00592aea NFS4FD(float, DAT_00592aea)
#define DAT_00592aee NFS4FD(float, DAT_00592aee)
#define DAT_00592af2 NFS4FD(float, DAT_00592af2)
#define DAT_00592af6 NFS4FD(float, DAT_00592af6)
#define DAT_00592afa NFS4FC(float, DAT_00592afa)
#define DAT_00592b02 NFS4FD(double, DAT_00592b02)
#define DAT_00592b0a NFS4FD(float, DAT_00592b0a)
#define DAT_00592b0e NFS4FD(float, DAT_00592b0e)
#define DAT_00592b12 NFS4FC(float, DAT_00592b12)
#define g_step_car NFS4FC(float, g_step_car)
#define g_step_traffic NFS4FD(float, g_step_traffic)
#define DAT_00592fcc NFS4FD(char, DAT_00592fcc)
#define DAT_00592fcd NFS4FC(char, DAT_00592fcd)
#define DAT_00592fd3 NFS4FC(char, DAT_00592fd3)
#define DAT_00592fd7 NFS4FC(char, DAT_00592fd7)
#define DAT_00592fde NFS4FC(char, DAT_00592fde)
#define DAT_00592ff2 NFS4FC(char, DAT_00592ff2)
#define DAT_0059300e NFS4FC(char, DAT_0059300e)
#define DAT_0059301d NFS4FC(char, DAT_0059301d)
#define DAT_00593025 NFS4FC(char, DAT_00593025)
#define DAT_00593041 NFS4FC(char, DAT_00593041)
#define DAT_00593055 NFS4FD(float, DAT_00593055)
#define DAT_00593059 NFS4FD(float, DAT_00593059)
#define DAT_0059305d NFS4FD(float, DAT_0059305d)
#define DAT_00593061 NFS4FD(float, DAT_00593061)
#define DAT_00593065 NFS4FC(float, DAT_00593065)
#define DAT_0059306d NFS4FD(double, DAT_0059306d)
#define DAT_00593075 NFS4FD(float, DAT_00593075)
#define DAT_00593079 NFS4FD(float, DAT_00593079)
#define DAT_0059307d NFS4FD(float, DAT_0059307d)
#define DAT_00593081 NFS4FC(char, DAT_00593081)
#define DAT_00593085 NFS4FC(char, DAT_00593085)
#define DAT_00593089 NFS4FC(char, DAT_00593089)
#define DAT_0059308d NFS4FC(char, DAT_0059308d)
#define DAT_00593092 NFS4FC(char, DAT_00593092)
#define DAT_00593097 NFS4FC(char, DAT_00593097)
#define DAT_0059309c NFS4FC(char, DAT_0059309c)
#define DAT_005930a0 NFS4FC(char, DAT_005930a0)
#define DAT_005930a4 NFS4FC(char, DAT_005930a4)
#define DAT_005930a9 NFS4FC(char, DAT_005930a9)
#define DAT_005930ae NFS4FC(char, DAT_005930ae)
#define DAT_005930b4 NFS4FC(char, DAT_005930b4)
#define DAT_005930ba NFS4FC(char, DAT_005930ba)
#define DAT_005930c0 NFS4FC(char, DAT_005930c0)
#define DAT_005930c6 NFS4FC(char, DAT_005930c6)
#define DAT_005930ca NFS4FC(char, DAT_005930ca)
#define DAT_005930ce NFS4FC(char, DAT_005930ce)
#define DAT_005930d5 NFS4FD(double, DAT_005930d5)
#define DAT_005930dd NFS4FD(float, DAT_005930dd)
#define DAT_005930e1 NFS4FD(int, DAT_005930e1)
#define DAT_005930e6 NFS4FD(int, DAT_005930e6)
#define DAT_005930eb NFS4FD(int, DAT_005930eb)
#define DAT_005930f0 NFS4FD(int, DAT_005930f0)
#define DAT_005930f5 NFS4FD(int, DAT_005930f5)
#define DAT_005930fa NFS4FD(int, DAT_005930fa)
#define DAT_005930ff NFS4FD(int, DAT_005930ff)
#define DAT_00593105 NFS4FD(float, DAT_00593105)
#define DAT_00593109 NFS4FD(float, DAT_00593109)
#define DAT_0059310d NFS4FD(float, DAT_0059310d)
#define DAT_00593111 NFS4FD(float, DAT_00593111)
#define DAT_00593115 NFS4FD(float, DAT_00593115)
#define DAT_00593119 NFS4FD(float, DAT_00593119)
#define DAT_0059311d NFS4FD(double, DAT_0059311d)
#define DAT_00593125 NFS4FD(double, DAT_00593125)
#define DAT_0059312d NFS4FD(float, DAT_0059312d)
#define DAT_00593131 NFS4FD(float, DAT_00593131)
#define DAT_00593135 NFS4FD(float, DAT_00593135)
#define DAT_00593139 NFS4FD(float, DAT_00593139)
#define DAT_0059313d NFS4FD(double, DAT_0059313d)
#define DAT_00593145 NFS4FD(float, DAT_00593145)
#define DAT_00593149 NFS4FD(float, DAT_00593149)
#define DAT_0059314d NFS4FC(float, DAT_0059314d)
#define DAT_00593155 NFS4FD(double, DAT_00593155)
#define DAT_0059315d NFS4FD(double, DAT_0059315d)
#define DAT_00593165 NFS4FC(float, DAT_00593165)
#define DAT_0059316d NFS4FD(double, DAT_0059316d)
#define DAT_00593175 NFS4FD(double, DAT_00593175)
#define DAT_0059317d NFS4FD(float, DAT_0059317d)
#define DAT_00593181 NFS4FD(float, DAT_00593181)
#define DAT_00593185 NFS4FD(double, DAT_00593185)
#define DAT_0059318d NFS4FD(double, DAT_0059318d)
#define DAT_00593195 NFS4FD(double, DAT_00593195)
#define DAT_0059319d NFS4FC(float, DAT_0059319d)
#define DAT_005931a5 NFS4FD(double, DAT_005931a5)
#define DAT_005931ad NFS4FD(double, DAT_005931ad)
#define DAT_005931b5 NFS4FD(double, DAT_005931b5)
#define DAT_005931bd NFS4FD(double, DAT_005931bd)
#define DAT_005931c5 NFS4FD(double, DAT_005931c5)
#define DAT_005931cd NFS4FD(double, DAT_005931cd)
#define DAT_005931d5 NFS4FD(double, DAT_005931d5)
#define DAT_005931dd NFS4FC(double, DAT_005931dd)
#define DAT_0059320d NFS4FD(double, DAT_0059320d)
#define DAT_00593215 NFS4FD(double, DAT_00593215)
#define DAT_0059321d NFS4FD(float, DAT_0059321d)
#define DAT_00593221 NFS4FD(float, DAT_00593221)
#define DAT_00593225 NFS4FC(float, DAT_00593225)
#define DAT_0059322d NFS4FD(double, DAT_0059322d)
#define DAT_00593235 NFS4FD(double, DAT_00593235)
#define DAT_0059323d NFS4FD(double, DAT_0059323d)
#define DAT_00593245 NFS4FD(double, DAT_00593245)
#define DAT_0059324d NFS4FD(double, DAT_0059324d)
#define DAT_00593255 NFS4FD(double, DAT_00593255)
#define DAT_0059325d NFS4FC(float, DAT_0059325d)
#define DAT_00593265 NFS4FD(double, DAT_00593265)
#define DAT_0059326d NFS4FD(double, DAT_0059326d)
#define DAT_00593275 NFS4FD(float, DAT_00593275)
#define DAT_00593279 NFS4FD(float, DAT_00593279)
#define DAT_0059327d NFS4FD(float, DAT_0059327d)
#define DAT_00593281 NFS4FD(float, DAT_00593281)
#define DAT_00593285 NFS4FC(float, DAT_00593285)
#define DAT_0059328d NFS4FD(double, DAT_0059328d)
#define DAT_00593295 NFS4FC(float, DAT_00593295)
#define DAT_0059329d NFS4FD(double, DAT_0059329d)
#define DAT_005932a5 NFS4FD(double, DAT_005932a5)
#define DAT_005932ad NFS4FC(float, DAT_005932ad)
#define DAT_005932b5 NFS4FD(double, DAT_005932b5)
#define DAT_005932bd NFS4FD(float, DAT_005932bd)
#define DAT_005932c1 NFS4FD(float, DAT_005932c1)
#define DAT_005932c5 NFS4FD(double, DAT_005932c5)
#define DAT_005932cd NFS4FD(double, DAT_005932cd)
#define DAT_005932d5 NFS4FD(double, DAT_005932d5)
#define DAT_005932dd NFS4FD(double, DAT_005932dd)
#define DAT_005932e5 NFS4FD(double, DAT_005932e5)
#define DAT_00593301 NFS4FD(float, DAT_00593301)
#define DAT_00593305 NFS4FD(float, DAT_00593305)
#define DAT_00593309 NFS4FD(float, DAT_00593309)
#define DAT_0059330d NFS4FD(float, DAT_0059330d)
#define DAT_00593311 NFS4FD(float, DAT_00593311)
#define DAT_00593315 NFS4FC(float, DAT_00593315)
#define DAT_0059331d NFS4FD(double, DAT_0059331d)
#define DAT_00593325 NFS4FC(float, DAT_00593325)
#define DAT_0059332d NFS4FD(double, DAT_0059332d)
#define DAT_00593335 NFS4FC(float, DAT_00593335)
#define DAT_0059333d NFS4FD(double, DAT_0059333d)
#define DAT_00593345 NFS4FC(float, DAT_00593345)
#define DAT_0059334d NFS4FD(double, DAT_0059334d)
#define DAT_00593355 NFS4FD(float, DAT_00593355)
#define DAT_00593359 NFS4FD(float, DAT_00593359)
#define DAT_0059335d NFS4FD(double, DAT_0059335d)
#define DAT_00593365 NFS4FD(double, DAT_00593365)
#define DAT_0059336d NFS4FD(double, DAT_0059336d)
#define DAT_00593375 NFS4FC(float, DAT_00593375)
#define DAT_0059337d NFS4FD(double, DAT_0059337d)
#define DAT_00593385 NFS4FD(float, DAT_00593385)
#define DAT_00593389 NFS4FD(float, DAT_00593389)
#define DAT_0059338d NFS4FD(float, DAT_0059338d)
#define DAT_00593391 NFS4FD(float, DAT_00593391)
#define DAT_00593395 NFS4FC(float, DAT_00593395)
#define DAT_0059339d NFS4FD(double, DAT_0059339d)
#define DAT_005933a5 NFS4FD(double, DAT_005933a5)
#define DAT_005933ad NFS4FD(double, DAT_005933ad)
#define DAT_005933b5 NFS4FD(double, DAT_005933b5)
#define DAT_005933bd NFS4FD(double, DAT_005933bd)
#define DAT_005933c5 NFS4FC(double, DAT_005933c5)
#define DAT_005933dd NFS4FC(char, DAT_005933dd)
#define DAT_005933e4 NFS4FC(char, DAT_005933e4)
#define DAT_005933fa NFS4FC(char, DAT_005933fa)
#define DAT_00593410 NFS4FC(char, DAT_00593410)
#define DAT_00593426 NFS4FC(char, DAT_00593426)
#define DAT_00593435 NFS4FC(char, DAT_00593435)
#define DAT_0059344b NFS4FC(char, DAT_0059344b)
#define DAT_00593461 NFS4FC(char, DAT_00593461)
#define DAT_00593477 NFS4FC(char, DAT_00593477)
#define DAT_00593486 NFS4FC(char, DAT_00593486)
#define DAT_00593491 NFS4FC(char, DAT_00593491)
#define DAT_005934ce NFS4FC(char, DAT_005934ce)
#define DAT_005934db NFS4FD(double, DAT_005934db)
#define DAT_005934e3 NFS4FD(double, DAT_005934e3)
#define DAT_005934eb NFS4FD(double, DAT_005934eb)
#define DAT_005934f3 NFS4FD(double, DAT_005934f3)
#define DAT_005934fb NFS4FD(double, DAT_005934fb)
#define DAT_00593503 NFS4FD(double, DAT_00593503)
#define DAT_0059350b NFS4FD(double, DAT_0059350b)
#define DAT_00593513 NFS4FD(double, DAT_00593513)
#define DAT_0059351b NFS4FC(double, DAT_0059351b)
#define DAT_00593553 NFS4FD(double, DAT_00593553)
#define DAT_0059355b NFS4FD(double, DAT_0059355b)
#define DAT_00593578 NFS4FC(char, DAT_00593578)
#define DAT_0059357c NFS4FC(char, DAT_0059357c)
#define DAT_00593588 NFS4FC(char, DAT_00593588)
#define DAT_005935a0 NFS4FC(char, DAT_005935a0)
#define DAT_005935c0 NFS4FC(char, DAT_005935c0)
#define DAT_005935d8 NFS4FC(char, DAT_005935d8)
#define DAT_005935f8 NFS4FC(char, DAT_005935f8)
#define DAT_00593618 NFS4FC(char, DAT_00593618)
#define DAT_00593638 NFS4FC(char, DAT_00593638)
#define DAT_00593658 NFS4FC(char, DAT_00593658)
#define DAT_00593678 NFS4FC(char, DAT_00593678)
#define DAT_00593690 NFS4FC(char, DAT_00593690)
#define DAT_005936ac NFS4FC(char, DAT_005936ac)
#define DAT_005936c4 NFS4FC(char, DAT_005936c4)
#define DAT_005936e4 NFS4FC(char, DAT_005936e4)
#define DAT_005936fc NFS4FC(char, DAT_005936fc)
#define DAT_0059371c NFS4FC(char, DAT_0059371c)
#define DAT_00593734 NFS4FC(char, DAT_00593734)
#define DAT_00593754 NFS4FC(char, DAT_00593754)
#define DAT_00593778 NFS4FC(char, DAT_00593778)
#define DAT_00593794 NFS4FC(char, DAT_00593794)
#define DAT_005937ac NFS4FC(char, DAT_005937ac)
#define DAT_005938c1 NFS4FD(float, DAT_005938c1)
#define DAT_005938c5 NFS4FD(float, DAT_005938c5)
#define DAT_005938c9 NFS4FD(float, DAT_005938c9)
#define DAT_005938cd NFS4FD(float, DAT_005938cd)
#define DAT_005938d1 NFS4FD(float, DAT_005938d1)
#define DAT_005938d5 NFS4FC(float, DAT_005938d5)
#define DAT_005938dd NFS4FD(double, DAT_005938dd)
#define DAT_005938e5 NFS4FD(double, DAT_005938e5)
#define DAT_005938ed NFS4FD(double, DAT_005938ed)
#define DAT_005938f5 NFS4FD(float, DAT_005938f5)
#define DAT_005938f9 NFS4FD(float, DAT_005938f9)
#define DAT_005938fd NFS4FD(float, DAT_005938fd)
#define DAT_00593901 NFS4FD(float, DAT_00593901)
#define DAT_00593905 NFS4FD(double, DAT_00593905)
#define DAT_0059390d NFS4FD(double, DAT_0059390d)
#define DAT_00593915 NFS4FD(double, DAT_00593915)
#define DAT_0059391d NFS4FD(double, DAT_0059391d)
#define DAT_00593925 NFS4FD(float, DAT_00593925)
#define DAT_00593929 NFS4FD(float, DAT_00593929)
#define DAT_0059392d NFS4FD(float, DAT_0059392d)
#define DAT_00593931 NFS4FD(float, DAT_00593931)
#define DAT_00593935 NFS4FC(float, DAT_00593935)
#define DAT_0059393d NFS4FD(double, DAT_0059393d)
#define DAT_00593945 NFS4FD(float, DAT_00593945)
#define DAT_00593949 NFS4FD(float, DAT_00593949)
#define DAT_0059394d NFS4FD(double, DAT_0059394d)
#define DAT_00593955 NFS4FD(double, DAT_00593955)
#define DAT_0059395d NFS4FD(double, DAT_0059395d)
#define DAT_00593965 NFS4FD(float, DAT_00593965)
#define DAT_00593969 NFS4FC(char, DAT_00593969)
#define DAT_0059396e NFS4FC(char, DAT_0059396e)
#define DAT_00593973 NFS4FC(char, DAT_00593973)
#define DAT_00593978 NFS4FC(char, DAT_00593978)
#define DAT_0059397d NFS4FC(char, DAT_0059397d)
#define DAT_00593982 NFS4FC(char, DAT_00593982)
#define DAT_00593987 NFS4FC(char, DAT_00593987)
#define DAT_0059398c NFS4FC(char, DAT_0059398c)
#define DAT_00593991 NFS4FC(char, DAT_00593991)
#define DAT_00593996 NFS4FC(char, DAT_00593996)
#define DAT_0059399b NFS4FC(char, DAT_0059399b)
#define DAT_005939a0 NFS4FC(char, DAT_005939a0)
#define DAT_005939a5 NFS4FC(char, DAT_005939a5)
#define DAT_005939aa NFS4FC(char, DAT_005939aa)
#define DAT_005939af NFS4FC(char, DAT_005939af)
#define DAT_005939b4 NFS4FC(char, DAT_005939b4)
#define DAT_005939b9 NFS4FC(char, DAT_005939b9)
#define DAT_005939be NFS4FC(char, DAT_005939be)
#define DAT_005939c3 NFS4FC(char, DAT_005939c3)
#define DAT_005939c8 NFS4FC(char, DAT_005939c8)
#define DAT_005939cd NFS4FC(char, DAT_005939cd)
#define DAT_00593a0a NFS4FD(float, DAT_00593a0a)
#define DAT_00593a0e NFS4FD(float, DAT_00593a0e)
#define DAT_00593a12 NFS4FD(float, DAT_00593a12)
#define DAT_00593a16 NFS4FD(float, DAT_00593a16)
#define DAT_00593a1a NFS4FD(float, DAT_00593a1a)
#define DAT_00593a1e NFS4FD(float, DAT_00593a1e)
#define DAT_00593a22 NFS4FD(float, DAT_00593a22)
#define DAT_00593a26 NFS4FD(float, DAT_00593a26)
#define DAT_00593a2a NFS4FD(float, DAT_00593a2a)
#define DAT_00593a2e NFS4FD(float, DAT_00593a2e)
#define DAT_00593a32 NFS4FD(float, DAT_00593a32)
#define DAT_00593a36 NFS4FD(float, DAT_00593a36)
#define DAT_00593a3a NFS4FD(float, DAT_00593a3a)
#define DAT_00593a3e NFS4FD(float, DAT_00593a3e)
#define DAT_00593a42 NFS4FD(float, DAT_00593a42)
#define DAT_00593a46 NFS4FD(float, DAT_00593a46)
#define DAT_00593a4a NFS4FD(float, DAT_00593a4a)
#define DAT_00593a4e NFS4FD(float, DAT_00593a4e)
#define DAT_00593a52 NFS4FD(float, DAT_00593a52)
#define DAT_00593a56 NFS4FD(float, DAT_00593a56)
#define DAT_00593a5a NFS4FD(float, DAT_00593a5a)
#define DAT_00593a5e NFS4FD(float, DAT_00593a5e)
#define DAT_00593a62 NFS4FD(float, DAT_00593a62)
#define DAT_00593a66 NFS4FD(float, DAT_00593a66)
#define DAT_00593a6a NFS4FD(float, DAT_00593a6a)
#define DAT_00593a6e NFS4FD(float, DAT_00593a6e)
#define DAT_00593a72 NFS4FD(float, DAT_00593a72)
#define DAT_00593a76 NFS4FD(float, DAT_00593a76)
#define DAT_00593a7a NFS4FD(float, DAT_00593a7a)
#define DAT_00593a7e NFS4FD(float, DAT_00593a7e)
#define DAT_00593a82 NFS4FD(float, DAT_00593a82)
#define DAT_00593a86 NFS4FD(float, DAT_00593a86)
#define DAT_00593a8a NFS4FD(float, DAT_00593a8a)
#define DAT_00593a8e NFS4FD(float, DAT_00593a8e)
#define DAT_00593a92 NFS4FD(float, DAT_00593a92)
#define DAT_00593a96 NFS4FD(float, DAT_00593a96)
#define DAT_00593a9a NFS4FD(float, DAT_00593a9a)
#define DAT_00593a9e NFS4FD(float, DAT_00593a9e)
#define DAT_00593aa2 NFS4FD(float, DAT_00593aa2)
#define DAT_00593aa6 NFS4FD(float, DAT_00593aa6)
#define DAT_00593add NFS4FC(char, DAT_00593add)
#define DAT_00593ae1 NFS4FC(char, DAT_00593ae1)
#define DAT_00593b03 NFS4FC(char, DAT_00593b03)
#define DAT_00593b0b NFS4FD(char, DAT_00593b0b)
#define DAT_00593b0c NFS4FC(char, DAT_00593b0c)
#define DAT_00593b14 NFS4FD(char, DAT_00593b14)
#define DAT_00593b15 NFS4FC(char, DAT_00593b15)
#define DAT_00593b1f NFS4FC(char, DAT_00593b1f)
#define DAT_00593b33 NFS4FC(char, DAT_00593b33)
#define DAT_00593b47 NFS4FC(char, DAT_00593b47)
#define DAT_00593b5b NFS4FC(char, DAT_00593b5b)
#define DAT_00593b6d NFS4FC(float, DAT_00593b6d)
#define DAT_00593b75 NFS4FD(double, DAT_00593b75)
#define DAT_00593b7d NFS4FD(double, DAT_00593b7d)
#define DAT_00593b85 NFS4FD(double, DAT_00593b85)
#define DAT_00593b8d NFS4FC(char, DAT_00593b8d)
#define DAT_00593b92 NFS4FC(char, DAT_00593b92)
#define DAT_00593b97 NFS4FC(char, DAT_00593b97)
#define DAT_00593b9c NFS4FC(char, DAT_00593b9c)
#define DAT_00593ba3 NFS4FC(char, DAT_00593ba3)
#define DAT_00593baa NFS4FC(char, DAT_00593baa)
#define DAT_00593bb5 NFS4FD(double, DAT_00593bb5)
#define DAT_00593bbd NFS4FD(double, DAT_00593bbd)
#define DAT_00593bc5 NFS4FD(double, DAT_00593bc5)
#define DAT_00593bcd NFS4FD(double, DAT_00593bcd)
#define DAT_00593bd5 NFS4FC(float, DAT_00593bd5)
#define DAT_00593bdd NFS4FD(double, DAT_00593bdd)
#define DAT_00593be5 NFS4FD(double, DAT_00593be5)
#define DAT_00593bed NFS4FD(double, DAT_00593bed)
#define DAT_00593bf5 NFS4FD(double, DAT_00593bf5)
#define DAT_00593bfd NFS4FD(double, DAT_00593bfd)
#define DAT_00593c05 NFS4FD(double, DAT_00593c05)
#define DAT_00593c0d NFS4FD(double, DAT_00593c0d)
#define DAT_00593c15 NFS4FC(float, DAT_00593c15)
#define DAT_00593c1d NFS4FD(double, DAT_00593c1d)
#define DAT_00593c25 NFS4FD(float, DAT_00593c25)
#define DAT_00593c4e NFS4FC(char, DAT_00593c4e)
#define DAT_00593ccc NFS4FC(char, DAT_00593ccc)
#define DAT_00593ce6 NFS4FC(char, DAT_00593ce6)
#define DAT_00593d00 NFS4FC(char, DAT_00593d00)
#define DAT_00593d1a NFS4FC(char, DAT_00593d1a)
#define DAT_00593ecb NFS4FC(char, DAT_00593ecb)
#define DAT_0059415c NFS4FC(float, DAT_0059415c)
#define DAT_0059416c NFS4FD(float, DAT_0059416c)
#define g_k_depth_far NFS4FD(double, g_k_depth_far)
#define g_k_depth_near NFS4FD(double, g_k_depth_near)
#define g_k_half NFS4FD(double, g_k_half)
#define g_k_cursor_size NFS4FD(float, g_k_cursor_size)
#define DAT_005941a3 NFS4FC(char, DAT_005941a3)
#define DAT_005941aa NFS4FC(char, DAT_005941aa)
#define DAT_005941af NFS4FC(char, DAT_005941af)
#define DAT_005941b8 NFS4FC(char, DAT_005941b8)
#define DAT_005941c1 NFS4FC(char, DAT_005941c1)
#define DAT_005941ca NFS4FC(char, DAT_005941ca)
#define DAT_005941d3 NFS4FC(char, DAT_005941d3)
#define DAT_005941dd NFS4FC(char, DAT_005941dd)
#define DAT_005941e6 NFS4FC(char, DAT_005941e6)
#define DAT_005941ef NFS4FC(char, DAT_005941ef)
#define DAT_005941f8 NFS4FC(char, DAT_005941f8)
#define DAT_00594202 NFS4FC(char, DAT_00594202)
#define DAT_0059420b NFS4FC(char, DAT_0059420b)
#define DAT_00594214 NFS4FC(char, DAT_00594214)
#define DAT_0059421d NFS4FC(char, DAT_0059421d)
#define DAT_00594226 NFS4FC(char, DAT_00594226)
#define DAT_00594230 NFS4FC(char, DAT_00594230)
#define DAT_00594239 NFS4FC(char, DAT_00594239)
#define DAT_00594242 NFS4FC(char, DAT_00594242)
#define DAT_0059424b NFS4FC(char, DAT_0059424b)
#define DAT_005942b4 NFS4FD(double, DAT_005942b4)
#define DAT_005942bc NFS4FD(double, DAT_005942bc)
#define DAT_005942c4 NFS4FD(double, DAT_005942c4)
#define DAT_005942cc NFS4FD(double, DAT_005942cc)
#define DAT_005942d4 NFS4FD(double, DAT_005942d4)
#define DAT_005942dc NFS4FD(double, DAT_005942dc)
#define DAT_005942e4 NFS4FD(double, DAT_005942e4)
#define DAT_005942ec NFS4FD(double, DAT_005942ec)
#define DAT_005942f4 NFS4FD(double, DAT_005942f4)
#define DAT_005942fc NFS4FD(double, DAT_005942fc)
#define DAT_0059432a NFS4FC(char, DAT_0059432a)
#define DAT_00594340 NFS4FC(char, DAT_00594340)
#define DAT_00594356 NFS4FC(char, DAT_00594356)
#define DAT_0059436c NFS4FC(char, DAT_0059436c)
#define DAT_00594382 NFS4FC(char, DAT_00594382)
#define DAT_00594396 NFS4FC(char, DAT_00594396)
#define DAT_005943aa NFS4FC(char, DAT_005943aa)
#define DAT_005943be NFS4FC(char, DAT_005943be)
#define DAT_005944d3 NFS4FC(char, DAT_005944d3)
#define DAT_005944d8 NFS4FC(char, DAT_005944d8)
#define DAT_005944dc NFS4FC(char, DAT_005944dc)
#define DAT_005944e0 NFS4FC(char, DAT_005944e0)
#define DAT_005944e4 NFS4FC(char, DAT_005944e4)
#define g_str_empty_a NFS4FD(char, g_str_empty_a)
#define g_str_empty_b NFS4FC(char, g_str_empty_b)
#define DAT_005944f3 NFS4FC(char, DAT_005944f3)
#define g_mem_tag_rec NFS4FD(char, g_mem_tag_rec)
#define g_mem_tag_data NFS4FD(char, g_mem_tag_data)
#define DAT_00594521 NFS4FC(char, DAT_00594521)
#define DAT_00594682 NFS4FD(float, DAT_00594682)
#define DAT_00594686 NFS4FC(float, DAT_00594686)
#define DAT_005946a6 NFS4FC(float, DAT_005946a6)
#define DAT_005946ae NFS4FD(double, DAT_005946ae)
#define DAT_005946b6 NFS4FC(char, DAT_005946b6)
#define DAT_0059470c NFS4FC(unsigned char, DAT_0059470c)
#define DAT_0059470e NFS4FC(unsigned char, DAT_0059470e)
#define DAT_00594710 NFS4FC(unsigned char, DAT_00594710)
#define DAT_00594712 NFS4FC(unsigned char, DAT_00594712)
#define DAT_00594714 NFS4FC(char, DAT_00594714)
#define DAT_0059471a NFS4FC(char, DAT_0059471a)
#define DAT_00594720 NFS4FC(char, DAT_00594720)
#define DAT_00594726 NFS4FC(char, DAT_00594726)
#define DAT_0059472c NFS4FC(char, DAT_0059472c)
#define DAT_00594732 NFS4FC(char, DAT_00594732)
#define DAT_00594736 NFS4FC(char, DAT_00594736)
#define DAT_00594743 NFS4FC(char, DAT_00594743)
#define DAT_00594749 NFS4FC(char, DAT_00594749)
#define DAT_0059474e NFS4FC(char, DAT_0059474e)
#define DAT_00594753 NFS4FC(char, DAT_00594753)
#define DAT_0059475f NFS4FC(char, DAT_0059475f)
#define DAT_00594764 NFS4FC(char, DAT_00594764)
#define DAT_00594769 NFS4FC(char, DAT_00594769)
#define DAT_0059476e NFS4FC(char, DAT_0059476e)
#define DAT_00594773 NFS4FC(char, DAT_00594773)
#define DAT_00594778 NFS4FC(char, DAT_00594778)
#define DAT_0059477d NFS4FC(char, DAT_0059477d)
#define DAT_00594782 NFS4FC(char, DAT_00594782)
#define DAT_00594787 NFS4FC(char, DAT_00594787)
#define DAT_0059478c NFS4FC(char, DAT_0059478c)
#define DAT_00594792 NFS4FC(char, DAT_00594792)
#define DAT_00594797 NFS4FC(char, DAT_00594797)
#define DAT_0059479e NFS4FC(char, DAT_0059479e)
#define DAT_005947ae NFS4FC(char, DAT_005947ae)
#define DAT_005947bd NFS4FC(char, DAT_005947bd)
#define DAT_005947cd NFS4FC(char, DAT_005947cd)
#define DAT_005947d3 NFS4FC(char, DAT_005947d3)
#define DAT_005947e6 NFS4FC(char, DAT_005947e6)
#define DAT_005947f7 NFS4FC(char, DAT_005947f7)
#define DAT_0059484e NFS4FC(char, DAT_0059484e)
#define DAT_00594853 NFS4FC(char, DAT_00594853)
#define DAT_00594858 NFS4FC(char, DAT_00594858)
#define DAT_0059485d NFS4FC(char, DAT_0059485d)
#define DAT_00594862 NFS4FC(char, DAT_00594862)
#define DAT_00594867 NFS4FC(char, DAT_00594867)
#define DAT_0059486c NFS4FD(char, DAT_0059486c)
#define DAT_0059486d NFS4FC(char, DAT_0059486d)
#define DAT_0059489a NFS4FC(char, DAT_0059489a)
#define DAT_0059492f NFS4FC(char, DAT_0059492f)
#define DAT_00594a26 NFS4FC(char, DAT_00594a26)
#define DAT_00594a29 NFS4FC(char, DAT_00594a29)
#define DAT_00594a34 NFS4FC(char, DAT_00594a34)
#define DAT_00594a39 NFS4FC(char, DAT_00594a39)
#define DAT_00594a3e NFS4FC(char, DAT_00594a3e)
#define DAT_00594a49 NFS4FC(char, DAT_00594a49)
#define DAT_00594a64 NFS4FC(char, DAT_00594a64)
#define DAT_00594a68 NFS4FC(char, DAT_00594a68)
#define DAT_00594a73 NFS4FC(char, DAT_00594a73)
#define DAT_00594a7b NFS4FC(char, DAT_00594a7b)
#define DAT_00594a8b NFS4FC(char, DAT_00594a8b)
#define DAT_00594a93 NFS4FC(char, DAT_00594a93)
#define DAT_00594a9a NFS4FC(char, DAT_00594a9a)
#define DAT_00594aa7 NFS4FC(char, DAT_00594aa7)
#define DAT_00594ab3 NFS4FC(char, DAT_00594ab3)
#define DAT_00594ab9 NFS4FC(char, DAT_00594ab9)
#define DAT_00594ac4 NFS4FC(char, DAT_00594ac4)
#define DAT_00594aca NFS4FC(char, DAT_00594aca)
#define DAT_00594ad5 NFS4FC(char, DAT_00594ad5)
#define DAT_00594ae0 NFS4FC(char, DAT_00594ae0)
#define DAT_00594ae5 NFS4FC(char, DAT_00594ae5)
#define DAT_00594af0 NFS4FC(char, DAT_00594af0)
#define DAT_00594af5 NFS4FC(char, DAT_00594af5)
#define DAT_00594afb NFS4FC(char, DAT_00594afb)
#define DAT_00595150 NFS4FC(char, DAT_00595150)
#define DAT_00595157 NFS4FC(char, DAT_00595157)
#define DAT_00595f92 NFS4FD(float, DAT_00595f92)
#define DAT_00595f96 NFS4FD(float, DAT_00595f96)
#define DAT_00595f9a NFS4FD(float, DAT_00595f9a)
#define DAT_00595f9e NFS4FD(float, DAT_00595f9e)
#define DAT_00595fa2 NFS4FC(char, DAT_00595fa2)
#define DAT_00595fae NFS4FC(char, DAT_00595fae)
#define DAT_00595fba NFS4FC(char, DAT_00595fba)
#define DAT_00595fc6 NFS4FC(char, DAT_00595fc6)
#define DAT_00595fd2 NFS4FC(char, DAT_00595fd2)
#define DAT_00595fe1 NFS4FC(char, DAT_00595fe1)
#define DAT_00595ff0 NFS4FC(char, DAT_00595ff0)
#define DAT_00595fff NFS4FC(char, DAT_00595fff)
#define DAT_0059600c NFS4FC(char, DAT_0059600c)
#define DAT_00596019 NFS4FC(char, DAT_00596019)
#define g_k_023 NFS4FD(float, g_k_023)
#define g_k_027 NFS4FD(float, g_k_027)
#define K_02b NFS4FD(float, K_02b)
#define K_02f NFS4FD(float, K_02f)
#define g_k_033 NFS4FD(float, g_k_033)
#define g_k_037 NFS4FD(float, g_k_037)
#define DAT_0059603b NFS4FD(double, DAT_0059603b)
#define g_k_043 NFS4FD(float, g_k_043)
#define g_k_047 NFS4FD(float, g_k_047)
#define K_04b NFS4FD(float, K_04b)
#define K_04f NFS4FD(float, K_04f)
#define g_k_053 NFS4FD(float, g_k_053)
#define g_k_057 NFS4FD(float, g_k_057)
#define DAT_0059605b NFS4FC(char, DAT_0059605b)
#define K_05f NFS4FD(float, K_05f)
#define g_k_063 NFS4FC(float, g_k_063)
#define DAT_0059606b NFS4FD(double, DAT_0059606b)
#define DAT_00596073 NFS4FC(float, DAT_00596073)
#define DAT_0059607b NFS4FD(double, DAT_0059607b)
#define DAT_00596083 NFS4FD(float, DAT_00596083)
#define DAT_00596087 NFS4FC(char, DAT_00596087)
#define DAT_00596089 NFS4FC(char, DAT_00596089)
#define DAT_0059608b NFS4FD(double, DAT_0059608b)
#define DAT_00596093 NFS4FD(double, DAT_00596093)
#define DAT_0059609b NFS4FD(float, DAT_0059609b)
#define DAT_0059609f NFS4FD(float, DAT_0059609f)
#define DAT_005960a3 NFS4FD(float, DAT_005960a3)
#define DAT_005960a7 NFS4FD(float, DAT_005960a7)
#define DAT_005960ab NFS4FD(double, DAT_005960ab)
#define DAT_005960b3 NFS4FC(float, DAT_005960b3)
#define DAT_005960bb NFS4FD(double, DAT_005960bb)
#define DAT_005960c3 NFS4FD(float, DAT_005960c3)
#define DAT_005960c7 NFS4FD(float, DAT_005960c7)
#define DAT_005960cb NFS4FD(float, DAT_005960cb)
#define g_k_0cf NFS4FD(float, g_k_0cf)
#define g_k_0d3 NFS4FD(float, g_k_0d3)
#define g_k_0d7 NFS4FD(float, g_k_0d7)
#define g_k_0db NFS4FD(float, g_k_0db)
#define g_k_0df NFS4FD(float, g_k_0df)
#define g_k_0e3 NFS4FD(float, g_k_0e3)
#define g_k_0e7 NFS4FD(float, g_k_0e7)
#define g_k_0eb NFS4FD(float, g_k_0eb)
#define g_k_0ef NFS4FD(float, g_k_0ef)
#define DAT_005960f3 NFS4FC(char, DAT_005960f3)
#define DAT_005960f5 NFS4FC(char, DAT_005960f5)
#define DAT_005960fb NFS4FC(double, DAT_005960fb)
#define DAT_0059610b NFS4FD(float, DAT_0059610b)
#define DAT_0059610f NFS4FD(float, DAT_0059610f)
#define DAT_00596113 NFS4FD(float, DAT_00596113)
#define DAT_00596117 NFS4FD(float, DAT_00596117)
#define DAT_0059611b NFS4FD(float, DAT_0059611b)
#define DAT_0059611f NFS4FD(float, DAT_0059611f)
#define DAT_00596123 NFS4FD(float, DAT_00596123)
#define DAT_00596127 NFS4FD(float, DAT_00596127)
#define DAT_0059612b NFS4FD(float, DAT_0059612b)
#define DAT_0059612f NFS4FD(float, DAT_0059612f)
#define DAT_00596133 NFS4FD(float, DAT_00596133)
#define DAT_00596137 NFS4FD(float, DAT_00596137)
#define DAT_0059613b NFS4FD(float, DAT_0059613b)
#define DAT_0059613f NFS4FD(float, DAT_0059613f)
#define DAT_00596143 NFS4FD(float, DAT_00596143)
#define DAT_00596147 NFS4FD(float, DAT_00596147)
#define DAT_0059614b NFS4FD(float, DAT_0059614b)
#define DAT_0059614f NFS4FD(float, DAT_0059614f)
#define DAT_00596153 NFS4FC(char, DAT_00596153)
#define DAT_00596158 NFS4FC(char, DAT_00596158)
#define DAT_0059615d NFS4FC(char, DAT_0059615d)
#define DAT_00596162 NFS4FC(char, DAT_00596162)
#define DAT_00596167 NFS4FC(char, DAT_00596167)
#define DAT_0059616c NFS4FC(char, DAT_0059616c)
#define DAT_00596171 NFS4FC(char, DAT_00596171)
#define DAT_00596176 NFS4FC(char, DAT_00596176)
#define DAT_0059617b NFS4FC(char, DAT_0059617b)
#define DAT_00596180 NFS4FC(char, DAT_00596180)
#define DAT_00596185 NFS4FC(char, DAT_00596185)
#define DAT_0059618a NFS4FC(char, DAT_0059618a)
#define DAT_0059618f NFS4FC(char, DAT_0059618f)
#define DAT_00596194 NFS4FC(char, DAT_00596194)
#define DAT_00596199 NFS4FC(char, DAT_00596199)
#define DAT_0059619e NFS4FC(char, DAT_0059619e)
#define DAT_005961a3 NFS4FC(char, DAT_005961a3)
#define DAT_0059620e NFS4FD(char, DAT_0059620e)
#define DAT_0059620f NFS4FC(char, DAT_0059620f)
#define DAT_0059622d NFS4FC(char, DAT_0059622d)
#define DAT_0059624e NFS4FD(char, DAT_0059624e)
#define DAT_0059624f NFS4FC(char, DAT_0059624f)
#define DAT_0059626e NFS4FC(char, DAT_0059626e)
#define DAT_0059628d NFS4FC(char, DAT_0059628d)
#define DAT_0059629f NFS4FC(char, DAT_0059629f)
#define DAT_005962b1 NFS4FC(char, DAT_005962b1)
#define DAT_005962b5 NFS4FC(char, DAT_005962b5)
#define DAT_005962b9 NFS4FC(char, DAT_005962b9)
#define DAT_005962bd NFS4FC(char, DAT_005962bd)
#define DAT_005962cd NFS4FC(char, DAT_005962cd)
#define DAT_005962d1 NFS4FC(char, DAT_005962d1)
#define DAT_005962d5 NFS4FC(char, DAT_005962d5)
#define DAT_005962d9 NFS4FC(char, DAT_005962d9)
#define DAT_005962f5 NFS4FC(char, DAT_005962f5)
#define DAT_005962f9 NFS4FC(char, DAT_005962f9)
#define DAT_005962fd NFS4FC(char, DAT_005962fd)
#define DAT_00596301 NFS4FC(char, DAT_00596301)
#define DAT_00596305 NFS4FC(char, DAT_00596305)
#define DAT_00596315 NFS4FC(char, DAT_00596315)
#define DAT_0059631f NFS4FC(char, DAT_0059631f)
#define DAT_0059632f NFS4FC(char, DAT_0059632f)
#define DAT_0059633b NFS4FC(char, DAT_0059633b)
#define DAT_00596343 NFS4FC(char, DAT_00596343)
#define DAT_00596347 NFS4FC(char, DAT_00596347)
#define DAT_00596357 NFS4FC(char, DAT_00596357)
#define g_flag_fmt NFS4FC(char, g_flag_fmt)
#define g_k_master_scale NFS4FD(float, g_k_master_scale)
#define g_k_anchor_mul NFS4FD(float, g_k_anchor_mul)
#define g_k_anchor_add NFS4FD(float, g_k_anchor_add)
#define g_k_set1 NFS4FD(float, g_k_set1)
#define g_k_set0 NFS4FD(float, g_k_set0)
#define g_k_set2 NFS4FD(float, g_k_set2)
#define g_k_set3 NFS4FD(float, g_k_set3)
#define g_k_set4 NFS4FD(float, g_k_set4)
#define g_k_ref_m NFS4FD(float, g_k_ref_m)
#define g_k_ref1 NFS4FD(float, g_k_ref1)
#define g_k_ref0 NFS4FD(float, g_k_ref0)
#define g_k_ref2 NFS4FD(float, g_k_ref2)
#define g_k_ref3 NFS4FD(float, g_k_ref3)
#define g_k_ref4 NFS4FC(float, g_k_ref4)
#define DAT_00596478 NFS4FC(char, DAT_00596478)
#define DAT_0059647d NFS4FC(char, DAT_0059647d)
#define DAT_00596493 NFS4FC(char, DAT_00596493)
#define DAT_005964a9 NFS4FC(char, DAT_005964a9)
#define DAT_005964bf NFS4FC(char, DAT_005964bf)
#define DAT_005964fa NFS4FC(double, DAT_005964fa)
#define DAT_00596512 NFS4FD(double, DAT_00596512)
#define DAT_00596641 NFS4FD(char, DAT_00596641)
#define DAT_00596642 NFS4FD(char, DAT_00596642)
#define DAT_00596643 NFS4FD(char, DAT_00596643)
#define DAT_00596644 NFS4FD(char, DAT_00596644)
#define DAT_00596645 NFS4FD(char, DAT_00596645)
#define DAT_00596646 NFS4FD(char, DAT_00596646)
#define DAT_00596647 NFS4FD(char, DAT_00596647)
#define DAT_00596648 NFS4FC(char, DAT_00596648)
#define DAT_0059664a NFS4FC(char, DAT_0059664a)
#define DAT_0059664c NFS4FD(char, DAT_0059664c)
#define DAT_0059664d NFS4FC(char, DAT_0059664d)
#define DAT_0059665a NFS4FC(char, DAT_0059665a)
#define DAT_00596665 NFS4FC(char, DAT_00596665)
#define DAT_00596672 NFS4FC(char, DAT_00596672)
#define DAT_0059667f NFS4FC(char, DAT_0059667f)
#define DAT_00596b98 NFS4FD(float, DAT_00596b98)
#define DAT_00596b9c NFS4FC(float, DAT_00596b9c)
#define DAT_00596bb0 NFS4FC(float, DAT_00596bb0)
#define DAT_00596c54 NFS4FD(float, DAT_00596c54)
#define DAT_00596c58 NFS4FC(float, DAT_00596c58)
#define DAT_00596c6c NFS4FD(float, DAT_00596c6c)
#define DAT_00596e81 NFS4FC(char, DAT_00596e81)
#define DAT_00597027 NFS4FC(char, DAT_00597027)
#define DAT_0059716b NFS4FC(char, DAT_0059716b)
#define g_tick_scale NFS4FD(float, g_tick_scale)
#define g_tick_scale2 NFS4FD(float, g_tick_scale2)
#define g_fx_dt NFS4FD(double, g_fx_dt)
#define g_fx_ratio_scale NFS4FD(float, g_fx_ratio_scale)
#define DAT_0059746b NFS4FC(char, DAT_0059746b)
#define DAT_0059746f NFS4FC(char, DAT_0059746f)
#define DAT_00597473 NFS4FC(char, DAT_00597473)
#define DAT_00597477 NFS4FC(char, DAT_00597477)
#define DAT_0059747b NFS4FC(char, DAT_0059747b)
#define DAT_0059748e NFS4FC(char, DAT_0059748e)
#define DAT_005975c2 NFS4FC(char, DAT_005975c2)
#define DAT_005975c7 NFS4FC(char, DAT_005975c7)
#define DAT_005975cc NFS4FC(char, DAT_005975cc)
#define DAT_005975e2 NFS4FC(char, DAT_005975e2)
#define DAT_005975e7 NFS4FC(char, DAT_005975e7)
#define DAT_005975ec NFS4FC(char, DAT_005975ec)
#define DAT_005975f1 NFS4FC(char, DAT_005975f1)
#define DAT_005975fa NFS4FC(char, DAT_005975fa)
#define g_cf_m7 NFS4FD(float, g_cf_m7)
#define g_cf_p7 NFS4FD(float, g_cf_p7)
#define g_cf_p6 NFS4FD(float, g_cf_p6)
#define g_cf_m6 NFS4FD(float, g_cf_m6)
#define g_cf_m2 NFS4FD(float, g_cf_m2)
#define g_cf_m7b NFS4FD(float, g_cf_m7b)
#define g_cf_m10 NFS4FD(float, g_cf_m10)
#define g_cf_m14 NFS4FD(float, g_cf_m14)
#define g_cf_m2b NFS4FD(float, g_cf_m2b)
#define DAT_0059762c NFS4FC(char, DAT_0059762c)
#define DAT_0059763c NFS4FD(double, DAT_0059763c)
#define DAT_00597644 NFS4FC(float, DAT_00597644)
#define DAT_00597650 NFS4FC(char, DAT_00597650)
#define DAT_00597854 NFS4FD(double, DAT_00597854)
#define DAT_0059785c NFS4FD(double, DAT_0059785c)
#define DAT_00597864 NFS4FD(double, DAT_00597864)
#define DAT_0059786c NFS4FD(double, DAT_0059786c)
#define DAT_00597874 NFS4FC(char, DAT_00597874)
#define DAT_00597879 NFS4FC(char, DAT_00597879)
#define DAT_0059787e NFS4FC(char, DAT_0059787e)
#define DAT_00597883 NFS4FC(char, DAT_00597883)
#define DAT_0059788f NFS4FC(char, DAT_0059788f)
#define DAT_0059789a NFS4FC(char, DAT_0059789a)
#define DAT_005978a6 NFS4FC(char, DAT_005978a6)
#define DAT_005978b4 NFS4FC(char, DAT_005978b4)
#define DAT_005978c6 NFS4FC(char, DAT_005978c6)
#define DAT_005978d6 NFS4FC(char, DAT_005978d6)
#define DAT_005978e3 NFS4FC(char, DAT_005978e3)
#define DAT_005978f0 NFS4FD(float, DAT_005978f0)
#define DAT_0059792d NFS4FD(double, DAT_0059792d)
#define DAT_00597935 NFS4FD(float, DAT_00597935)
#define DAT_00597939 NFS4FD(float, DAT_00597939)
#define DAT_0059793d NFS4FC(float, DAT_0059793d)
#define DAT_00597945 NFS4FD(double, DAT_00597945)
#define DAT_0059794d NFS4FC(char, DAT_0059794d)
#define DAT_00597950 NFS4FC(char, DAT_00597950)
#define DAT_00597955 NFS4FC(float, DAT_00597955)
#define DAT_0059795d NFS4FD(double, DAT_0059795d)
#define DAT_00597965 NFS4FD(float, DAT_00597965)
#define DAT_00597969 NFS4FD(float, DAT_00597969)
#define DAT_0059796d NFS4FC(float, DAT_0059796d)
#define DAT_00597975 NFS4FD(double, DAT_00597975)
#define DAT_0059797d NFS4FD(double, DAT_0059797d)
#define DAT_00597985 NFS4FD(float, DAT_00597985)
#define DAT_00597989 NFS4FD(float, DAT_00597989)
#define DAT_0059798d NFS4FD(double, DAT_0059798d)
#define DAT_00597995 NFS4FC(char, DAT_00597995)
#define DAT_00597999 NFS4FD(float, DAT_00597999)
#define DAT_0059799d NFS4FD(float, DAT_0059799d)
#define DAT_005979a1 NFS4FD(float, DAT_005979a1)
#define DAT_005979a5 NFS4FC(char, DAT_005979a5)
#define DAT_005979aa NFS4FC(char, DAT_005979aa)
#define DAT_005979ae NFS4FC(char, DAT_005979ae)
#define DAT_005979b7 NFS4FC(char, DAT_005979b7)
#define DAT_005979c0 NFS4FC(char, DAT_005979c0)
#define DAT_005979c9 NFS4FC(char, DAT_005979c9)
#define DAT_005979d2 NFS4FC(char, DAT_005979d2)
#define DAT_005979d5 NFS4FC(char, DAT_005979d5)
#define DAT_005979d8 NFS4FC(char, DAT_005979d8)
#define DAT_005979df NFS4FC(char, DAT_005979df)
#define DAT_005979e8 NFS4FC(char, DAT_005979e8)
#define DAT_005979f0 NFS4FC(char, DAT_005979f0)
#define DAT_005979fc NFS4FC(char, DAT_005979fc)
#define DAT_00597a04 NFS4FC(char, DAT_00597a04)
#define DAT_00597a0c NFS4FC(char, DAT_00597a0c)
#define DAT_00597a1a NFS4FC(char, DAT_00597a1a)
#define DAT_00597a24 NFS4FC(char, DAT_00597a24)
#define DAT_00597a2d NFS4FD(double, DAT_00597a2d)
#define DAT_00597a35 NFS4FD(double, DAT_00597a35)
#define DAT_00597a3d NFS4FD(double, DAT_00597a3d)
#define DAT_00597a45 NFS4FC(float, DAT_00597a45)
#define DAT_00597a4d NFS4FD(double, DAT_00597a4d)
#define DAT_00597a55 NFS4FD(double, DAT_00597a55)
#define DAT_00597a5d NFS4FC(float, DAT_00597a5d)
#define DAT_00597a65 NFS4FD(double, DAT_00597a65)
#define DAT_00597a6d NFS4FC(char, DAT_00597a6d)
#define DAT_00597a75 NFS4FD(double, DAT_00597a75)
#define DAT_00597a7d NFS4FC(char, DAT_00597a7d)
#define DAT_00597a87 NFS4FC(char, DAT_00597a87)
#define DAT_00597a89 NFS4FC(char, DAT_00597a89)
#define DAT_00597a8c NFS4FC(char, DAT_00597a8c)
#define DAT_00597aa9 NFS4FC(char, DAT_00597aa9)
#define DAT_00597ab1 NFS4FC(char, DAT_00597ab1)
#define DAT_00597bfb NFS4FC(char, DAT_00597bfb)
#define DAT_00597c00 NFS4FC(char, DAT_00597c00)
#define DAT_00597c0d NFS4FC(char, DAT_00597c0d)
#define DAT_00597c12 NFS4FC(char, DAT_00597c12)
#define DAT_00597c17 NFS4FC(char, DAT_00597c17)
#define DAT_00597c1c NFS4FC(char, DAT_00597c1c)
#define DAT_00597c27 NFS4FC(char, DAT_00597c27)
#define DAT_00597c2c NFS4FC(char, DAT_00597c2c)
#define DAT_00597c31 NFS4FC(char, DAT_00597c31)
#define DAT_00597c36 NFS4FC(char, DAT_00597c36)
#define DAT_00597c65 NFS4FC(char, DAT_00597c65)
#define DAT_00597c7e NFS4FC(char, DAT_00597c7e)
#define DAT_00597c83 NFS4FC(char, DAT_00597c83)
#define DAT_00597c88 NFS4FC(char, DAT_00597c88)
#define DAT_00597c8d NFS4FC(char, DAT_00597c8d)
#define DAT_00597c92 NFS4FC(char, DAT_00597c92)
#define DAT_00597c97 NFS4FC(char, DAT_00597c97)
#define DAT_00597c9c NFS4FC(char, DAT_00597c9c)
#define DAT_00597ca4 NFS4FC(char, DAT_00597ca4)
#define DAT_00597cad NFS4FC(char, DAT_00597cad)
#define DAT_00597cba NFS4FC(char, DAT_00597cba)
#define DAT_00597cd0 NFS4FC(char, DAT_00597cd0)
#define DAT_00597ced NFS4FD(double, DAT_00597ced)
#define DAT_00597cf5 NFS4FD(double, DAT_00597cf5)
#define DAT_00597cfd NFS4FD(float, DAT_00597cfd)
#define DAT_00597d01 NFS4FD(float, DAT_00597d01)
#define DAT_00597d05 NFS4FD(double, DAT_00597d05)
#define DAT_00597d0d NFS4FD(double, DAT_00597d0d)
#define DAT_00597d23 NFS4FC(char, DAT_00597d23)
#define DAT_00597d28 NFS4FC(char, DAT_00597d28)
#define DAT_00597d2d NFS4FC(char, DAT_00597d2d)
#define DAT_00597d32 NFS4FC(char, DAT_00597d32)
#define DAT_00597d6b NFS4FC(char, DAT_00597d6b)
#define DAT_00597d6f NFS4FC(char, DAT_00597d6f)
#define DAT_00597d78 NFS4FC(char, DAT_00597d78)
#define DAT_00597d83 NFS4FD(float, DAT_00597d83)
#define DAT_00597d87 NFS4FC(float, DAT_00597d87)
#define DAT_00597d93 NFS4FC(char, DAT_00597d93)
#define DAT_00597d98 NFS4FC(char, DAT_00597d98)
#define DAT_00597d9d NFS4FC(char, DAT_00597d9d)
#define DAT_00597da2 NFS4FC(char, DAT_00597da2)
#define g_fade_k0 NFS4FD(float, g_fade_k0)
#define g_fade_k1 NFS4FD(float, g_fade_k1)
#define g_fade_k2 NFS4FD(float, g_fade_k2)
#define g_fade_k3 NFS4FD(float, g_fade_k3)
#define g_fade_k4 NFS4FD(float, g_fade_k4)
#define g_fade_k5 NFS4FD(float, g_fade_k5)
#define g_fade_k6 NFS4FD(float, g_fade_k6)
#define DAT_0059804a NFS4FC(char, DAT_0059804a)
#define g_fixed_scale NFS4FC(float, g_fixed_scale)
#define g_fixed_scale2 NFS4FC(float, g_fixed_scale2)
#define g_fixed_unscale NFS4FC(float, g_fixed_unscale)
#define DAT_0059814f NFS4FC(char, DAT_0059814f)
#define DAT_005982af NFS4FC(char, DAT_005982af)
#define DAT_005982b4 NFS4FC(char, DAT_005982b4)
#define DAT_00598330 NFS4FD(double, DAT_00598330)
#define DAT_005986ff NFS4FD(float, DAT_005986ff)
#define DAT_00598703 NFS4FD(double, DAT_00598703)
#define DAT_0059870b NFS4FD(double, DAT_0059870b)
#define DAT_00598713 NFS4FD(double, DAT_00598713)
#define DAT_0059871b NFS4FD(double, DAT_0059871b)
#define DAT_00598723 NFS4FD(float, DAT_00598723)
#define DAT_00598727 NFS4FC(char, DAT_00598727)
#define DAT_0059872a NFS4FC(char, DAT_0059872a)
#define DAT_0059872f NFS4FC(char, DAT_0059872f)
#define DAT_0059873e NFS4FC(char, DAT_0059873e)
#define DAT_00598743 NFS4FC(char, DAT_00598743)
#define DAT_00598748 NFS4FC(char, DAT_00598748)
#define DAT_0059874d NFS4FC(char, DAT_0059874d)
#define DAT_00598752 NFS4FC(char, DAT_00598752)
#define DAT_00598772 NFS4FD(float, DAT_00598772)
#define DAT_00598776 NFS4FC(char, DAT_00598776)
#define DAT_0059877a NFS4FC(float, DAT_0059877a)
#define DAT_00598782 NFS4FD(double, DAT_00598782)
#define DAT_0059878a NFS4FD(double, DAT_0059878a)
#define DAT_00598792 NFS4FD(double, DAT_00598792)
#define DAT_0059879a NFS4FD(double, DAT_0059879a)
#define DAT_005987a2 NFS4FD(float, DAT_005987a2)
#define DAT_005987a6 NFS4FD(float, DAT_005987a6)
#define DAT_005987aa NFS4FC(char, DAT_005987aa)
#define DAT_005987ea NFS4FC(float, DAT_005987ea)
#define DAT_005987f2 NFS4FD(double, DAT_005987f2)
#define DAT_005987fa NFS4FC(float, DAT_005987fa)
#define DAT_00598802 NFS4FD(double, DAT_00598802)
#define DAT_0059880a NFS4FC(float, DAT_0059880a)
#define DAT_00598812 NFS4FD(double, DAT_00598812)
#define DAT_0059881a NFS4FC(char, DAT_0059881a)
#define DAT_0059885a NFS4FD(float, DAT_0059885a)
#define DAT_0059885e NFS4FD(float, DAT_0059885e)
#define DAT_00598862 NFS4FD(double, DAT_00598862)
#define DAT_0059886a NFS4FD(double, DAT_0059886a)
#define DAT_00598872 NFS4FD(double, DAT_00598872)
#define DAT_0059887a NFS4FD(float, DAT_0059887a)
#define DAT_0059887e NFS4FD(float, DAT_0059887e)
#define DAT_00598882 NFS4FD(float, DAT_00598882)
#define DAT_00598886 NFS4FD(float, DAT_00598886)
#define DAT_0059888a NFS4FD(float, DAT_0059888a)
#define DAT_0059888e NFS4FD(float, DAT_0059888e)
#define DAT_00598892 NFS4FD(double, DAT_00598892)
#define DAT_0059889a NFS4FD(float, DAT_0059889a)
#define DAT_0059889e NFS4FD(float, DAT_0059889e)
#define DAT_005988a2 NFS4FD(float, DAT_005988a2)
#define DAT_005988a6 NFS4FD(float, DAT_005988a6)
#define DAT_005988aa NFS4FD(double, DAT_005988aa)
#define DAT_005988b2 NFS4FC(char, DAT_005988b2)
#define DAT_005988b6 NFS4FC(char, DAT_005988b6)
#define DAT_005988ba NFS4FC(char, DAT_005988ba)
#define DAT_005988be NFS4FC(char, DAT_005988be)
#define DAT_005988c2 NFS4FC(char, DAT_005988c2)
#define DAT_005988c6 NFS4FC(char, DAT_005988c6)
#define DAT_005988cb NFS4FC(char, DAT_005988cb)
#define DAT_005988d0 NFS4FC(char, DAT_005988d0)
#define DAT_005988d4 NFS4FC(char, DAT_005988d4)
#define DAT_005988d8 NFS4FC(char, DAT_005988d8)
#define DAT_005988de NFS4FC(char, DAT_005988de)
#define DAT_005988e4 NFS4FC(char, DAT_005988e4)
#define DAT_005988ea NFS4FC(char, DAT_005988ea)
#define DAT_005988f0 NFS4FC(char, DAT_005988f0)
#define DAT_005988f4 NFS4FC(char, DAT_005988f4)
#define DAT_005988fa NFS4FC(char, DAT_005988fa)
#define DAT_00598900 NFS4FC(char, DAT_00598900)
#define DAT_00598906 NFS4FC(char, DAT_00598906)
#define DAT_0059890c NFS4FC(char, DAT_0059890c)
#define DAT_00598912 NFS4FD(double, DAT_00598912)
#define DAT_0059891a NFS4FD(double, DAT_0059891a)
#define DAT_00598922 NFS4FC(char, DAT_00598922)
#define DAT_0059892a NFS4FC(char, DAT_0059892a)
#define DAT_00598932 NFS4FC(float, DAT_00598932)
#define DAT_0059893a NFS4FD(double, DAT_0059893a)
#define DAT_00598942 NFS4FD(double, DAT_00598942)
#define DAT_0059894a NFS4FD(float, DAT_0059894a)
#define DAT_0059894e NFS4FD(float, DAT_0059894e)
#define DAT_00598952 NFS4FD(double, DAT_00598952)
#define DAT_0059895a NFS4FC(char, DAT_0059895a)
#define DAT_00598962 NFS4FD(double, DAT_00598962)
#define DAT_0059896a NFS4FC(char, DAT_0059896a)
#define DAT_0059898d NFS4FC(char, DAT_0059898d)
#define DAT_00598990 NFS4FC(char, DAT_00598990)
#define DAT_00598995 NFS4FC(char, DAT_00598995)
#define DAT_00598998 NFS4FC(char, DAT_00598998)
#define DAT_0059899d NFS4FC(char, DAT_0059899d)
#define DAT_005989a2 NFS4FC(char, DAT_005989a2)
#define DAT_005989b0 NFS4FC(char, DAT_005989b0)
#define DAT_005989c0 NFS4FD(char, DAT_005989c0)
#define DAT_005989c1 NFS4FD(char, DAT_005989c1)
#define DAT_005989c2 NFS4FD(char, DAT_005989c2)
#define DAT_005989c3 NFS4FC(char, DAT_005989c3)
#define DAT_005989c8 NFS4FC(char, DAT_005989c8)
#define DAT_005989ca NFS4FD(double, DAT_005989ca)
#define DAT_00598a57 NFS4FD(double, DAT_00598a57)
#define DAT_00598a5f NFS4FD(double, DAT_00598a5f)
#define DAT_00598a67 NFS4FD(float, DAT_00598a67)
#define DAT_00598a6b NFS4FD(float, DAT_00598a6b)
#define DAT_00598a6f NFS4FD(float, DAT_00598a6f)
#define DAT_00598a73 NFS4FD(float, DAT_00598a73)
#define DAT_00598a77 NFS4FC(float, DAT_00598a77)
#define DAT_00598a83 NFS4FD(float, DAT_00598a83)
#define DAT_00598a87 NFS4FD(float, DAT_00598a87)
#define DAT_00598a8b NFS4FD(float, DAT_00598a8b)
#define DAT_00598a8f NFS4FD(float, DAT_00598a8f)
#define DAT_00598a93 NFS4FC(float, DAT_00598a93)
#define DAT_00598aab NFS4FD(float, DAT_00598aab)
#define DAT_00598aaf NFS4FD(float, DAT_00598aaf)
#define DAT_00598ab3 NFS4FC(float, DAT_00598ab3)
#define DAT_00598acb NFS4FD(float, DAT_00598acb)
#define DAT_00598acf NFS4FD(float, DAT_00598acf)
#define DAT_00598ad3 NFS4FD(float, DAT_00598ad3)
#define DAT_00598bf8 NFS4FD(float, DAT_00598bf8)
#define DAT_00598bfc NFS4FD(float, DAT_00598bfc)
#define DAT_00598c00 NFS4FD(double, DAT_00598c00)
#define DAT_00598c08 NFS4FD(double, DAT_00598c08)
#define DAT_00598c10 NFS4FD(float, DAT_00598c10)
#define DAT_00598c14 NFS4FD(float, DAT_00598c14)
#define DAT_00598c18 NFS4FD(double, DAT_00598c18)
#define DAT_00598c20 NFS4FD(float, DAT_00598c20)
#define DAT_00598c24 NFS4FD(float, DAT_00598c24)
#define DAT_00598c28 NFS4FD(float, DAT_00598c28)
#define DAT_00598c2c NFS4FD(float, DAT_00598c2c)
#define DAT_00598c30 NFS4FD(float, DAT_00598c30)
#define DAT_00598c34 NFS4FD(float, DAT_00598c34)
#define DAT_00598c38 NFS4FD(float, DAT_00598c38)
#define DAT_00598c3c NFS4FD(float, DAT_00598c3c)
#define DAT_00598c40 NFS4FD(float, DAT_00598c40)
#define DAT_00598c44 NFS4FD(float, DAT_00598c44)
#define DAT_00598c48 NFS4FD(double, DAT_00598c48)
#define DAT_00598c50 NFS4FD(double, DAT_00598c50)
#define DAT_00598c58 NFS4FD(double, DAT_00598c58)
#define DAT_00598c60 NFS4FD(double, DAT_00598c60)
#define DAT_00598c68 NFS4FD(float, DAT_00598c68)
#define DAT_00598c6c NFS4FD(char, DAT_00598c6c)
#define DAT_00598c6d NFS4FC(char, DAT_00598c6d)
#define DAT_00598c88 NFS4FC(char, DAT_00598c88)
#define DAT_00598c98 NFS4FD(int, DAT_00598c98)
#define DAT_00598c9d NFS4FC(char, DAT_00598c9d)
#define DAT_00598ca6 NFS4FC(char, DAT_00598ca6)
#define DAT_00598cac NFS4FC(char, DAT_00598cac)
#define DAT_00598cb8 NFS4FD(float, DAT_00598cb8)
#define DAT_00598cbc NFS4FD(float, DAT_00598cbc)
#define DAT_00598cc0 NFS4FD(float, DAT_00598cc0)
#define DAT_00598cc4 NFS4FD(double, DAT_00598cc4)
#define DAT_00598ccc NFS4FD(float, DAT_00598ccc)
#define DAT_00598cd0 NFS4FD(float, DAT_00598cd0)
#define DAT_00598cd4 NFS4FD(double, DAT_00598cd4)
#define DAT_00598cdc NFS4FC(char, DAT_00598cdc)
#define DAT_00598cf4 NFS4FD(double, DAT_00598cf4)
#define DAT_00598cfc NFS4FD(double, DAT_00598cfc)
#define DAT_00598d04 NFS4FD(double, DAT_00598d04)
#define DAT_00598d0c NFS4FD(double, DAT_00598d0c)
#define DAT_00598d14 NFS4FD(float, DAT_00598d14)
#define g_k_node_fix NFS4FD(float, g_k_node_fix)
#define g_k_delta_fix NFS4FC(float, g_k_delta_fix)
#define g_k_mat_fix NFS4FD(float, g_k_mat_fix)
#define g_k_fix_to_f NFS4FD(float, g_k_fix_to_f)
#define g_k_vel_scale NFS4FD(float, g_k_vel_scale)
#define DAT_005994c3 NFS4FC(float, DAT_005994c3)
#define DAT_005994f3 NFS4FD(float, DAT_005994f3)
#define DAT_005994f7 NFS4FD(float, DAT_005994f7)
#define DAT_005994fb NFS4FD(double, DAT_005994fb)
#define DAT_00599503 NFS4FD(double, DAT_00599503)
#define DAT_0059954f NFS4FD(float, DAT_0059954f)
#define DAT_00599553 NFS4FD(float, DAT_00599553)
#define DAT_00599557 NFS4FD(float, DAT_00599557)
#define DAT_0059955b NFS4FD(float, DAT_0059955b)
#define DAT_0059955f NFS4FD(float, DAT_0059955f)
#define DAT_00599563 NFS4FD(double, DAT_00599563)
#define DAT_0059956b NFS4FC(float, DAT_0059956b)
#define DAT_00599573 NFS4FD(double, DAT_00599573)
#define DAT_0059957b NFS4FD(double, DAT_0059957b)
#define DAT_00599583 NFS4FD(double, DAT_00599583)
#define DAT_0059958b NFS4FC(float, DAT_0059958b)
#define DAT_00599593 NFS4FD(double, DAT_00599593)
#define DAT_0059959b NFS4FD(double, DAT_0059959b)
#define DAT_005995a3 NFS4FD(float, DAT_005995a3)
#define DAT_005995a7 NFS4FD(float, DAT_005995a7)
#define DAT_005995ab NFS4FC(float, DAT_005995ab)
#define DAT_005995b3 NFS4FD(double, DAT_005995b3)
#define DAT_005995bb NFS4FD(float, DAT_005995bb)
#define DAT_005995bf NFS4FD(float, DAT_005995bf)
#define DAT_005995c3 NFS4FD(float, DAT_005995c3)
#define DAT_005995c7 NFS4FD(float, DAT_005995c7)
#define DAT_005995cb NFS4FD(float, DAT_005995cb)
#define DAT_005995cf NFS4FD(float, DAT_005995cf)
#define DAT_005995d3 NFS4FC(char, DAT_005995d3)
#define DAT_005995f3 NFS4FD(float, DAT_005995f3)
#define DAT_005995f7 NFS4FD(float, DAT_005995f7)
#define DAT_005995fb NFS4FD(double, DAT_005995fb)
#define DAT_00599603 NFS4FC(float, DAT_00599603)
#define DAT_0059960b NFS4FD(double, DAT_0059960b)
#define DAT_00599613 NFS4FD(double, DAT_00599613)
#define DAT_0059961b NFS4FD(double, DAT_0059961b)
#define DAT_00599623 NFS4FD(double, DAT_00599623)
#define DAT_0059962b NFS4FD(double, DAT_0059962b)
#define DAT_00599633 NFS4FD(double, DAT_00599633)
#define DAT_0059963b NFS4FD(float, DAT_0059963b)
#define DAT_0059963f NFS4FD(float, DAT_0059963f)
#define DAT_00599643 NFS4FC(float, DAT_00599643)
#define DAT_0059964b NFS4FD(double, DAT_0059964b)
#define DAT_00599653 NFS4FD(float, DAT_00599653)
#define DAT_00599657 NFS4FD(float, DAT_00599657)
#define DAT_0059965b NFS4FD(float, DAT_0059965b)
#define DAT_0059965f NFS4FD(float, DAT_0059965f)
#define DAT_00599663 NFS4FD(float, DAT_00599663)
#define DAT_00599667 NFS4FD(float, DAT_00599667)
#define DAT_0059966b NFS4FC(float, DAT_0059966b)
#define DAT_00599673 NFS4FD(double, DAT_00599673)
#define DAT_0059967b NFS4FD(float, DAT_0059967b)
#define DAT_0059967f NFS4FD(float, DAT_0059967f)
#define DAT_00599683 NFS4FD(float, DAT_00599683)
#define DAT_00599687 NFS4FD(float, DAT_00599687)
#define DAT_0059968b NFS4FC(float, DAT_0059968b)
#define DAT_00599693 NFS4FD(double, DAT_00599693)
#define DAT_0059969b NFS4FD(double, DAT_0059969b)
#define DAT_005996a3 NFS4FD(double, DAT_005996a3)
#define DAT_005996ab NFS4FD(float, DAT_005996ab)
#define DAT_005996af NFS4FC(float, DAT_005996af)
#define DAT_00599713 NFS4FC(float, DAT_00599713)
#define DAT_00599787 NFS4FD(float, DAT_00599787)
#define DAT_0059978b NFS4FD(double, DAT_0059978b)
#define DAT_00599793 NFS4FD(double, DAT_00599793)
#define DAT_0059979b NFS4FD(float, DAT_0059979b)
#define DAT_0059979f NFS4FD(float, DAT_0059979f)
#define DAT_005997a3 NFS4FD(float, DAT_005997a3)
#define DAT_005997a7 NFS4FD(float, DAT_005997a7)
#define DAT_005997ab NFS4FD(float, DAT_005997ab)
#define DAT_005997af NFS4FD(float, DAT_005997af)
#define DAT_005997b3 NFS4FD(float, DAT_005997b3)
#define DAT_005997b7 NFS4FD(float, DAT_005997b7)
#define g_k_edge NFS4FD(float, g_k_edge)
#define DAT_005997e8 NFS4FC(char, DAT_005997e8)
#define g_k_light_scale NFS4FC(float, g_k_light_scale)
#define g_k_env_scale NFS4FD(double, g_k_env_scale)
#define DAT_00599863 NFS4FC(char, DAT_00599863)
#define DAT_00599865 NFS4FC(char, DAT_00599865)
#define DAT_00599867 NFS4FC(char, DAT_00599867)
#define DAT_00599869 NFS4FC(char, DAT_00599869)
#define DAT_0059986b NFS4FC(char, DAT_0059986b)
#define DAT_0059986d NFS4FC(char, DAT_0059986d)
#define DAT_0059986f NFS4FC(char, DAT_0059986f)
#define DAT_00599871 NFS4FC(char, DAT_00599871)
#define DAT_00599877 NFS4FC(char, DAT_00599877)
#define DAT_0059988a NFS4FC(char, DAT_0059988a)
#define DAT_0059989f NFS4FD(float, DAT_0059989f)
#define DAT_005998a3 NFS4FD(float, DAT_005998a3)
#define DAT_005998a7 NFS4FD(float, DAT_005998a7)
#define DAT_005998ab NFS4FC(char, DAT_005998ab)
#define DAT_005998af NFS4FC(char, DAT_005998af)
#define DAT_005998b3 NFS4FD(float, DAT_005998b3)
#define DAT_005998b7 NFS4FD(float, DAT_005998b7)
#define DAT_005998bb NFS4FD(float, DAT_005998bb)
#define DAT_005998bf NFS4FC(char, DAT_005998bf)
#define DAT_005998c3 NFS4FD(float, DAT_005998c3)
#define DAT_005998c7 NFS4FD(float, DAT_005998c7)
#define DAT_005998cb NFS4FD(float, DAT_005998cb)
#define DAT_005998cf NFS4FD(float, DAT_005998cf)
#define DAT_005998d3 NFS4FD(float, DAT_005998d3)
#define DAT_005998d7 NFS4FD(float, DAT_005998d7)
#define DAT_005998db NFS4FD(float, DAT_005998db)
#define DAT_005998df NFS4FC(char, DAT_005998df)
#define DAT_005998e3 NFS4FC(char, DAT_005998e3)
#define DAT_005998e7 NFS4FC(char, DAT_005998e7)
#define DAT_005998eb NFS4FC(char, DAT_005998eb)
#define DAT_005998ef NFS4FC(char, DAT_005998ef)
#define DAT_005998f3 NFS4FC(char, DAT_005998f3)
#define DAT_005998f7 NFS4FC(char, DAT_005998f7)
#define DAT_005998fb NFS4FC(char, DAT_005998fb)
#define DAT_005998ff NFS4FC(char, DAT_005998ff)
#define DAT_00599903 NFS4FC(char, DAT_00599903)
#define DAT_00599907 NFS4FC(char, DAT_00599907)
#define DAT_0059990b NFS4FC(char, DAT_0059990b)
#define DAT_0059990f NFS4FC(char, DAT_0059990f)
#define DAT_00599913 NFS4FC(char, DAT_00599913)
#define DAT_00599917 NFS4FC(char, DAT_00599917)
#define DAT_0059991b NFS4FC(char, DAT_0059991b)
#define DAT_0059991f NFS4FC(char, DAT_0059991f)
#define DAT_00599923 NFS4FC(char, DAT_00599923)
#define DAT_00599927 NFS4FC(char, DAT_00599927)
#define DAT_0059992b NFS4FC(char, DAT_0059992b)
#define DAT_0059992d NFS4FC(char, DAT_0059992d)
#define DAT_0059992f NFS4FC(char, DAT_0059992f)
#define DAT_00599935 NFS4FC(char, DAT_00599935)
#define DAT_0059993b NFS4FD(float, DAT_0059993b)
#define DAT_0059993f NFS4FD(float, DAT_0059993f)
#define DAT_00599943 NFS4FD(float, DAT_00599943)
#define DAT_00599947 NFS4FD(float, DAT_00599947)
#define DAT_0059994b NFS4FD(float, DAT_0059994b)
#define DAT_0059994f NFS4FD(float, DAT_0059994f)
#define DAT_00599953 NFS4FD(float, DAT_00599953)
#define DAT_00599957 NFS4FD(float, DAT_00599957)
#define DAT_0059995b NFS4FD(float, DAT_0059995b)
#define DAT_0059995f NFS4FD(float, DAT_0059995f)
#define DAT_00599963 NFS4FD(float, DAT_00599963)
#define DAT_00599967 NFS4FD(float, DAT_00599967)
#define DAT_0059996b NFS4FD(float, DAT_0059996b)
#define DAT_0059996f NFS4FD(float, DAT_0059996f)
#define DAT_00599973 NFS4FD(float, DAT_00599973)
#define DAT_00599977 NFS4FD(float, DAT_00599977)
#define DAT_0059997b NFS4FD(float, DAT_0059997b)
#define DAT_0059997f NFS4FC(char, DAT_0059997f)
#define DAT_00599983 NFS4FC(char, DAT_00599983)
#define DAT_00599987 NFS4FC(char, DAT_00599987)
#define DAT_0059998b NFS4FC(char, DAT_0059998b)
#define DAT_0059998f NFS4FC(char, DAT_0059998f)
#define DAT_00599993 NFS4FC(char, DAT_00599993)
#define DAT_00599997 NFS4FC(char, DAT_00599997)
#define DAT_0059999b NFS4FC(char, DAT_0059999b)
#define DAT_0059999f NFS4FC(char, DAT_0059999f)
#define DAT_005999a3 NFS4FC(char, DAT_005999a3)
#define DAT_005999a7 NFS4FC(char, DAT_005999a7)
#define DAT_005999ab NFS4FC(char, DAT_005999ab)
#define DAT_005999af NFS4FC(char, DAT_005999af)
#define DAT_005999b3 NFS4FC(char, DAT_005999b3)
#define DAT_005999b7 NFS4FC(char, DAT_005999b7)
#define DAT_005999bb NFS4FC(char, DAT_005999bb)
#define DAT_005999bf NFS4FC(char, DAT_005999bf)
#define DAT_005999c3 NFS4FC(char, DAT_005999c3)
#define DAT_005999c7 NFS4FC(float, DAT_005999c7)
#define DAT_00599a1f NFS4FD(float, DAT_00599a1f)
#define DAT_00599a23 NFS4FD(double, DAT_00599a23)
#define DAT_00599a2b NFS4FD(float, DAT_00599a2b)
#define DAT_00599a2f NFS4FD(float, DAT_00599a2f)
#define DAT_00599a33 NFS4FD(double, DAT_00599a33)
#define DAT_00599a3b NFS4FD(float, DAT_00599a3b)
#define DAT_00599a3f NFS4FD(float, DAT_00599a3f)
#define DAT_00599a43 NFS4FD(float, DAT_00599a43)
#define DAT_00599a47 NFS4FD(float, DAT_00599a47)
#define DAT_00599a4b NFS4FD(double, DAT_00599a4b)
#define DAT_00599a53 NFS4FD(double, DAT_00599a53)
#define DAT_00599a5b NFS4FD(float, DAT_00599a5b)
#define DAT_00599a5f NFS4FD(float, DAT_00599a5f)
#define DAT_00599a63 NFS4FD(float, DAT_00599a63)
#define DAT_00599a67 NFS4FD(float, DAT_00599a67)
#define DAT_00599a6b NFS4FD(float, DAT_00599a6b)
#define DAT_00599a6f NFS4FD(float, DAT_00599a6f)
#define DAT_00599a73 NFS4FD(float, DAT_00599a73)
#define DAT_00599a77 NFS4FC(char, DAT_00599a77)
#define DAT_00599a7a NFS4FC(char, DAT_00599a7a)
#define DAT_00599a7d NFS4FC(char, DAT_00599a7d)
#define DAT_00599a7f NFS4FC(char, DAT_00599a7f)
#define DAT_00599a84 NFS4FC(char, DAT_00599a84)
#define DAT_00599a87 NFS4FD(float, DAT_00599a87)
#define DAT_00599a8b NFS4FD(float, DAT_00599a8b)
#define DAT_00599a8f NFS4FD(float, DAT_00599a8f)
#define DAT_00599a93 NFS4FD(float, DAT_00599a93)
#define DAT_00599a97 NFS4FD(float, DAT_00599a97)
#define DAT_00599a9b NFS4FD(float, DAT_00599a9b)
#define DAT_00599a9f NFS4FD(float, DAT_00599a9f)
#define DAT_00599aa3 NFS4FD(float, DAT_00599aa3)
#define DAT_00599aa7 NFS4FC(char, DAT_00599aa7)
#define DAT_00599aab NFS4FC(char, DAT_00599aab)
#define DAT_00599aaf NFS4FD(float, DAT_00599aaf)
#define DAT_00599ab3 NFS4FD(float, DAT_00599ab3)
#define DAT_00599ab7 NFS4FD(float, DAT_00599ab7)
#define DAT_00599abb NFS4FD(float, DAT_00599abb)
#define DAT_00599abf NFS4FD(float, DAT_00599abf)
#define DAT_00599ac3 NFS4FD(float, DAT_00599ac3)
#define DAT_00599ac7 NFS4FC(char, DAT_00599ac7)
#define DAT_00599ac9 NFS4FC(char, DAT_00599ac9)
#define DAT_00599acb NFS4FD(float, DAT_00599acb)
#define DAT_00599acf NFS4FD(float, DAT_00599acf)
#define DAT_00599ad3 NFS4FD(float, DAT_00599ad3)
#define DAT_00599ad7 NFS4FC(char, DAT_00599ad7)
#define DAT_00599adb NFS4FC(char, DAT_00599adb)
#define DAT_00599adf NFS4FD(float, DAT_00599adf)
#define DAT_00599ae3 NFS4FD(float, DAT_00599ae3)
#define DAT_00599ae7 NFS4FC(char, DAT_00599ae7)
#define DAT_00599aef NFS4FD(float, DAT_00599aef)
#define DAT_00599af3 NFS4FD(float, DAT_00599af3)
#define DAT_00599af7 NFS4FD(float, DAT_00599af7)
#define DAT_00599afb NFS4FD(double, DAT_00599afb)
#define DAT_00599b03 NFS4FD(double, DAT_00599b03)
#define DAT_00599b0b NFS4FD(double, DAT_00599b0b)
#define DAT_00599b13 NFS4FD(double, DAT_00599b13)
#define DAT_00599b1b NFS4FD(float, DAT_00599b1b)
#define DAT_00599b1f NFS4FD(float, DAT_00599b1f)
#define DAT_00599b23 NFS4FC(float, DAT_00599b23)
#define DAT_00599b2b NFS4FD(double, DAT_00599b2b)
#define DAT_00599b33 NFS4FD(double, DAT_00599b33)
#define DAT_00599b3b NFS4FD(double, DAT_00599b3b)
#define DAT_00599b43 NFS4FC(float, DAT_00599b43)
#define DAT_00599b4b NFS4FD(double, DAT_00599b4b)
#define DAT_00599b53 NFS4FD(float, DAT_00599b53)
#define DAT_00599b57 NFS4FD(float, DAT_00599b57)
#define DAT_00599b5b NFS4FC(float, DAT_00599b5b)
#define DAT_00599b63 NFS4FD(double, DAT_00599b63)
#define DAT_00599b6b NFS4FD(double, DAT_00599b6b)
#define DAT_00599b73 NFS4FC(float, DAT_00599b73)
#define DAT_00599b7b NFS4FD(double, DAT_00599b7b)
#define DAT_00599b83 NFS4FC(float, DAT_00599b83)
#define DAT_00599b8b NFS4FD(double, DAT_00599b8b)
#define DAT_00599b93 NFS4FD(double, DAT_00599b93)
#define DAT_00599b9b NFS4FD(double, DAT_00599b9b)
#define DAT_00599ba3 NFS4FD(float, DAT_00599ba3)
#define DAT_00599ba7 NFS4FD(float, DAT_00599ba7)
#define DAT_00599bab NFS4FD(float, DAT_00599bab)
#define DAT_00599baf NFS4FD(float, DAT_00599baf)
#define DAT_00599bb3 NFS4FD(float, DAT_00599bb3)
#define DAT_00599bb7 NFS4FD(float, DAT_00599bb7)
#define DAT_00599bbb NFS4FD(float, DAT_00599bbb)
#define DAT_00599bbf NFS4FD(float, DAT_00599bbf)
#define DAT_00599bc3 NFS4FD(float, DAT_00599bc3)
#define DAT_00599bc7 NFS4FD(double, DAT_00599bc7)
#define DAT_00599bcf NFS4FD(double, DAT_00599bcf)
#define DAT_00599bd7 NFS4FD(double, DAT_00599bd7)
#define DAT_00599bdf NFS4FD(double, DAT_00599bdf)
#define DAT_00599be7 NFS4FC(float, DAT_00599be7)
#define DAT_00599bef NFS4FD(double, DAT_00599bef)
#define DAT_00599bf7 NFS4FD(double, DAT_00599bf7)
#define DAT_00599bff NFS4FD(double, DAT_00599bff)
#define DAT_00599c07 NFS4FC(double, DAT_00599c07)
#define DAT_00599c2f NFS4FC(char, DAT_00599c2f)
#define DAT_00599c31 NFS4FC(char, DAT_00599c31)
#define DAT_00599c37 NFS4FD(double, DAT_00599c37)
#define DAT_00599c3f NFS4FD(double, DAT_00599c3f)
#define DAT_00599c47 NFS4FD(double, DAT_00599c47)
#define DAT_00599c4f NFS4FD(double, DAT_00599c4f)
#define DAT_00599c57 NFS4FD(double, DAT_00599c57)
#define DAT_00599c5f NFS4FD(float, DAT_00599c5f)
#define DAT_00599c63 NFS4FD(float, DAT_00599c63)
#define DAT_00599c67 NFS4FD(float, DAT_00599c67)
#define DAT_00599c6b NFS4FD(double, DAT_00599c6b)
#define DAT_00599c73 NFS4FD(float, DAT_00599c73)
#define DAT_00599c77 NFS4FD(float, DAT_00599c77)
#define DAT_00599c7b NFS4FD(float, DAT_00599c7b)
#define DAT_00599c7f NFS4FD(float, DAT_00599c7f)
#define DAT_00599c83 NFS4FC(float, DAT_00599c83)
#define DAT_00599c8b NFS4FD(double, DAT_00599c8b)
#define DAT_00599c93 NFS4FC(float, DAT_00599c93)
#define DAT_00599c9b NFS4FD(double, DAT_00599c9b)
#define DAT_00599ca3 NFS4FD(double, DAT_00599ca3)
#define DAT_00599cab NFS4FD(double, DAT_00599cab)
#define DAT_00599cb3 NFS4FD(double, DAT_00599cb3)
#define DAT_00599cbb NFS4FC(float, DAT_00599cbb)
#define DAT_00599cc3 NFS4FD(double, DAT_00599cc3)
#define DAT_00599ccb NFS4FD(float, DAT_00599ccb)
#define DAT_00599ccf NFS4FD(float, DAT_00599ccf)
#define DAT_00599cd3 NFS4FD(float, DAT_00599cd3)
#define DAT_00599cd7 NFS4FD(float, DAT_00599cd7)
#define DAT_00599cdb NFS4FD(float, DAT_00599cdb)
#define DAT_00599cdf NFS4FD(float, DAT_00599cdf)
#define DAT_00599ce3 NFS4FD(float, DAT_00599ce3)
#define DAT_00599ce7 NFS4FD(float, DAT_00599ce7)
#define DAT_00599ceb NFS4FD(double, DAT_00599ceb)
#define DAT_00599cf3 NFS4FD(double, DAT_00599cf3)
#define DAT_00599cfb NFS4FD(double, DAT_00599cfb)
#define DAT_00599d03 NFS4FD(double, DAT_00599d03)
#define DAT_00599d0b NFS4FD(double, DAT_00599d0b)
#define DAT_00599d13 NFS4FD(double, DAT_00599d13)
#define DAT_00599d1b NFS4FC(char, DAT_00599d1b)
#define DAT_00599d27 NFS4FC(char, DAT_00599d27)
#define DAT_00599d2c NFS4FC(char, DAT_00599d2c)
#define DAT_00599d2f NFS4FC(char, DAT_00599d2f)
#define DAT_00599d34 NFS4FC(char, DAT_00599d34)
#define DAT_00599d39 NFS4FC(char, DAT_00599d39)
#define DAT_00599d40 NFS4FD(float, DAT_00599d40)
#define DAT_00599d44 NFS4FD(double, DAT_00599d44)
#define g_tag_list NFS4FD(char, g_tag_list)
#define g_tag_node NFS4FD(char, g_tag_node)
#define g_tag_node2 NFS4FD(char, g_tag_node2)
#define DAT_0059a02e NFS4FC(char, DAT_0059a02e)
#define DAT_0059a032 NFS4FD(double, DAT_0059a032)
#define DAT_0059a03a NFS4FD(double, DAT_0059a03a)
#define DAT_0059a042 NFS4FC(float, DAT_0059a042)
#define DAT_0059a04a NFS4FD(double, DAT_0059a04a)
#define DAT_0059a052 NFS4FC(double, DAT_0059a052)
#define DAT_0059a102 NFS4FC(char, DAT_0059a102)
#define DAT_0059a131 NFS4FD(char, DAT_0059a131)
#define DAT_0059a132 NFS4FD(double, DAT_0059a132)
#define DAT_0059a13a NFS4FD(char, DAT_0059a13a)
#define DAT_0059a13b NFS4FC(char, DAT_0059a13b)
#define DAT_0059a15a NFS4FD(char, DAT_0059a15a)
#define DAT_0059a15b NFS4FD(double, DAT_0059a15b)
#define DAT_0059a254 NFS4FD(double, DAT_0059a254)
#define DAT_0059a25c NFS4FC(float, DAT_0059a25c)
#define DAT_0059a26c NFS4FD(double, DAT_0059a26c)
#define DAT_0059a274 NFS4FD(char, DAT_0059a274)
#define DAT_0059a275 NFS4FD(char, DAT_0059a275)
#define DAT_0059a276 NFS4FC(char, DAT_0059a276)
#define DAT_0059a292 NFS4FD(char, DAT_0059a292)
#define DAT_0059a293 NFS4FC(char, DAT_0059a293)
#define DAT_0059a2ac NFS4FC(char, DAT_0059a2ac)
#define DAT_0059a2b3 NFS4FC(char, DAT_0059a2b3)
#define DAT_0059a2bb NFS4FC(char, DAT_0059a2bb)
#define DAT_0059a2cc NFS4FC(char, DAT_0059a2cc)
#define DAT_0059a2d4 NFS4FD(double, DAT_0059a2d4)
#define DAT_0059a2dc NFS4FD(double, DAT_0059a2dc)
#define DAT_0059a2e4 NFS4FD(double, DAT_0059a2e4)
#define DAT_0059a2ec NFS4FD(char, DAT_0059a2ec)
#define DAT_0059a2ed NFS4FD(char, DAT_0059a2ed)
#define DAT_0059a2ee NFS4FD(char, DAT_0059a2ee)
#define DAT_0059a2ef NFS4FD(char, DAT_0059a2ef)
#define DAT_0059a2f0 NFS4FC(char, DAT_0059a2f0)
#define DAT_0059a31a NFS4FC(char, DAT_0059a31a)
#define DAT_0059a321 NFS4FC(char, DAT_0059a321)
#define DAT_0059a32a NFS4FC(char, DAT_0059a32a)
#define DAT_0059a331 NFS4FC(char, DAT_0059a331)
#define DAT_0059a350 NFS4FD(float, DAT_0059a350)
#define DAT_0059a354 NFS4FD(double, DAT_0059a354)
#define DAT_0059a35c NFS4FD(float, DAT_0059a35c)
#define DAT_0059a360 NFS4FD(float, DAT_0059a360)
#define DAT_0059a364 NFS4FC(float, DAT_0059a364)
#define DAT_0059a36c NFS4FD(double, DAT_0059a36c)
#define DAT_0059a374 NFS4FD(float, DAT_0059a374)
#define DAT_0059a455 NFS4FD(double, DAT_0059a455)
#define DAT_0059a45d NFS4FD(double, DAT_0059a45d)
#define DAT_0059a465 NFS4FC(float, DAT_0059a465)
#define DAT_0059a46d NFS4FD(double, DAT_0059a46d)
#define DAT_0059a475 NFS4FD(double, DAT_0059a475)
#define DAT_0059a47d NFS4FC(float, DAT_0059a47d)
#define DAT_0059a485 NFS4FD(double, DAT_0059a485)
#define DAT_0059a48d NFS4FC(float, DAT_0059a48d)
#define DAT_0059a495 NFS4FD(double, DAT_0059a495)
#define DAT_0059a49d NFS4FD(double, DAT_0059a49d)
#define DAT_0059a4a5 NFS4FD(float, DAT_0059a4a5)
#define DAT_0059a4a9 NFS4FD(float, DAT_0059a4a9)
#define DAT_0059a4ad NFS4FD(float, DAT_0059a4ad)
#define DAT_0059a4b1 NFS4FD(float, DAT_0059a4b1)
#define DAT_0059a4b5 NFS4FC(float, DAT_0059a4b5)
#define DAT_0059a4bd NFS4FD(double, DAT_0059a4bd)
#define DAT_0059a4c5 NFS4FC(float, DAT_0059a4c5)
#define DAT_0059a4d5 NFS4FD(double, DAT_0059a4d5)
#define DAT_0059a4dd NFS4FD(double, DAT_0059a4dd)
#define DAT_0059a4e5 NFS4FD(float, DAT_0059a4e5)
#define DAT_0059a4e9 NFS4FD(float, DAT_0059a4e9)
#define DAT_0059a4ed NFS4FD(double, DAT_0059a4ed)
#define DAT_0059a4f5 NFS4FD(double, DAT_0059a4f5)
#define DAT_0059a4fd NFS4FD(double, DAT_0059a4fd)
#define DAT_0059a505 NFS4FD(double, DAT_0059a505)
#define DAT_0059a50d NFS4FD(float, DAT_0059a50d)
#define DAT_0059a511 NFS4FD(float, DAT_0059a511)
#define DAT_0059a515 NFS4FC(float, DAT_0059a515)
#define DAT_0059a51d NFS4FD(double, DAT_0059a51d)
#define DAT_0059a525 NFS4FD(double, DAT_0059a525)
#define DAT_0059a52d NFS4FD(float, DAT_0059a52d)
#define DAT_0059a531 NFS4FD(float, DAT_0059a531)
#define DAT_0059a535 NFS4FD(double, DAT_0059a535)
#define DAT_0059a53d NFS4FC(float, DAT_0059a53d)
#define DAT_0059a545 NFS4FD(double, DAT_0059a545)
#define DAT_0059a54d NFS4FC(float, DAT_0059a54d)
#define DAT_0059a555 NFS4FD(double, DAT_0059a555)
#define DAT_0059a55d NFS4FD(float, DAT_0059a55d)
#define DAT_0059a561 NFS4FD(float, DAT_0059a561)
#define DAT_0059a565 NFS4FD(double, DAT_0059a565)
#define DAT_0059a56d NFS4FD(double, DAT_0059a56d)
#define DAT_0059a575 NFS4FD(float, DAT_0059a575)
#define DAT_0059a579 NFS4FD(float, DAT_0059a579)
#define DAT_0059a57d NFS4FD(float, DAT_0059a57d)
#define DAT_0059a581 NFS4FD(float, DAT_0059a581)
#define DAT_0059a585 NFS4FC(float, DAT_0059a585)
#define DAT_0059a58d NFS4FD(double, DAT_0059a58d)
#define DAT_0059a595 NFS4FD(double, DAT_0059a595)
#define DAT_0059a59d NFS4FD(char, DAT_0059a59d)
#define DAT_0059a59e NFS4FC(char, DAT_0059a59e)
#define DAT_0059a5a3 NFS4FD(char, DAT_0059a5a3)
#define DAT_0059a5a4 NFS4FD(char, DAT_0059a5a4)
#define DAT_0059a5a5 NFS4FC(char, DAT_0059a5a5)
#define DAT_0059a5a8 NFS4FC(char, DAT_0059a5a8)
#define DAT_0059a5bc NFS4FC(char, DAT_0059a5bc)
#define DAT_0059a5dc NFS4FC(char, DAT_0059a5dc)
#define DAT_0059a669 NFS4FC(char, DAT_0059a669)
#define DAT_0059a685 NFS4FC(char, DAT_0059a685)
#define DAT_0059a6a2 NFS4FC(char, DAT_0059a6a2)
#define DAT_0059a704 NFS4FC(char, DAT_0059a704)
#define g_ini_nfs4 NFS4FC(char, g_ini_nfs4)
#define DAT_0059a718 NFS4FC(char, DAT_0059a718)
#define DAT_0059a724 NFS4FC(char, DAT_0059a724)
#define DAT_0059a730 NFS4FC(char, DAT_0059a730)
#define DAT_0059a744 NFS4FC(char, DAT_0059a744)
#define DAT_0059a758 NFS4FC(char, DAT_0059a758)
#define DAT_0059a768 NFS4FC(char, DAT_0059a768)
#define DAT_0059a770 NFS4FC(char, DAT_0059a770)
#define DAT_0059a780 NFS4FC(char, DAT_0059a780)
#define DAT_0059a784 NFS4FC(char, DAT_0059a784)
#define DAT_0059a790 NFS4FC(char, DAT_0059a790)
#define g_ini_thrash NFS4FC(char, g_ini_thrash)
#define DAT_0059a7a4 NFS4FC(char, DAT_0059a7a4)
#define DAT_0059a7ac NFS4FC(char, DAT_0059a7ac)
#define DAT_0059a7b4 NFS4FC(char, DAT_0059a7b4)
#define DAT_0059a7c0 NFS4FC(char, DAT_0059a7c0)
#define DAT_0059a7d4 NFS4FC(char, DAT_0059a7d4)
#define DAT_0059a7d8 NFS4FC(char, DAT_0059a7d8)
#define DAT_0059a7e4 NFS4FC(char, DAT_0059a7e4)
#define DAT_0059a7f8 NFS4FC(char, DAT_0059a7f8)
#define DAT_0059a808 NFS4FC(char, DAT_0059a808)
#define DAT_0059a820 NFS4FC(char, DAT_0059a820)
#define DAT_0059a9be NFS4FC(char, DAT_0059a9be)
#define DAT_0059a9cf NFS4FC(char, DAT_0059a9cf)
#define DAT_0059b9bd NFS4FC(char, DAT_0059b9bd)
#define DAT_0059b9d1 NFS4FC(char, DAT_0059b9d1)
#define DAT_0059b9e5 NFS4FC(char, DAT_0059b9e5)
#define DAT_0059b9f9 NFS4FC(char, DAT_0059b9f9)
#define DAT_0059bb70 NFS4FD(float, DAT_0059bb70)
#define DAT_0059bb74 NFS4FD(float, DAT_0059bb74)
#define DAT_0059bb78 NFS4FD(float, DAT_0059bb78)
#define DAT_0059bb7c NFS4FD(float, DAT_0059bb7c)
#define DAT_0059bb80 NFS4FD(float, DAT_0059bb80)
#define DAT_0059bb84 NFS4FD(float, DAT_0059bb84)
#define DAT_0059bb88 NFS4FD(float, DAT_0059bb88)
#define DAT_0059bb8c NFS4FD(float, DAT_0059bb8c)
#define DAT_0059bb90 NFS4FD(float, DAT_0059bb90)
#define DAT_0059bb94 NFS4FD(float, DAT_0059bb94)
#define DAT_0059bb98 NFS4FD(float, DAT_0059bb98)
#define DAT_0059bb9c NFS4FD(float, DAT_0059bb9c)
#define DAT_0059bba0 NFS4FD(float, DAT_0059bba0)
#define DAT_0059bba4 NFS4FD(float, DAT_0059bba4)
#define DAT_0059bba8 NFS4FD(float, DAT_0059bba8)
#define DAT_0059bbac NFS4FD(float, DAT_0059bbac)
#define DAT_0059bbb0 NFS4FD(float, DAT_0059bbb0)
#define DAT_0059bbb4 NFS4FD(float, DAT_0059bbb4)
#define DAT_0059bbb8 NFS4FD(float, DAT_0059bbb8)
#define DAT_0059bbbc NFS4FD(float, DAT_0059bbbc)
#define DAT_0059bbc0 NFS4FD(float, DAT_0059bbc0)
#define DAT_0059bbc4 NFS4FD(float, DAT_0059bbc4)
#define DAT_0059bbc8 NFS4FC(float, DAT_0059bbc8)
#define DAT_0059bbd0 NFS4FD(double, DAT_0059bbd0)
#define DAT_0059bbd8 NFS4FC(float, DAT_0059bbd8)
#define DAT_0059bbe0 NFS4FD(double, DAT_0059bbe0)
#define DAT_0059bbe8 NFS4FD(float, DAT_0059bbe8)
#define DAT_0059bbec NFS4FD(float, DAT_0059bbec)
#define DAT_0059bbf0 NFS4FD(float, DAT_0059bbf0)
#define DAT_0059bbf4 NFS4FD(float, DAT_0059bbf4)
#define DAT_0059bbf8 NFS4FD(float, DAT_0059bbf8)
#define DAT_0059bbfc NFS4FD(float, DAT_0059bbfc)
#define DAT_0059bc00 NFS4FC(float, DAT_0059bc00)
#define DAT_0059bc08 NFS4FD(double, DAT_0059bc08)
#define DAT_0059bc10 NFS4FD(double, DAT_0059bc10)
#define DAT_0059bc18 NFS4FD(double, DAT_0059bc18)
#define DAT_0059bc20 NFS4FD(float, DAT_0059bc20)
#define DAT_0059bc24 NFS4FD(float, DAT_0059bc24)
#define DAT_0059bc28 NFS4FD(float, DAT_0059bc28)
#define DAT_0059bc2c NFS4FD(float, DAT_0059bc2c)
#define DAT_0059bc30 NFS4FD(float, DAT_0059bc30)
#define DAT_0059bc34 NFS4FD(float, DAT_0059bc34)
#define DAT_0059bc38 NFS4FD(float, DAT_0059bc38)
#define DAT_0059bc3c NFS4FD(float, DAT_0059bc3c)
#define DAT_0059bc40 NFS4FD(float, DAT_0059bc40)
#define DAT_0059bc44 NFS4FD(float, DAT_0059bc44)
#define DAT_0059bc48 NFS4FD(float, DAT_0059bc48)
#define DAT_0059bc4c NFS4FD(float, DAT_0059bc4c)
#define DAT_0059bc50 NFS4FD(float, DAT_0059bc50)
#define DAT_0059bc54 NFS4FD(float, DAT_0059bc54)
#define DAT_0059bc58 NFS4FD(float, DAT_0059bc58)
#define DAT_0059bc5c NFS4FD(float, DAT_0059bc5c)
#define DAT_0059bc60 NFS4FD(float, DAT_0059bc60)
#define DAT_0059bc64 NFS4FD(float, DAT_0059bc64)
#define DAT_0059bc68 NFS4FD(float, DAT_0059bc68)
#define DAT_0059bc6c NFS4FD(float, DAT_0059bc6c)
#define DAT_0059bc70 NFS4FD(float, DAT_0059bc70)
#define DAT_0059bc74 NFS4FD(float, DAT_0059bc74)
#define DAT_0059bc78 NFS4FD(float, DAT_0059bc78)
#define DAT_0059bc7c NFS4FD(float, DAT_0059bc7c)
#define DAT_0059bc80 NFS4FD(float, DAT_0059bc80)
#define DAT_0059bc84 NFS4FD(float, DAT_0059bc84)
#define DAT_0059bc88 NFS4FD(float, DAT_0059bc88)
#define DAT_0059bc8c NFS4FD(float, DAT_0059bc8c)
#define DAT_0059bc90 NFS4FD(float, DAT_0059bc90)
#define DAT_0059bc94 NFS4FD(float, DAT_0059bc94)
#define DAT_0059bc98 NFS4FD(float, DAT_0059bc98)
#define DAT_0059bc9c NFS4FD(float, DAT_0059bc9c)
#define DAT_0059bca0 NFS4FD(float, DAT_0059bca0)
#define DAT_0059bca4 NFS4FD(float, DAT_0059bca4)
#define DAT_0059bca8 NFS4FD(float, DAT_0059bca8)
#define DAT_0059bcac NFS4FD(float, DAT_0059bcac)
#define DAT_0059bcb0 NFS4FD(float, DAT_0059bcb0)
#define DAT_0059bcb4 NFS4FD(float, DAT_0059bcb4)
#define DAT_0059bcb8 NFS4FD(float, DAT_0059bcb8)
#define DAT_0059bcbc NFS4FD(float, DAT_0059bcbc)
#define DAT_0059bcc0 NFS4FD(float, DAT_0059bcc0)
#define DAT_0059bcc4 NFS4FD(float, DAT_0059bcc4)
#define DAT_0059bcc8 NFS4FC(float, DAT_0059bcc8)
#define DAT_0059bcd0 NFS4FD(double, DAT_0059bcd0)
#define DAT_0059bcd8 NFS4FD(double, DAT_0059bcd8)
#define DAT_0059bce0 NFS4FD(double, DAT_0059bce0)
#define DAT_0059bce8 NFS4FD(float, DAT_0059bce8)
#define DAT_0059bcec NFS4FD(float, DAT_0059bcec)
#define DAT_0059bcf0 NFS4FD(float, DAT_0059bcf0)
#define DAT_0059bcf4 NFS4FD(float, DAT_0059bcf4)
#define DAT_0059bcf8 NFS4FD(float, DAT_0059bcf8)
#define DAT_0059bcfc NFS4FD(float, DAT_0059bcfc)
#define DAT_0059bd00 NFS4FD(float, DAT_0059bd00)
#define DAT_0059bd04 NFS4FD(float, DAT_0059bd04)
#define DAT_0059bd08 NFS4FD(float, DAT_0059bd08)
#define DAT_0059bd0c NFS4FD(float, DAT_0059bd0c)
#define DAT_0059bd10 NFS4FD(float, DAT_0059bd10)
#define DAT_0059bd14 NFS4FD(float, DAT_0059bd14)
#define DAT_0059bd18 NFS4FD(double, DAT_0059bd18)
#define DAT_0059bd20 NFS4FD(double, DAT_0059bd20)
#define DAT_0059bd28 NFS4FD(float, DAT_0059bd28)
#define DAT_0059bd2c NFS4FD(float, DAT_0059bd2c)
#define DAT_0059bd30 NFS4FD(float, DAT_0059bd30)
#define DAT_0059bd34 NFS4FD(float, DAT_0059bd34)
#define DAT_0059bd38 NFS4FC(float, DAT_0059bd38)
#define DAT_0059bd40 NFS4FD(double, DAT_0059bd40)
#define DAT_0059bd48 NFS4FC(float, DAT_0059bd48)
#define DAT_0059bd50 NFS4FD(double, DAT_0059bd50)
#define DAT_0059bd58 NFS4FD(float, DAT_0059bd58)
#define DAT_0059bd5c NFS4FD(float, DAT_0059bd5c)
#define DAT_0059bd60 NFS4FD(float, DAT_0059bd60)
#define DAT_0059bd64 NFS4FD(float, DAT_0059bd64)
#define DAT_0059bd68 NFS4FD(float, DAT_0059bd68)
#define DAT_0059bd6c NFS4FD(float, DAT_0059bd6c)
#define DAT_0059bd70 NFS4FD(float, DAT_0059bd70)
#define DAT_0059bd74 NFS4FD(float, DAT_0059bd74)
#define DAT_0059bd78 NFS4FD(float, DAT_0059bd78)
#define DAT_0059bd7c NFS4FD(float, DAT_0059bd7c)
#define DAT_0059bd80 NFS4FD(double, DAT_0059bd80)
#define DAT_0059bd88 NFS4FD(double, DAT_0059bd88)
#define DAT_0059bd90 NFS4FD(float, DAT_0059bd90)
#define DAT_0059bd94 NFS4FD(float, DAT_0059bd94)
#define DAT_0059bd98 NFS4FD(float, DAT_0059bd98)
#define DAT_0059bd9c NFS4FD(float, DAT_0059bd9c)
#define DAT_0059bda0 NFS4FC(float, DAT_0059bda0)
#define DAT_0059bda8 NFS4FD(double, DAT_0059bda8)
#define DAT_0059bdb0 NFS4FD(double, DAT_0059bdb0)
#define DAT_0059bdb8 NFS4FD(float, DAT_0059bdb8)
#define DAT_0059bdbc NFS4FD(float, DAT_0059bdbc)
#define DAT_0059bdc0 NFS4FD(float, DAT_0059bdc0)
#define DAT_0059bdc4 NFS4FD(float, DAT_0059bdc4)
#define DAT_0059bdc8 NFS4FD(float, DAT_0059bdc8)
#define DAT_0059bdcc NFS4FD(float, DAT_0059bdcc)
#define DAT_0059bdd0 NFS4FD(float, DAT_0059bdd0)
#define DAT_0059bdd4 NFS4FD(float, DAT_0059bdd4)
#define DAT_0059bdd8 NFS4FD(float, DAT_0059bdd8)
#define DAT_0059bddc NFS4FD(float, DAT_0059bddc)
#define DAT_0059bde0 NFS4FD(float, DAT_0059bde0)
#define DAT_0059bde4 NFS4FD(float, DAT_0059bde4)
#define DAT_0059bde8 NFS4FD(float, DAT_0059bde8)
#define DAT_0059bdec NFS4FD(float, DAT_0059bdec)
#define DAT_0059bdf0 NFS4FD(float, DAT_0059bdf0)
#define DAT_0059bdf4 NFS4FD(float, DAT_0059bdf4)
#define DAT_0059bdf8 NFS4FD(float, DAT_0059bdf8)
#define DAT_0059bdfc NFS4FD(float, DAT_0059bdfc)
#define DAT_0059be00 NFS4FD(float, DAT_0059be00)
#define DAT_0059be04 NFS4FD(float, DAT_0059be04)
#define DAT_0059be08 NFS4FC(float, DAT_0059be08)
#define DAT_0059be10 NFS4FD(double, DAT_0059be10)
#define DAT_0059be18 NFS4FD(float, DAT_0059be18)
#define DAT_0059be1c NFS4FD(float, DAT_0059be1c)
#define DAT_0059be20 NFS4FC(float, DAT_0059be20)
#define DAT_0059be28 NFS4FD(double, DAT_0059be28)
#define DAT_0059be30 NFS4FD(float, DAT_0059be30)
#define DAT_0059be34 NFS4FD(float, DAT_0059be34)
#define DAT_0059be38 NFS4FD(float, DAT_0059be38)
#define DAT_0059be3c NFS4FD(float, DAT_0059be3c)
#define DAT_0059be40 NFS4FD(float, DAT_0059be40)
#define DAT_0059be44 NFS4FD(float, DAT_0059be44)
#define DAT_0059be48 NFS4FD(float, DAT_0059be48)
#define DAT_0059be4c NFS4FD(float, DAT_0059be4c)
#define DAT_0059be50 NFS4FD(float, DAT_0059be50)
#define DAT_0059be54 NFS4FD(float, DAT_0059be54)
#define DAT_0059be58 NFS4FD(float, DAT_0059be58)
#define DAT_0059be5c NFS4FD(float, DAT_0059be5c)
#define DAT_0059be60 NFS4FD(float, DAT_0059be60)
#define DAT_0059be64 NFS4FD(float, DAT_0059be64)
#define DAT_0059be8b NFS4FC(char, DAT_0059be8b)
#define DAT_0059be95 NFS4FC(char, DAT_0059be95)
#define DAT_0059be98 NFS4FC(char, DAT_0059be98)
#define DAT_0059be9b NFS4FC(char, DAT_0059be9b)
#define DAT_0059be9d NFS4FC(char, DAT_0059be9d)
#define DAT_0059bea0 NFS4FC(char, DAT_0059bea0)
#define DAT_0059bea2 NFS4FC(char, DAT_0059bea2)
#define DAT_0059bea5 NFS4FC(char, DAT_0059bea5)
#define DAT_0059bea7 NFS4FC(char, DAT_0059bea7)
#define DAT_0059beab NFS4FC(char, DAT_0059beab)
#define DAT_0059bead NFS4FC(char, DAT_0059bead)
#define DAT_0059beb0 NFS4FC(char, DAT_0059beb0)
#define DAT_0059beb2 NFS4FC(char, DAT_0059beb2)
#define DAT_0059beb5 NFS4FC(char, DAT_0059beb5)
#define DAT_0059beb7 NFS4FC(char, DAT_0059beb7)
#define DAT_0059beba NFS4FD(char, DAT_0059beba)
#define DAT_0059bebb NFS4FD(char, DAT_0059bebb)
#define DAT_0059bebc NFS4FD(float, DAT_0059bebc)
#define DAT_0059c662 NFS4FD(char, DAT_0059c662)
#define DAT_0059c663 NFS4FD(char, DAT_0059c663)
#define DAT_0059c664 NFS4FD(char, DAT_0059c664)
#define DAT_0059c665 NFS4FC(char, DAT_0059c665)
#define DAT_0059c67b NFS4FC(char, DAT_0059c67b)
#define DAT_0059c691 NFS4FC(char, DAT_0059c691)
#define DAT_0059c6a7 NFS4FC(char, DAT_0059c6a7)
#define DAT_0059c6b6 NFS4FC(char, DAT_0059c6b6)
#define DAT_0059c6b8 NFS4FC(char, DAT_0059c6b8)
#define DAT_0059c6c6 NFS4FC(char, DAT_0059c6c6)
#define DAT_0059c6dc NFS4FC(char, DAT_0059c6dc)
#define DAT_0059c6f2 NFS4FC(char, DAT_0059c6f2)
#define DAT_0059c708 NFS4FC(char, DAT_0059c708)
#define DAT_0059c717 NFS4FD(char, DAT_0059c717)
#define DAT_0059c718 NFS4FC(char, DAT_0059c718)
#define DAT_0059c72e NFS4FC(char, DAT_0059c72e)
#define DAT_0059c744 NFS4FC(char, DAT_0059c744)
#define DAT_0059c75a NFS4FC(char, DAT_0059c75a)
#define DAT_0059c769 NFS4FC(char, DAT_0059c769)
#define DAT_0059c76c NFS4FC(char, DAT_0059c76c)
#define DAT_0059c846 NFS4FC(char, DAT_0059c846)
#define DAT_0059c887 NFS4FC(char, DAT_0059c887)
#define DAT_0059c88f NFS4FC(char, DAT_0059c88f)
#define DAT_0059c899 NFS4FC(char, DAT_0059c899)
#define DAT_0059c8aa NFS4FD(char, DAT_0059c8aa)
#define DAT_0059c8ab NFS4FC(char, DAT_0059c8ab)
#define DAT_0059c8bb NFS4FD(char, DAT_0059c8bb)
#define DAT_0059c8bc NFS4FC(char, DAT_0059c8bc)
#define DAT_0059c8d4 NFS4FC(char, DAT_0059c8d4)
#define DAT_0059c8d6 NFS4FC(char, DAT_0059c8d6)
#define DAT_0059c8e9 NFS4FC(char, DAT_0059c8e9)
#define DAT_0059c8eb NFS4FC(char, DAT_0059c8eb)
#define DAT_0059c8f8 NFS4FC(char, DAT_0059c8f8)
#define DAT_0059c8fa NFS4FC(char, DAT_0059c8fa)
#define DAT_0059c909 NFS4FC(char, DAT_0059c909)
#define DAT_0059c914 NFS4FD(char, DAT_0059c914)
#define DAT_0059c915 NFS4FC(char, DAT_0059c915)
#define DAT_0059c920 NFS4FC(char, DAT_0059c920)
#define DAT_0059c92d NFS4FD(char, DAT_0059c92d)
#define DAT_0059c92e NFS4FC(char, DAT_0059c92e)
#define DAT_0059c93b NFS4FC(char, DAT_0059c93b)
#define DAT_0059c946 NFS4FD(char, DAT_0059c946)
#define DAT_0059c947 NFS4FC(char, DAT_0059c947)
#define DAT_0059c952 NFS4FC(char, DAT_0059c952)
#define DAT_0059c95f NFS4FD(char, DAT_0059c95f)
#define DAT_0059c960 NFS4FC(char, DAT_0059c960)
#define DAT_0059c96d NFS4FC(char, DAT_0059c96d)
#define DAT_0059c978 NFS4FD(char, DAT_0059c978)
#define DAT_0059c979 NFS4FC(char, DAT_0059c979)
#define DAT_0059c984 NFS4FC(char, DAT_0059c984)
#define DAT_0059c991 NFS4FD(char, DAT_0059c991)
#define DAT_0059c992 NFS4FC(char, DAT_0059c992)
#define DAT_0059c99f NFS4FC(char, DAT_0059c99f)
#define DAT_0059c9aa NFS4FD(char, DAT_0059c9aa)
#define DAT_0059c9ab NFS4FC(char, DAT_0059c9ab)
#define DAT_0059c9b5 NFS4FC(char, DAT_0059c9b5)
#define DAT_0059c9c2 NFS4FD(char, DAT_0059c9c2)
#define DAT_0059c9c3 NFS4FC(char, DAT_0059c9c3)
#define DAT_0059c9cf NFS4FC(char, DAT_0059c9cf)
#define DAT_0059c9d1 NFS4FC(char, DAT_0059c9d1)
#define DAT_0059c9eb NFS4FC(char, DAT_0059c9eb)
#define DAT_0059c9ed NFS4FC(char, DAT_0059c9ed)
#define DAT_0059e08e NFS4FC(char, DAT_0059e08e)
#define DAT_0059e093 NFS4FC(char, DAT_0059e093)
#define DAT_0059e0ff NFS4FD(double, DAT_0059e0ff)
#define DAT_0059e158 NFS4FC(char, DAT_0059e158)
#define DAT_0059e16c NFS4FC(char, DAT_0059e16c)
#define DAT_0059e177 NFS4FD(float, DAT_0059e177)
#define DAT_0059e17b NFS4FD(float, DAT_0059e17b)
#define DAT_0059e17f NFS4FD(double, DAT_0059e17f)
#define DAT_0059e187 NFS4FD(double, DAT_0059e187)
#define DAT_0059e18f NFS4FD(double, DAT_0059e18f)
#define DAT_0059e19e NFS4FC(char, DAT_0059e19e)
#define DAT_0059e1a8 NFS4FC(char, DAT_0059e1a8)
#define DAT_0059e1b1 NFS4FC(char, DAT_0059e1b1)
#define DAT_0059e1b8 NFS4FC(char, DAT_0059e1b8)
#define DAT_0059e1c1 NFS4FC(char, DAT_0059e1c1)
#define DAT_0059e1d0 NFS4FC(char, DAT_0059e1d0)
#define DAT_0059e1d9 NFS4FC(char, DAT_0059e1d9)
#define DAT_0059e217 NFS4FD(double, DAT_0059e217)
#define DAT_0059e21f NFS4FD(double, DAT_0059e21f)
#define DAT_0059e227 NFS4FD(float, DAT_0059e227)
#define DAT_0059e22b NFS4FD(float, DAT_0059e22b)
#define DAT_0059e22f NFS4FD(float, DAT_0059e22f)
#define DAT_0059e233 NFS4FD(float, DAT_0059e233)
#define DAT_0059e237 NFS4FC(float, DAT_0059e237)
#define DAT_0059e23f NFS4FD(double, DAT_0059e23f)
#define DAT_0059e247 NFS4FD(double, DAT_0059e247)
#define DAT_0059e24f NFS4FC(float, DAT_0059e24f)
#define DAT_0059e257 NFS4FD(double, DAT_0059e257)
#define DAT_0059e25f NFS4FD(float, DAT_0059e25f)
#define DAT_0059e263 NFS4FD(float, DAT_0059e263)
#define DAT_0059e267 NFS4FD(double, DAT_0059e267)
#define DAT_0059e26f NFS4FD(double, DAT_0059e26f)
#define DAT_0059e277 NFS4FD(float, DAT_0059e277)
#define DAT_0059e27b NFS4FD(float, DAT_0059e27b)
#define DAT_0059e27f NFS4FD(double, DAT_0059e27f)
#define DAT_0059e287 NFS4FD(double, DAT_0059e287)
#define DAT_0059e28f NFS4FD(double, DAT_0059e28f)
#define DAT_0059e297 NFS4FD(float, DAT_0059e297)
#define DAT_0059e29b NFS4FD(float, DAT_0059e29b)
#define DAT_0059e29f NFS4FD(float, DAT_0059e29f)
#define DAT_0059e2a3 NFS4FD(float, DAT_0059e2a3)
#define DAT_0059e2a7 NFS4FC(float, DAT_0059e2a7)
#define DAT_0059e2af NFS4FD(double, DAT_0059e2af)
#define DAT_0059e2b7 NFS4FD(double, DAT_0059e2b7)
#define DAT_0059e2bf NFS4FD(double, DAT_0059e2bf)
#define DAT_0059e2c7 NFS4FD(float, DAT_0059e2c7)
#define DAT_0059e2cb NFS4FD(float, DAT_0059e2cb)
#define DAT_0059e2cf NFS4FD(double, DAT_0059e2cf)
#define DAT_0059e2d7 NFS4FD(float, DAT_0059e2d7)
#define DAT_0059e2db NFS4FD(float, DAT_0059e2db)
#define DAT_0059e2df NFS4FD(double, DAT_0059e2df)
#define DAT_0059e2e7 NFS4FC(float, DAT_0059e2e7)
#define DAT_0059e2ef NFS4FD(double, DAT_0059e2ef)
#define DAT_0059e2f7 NFS4FC(float, DAT_0059e2f7)
#define DAT_0059e2ff NFS4FD(double, DAT_0059e2ff)
#define DAT_0059e307 NFS4FC(float, DAT_0059e307)
#define DAT_0059e30f NFS4FD(double, DAT_0059e30f)
#define DAT_0059e317 NFS4FD(float, DAT_0059e317)
#define DAT_0059e31b NFS4FD(float, DAT_0059e31b)
#define DAT_0059e31f NFS4FD(float, DAT_0059e31f)
#define DAT_0059e323 NFS4FD(float, DAT_0059e323)
#define DAT_0059e327 NFS4FD(double, DAT_0059e327)
#define DAT_0059e32f NFS4FC(float, DAT_0059e32f)
#define DAT_0059e337 NFS4FD(double, DAT_0059e337)
#define DAT_0059e33f NFS4FD(double, DAT_0059e33f)
#define DAT_0059e347 NFS4FD(double, DAT_0059e347)
#define DAT_0059e34f NFS4FD(float, DAT_0059e34f)
#define DAT_0059e353 NFS4FD(float, DAT_0059e353)
#define DAT_0059e357 NFS4FD(float, DAT_0059e357)
#define DAT_0059e35b NFS4FD(float, DAT_0059e35b)
#define DAT_0059e35f NFS4FD(double, DAT_0059e35f)
#define DAT_0059e367 NFS4FD(float, DAT_0059e367)
#define DAT_0059e36b NFS4FD(float, DAT_0059e36b)
#define DAT_0059e36f NFS4FC(float, DAT_0059e36f)
#define DAT_0059e3b3 NFS4FD(float, DAT_0059e3b3)
#define DAT_0059e3b7 NFS4FC(float, DAT_0059e3b7)
#define DAT_0059e3bf NFS4FD(double, DAT_0059e3bf)
#define DAT_0059e3c7 NFS4FD(float, DAT_0059e3c7)
#define DAT_0059e3cb NFS4FD(float, DAT_0059e3cb)
#define DAT_0059e3cf NFS4FC(float, DAT_0059e3cf)
#define DAT_0059e3ef NFS4FC(float, DAT_0059e3ef)
#define DAT_0059e3f7 NFS4FD(double, DAT_0059e3f7)
#define DAT_0059e3ff NFS4FD(double, DAT_0059e3ff)
#define DAT_0059e407 NFS4FD(double, DAT_0059e407)
#define DAT_0059e40f NFS4FD(double, DAT_0059e40f)
#define DAT_0059e523 NFS4FC(char, DAT_0059e523)
#define DAT_0059e526 NFS4FC(char, DAT_0059e526)
#define DAT_0059e69b NFS4FD(float, DAT_0059e69b)
#define DAT_0059e69f NFS4FD(double, DAT_0059e69f)
#define DAT_0059e6cd NFS4FC(char, DAT_0059e6cd)
#define g_s_ent_list NFS4FC(char, g_s_ent_list)
#define g_s_lobbytag NFS4FD(char, g_s_lobbytag)
#define g_s_ent_btn NFS4FC(char, g_s_ent_btn)
#define g_s_pw_init NFS4FD(unsigned char, g_s_pw_init)
#define g_s_ent_room NFS4FC(char, g_s_ent_room)
#define g_s_pw_init2 NFS4FD(unsigned char, g_s_pw_init2)
#define g_s_numfmt NFS4FC(char, g_s_numfmt)
#define g_str_apppath1 NFS4FC(char, g_str_apppath1)
#define g_str_leave1 NFS4FC(char, g_str_leave1)
#define g_str_create NFS4FC(char, g_str_create)
#define g_str_sep NFS4FC(char, g_str_sep)
#define g_str_apppath2 NFS4FC(char, g_str_apppath2)
#define g_str_leave2 NFS4FC(char, g_str_leave2)
#define g_cb_tag NFS4FD(char, g_cb_tag)
#define DAT_0059eac6 NFS4FC(char, DAT_0059eac6)
#define DAT_0059eada NFS4FC(char, DAT_0059eada)
#define DAT_0059eaee NFS4FC(char, DAT_0059eaee)
#define DAT_0059eb02 NFS4FC(char, DAT_0059eb02)
#define DAT_0059eb11 NFS4FC(char, DAT_0059eb11)
#define DAT_0059eb25 NFS4FC(char, DAT_0059eb25)
#define DAT_0059eb39 NFS4FC(char, DAT_0059eb39)
#define DAT_0059eb4d NFS4FC(char, DAT_0059eb4d)
#define DAT_0059eb78 NFS4FC(char, DAT_0059eb78)
#define DAT_0059eb7d NFS4FC(char, DAT_0059eb7d)
#define DAT_0059eb82 NFS4FC(char, DAT_0059eb82)
#define DAT_0059eb87 NFS4FC(char, DAT_0059eb87)
#define DAT_0059eb8c NFS4FC(char, DAT_0059eb8c)
#define DAT_0059eb91 NFS4FC(char, DAT_0059eb91)
#define DAT_0059ec5a NFS4FC(char, DAT_0059ec5a)
#define DAT_0059ec60 NFS4FD(float, DAT_0059ec60)
#define DAT_0059ec64 NFS4FD(float, DAT_0059ec64)
#define DAT_0059ec68 NFS4FC(char, DAT_0059ec68)
#define DAT_0059ec71 NFS4FD(double, DAT_0059ec71)
#define DAT_0059ec79 NFS4FD(double, DAT_0059ec79)
#define DAT_0059ec81 NFS4FD(double, DAT_0059ec81)
#define DAT_0059ec89 NFS4FD(double, DAT_0059ec89)
#define DAT_0059ec91 NFS4FD(double, DAT_0059ec91)
#define DAT_0059ec99 NFS4FD(double, DAT_0059ec99)
#define DAT_0059eca1 NFS4FD(double, DAT_0059eca1)
#define DAT_0059eca9 NFS4FD(double, DAT_0059eca9)
#define DAT_0059ecb1 NFS4FD(double, DAT_0059ecb1)
#define DAT_0059ecb9 NFS4FD(double, DAT_0059ecb9)
#define DAT_0059ecc1 NFS4FD(double, DAT_0059ecc1)
#define DAT_0059ecc9 NFS4FD(double, DAT_0059ecc9)
#define DAT_0059ecd1 NFS4FD(double, DAT_0059ecd1)
#define DAT_0059ecf5 NFS4FD(float, DAT_0059ecf5)
#define DAT_0059ecf9 NFS4FD(double, DAT_0059ecf9)
#define DAT_0059ed01 NFS4FD(float, DAT_0059ed01)
#define DAT_0059ed05 NFS4FD(float, DAT_0059ed05)
#define DAT_0059ed09 NFS4FC(float, DAT_0059ed09)
#define DAT_0059ed2d NFS4FD(float, DAT_0059ed2d)
#define DAT_0059ed31 NFS4FD(double, DAT_0059ed31)
#define DAT_0059ed39 NFS4FD(float, DAT_0059ed39)
#define DAT_0059ed3d NFS4FD(char, DAT_0059ed3d)
#define DAT_0059ed3e NFS4FC(double, DAT_0059ed3e)
#define DAT_0059ed5e NFS4FD(double, DAT_0059ed5e)
#define DAT_0059ed66 NFS4FD(float, DAT_0059ed66)
#define DAT_0059ed6a NFS4FD(float, DAT_0059ed6a)
#define DAT_0059ed6e NFS4FD(float, DAT_0059ed6e)
#define g_k_quad_avg NFS4FD(float, g_k_quad_avg)
#define g_k_tri_avg NFS4FD(float, g_k_tri_avg)
#define g_k_range_num NFS4FD(float, g_k_range_num)
#define g_k_far_bias_scale NFS4FD(float, g_k_far_bias_scale)
#define DAT_0059ed82 NFS4FD(double, DAT_0059ed82)
#define DAT_0059ed8a NFS4FD(float, DAT_0059ed8a)
#define DAT_0059ed8e NFS4FD(float, DAT_0059ed8e)
#define DAT_0059ed92 NFS4FD(double, DAT_0059ed92)
#define DAT_0059ed9a NFS4FC(float, DAT_0059ed9a)
#define DAT_0059eda2 NFS4FD(double, DAT_0059eda2)
#define DAT_0059edaa NFS4FC(float, DAT_0059edaa)
#define DAT_0059edb2 NFS4FD(double, DAT_0059edb2)
#define g_k_speed_scale NFS4FD(float, g_k_speed_scale)
#define g_k_speed_rev NFS4FD(float, g_k_speed_rev)
#define g_k_extrap NFS4FD(float, g_k_extrap)
#define g_k_pos_pack NFS4FD(float, g_k_pos_pack)
#define g_k_pos_unpack NFS4FD(float, g_k_pos_unpack)
#define g_k_vel_pack NFS4FD(float, g_k_vel_pack)
#define g_k_vel_unpack NFS4FD(float, g_k_vel_unpack)
#define g_k_quat_pack NFS4FD(float, g_k_quat_pack)
#define g_k_quat_unpack NFS4FD(float, g_k_quat_unpack)
#define DAT_0059edeb NFS4FC(char, DAT_0059edeb)
#define g_k_lane_edge_r NFS4FD(float, g_k_lane_edge_r)
#define g_k_lane_edge_l NFS4FD(float, g_k_lane_edge_l)
#define g_k_lane_half NFS4FD(float, g_k_lane_half)
#define g_k_half_width_scale NFS4FD(float, g_k_half_width_scale)
#define g_k_edge_scale NFS4FD(float, g_k_edge_scale)
#define g_k_strip_scale NFS4FD(float, g_k_strip_scale)
#define g_k_height_offset NFS4FC(float, g_k_height_offset)
#define g_k_blink_scale NFS4FD(double, g_k_blink_scale)
#define g_k_near_z NFS4FD(double, g_k_near_z)
#define g_k_hi NFS4FD(double, g_k_hi)
#define g_k_lo NFS4FC(double, g_k_lo)
#define DAT_0059eef5 NFS4FD(double, DAT_0059eef5)
#define DAT_0059eefd NFS4FC(float, DAT_0059eefd)
#define DAT_0059ef05 NFS4FD(double, DAT_0059ef05)
#define DAT_0059ef0d NFS4FD(double, DAT_0059ef0d)
#define DAT_0059ef15 NFS4FC(float, DAT_0059ef15)
#define DAT_0059ef1d NFS4FD(double, DAT_0059ef1d)
#define DAT_0059ef25 NFS4FD(double, DAT_0059ef25)
#define DAT_0059ef2d NFS4FD(double, DAT_0059ef2d)
#define DAT_0059ef35 NFS4FD(double, DAT_0059ef35)
#define DAT_0059ef3d NFS4FC(float, DAT_0059ef3d)
#define DAT_0059ef45 NFS4FD(double, DAT_0059ef45)
#define DAT_0059ef4d NFS4FD(double, DAT_0059ef4d)
#define DAT_0059ef55 NFS4FD(double, DAT_0059ef55)
#define DAT_0059ef5d NFS4FD(float, DAT_0059ef5d)
#define DAT_0059ef61 NFS4FD(float, DAT_0059ef61)
#define DAT_0059ef65 NFS4FD(double, DAT_0059ef65)
#define DAT_0059ef6d NFS4FD(float, DAT_0059ef6d)
#define DAT_0059ef71 NFS4FD(float, DAT_0059ef71)
#define DAT_0059ef75 NFS4FD(double, DAT_0059ef75)
#define DAT_0059ef7d NFS4FD(double, DAT_0059ef7d)
#define DAT_0059ef85 NFS4FD(float, DAT_0059ef85)
#define DAT_0059ef89 NFS4FC(float, DAT_0059ef89)
#define DAT_0059ef9d NFS4FC(float, DAT_0059ef9d)
#define DAT_0059efa5 NFS4FC(double, DAT_0059efa5)
#define DAT_0059efcd NFS4FC(float, DAT_0059efcd)
#define DAT_0059eff1 NFS4FD(float, DAT_0059eff1)
#define DAT_0059eff5 NFS4FC(char, DAT_0059eff5)
#define DAT_0059f024 NFS4FD(char, DAT_0059f024)
#define DAT_0059f025 NFS4FD(char, DAT_0059f025)
#define DAT_0059f026 NFS4FC(char, DAT_0059f026)
#define DAT_0059f045 NFS4FC(char, DAT_0059f045)
#define DAT_0059f058 NFS4FD(float, DAT_0059f058)
#define DAT_0059f05c NFS4FD(float, DAT_0059f05c)
#define DAT_0059f060 NFS4FD(float, DAT_0059f060)
#define DAT_0059f064 NFS4FD(float, DAT_0059f064)
#define DAT_0059f068 NFS4FD(double, DAT_0059f068)
#define DAT_0059f070 NFS4FC(double, DAT_0059f070)
#define DAT_0059f088 NFS4FD(float, DAT_0059f088)
#define DAT_0059f08c NFS4FC(float, DAT_0059f08c)
#define DAT_0059f0a8 NFS4FD(double, DAT_0059f0a8)
#define DAT_0059f0b0 NFS4FC(char, DAT_0059f0b0)
#define DAT_0059f0df NFS4FC(char, DAT_0059f0df)
#define DAT_0059f105 NFS4FC(char, DAT_0059f105)
#define DAT_0059f128 NFS4FC(char, DAT_0059f128)
#define DAT_0059f14f NFS4FC(char, DAT_0059f14f)
#define DAT_0059f176 NFS4FC(char, DAT_0059f176)
#define DAT_0059f19e NFS4FC(char, DAT_0059f19e)
#define DAT_0059f1c5 NFS4FC(char, DAT_0059f1c5)
#define DAT_0059f1ee NFS4FC(char, DAT_0059f1ee)
#define DAT_0059f225 NFS4FC(char, DAT_0059f225)
#define DAT_0059f248 NFS4FC(char, DAT_0059f248)
#define DAT_0059f273 NFS4FC(char, DAT_0059f273)
#define DAT_0059f29b NFS4FC(char, DAT_0059f29b)
#define DAT_0059f2c5 NFS4FC(char, DAT_0059f2c5)
#define DAT_0059f2ef NFS4FC(char, DAT_0059f2ef)
#define DAT_0059f31c NFS4FC(char, DAT_0059f31c)
#define DAT_0059f343 NFS4FC(char, DAT_0059f343)
#define DAT_0059f379 NFS4FC(char, DAT_0059f379)
#define DAT_0059f3a1 NFS4FC(char, DAT_0059f3a1)
#define DAT_0059f3cd NFS4FC(char, DAT_0059f3cd)
#define DAT_0059f3fc NFS4FC(char, DAT_0059f3fc)
#define DAT_0059f42b NFS4FC(char, DAT_0059f42b)
#define DAT_0059f455 NFS4FC(char, DAT_0059f455)
#define DAT_0059f47c NFS4FC(char, DAT_0059f47c)
#define DAT_0059f4a3 NFS4FC(char, DAT_0059f4a3)
#define DAT_0059f4cd NFS4FC(char, DAT_0059f4cd)
#define DAT_0059f4f6 NFS4FC(char, DAT_0059f4f6)
#define DAT_0059f524 NFS4FC(char, DAT_0059f524)
#define DAT_0059f549 NFS4FC(char, DAT_0059f549)
#define DAT_0059f56d NFS4FC(char, DAT_0059f56d)
#define DAT_0059f595 NFS4FC(char, DAT_0059f595)
#define DAT_0059f5d1 NFS4FC(char, DAT_0059f5d1)
#define DAT_0059f603 NFS4FC(char, DAT_0059f603)
#define DAT_0059f62c NFS4FC(char, DAT_0059f62c)
#define DAT_0059f652 NFS4FC(char, DAT_0059f652)
#define DAT_0059f680 NFS4FC(char, DAT_0059f680)
#define DAT_0059f6ab NFS4FC(char, DAT_0059f6ab)
#define DAT_0059f6d7 NFS4FC(char, DAT_0059f6d7)
#define DAT_0059f704 NFS4FC(char, DAT_0059f704)
#define DAT_0059f8ba NFS4FC(float, DAT_0059f8ba)
#define DAT_0059f8d2 NFS4FD(float, DAT_0059f8d2)
#define DAT_0059f8d6 NFS4FD(float, DAT_0059f8d6)
#define DAT_0059f8da NFS4FD(float, DAT_0059f8da)
#define DAT_0059f8de NFS4FD(float, DAT_0059f8de)
#define DAT_0059f8e2 NFS4FD(float, DAT_0059f8e2)
#define DAT_0059f8e6 NFS4FD(float, DAT_0059f8e6)
#define DAT_0059f8ea NFS4FD(float, DAT_0059f8ea)
#define DAT_0059f8ee NFS4FD(float, DAT_0059f8ee)
#define g_text_fmt NFS4FC(char, g_text_fmt)
#define g_empty_str NFS4FC(char, g_empty_str)
#define DAT_005a9584 NFS4FD(char, DAT_005a9584)
#define DAT_005a9585 NFS4FD(char, DAT_005a9585)
#define DAT_005a9586 NFS4FC(char, DAT_005a9586)
#define DAT_005a9591 NFS4FC(char, DAT_005a9591)
#define DAT_005a959c NFS4FC(char, DAT_005a959c)
#define DAT_005a95ad NFS4FC(char, DAT_005a95ad)
#define DAT_005a95b2 NFS4FC(char, DAT_005a95b2)
#define DAT_005a95b7 NFS4FC(char, DAT_005a95b7)
#define DAT_005a95bc NFS4FC(char, DAT_005a95bc)
#define DAT_005a95c1 NFS4FC(char, DAT_005a95c1)
#define DAT_005a95c6 NFS4FC(char, DAT_005a95c6)
#define DAT_005a95cb NFS4FC(char, DAT_005a95cb)
#define DAT_005a95d0 NFS4FC(char, DAT_005a95d0)
#define DAT_005a95d5 NFS4FC(char, DAT_005a95d5)
#define DAT_005a95da NFS4FC(char, DAT_005a95da)
#define DAT_005a95df NFS4FC(char, DAT_005a95df)
#define DAT_005a95e4 NFS4FC(char, DAT_005a95e4)
#define DAT_005a95e9 NFS4FC(char, DAT_005a95e9)
#define DAT_005a95ee NFS4FC(char, DAT_005a95ee)
#define DAT_005a95f3 NFS4FC(char, DAT_005a95f3)
#define DAT_005a95f8 NFS4FC(char, DAT_005a95f8)
#define DAT_005a95fd NFS4FC(char, DAT_005a95fd)
#define DAT_005a9602 NFS4FC(char, DAT_005a9602)
#define DAT_005a9607 NFS4FC(char, DAT_005a9607)
#define DAT_005a960c NFS4FC(char, DAT_005a960c)
#define DAT_005a9611 NFS4FC(char, DAT_005a9611)
#define DAT_005a9616 NFS4FC(char, DAT_005a9616)
#define DAT_005a961b NFS4FC(char, DAT_005a961b)
#define DAT_005a9620 NFS4FC(char, DAT_005a9620)
#define DAT_005a9625 NFS4FC(char, DAT_005a9625)
#define DAT_005a962c NFS4FD(double, DAT_005a962c)
#define DAT_005a9634 NFS4FD(double, DAT_005a9634)
#define DAT_005a963c NFS4FD(double, DAT_005a963c)
#define DAT_005a9644 NFS4FD(double, DAT_005a9644)
#define DAT_005a964c NFS4FD(char, DAT_005a964c)
#define DAT_005a964d NFS4FC(char, DAT_005a964d)
#define DAT_005a9671 NFS4FD(char, DAT_005a9671)
#define DAT_005a9672 NFS4FD(char, DAT_005a9672)
#define DAT_005a9673 NFS4FD(char, DAT_005a9673)
#define DAT_005a9674 NFS4FC(char, DAT_005a9674)
#define DAT_005a967d NFS4FD(char, DAT_005a967d)
#define DAT_005a967e NFS4FD(char, DAT_005a967e)
#define DAT_005a967f NFS4FC(char, DAT_005a967f)
#define DAT_005a9699 NFS4FC(char, DAT_005a9699)
#define DAT_005a96b3 NFS4FC(char, DAT_005a96b3)
#define DAT_005a96cd NFS4FC(char, DAT_005a96cd)
#define DAT_005a96ec NFS4FD(double, DAT_005a96ec)
#define DAT_005a96f4 NFS4FC(double, DAT_005a96f4)
#define DAT_005a9704 NFS4FD(double, DAT_005a9704)
#define DAT_005a970c NFS4FD(float, DAT_005a970c)
#define DAT_005a9710 NFS4FC(float, DAT_005a9710)
#define DAT_005a971c NFS4FC(float, DAT_005a971c)
#define DAT_005a9724 NFS4FD(double, DAT_005a9724)
#define DAT_005a972c NFS4FD(double, DAT_005a972c)
#define DAT_005a9734 NFS4FD(double, DAT_005a9734)
#define DAT_005a973c NFS4FD(double, DAT_005a973c)
#define g_k_angle NFS4FD(float, g_k_angle)
#define g_k_pos NFS4FD(float, g_k_pos)
#define g_k_scale_a NFS4FC(float, g_k_scale_a)
#define g_k_scale_b NFS4FD(double, g_k_scale_b)
#define g_k_glow_a NFS4FC(float, g_k_glow_a)
#define g_k_glow_b NFS4FD(double, g_k_glow_b)
#define g_k_rand NFS4FD(float, g_k_rand)
#define DAT_005a9770 NFS4FD(float, DAT_005a9770)
#define DAT_005a9774 NFS4FD(float, DAT_005a9774)
#define g_k0 NFS4FD(double, g_k0)
#define g_k1 NFS4FD(double, g_k1)
#define g_k2 NFS4FD(double, g_k2)
#define g_k3 NFS4FD(double, g_k3)
#define g_lens_k NFS4FD(double, g_lens_k)
#define DAT_005a97a0 NFS4FC(char, DAT_005a97a0)
#define DAT_005a97ab NFS4FC(char, DAT_005a97ab)
#define DAT_005a97b7 NFS4FC(char, DAT_005a97b7)
#define DAT_005a97c5 NFS4FC(char, DAT_005a97c5)
#define DAT_005a97d4 NFS4FC(char, DAT_005a97d4)
#define DAT_005a97e2 NFS4FC(char, DAT_005a97e2)
#define DAT_005a97f7 NFS4FC(char, DAT_005a97f7)
#define DAT_005a9801 NFS4FC(char, DAT_005a9801)
#define DAT_005a9819 NFS4FC(char, DAT_005a9819)
#define DAT_005a982e NFS4FC(char, DAT_005a982e)
#define DAT_005a9845 NFS4FC(char, DAT_005a9845)
#define DAT_005a985d NFS4FC(char, DAT_005a985d)
#define DAT_005a9875 NFS4FC(char, DAT_005a9875)
#define DAT_005a9881 NFS4FC(char, DAT_005a9881)
#define DAT_005a988f NFS4FC(char, DAT_005a988f)
#define DAT_005a989e NFS4FC(char, DAT_005a989e)
#define DAT_005a98ac NFS4FC(char, DAT_005a98ac)
#define DAT_005a98bd NFS4FC(char, DAT_005a98bd)
#define DAT_005a98d2 NFS4FC(char, DAT_005a98d2)
#define DAT_005a98e0 NFS4FD(float, DAT_005a98e0)
#define DAT_005a98e4 NFS4FD(float, DAT_005a98e4)
#define DAT_005a98e8 NFS4FD(float, DAT_005a98e8)
#define DAT_005a98ec NFS4FD(float, DAT_005a98ec)
#define DAT_005a98f0 NFS4FD(double, DAT_005a98f0)
#define DAT_005a98f8 NFS4FC(char, DAT_005a98f8)
#define DAT_005a98fb NFS4FC(char, DAT_005a98fb)
#define DAT_005a98fe NFS4FC(char, DAT_005a98fe)
#define DAT_005a9901 NFS4FC(char, DAT_005a9901)
#define DAT_005a9904 NFS4FC(char, DAT_005a9904)
#define DAT_005a9907 NFS4FC(char, DAT_005a9907)
#define g_suffix NFS4FC(char, g_suffix)
#define DAT_005a9948 NFS4FC(char, DAT_005a9948)
#define DAT_005a994d NFS4FD(float, DAT_005a994d)
#define DAT_005a9951 NFS4FD(double, DAT_005a9951)
#define DAT_005a9959 NFS4FD(float, DAT_005a9959)
#define DAT_005a995d NFS4FD(char, DAT_005a995d)
#define DAT_005a995e NFS4FD(char, DAT_005a995e)
#define DAT_005a995f NFS4FC(char, DAT_005a995f)
#define DAT_005a9961 NFS4FD(double, DAT_005a9961)
#define DAT_005a9969 NFS4FD(double, DAT_005a9969)
#define DAT_005a9971 NFS4FD(double, DAT_005a9971)
#define DAT_005a9979 NFS4FD(double, DAT_005a9979)
#define DAT_005a9981 NFS4FD(double, DAT_005a9981)
#define DAT_005a9989 NFS4FD(double, DAT_005a9989)
#define DAT_005a99b3 NFS4FC(char, DAT_005a99b3)
#define DAT_005a99fe NFS4FC(char, DAT_005a99fe)
#define DAT_005a9a4c NFS4FC(char, DAT_005a9a4c)
#define DAT_005a9aa4 NFS4FC(char, DAT_005a9aa4)
#define DAT_005a9af6 NFS4FC(char, DAT_005a9af6)
#define DAT_005a9b29 NFS4FC(char, DAT_005a9b29)
#define DAT_005a9b6a NFS4FC(char, DAT_005a9b6a)
#define DAT_005a9b6f NFS4FC(char, DAT_005a9b6f)
#define DAT_005a9b7e NFS4FC(char, DAT_005a9b7e)
#define DAT_005a9b91 NFS4FC(char, DAT_005a9b91)
#define DAT_005a9ba4 NFS4FC(char, DAT_005a9ba4)
#define DAT_005a9bb7 NFS4FC(char, DAT_005a9bb7)
#define DAT_005a9bca NFS4FC(char, DAT_005a9bca)
#define DAT_005a9bdd NFS4FC(char, DAT_005a9bdd)
#define DAT_005a9bf1 NFS4FC(char, DAT_005a9bf1)
#define DAT_005a9c05 NFS4FC(char, DAT_005a9c05)
#define DAT_005a9c19 NFS4FC(char, DAT_005a9c19)
#define DAT_005a9c39 NFS4FC(char, DAT_005a9c39)
#define DAT_005a9c3e NFS4FC(char, DAT_005a9c3e)
#define DAT_005a9c6e NFS4FC(char, DAT_005a9c6e)
#define DAT_005a9c77 NFS4FD(char, DAT_005a9c77)
#define DAT_005a9c78 NFS4FD(char, DAT_005a9c78)
#define DAT_005a9c79 NFS4FD(char, DAT_005a9c79)
#define DAT_005a9c7a NFS4FD(char, DAT_005a9c7a)
#define DAT_005a9c7b NFS4FC(char, DAT_005a9c7b)
#define DAT_005a9c84 NFS4FD(char, DAT_005a9c84)
#define DAT_005a9c85 NFS4FD(char, DAT_005a9c85)
#define DAT_005a9c86 NFS4FD(char, DAT_005a9c86)
#define DAT_005a9c87 NFS4FD(char, DAT_005a9c87)
#define DAT_005a9c88 NFS4FD(char, DAT_005a9c88)
#define DAT_005a9c89 NFS4FD(char, DAT_005a9c89)
#define DAT_005a9c8a NFS4FD(char, DAT_005a9c8a)
#define DAT_005a9c8b NFS4FD(char, DAT_005a9c8b)
#define DAT_005a9c8c NFS4FD(char, DAT_005a9c8c)
#define DAT_005a9c8d NFS4FC(char, DAT_005a9c8d)
#define DAT_005a9cba NFS4FC(char, DAT_005a9cba)
#define DAT_005a9cce NFS4FD(char, DAT_005a9cce)
#define DAT_005a9ccf NFS4FD(char, DAT_005a9ccf)
#define DAT_005a9cd0 NFS4FD(char, DAT_005a9cd0)
#define DAT_005a9cd1 NFS4FD(char, DAT_005a9cd1)
#define DAT_005a9cd2 NFS4FD(char, DAT_005a9cd2)
#define DAT_005a9cd3 NFS4FD(char, DAT_005a9cd3)
#define DAT_005a9cd4 NFS4FD(char, DAT_005a9cd4)
#define DAT_005a9cd5 NFS4FD(char, DAT_005a9cd5)
#define DAT_005a9cd6 NFS4FD(char, DAT_005a9cd6)
#define DAT_005a9cd7 NFS4FD(char, DAT_005a9cd7)
#define DAT_005a9cd8 NFS4FD(char, DAT_005a9cd8)
#define DAT_005a9cd9 NFS4FD(char, DAT_005a9cd9)
#define DAT_005a9cda NFS4FD(char, DAT_005a9cda)
#define DAT_005a9cdb NFS4FD(char, DAT_005a9cdb)
#define DAT_005a9cdc NFS4FD(char, DAT_005a9cdc)
#define DAT_005a9cdd NFS4FD(char, DAT_005a9cdd)
#define DAT_005a9cde NFS4FD(char, DAT_005a9cde)
#define DAT_005a9cdf NFS4FD(char, DAT_005a9cdf)
#define DAT_005a9ce0 NFS4FD(char, DAT_005a9ce0)
#define DAT_005a9ce1 NFS4FD(char, DAT_005a9ce1)
#define DAT_005a9ce2 NFS4FD(char, DAT_005a9ce2)
#define DAT_005a9ce3 NFS4FD(char, DAT_005a9ce3)
#define DAT_005a9ce4 NFS4FD(char, DAT_005a9ce4)
#define DAT_005a9ce5 NFS4FD(char, DAT_005a9ce5)
#define DAT_005a9ce6 NFS4FD(char, DAT_005a9ce6)
#define DAT_005a9ce7 NFS4FD(char, DAT_005a9ce7)
#define DAT_005a9ce8 NFS4FD(char, DAT_005a9ce8)
#define DAT_005a9ce9 NFS4FD(char, DAT_005a9ce9)
#define DAT_005a9cea NFS4FD(char, DAT_005a9cea)
#define DAT_005a9ceb NFS4FD(char, DAT_005a9ceb)
#define DAT_005a9cec NFS4FD(char, DAT_005a9cec)
#define DAT_005a9ced NFS4FD(char, DAT_005a9ced)
#define DAT_005a9cee NFS4FD(char, DAT_005a9cee)
#define DAT_005a9cef NFS4FD(char, DAT_005a9cef)
#define DAT_005a9cf0 NFS4FD(char, DAT_005a9cf0)
#define DAT_005a9cf1 NFS4FD(char, DAT_005a9cf1)
#define DAT_005a9cf2 NFS4FD(char, DAT_005a9cf2)
#define DAT_005a9cf3 NFS4FD(char, DAT_005a9cf3)
#define DAT_005a9cf4 NFS4FC(char, DAT_005a9cf4)
#define DAT_005a9d21 NFS4FC(char, DAT_005a9d21)
#define DAT_005a9d26 NFS4FC(char, DAT_005a9d26)
#define DAT_005a9d2b NFS4FC(char, DAT_005a9d2b)
#define DAT_005a9d87 NFS4FD(float, DAT_005a9d87)
#define DAT_005a9d8b NFS4FD(float, DAT_005a9d8b)
#define DAT_005a9d8f NFS4FD(float, DAT_005a9d8f)
#define DAT_005a9d93 NFS4FD(float, DAT_005a9d93)
#define DAT_005a9d97 NFS4FD(float, DAT_005a9d97)
#define DAT_005a9d9b NFS4FD(float, DAT_005a9d9b)
#define DAT_005a9d9f NFS4FD(float, DAT_005a9d9f)
#define DAT_005a9da3 NFS4FD(double, DAT_005a9da3)
#define DAT_005a9dab NFS4FC(char, DAT_005a9dab)
#define DAT_005a9dcb NFS4FD(double, DAT_005a9dcb)
#define DAT_005a9dd3 NFS4FC(float, DAT_005a9dd3)
#define DAT_005a9ddb NFS4FD(double, DAT_005a9ddb)
#define DAT_005a9de3 NFS4FD(double, DAT_005a9de3)
#define DAT_005a9deb NFS4FD(double, DAT_005a9deb)
#define DAT_005a9df3 NFS4FC(float, DAT_005a9df3)
#define DAT_005a9dfb NFS4FD(double, DAT_005a9dfb)
#define DAT_005a9e03 NFS4FD(double, DAT_005a9e03)
#define g_turns_to_rad NFS4FD(double, g_turns_to_rad)
#define g_turns_to_rad_c NFS4FD(double, g_turns_to_rad_c)
#define g_rad_to_turns NFS4FD(double, g_rad_to_turns)
#define g_rad_to_turns_b NFS4FD(double, g_rad_to_turns_b)
#define g_float_magic NFS4FD(double, g_float_magic)
#define DAT_005aa0f4 NFS4FC(float, DAT_005aa0f4)
#define DAT_005aa118 NFS4FC(char, DAT_005aa118)
#define DAT_005aa1a0 NFS4FC(char, DAT_005aa1a0)
#define k_scale NFS4FD(float, k_scale)
#define k_65536 NFS4FD(float, k_65536)
#define g_tag_reader NFS4FC(char, g_tag_reader)
#define g_tag_file NFS4FC(char, g_tag_file)
#define DAT_005aa270 NFS4FC(char, DAT_005aa270)
#define g_yuv_k1 NFS4FD(double, g_yuv_k1)
#define g_yuv_k2 NFS4FD(double, g_yuv_k2)
#define g_yuv_k3 NFS4FD(double, g_yuv_k3)
#define g_yuv_k4 NFS4FD(double, g_yuv_k4)
#define g_yuv_k0 NFS4FD(double, g_yuv_k0)
#define DAT_005aa2b0 NFS4FC(char, DAT_005aa2b0)
#define DAT_005aa2b8 NFS4FC(char, DAT_005aa2b8)
#define DAT_005aa4bc NFS4FC(char, DAT_005aa4bc)
#define DAT_005aa4c0 NFS4FC(char, DAT_005aa4c0)
#define DAT_005aa4d0 NFS4FC(char, DAT_005aa4d0)
#define DAT_005aa4e8 NFS4FC(char, DAT_005aa4e8)
#define DAT_005aa4f8 NFS4FC(char, DAT_005aa4f8)
#define DAT_005aa50c NFS4FC(char, DAT_005aa50c)
#define DAT_005aa524 NFS4FC(char, DAT_005aa524)
#define DAT_005aa53c NFS4FC(char, DAT_005aa53c)
#define DAT_005aa550 NFS4FC(char, DAT_005aa550)
#define DAT_005aa56c NFS4FC(char, DAT_005aa56c)
#define DAT_005aa588 NFS4FC(char, DAT_005aa588)
#define DAT_005aa59c NFS4FC(char, DAT_005aa59c)
#define DAT_005aa5b4 NFS4FC(char, DAT_005aa5b4)
#define DAT_005aa5c8 NFS4FC(char, DAT_005aa5c8)
#define DAT_005aa5e0 NFS4FC(char, DAT_005aa5e0)
#define DAT_005aa5f8 NFS4FC(char, DAT_005aa5f8)
#define DAT_005aa610 NFS4FC(char, DAT_005aa610)
#define DAT_005aa628 NFS4FC(char, DAT_005aa628)
#define DAT_005aa638 NFS4FC(char, DAT_005aa638)
#define DAT_005aa648 NFS4FC(char, DAT_005aa648)
#define DAT_005aa660 NFS4FC(char, DAT_005aa660)
#define DAT_005aa674 NFS4FC(char, DAT_005aa674)
#define DAT_005aa688 NFS4FC(char, DAT_005aa688)
#define DAT_005aa69c NFS4FC(char, DAT_005aa69c)
#define DAT_005aa6b4 NFS4FC(char, DAT_005aa6b4)
#define DAT_005aa6c8 NFS4FC(char, DAT_005aa6c8)
#define DAT_005aa6e0 NFS4FC(char, DAT_005aa6e0)
#define DAT_005aa6f8 NFS4FC(char, DAT_005aa6f8)
#define DAT_005aa708 NFS4FC(char, DAT_005aa708)
#define DAT_005aa71c NFS4FC(char, DAT_005aa71c)
#define DAT_005aa730 NFS4FC(char, DAT_005aa730)
#define DAT_005aa744 NFS4FC(char, DAT_005aa744)
#define DAT_005aa75c NFS4FC(char, DAT_005aa75c)
#define DAT_005aa770 NFS4FC(char, DAT_005aa770)
#define DAT_005aa788 NFS4FC(char, DAT_005aa788)
#define DAT_005aa79c NFS4FC(char, DAT_005aa79c)
#define DAT_005aa7ac NFS4FC(char, DAT_005aa7ac)
#define DAT_005aa7c0 NFS4FC(char, DAT_005aa7c0)
#define DAT_005aa7d4 NFS4FC(char, DAT_005aa7d4)
#define DAT_005aa7dc NFS4FC(char, DAT_005aa7dc)
#define g_tail_magic NFS4FC(unsigned int, g_tail_magic)
#define DAT_005aa8f0 NFS4FC(char, DAT_005aa8f0)
#define DAT_005aa904 NFS4FC(char, DAT_005aa904)
#define DAT_005aa924 NFS4FC(char, DAT_005aa924)
#define DAT_005aa998 NFS4FC(char, DAT_005aa998)
#define DAT_005aaa44 NFS4FD(double, DAT_005aaa44)
#define DAT_005aaa4c NFS4FD(double, DAT_005aaa4c)
#define DAT_005aaa54 NFS4FD(double, DAT_005aaa54)
#define DAT_005aaa5c NFS4FD(double, DAT_005aaa5c)
#define DAT_005aaa64 NFS4FC(char, DAT_005aaa64)
#define DAT_005aaa7c NFS4FC(char, DAT_005aaa7c)
#define DAT_005aaa9c NFS4FC(char, DAT_005aaa9c)
#define DAT_005aab20 NFS4FC(char, DAT_005aab20)
#define g_tag_ras NFS4FC(char, g_tag_ras)
#define g_tag_serialbuf NFS4FC(char, g_tag_serialbuf)
#define g_float_a NFS4FC(float, g_float_a)
#define g_double_b NFS4FD(double, g_double_b)
#define DAT_005ab41c NFS4FD(double, DAT_005ab41c)
#define DAT_005ab424 NFS4FD(double, DAT_005ab424)
#define DAT_005ab42c NFS4FD(double, DAT_005ab42c)
#define DAT_005ab434 NFS4FD(double, DAT_005ab434)
#define DAT_005ab43c NFS4FD(double, DAT_005ab43c)
#define DAT_005ab444 NFS4FD(double, DAT_005ab444)
#define DAT_005ab44c NFS4FD(double, DAT_005ab44c)
#define DAT_005ab454 NFS4FD(double, DAT_005ab454)
#define DAT_005ab45c NFS4FD(double, DAT_005ab45c)
#define DAT_005ab464 NFS4FC(char, DAT_005ab464)
#define DAT_005ab46c NFS4FC(char, DAT_005ab46c)
#define DAT_005ab474 NFS4FC(double, DAT_005ab474)
#define DAT_005ab53c NFS4FC(char, DAT_005ab53c)
#define DAT_005ab544 NFS4FC(char, DAT_005ab544)
#define g_k_smooth0 NFS4FD(double, g_k_smooth0)
#define g_k_smooth1 NFS4FD(double, g_k_smooth1)
#define g_k_smooth2 NFS4FD(double, g_k_smooth2)
#define g_k_hdr_gain NFS4FD(double, g_k_hdr_gain)
#define g_k_hdr_ratio0 NFS4FD(double, g_k_hdr_ratio0)
#define g_k_hdr_ratio1 NFS4FD(double, g_k_hdr_ratio1)
#define g_k_coef_step NFS4FD(double, g_k_coef_step)
#define g_k_pitch_gain NFS4FD(double, g_k_pitch_gain)
#define g_k_smooth_gain NFS4FD(double, g_k_smooth_gain)
#define g_loc_file1 NFS4FD(int, g_loc_file1)
#define g_loc_func1 NFS4FD(int, g_loc_func1)
#define g_loc_line1 NFS4FD(int, g_loc_line1)
#define g_loc_file2 NFS4FD(int, g_loc_file2)
#define g_loc_func2 NFS4FD(int, g_loc_func2)
#define g_loc_line2 NFS4FD(int, g_loc_line2)
#define g_fatal_busy NFS4FD(int, g_fatal_busy)
#define g_impact_sounds NFS4FC(int, g_impact_sounds)
#define DAT_005abc2c NFS4FD(float, DAT_005abc2c)
#define DAT_005abc30 NFS4FD(float, DAT_005abc30)
#define DAT_005abc34 NFS4FC(float, DAT_005abc34)
#define g_ai_assets_a NFS4FC(int, g_ai_assets_a)
#define g_ai_assets_b NFS4FC(int, g_ai_assets_b)
#define g_ai_profiles NFS4FC(char, g_ai_profiles)
#define DAT_005abc8c NFS4FD(int, DAT_005abc8c)
#define DAT_005abc90 NFS4FC(int, DAT_005abc90)
#define DAT_005ac580 NFS4FC(char, DAT_005ac580)
#define DAT_005ac5f0 NFS4FC(int, DAT_005ac5f0)
#define DAT_005ac940 NFS4FC(int, DAT_005ac940)
#define g_ar_voices_alt NFS4FC(int, g_ar_voices_alt)
#define g_ar_voices_0 NFS4FC(int, g_ar_voices_0)
#define g_ar_voices_1 NFS4FC(int, g_ar_voices_1)
#define DAT_005ace20 NFS4FD(unsigned int, DAT_005ace20)
#define DAT_005ace24 NFS4FD(int, DAT_005ace24)
#define g_ar_colors NFS4FC(char *, g_ar_colors)
#define g_ar_lang_a NFS4FC(char *, g_ar_lang_a)
#define g_ar_lang_b NFS4FC(char *, g_ar_lang_b)
#define g_jitter_tbl NFS4FC(float, g_jitter_tbl)
#define DAT_005acea0 NFS4FC(char, DAT_005acea0)
#define g_aicar_track_dir_sign NFS4FD(int, g_aicar_track_dir_sign)
#define g_aicar_track_flag NFS4FD(int, g_aicar_track_flag)
#define DAT_005aceb8 NFS4FC(unsigned char, DAT_005aceb8)
#define DAT_005acf88 NFS4FC(unsigned char, DAT_005acf88)
#define DAT_005ad058 NFS4FC(unsigned char, DAT_005ad058)
#define DAT_005ad108 NFS4FC(unsigned char, DAT_005ad108)
#define DAT_005ad188 NFS4FC(unsigned char, DAT_005ad188)
#define DAT_005ad228 NFS4FC(unsigned char, DAT_005ad228)
#define DAT_005ad2c8 NFS4FC(unsigned char, DAT_005ad2c8)
#define DAT_005ad378 NFS4FC(unsigned char, DAT_005ad378)
#define DAT_005ad428 NFS4FC(unsigned char, DAT_005ad428)
#define DAT_005ad4e8 NFS4FC(unsigned char, DAT_005ad4e8)
#define DAT_005ad648 NFS4FC(unsigned char, DAT_005ad648)
#define DAT_005ad778 NFS4FC(unsigned char, DAT_005ad778)
#define DAT_005ad868 NFS4FC(unsigned char, DAT_005ad868)
#define DAT_005ad988 NFS4FC(unsigned char, DAT_005ad988)
#define DAT_005ada78 NFS4FC(unsigned char, DAT_005ada78)
#define DAT_005adb38 NFS4FC(unsigned char, DAT_005adb38)
#define DAT_005adcd8 NFS4FC(char, DAT_005adcd8)
#define DAT_005adce0 NFS4FC(char, DAT_005adce0)
#define g_audio_cur_state NFS4FD(unsigned int, g_audio_cur_state)
#define g_audio_cd_last_track NFS4FD(int, g_audio_cd_last_track)
#define g_audio_cd_cur_track NFS4FD(int, g_audio_cd_cur_track)
#define g_racesnd_ambient_track_table NFS4FC(unsigned int, g_racesnd_ambient_track_table)
#define zone_tables NFS4FC(int *, zone_tables)
#define DAT_005ae5cc NFS4FD(int, DAT_005ae5cc)
#define DAT_005ae5d0 NFS4FD(int, DAT_005ae5d0)
#define DAT_005ae5d4 NFS4FD(int, DAT_005ae5d4)
#define DAT_005ae5d8 NFS4FC(int, DAT_005ae5d8)
#define DAT_005ae5e0 NFS4FC(int, DAT_005ae5e0)
#define DAT_005ae910 NFS4FC(int, DAT_005ae910)
#define tbl_5ae92e NFS4FC(unsigned char, tbl_5ae92e)
#define DAT_005ae970 NFS4FD(int, DAT_005ae970)
#define pc_layer_fade NFS4FD(int, pc_layer_fade)
#define rs_ambient_tbl NFS4FC(int, rs_ambient_tbl)
#define rs_engine_tbl_a NFS4FC(int, rs_engine_tbl_a)
#define rs_engine_tbl_b NFS4FC(int, rs_engine_tbl_b)
#define DAT_005aeb54 NFS4FC(int, DAT_005aeb54)
#define g_glow_mode NFS4FD(unsigned char, g_glow_mode)
#define g_alt_flag_f1 NFS4FD(unsigned char, g_alt_flag_f1)
#define g_alt_flag_f2 NFS4FC(unsigned char, g_alt_flag_f2)
#define ae_enabled NFS4FD(int, ae_enabled)
#define g_audio_ok_b NFS4FD(int, g_audio_ok_b)
#define g_alt_vol_d00 NFS4FD(int, g_alt_vol_d00)
#define g_alt_vol_d04 NFS4FD(int, g_alt_vol_d04)
#define g_audio_flag_c04 NFS4FC(int, g_audio_flag_c04)
#define pc_layer_tables NFS4FC(unsigned char *, pc_layer_tables)
#define rs_cop_table NFS4FC(unsigned char, rs_cop_table)
#define rs_tram_table NFS4FC(unsigned char, rs_tram_table)
#define rs_lang_names NFS4FC(char *, rs_lang_names)
#define g_dur_a NFS4FC(unsigned int, g_dur_a)
#define g_dur_b NFS4FC(unsigned int, g_dur_b)
#define ae_gain_tbl NFS4FC(unsigned char, ae_gain_tbl)
#define DAT_005aee04 NFS4FC(char, DAT_005aee04)
#define DAT_005aee94 NFS4FC(char, DAT_005aee94)
#define DAT_005aef24 NFS4FC(float, DAT_005aef24)
#define g_depth_near NFS4FD(float, g_depth_near)
#define g_depth_far NFS4FD(float, g_depth_far)
#define g_depth_min NFS4FD(float, g_depth_min)
#define g_depth_recip NFS4FD(float, g_depth_recip)
#define g_depth_sign NFS4FD(float, g_depth_sign)
#define g_snd_phase NFS4FD(int, g_snd_phase)
#define g_detail_slots NFS4FC(int, g_detail_slots)
#define DAT_005af96c NFS4FC(char, DAT_005af96c)
#define g_uv_table NFS4FD(char *, g_uv_table)
#define DAT_005b0370 NFS4FC(float, DAT_005b0370)
#define g_detail_tab_b NFS4FC(int, g_detail_tab_b)
#define g_detail_tab_a NFS4FC(int, g_detail_tab_a)
#define DAT_005b03ac NFS4FC(int, DAT_005b03ac)
#define g_mode_after_finish NFS4FC(int, g_mode_after_finish)
#define DAT_005b0434 NFS4FC(float, DAT_005b0434)
#define DAT_005b0454 NFS4FC(float, DAT_005b0454)
#define DAT_005b0460 NFS4FC(float, DAT_005b0460)
#define DAT_005b0480 NFS4FC(float, DAT_005b0480)
#define DAT_005b04a0 NFS4FC(int, DAT_005b04a0)
#define DAT_005b04c0 NFS4FC(int, DAT_005b04c0)
#define g_flag_5b04e0 NFS4FD(int, g_flag_5b04e0)
#define DAT_005b04e4 NFS4FC(int, DAT_005b04e4)
#define DAT_005b04f0 NFS4FC(char, DAT_005b04f0)
#define DAT_005b04f8 NFS4FC(char, DAT_005b04f8)
#define g_col_table NFS4FC(unsigned int, g_col_table)
#define g_blend_tbl_a NFS4FC(float, g_blend_tbl_a)
#define g_blend_tbl_b NFS4FC(float, g_blend_tbl_b)
#define DAT_005b0528 NFS4FC(char, DAT_005b0528)
#define DAT_005b0538 NFS4FC(char, DAT_005b0538)
#define DAT_005b0590 NFS4FC(char, DAT_005b0590)
#define DAT_005b05a0 NFS4FD(unsigned int, DAT_005b05a0)
#define DAT_005b05a4 NFS4FC(char, DAT_005b05a4)
#define DAT_005b0634 NFS4FC(int, DAT_005b0634)
#define DAT_005b0654 NFS4FC(int, DAT_005b0654)
#define DAT_005b0674 NFS4FC(int, DAT_005b0674)
#define DAT_005b0690 NFS4FC(float, DAT_005b0690)
#define DAT_005b069c NFS4FC(float, DAT_005b069c)
#define g_last_tier NFS4FD(int, g_last_tier)
#define g_cdb_ext_cdb NFS4FC(char, g_cdb_ext_cdb)
#define g_cdb_ext_dam NFS4FC(char, g_cdb_ext_dam)
#define g_cdb_table_keycount NFS4FD(g_cdb_table_keycount_t, g_cdb_table_keycount)
#define g_cdb_table_recsize NFS4FD(g_cdb_table_recsize_t, g_cdb_table_recsize)
#define g_cdb_table_magic NFS4FC(int *, g_cdb_table_magic)
#define g_cdb_table_file_ptrs NFS4FC(g_cdb_table_file_ptrs_t, g_cdb_table_file_ptrs)
#define DAT_005b0788 NFS4FC(short, DAT_005b0788)
#define DAT_005b0798 NFS4FC(short, DAT_005b0798)
#define g_cdb_table_buf_ptrs NFS4FC(g_cdb_table_buf_ptrs_t, g_cdb_table_buf_ptrs)
#define g_cdb_table_names NFS4FC(g_cdb_table_names_t, g_cdb_table_names)
#define DAT_005b07d8 NFS4FC(int, DAT_005b07d8)
#define DAT_005b07e0 NFS4FD(int, DAT_005b07e0)
#define g_fan_tab NFS4FC(float *, g_fan_tab)
#define g_poly_tab NFS4FC(float *, g_poly_tab)
#define g_chk_tab NFS4FC(float *, g_chk_tab)
#define g_k_depth_scale NFS4FD(float, g_k_depth_scale)
#define g_k_depth_bias NFS4FD(float, g_k_depth_bias)
#define DAT_005b0838 NFS4FC(char, DAT_005b0838)
#define g_lens_x NFS4FD(float, g_lens_x)
#define g_lens_y NFS4FD(float, g_lens_y)
#define g_lens_scale_x NFS4FD(float, g_lens_scale_x)
#define g_lens_scale_y NFS4FC(float, g_lens_scale_y)
#define DAT_005b0974 NFS4FD(float, DAT_005b0974)
#define C_5b0978 NFS4FD(float, C_5b0978)
#define C_5b097c NFS4FD(float, C_5b097c)
#define C_5b0980 NFS4FD(float, C_5b0980)
#define C_5b0984 NFS4FD(float, C_5b0984)
#define C_5b0988 NFS4FD(float, C_5b0988)
#define DAT_005b098c NFS4FC(unsigned int, DAT_005b098c)
#define g_nearpt NFS4FC(int, g_nearpt)
#define DAT_005b214c NFS4FD(float, DAT_005b214c)
#define DAT_005b2150 NFS4FD(float, DAT_005b2150)
#define DAT_005b2154 NFS4FD(float, DAT_005b2154)
#define DAT_005b2158 NFS4FD(float, DAT_005b2158)
#define DAT_005b215c NFS4FD(float, DAT_005b215c)
#define DAT_005b2160 NFS4FD(float, DAT_005b2160)
#define DAT_005b2164 NFS4FC(float, DAT_005b2164)
#define DAT_005b216c NFS4FD(float, DAT_005b216c)
#define DAT_005b2170 NFS4FD(float, DAT_005b2170)
#define DAT_005b2174 NFS4FD(float, DAT_005b2174)
#define DAT_005b2178 NFS4FD(float, DAT_005b2178)
#define DAT_005b217c NFS4FD(float, DAT_005b217c)
#define DAT_005b2180 NFS4FD(float, DAT_005b2180)
#define DAT_005b2184 NFS4FD(float, DAT_005b2184)
#define DAT_005b2188 NFS4FD(float, DAT_005b2188)
#define DAT_005b218c NFS4FD(float, DAT_005b218c)
#define DAT_005b2190 NFS4FD(int, DAT_005b2190)
#define DAT_005b21ac NFS4FD(int, DAT_005b21ac)
#define g_tier_screen NFS4FD(int, g_tier_screen)
#define DAT_005b221c NFS4FD(int, DAT_005b221c)
#define DAT_005b2238 NFS4FD(int, DAT_005b2238)
#define DAT_005b2254 NFS4FD(int, DAT_005b2254)
#define DAT_005b2270 NFS4FD(int, DAT_005b2270)
#define DAT_005b228c NFS4FD(int, DAT_005b228c)
#define DAT_005b22a8 NFS4FD(int, DAT_005b22a8)
#define DAT_005b22c4 NFS4FD(int, DAT_005b22c4)
#define DAT_005b22e0 NFS4FD(int, DAT_005b22e0)
#define DAT_005b22fc NFS4FD(int, DAT_005b22fc)
#define DAT_005b236c NFS4FD(int, DAT_005b236c)
#define DAT_005b2414 NFS4FD(int, DAT_005b2414)
#define DAT_005b2430 NFS4FD(int, DAT_005b2430)
#define DAT_005b244c NFS4FD(int, DAT_005b244c)
#define DAT_005b2484 NFS4FC(int, DAT_005b2484)
#define DAT_005b2490 NFS4FC(char, DAT_005b2490)
#define DAT_005b24c8 NFS4FD(unsigned char *, DAT_005b24c8)
#define DAT_005b24e4 NFS4FD(unsigned char *, DAT_005b24e4)
#define DAT_005b251c NFS4FD(unsigned char *, DAT_005b251c)
#define DAT_005b25a8 NFS4FC(char, DAT_005b25a8)
#define DAT_005b25e0 NFS4FD(int, DAT_005b25e0)
#define DAT_005b25fc NFS4FD(int, DAT_005b25fc)
#define DAT_005b2650 NFS4FD(int, DAT_005b2650)
#define DAT_005b266c NFS4FD(int, DAT_005b266c)
#define DAT_005b26b4 NFS4FC(char *, DAT_005b26b4)
#define DAT_005b26c4 NFS4FC(char *, DAT_005b26c4)
#define g_round_ids NFS4FC(short, g_round_ids)
#define g_round_enabled NFS4FC(unsigned short, g_round_enabled)
#define DAT_005b2708 NFS4FC(char, DAT_005b2708)
#define DAT_005b2740 NFS4FD(unsigned char *, DAT_005b2740)
#define DAT_005b275c NFS4FD(unsigned char *, DAT_005b275c)
#define DAT_005b2778 NFS4FD(unsigned char *, DAT_005b2778)
#define DAT_005b27b0 NFS4FD(int, DAT_005b27b0)
#define DAT_005b27cc NFS4FD(int, DAT_005b27cc)
#define DAT_005b2938 NFS4FC(float, DAT_005b2938)
#define DAT_005b2948 NFS4FD(char *, DAT_005b2948)
#define DAT_005b294c NFS4FD(char *, DAT_005b294c)
#define DAT_005b2950 NFS4FD(char *, DAT_005b2950)
#define DAT_005b2958 NFS4FC(char, DAT_005b2958)
#define g_level_text NFS4FC(short, g_level_text)
#define g_level_flags NFS4FC(short, g_level_flags)
#define DAT_005b2974 NFS4FC(char, DAT_005b2974)
#define DAT_005b29ac NFS4FD(int, DAT_005b29ac)
#define DAT_005b29c8 NFS4FD(int, DAT_005b29c8)
#define DAT_005b29e4 NFS4FD(int, DAT_005b29e4)
#define DAT_005b2a00 NFS4FD(int, DAT_005b2a00)
#define DAT_005b2a1c NFS4FD(int, DAT_005b2a1c)
#define DAT_005b2a38 NFS4FD(int, DAT_005b2a38)
#define DAT_005b2a54 NFS4FD(int, DAT_005b2a54)
#define DAT_005b2a70 NFS4FD(int, DAT_005b2a70)
#define DAT_005b2a8c NFS4FD(int, DAT_005b2a8c)
#define DAT_005b2aa8 NFS4FD(int, DAT_005b2aa8)
#define DAT_005b2ac4 NFS4FD(int, DAT_005b2ac4)
#define DAT_005b2ae0 NFS4FD(int, DAT_005b2ae0)
#define DAT_005b2afc NFS4FD(int, DAT_005b2afc)
#define DAT_005b2b18 NFS4FD(int, DAT_005b2b18)
#define DAT_005b2b34 NFS4FD(int, DAT_005b2b34)
#define g_level_prices NFS4FC(int, g_level_prices)
#define g_bind_fns NFS4FC(char, g_bind_fns)
#define g_render_cache_texture NFS4FD(int, g_render_cache_texture)
#define g_render_cache_state_68 NFS4FD(int, g_render_cache_state_68)
#define g_render_cache_state_15 NFS4FD(int, g_render_cache_state_15)
#define g_render_cache_state_0d NFS4FD(int, g_render_cache_state_0d)
#define g_render_cache_state_04 NFS4FD(int, g_render_cache_state_04)
#define g_cache_0e NFS4FD(int, g_cache_0e)
#define g_cache_0f NFS4FD(int, g_cache_0f)
#define g_cache_6a NFS4FD(int, g_cache_6a)
#define DAT_005b2bb0 NFS4FD(int, DAT_005b2bb0)
#define g_mask_b NFS4FD(unsigned int, g_mask_b)
#define g_mask_g NFS4FD(unsigned int, g_mask_g)
#define g_mask_r NFS4FD(unsigned int, g_mask_r)
#define g_shift_g NFS4FD(unsigned int, g_shift_g)
#define DAT_005b2bc4 NFS4FC(unsigned int, DAT_005b2bc4)
#define g_effect_guids NFS4FC(void *, g_effect_guids)
#define g_axis_obj_ofs NFS4FC(unsigned int, g_axis_obj_ofs)
#define g_axis_obj_ofs2 NFS4FC(unsigned int, g_axis_obj_ofs2)
#define g_lcg_state NFS4FD(unsigned int, g_lcg_state)
#define g_rand_mult NFS4FD(unsigned int, g_rand_mult)
#define g_item_table_a NFS4FD(int, g_item_table_a)
#define g_item_table_b NFS4FD(int, g_item_table_b)
#define g_item_table_c NFS4FD(int, g_item_table_c)
#define DAT_005b2d2c NFS4FC(char, DAT_005b2d2c)
#define DAT_005b2d80 NFS4FD(char *, DAT_005b2d80)
#define DAT_005b2df0 NFS4FC(int, DAT_005b2df0)
#define DAT_005b2e00 NFS4FC(int, DAT_005b2e00)
#define DAT_005b2e14 NFS4FC(int, DAT_005b2e14)
#define DAT_005b2e28 NFS4FC(char, DAT_005b2e28)
#define DAT_005b2e2c NFS4FC(int, DAT_005b2e2c)
#define g_cardb_enable_list2 NFS4FC(short, g_cardb_enable_list2)
#define DAT_005b2ea8 NFS4FC(short, DAT_005b2ea8)
#define DAT_005b2f08 NFS4FC(unsigned int, DAT_005b2f08)
#define g_row_color NFS4FC(unsigned int, g_row_color)
#define g_enable_list0 NFS4FD(short, g_enable_list0)
#define DAT_005b3092 NFS4FD(short, DAT_005b3092)
#define DAT_005b3094 NFS4FD(short, DAT_005b3094)
#define DAT_005b3096 NFS4FD(short, DAT_005b3096)
#define DAT_005b3098 NFS4FD(short, DAT_005b3098)
#define g_cardb_enable_list1 NFS4FC(short, g_cardb_enable_list1)
#define DAT_005b30fc NFS4FD(unsigned int, DAT_005b30fc)
#define DAT_005b3100 NFS4FD(unsigned int, DAT_005b3100)
#define DAT_005b3104 NFS4FD(unsigned int, DAT_005b3104)
#define DAT_005b3108 NFS4FD(unsigned int, DAT_005b3108)
#define DAT_005b310c NFS4FD(unsigned int, DAT_005b310c)
#define DAT_005b3110 NFS4FC(unsigned int, DAT_005b3110)
#define DAT_005b31d4 NFS4FD(int, DAT_005b31d4)
#define g_career_title NFS4FC(char, g_career_title)
#define g_entry_text NFS4FC(char, g_entry_text)
#define DAT_005b3640 NFS4FD(char *, DAT_005b3640)
#define DAT_005b373c NFS4FD(unsigned char *, DAT_005b373c)
#define DAT_005b3758 NFS4FD(unsigned char *, DAT_005b3758)
#define DAT_005b3774 NFS4FD(unsigned char *, DAT_005b3774)
#define DAT_005b3790 NFS4FD(unsigned char *, DAT_005b3790)
#define DAT_005b37c8 NFS4FC(unsigned int, DAT_005b37c8)
#define g_row_h NFS4FD(int, g_row_h)
#define DAT_005b37ec NFS4FC(short, DAT_005b37ec)
#define DAT_005b380c NFS4FC(unsigned int, DAT_005b380c)
#define DAT_005b384c NFS4FC(char, DAT_005b384c)
#define g_flagptr NFS4FC(unsigned int, g_flagptr)
#define g_namebtns NFS4FC(unsigned char, g_namebtns)
#define g_w3862 NFS4FC(short, g_w3862)
#define g_tracktbl NFS4FC(int, g_tracktbl)
#define g_modetbl NFS4FC(int, g_modetbl)
#define g_valtbl NFS4FC(int, g_valtbl)
#define g_cr_scroll0 NFS4FD(int, g_cr_scroll0)
#define g_cred NFS4FD(int *, g_cred)
#define DAT_005b3bd0 NFS4FC(int *, DAT_005b3bd0)
#define DAT_005b3c00 NFS4FC(int *, DAT_005b3c00)
#define DAT_005b3c5c NFS4FC(int *, DAT_005b3c5c)
#define DAT_005b3c78 NFS4FC(int *, DAT_005b3c78)
#define DAT_005b3ca4 NFS4FC(int *, DAT_005b3ca4)
#define g_mgl NFS4FC(char, g_mgl)
#define g_presets NFS4FC(char *, g_presets)
#define DAT_005b44e4 NFS4FD(short, DAT_005b44e4)
#define DAT_005b44e6 NFS4FC(short, DAT_005b44e6)
#define DAT_005b44fe NFS4FD(short, DAT_005b44fe)
#define DAT_005b4500 NFS4FD(short, DAT_005b4500)
#define DAT_005b4502 NFS4FD(short, DAT_005b4502)
#define DAT_005b4504 NFS4FC(short, DAT_005b4504)
#define DAT_005b4544 NFS4FD(short, DAT_005b4544)
#define DAT_005b4546 NFS4FC(short, DAT_005b4546)
#define DAT_005b4568 NFS4FD(short, DAT_005b4568)
#define DAT_005b456a NFS4FD(short, DAT_005b456a)
#define DAT_005b456c NFS4FC(short, DAT_005b456c)
#define DAT_005b4580 NFS4FC(short, DAT_005b4580)
#define g_s_slot_tbl NFS4FD(short, g_s_slot_tbl)
#define DAT_005b45a2 NFS4FD(short, DAT_005b45a2)
#define DAT_005b45a4 NFS4FC(short, DAT_005b45a4)
#define DAT_005b462e NFS4FC(short, DAT_005b462e)
#define DAT_005b4632 NFS4FC(short, DAT_005b4632)
#define DAT_005b4638 NFS4FC(short, DAT_005b4638)
#define DAT_005b463c NFS4FC(short, DAT_005b463c)
#define DAT_005b4652 NFS4FC(short, DAT_005b4652)
#define DAT_005b465a NFS4FC(short, DAT_005b465a)
#define DAT_005b46ae NFS4FC(short, DAT_005b46ae)
#define g_entry_enabled NFS4FC(unsigned short, g_entry_enabled)
#define g_car_class_text_ids NFS4FC(unsigned short, g_car_class_text_ids)
#define DAT_005b471a NFS4FC(short, DAT_005b471a)
#define DAT_005b4728 NFS4FC(short, DAT_005b4728)
#define DAT_005b4742 NFS4FC(unsigned short, DAT_005b4742)
#define DAT_005b4748 NFS4FC(short, DAT_005b4748)
#define DAT_005b476a NFS4FC(unsigned short, DAT_005b476a)
#define DAT_005b4792 NFS4FC(unsigned short, DAT_005b4792)
#define DAT_005b47c2 NFS4FC(short, DAT_005b47c2)
#define DAT_005b4810 NFS4FC(char, DAT_005b4810)
#define g_multgrid NFS4FC(char, g_multgrid)
#define g_ptr_table NFS4FC(char *, g_ptr_table)
#define g_type_table NFS4FD(int, g_type_table)
#define DAT_005b64b8 NFS4FD(char *, DAT_005b64b8)
#define DAT_005b64bc NFS4FD(void *, DAT_005b64bc)
#define DAT_005b6694 NFS4FD(int, DAT_005b6694)
#define DAT_005b6698 NFS4FD(char *, DAT_005b6698)
#define DAT_005b669c NFS4FD(int, DAT_005b669c)
#define DAT_005b66a0 NFS4FC(unsigned int, DAT_005b66a0)
#define g_tip_hover NFS4FD(int, g_tip_hover)
#define DAT_005b7608 NFS4FD(int, DAT_005b7608)
#define DAT_005b760c NFS4FD(int, DAT_005b760c)
#define g_ui_hover_row NFS4FD(int, g_ui_hover_row)
#define g_ui_selected_button NFS4FD(int, g_ui_selected_button)
#define g_ui_input_filter NFS4FD(int, g_ui_input_filter)
#define g_ui_sel_extra NFS4FD(int, g_ui_sel_extra)
#define DAT_005b7620 NFS4FC(char, DAT_005b7620)
#define DAT_005b7630 NFS4FC(char, DAT_005b7630)
#define g_save_name NFS4FC(char, g_save_name)
#define g_slider_master NFS4FD(int, g_slider_master)
#define g_slider_v0 NFS4FD(int, g_slider_v0)
#define g_slider_v1 NFS4FD(int, g_slider_v1)
#define g_slider_v2 NFS4FD(int, g_slider_v2)
#define g_slider_v3 NFS4FD(int, g_slider_v3)
#define g_slider_v4 NFS4FD(int, g_slider_v4)
#define DAT_005b7734 NFS4FD(int, DAT_005b7734)
#define tile_x NFS4FC(int, tile_x)
#define tile_y NFS4FC(int, tile_y)
#define sprite_x NFS4FC(int, sprite_x)
#define sprite_y NFS4FC(int, sprite_y)
#define DAT_005b781c NFS4FC(char, DAT_005b781c)
#define DAT_005b788c NFS4FC(char, DAT_005b788c)
#define DAT_005b79c0 NFS4FD(int, DAT_005b79c0)
#define DAT_005b79dc NFS4FD(int, DAT_005b79dc)
#define g_test_scrollbar NFS4FD(unsigned int, g_test_scrollbar)
#define DAT_005b7a18 NFS4FC(char, DAT_005b7a18)
#define g_test_grid NFS4FD(int, g_test_grid)
#define g_test_entry_b NFS4FD(int, g_test_entry_b)
#define g_test_entry_a NFS4FD(int, g_test_entry_a)
#define g_test_header NFS4FD(unsigned int, g_test_header)
#define DAT_005b7c64 NFS4FC(short, DAT_005b7c64)
#define DAT_005b7c72 NFS4FC(short, DAT_005b7c72)
#define DAT_005b7c7c NFS4FC(short, DAT_005b7c7c)
#define DAT_005b7c8a NFS4FC(short, DAT_005b7c8a)
#define DAT_005b7c94 NFS4FC(int, DAT_005b7c94)
#define DAT_005b7e74 NFS4FC(char, DAT_005b7e74)
#define g_entry_a NFS4FD(unsigned char *, g_entry_a)
#define g_entry_b NFS4FD(unsigned char *, g_entry_b)
#define g_flags_path NFS4FC(int, g_flags_path)
#define DAT_005b8000 NFS4FC(char, DAT_005b8000)
#define DAT_005b8008 NFS4FC(char, DAT_005b8008)
#define g_ent_a NFS4FD(unsigned char *, g_ent_a)
#define DAT_005b80b0 NFS4FC(char, DAT_005b80b0)
#define g_ent_b NFS4FD(unsigned char *, g_ent_b)
#define DAT_005b8190 NFS4FD(int, DAT_005b8190)
#define g_s_prev_d00 NFS4FD(int, g_s_prev_d00)
#define g_s_prev_d04 NFS4FD(int, g_s_prev_d04)
#define g_s_prev_bf4 NFS4FD(int, g_s_prev_bf4)
#define g_s_prev_b40 NFS4FD(int, g_s_prev_b40)
#define g_s_prev_b94 NFS4FD(int, g_s_prev_b94)
#define g_s_prev_b4c NFS4FD(int, g_s_prev_b4c)
#define g_s_prev_ba0 NFS4FD(int, g_s_prev_ba0)
#define g_s_prev_cdc NFS4FD(int, g_s_prev_cdc)
#define g_confirm_code NFS4FC(int, g_confirm_code)
#define DAT_005b81c0 NFS4FC(char, DAT_005b81c0)
#define DAT_005b81c8 NFS4FC(char, DAT_005b81c8)
#define DAT_005b81d0 NFS4FC(char, DAT_005b81d0)
#define DAT_005b81d8 NFS4FC(char, DAT_005b81d8)
#define DAT_005b81e0 NFS4FC(char, DAT_005b81e0)
#define DAT_005b81e6 NFS4FC(char, DAT_005b81e6)
#define DAT_005b81e8 NFS4FC(char, DAT_005b81e8)
#define DAT_005b81fe NFS4FC(char, DAT_005b81fe)
#define DAT_005b8200 NFS4FC(char, DAT_005b8200)
#define g_sheet_titles NFS4FC(char, g_sheet_titles)
#define DAT_005b8274 NFS4FC(char, DAT_005b8274)
#define DAT_005b8294 NFS4FC(char, DAT_005b8294)
#define DAT_005b82b4 NFS4FC(char, DAT_005b82b4)
#define DAT_005b82d4 NFS4FC(char, DAT_005b82d4)
#define g_pending_tier_a NFS4FD(unsigned int, g_pending_tier_a)
#define g_pending_tier_b NFS4FD(unsigned int, g_pending_tier_b)
#define DAT_005b82fc NFS4FC(int, DAT_005b82fc)
#define DAT_005b8308 NFS4FC(int, DAT_005b8308)
#define DAT_005b8314 NFS4FC(char, DAT_005b8314)
#define DAT_005b831c NFS4FC(int, DAT_005b831c)
#define DAT_005b8328 NFS4FC(char, DAT_005b8328)
#define DAT_005b8360 NFS4FD(int, DAT_005b8360)
#define DAT_005b837c NFS4FD(int, DAT_005b837c)
#define DAT_005b83b4 NFS4FD(int, DAT_005b83b4)
#define DAT_005b83d0 NFS4FD(int, DAT_005b83d0)
#define DAT_005b83ec NFS4FD(int, DAT_005b83ec)
#define DAT_005b8408 NFS4FD(int, DAT_005b8408)
#define DAT_005b8424 NFS4FD(int, DAT_005b8424)
#define DAT_005b8460 NFS4FC(char, DAT_005b8460)
#define g_text_alpha NFS4FD(float, g_text_alpha)
#define DAT_005b846c NFS4FD(int, DAT_005b846c)
#define DAT_005b8470 NFS4FD(int, DAT_005b8470)
#define DAT_005b8474 NFS4FD(int, DAT_005b8474)
#define DAT_005b8478 NFS4FD(int, DAT_005b8478)
#define DAT_005b847c NFS4FD(int, DAT_005b847c)
#define DAT_005b8480 NFS4FD(int, DAT_005b8480)
#define DAT_005b8484 NFS4FC(char, DAT_005b8484)
#define DAT_005b8560 NFS4FC(char, DAT_005b8560)
#define DAT_005b856c NFS4FC(char *, DAT_005b856c)
#define DAT_005b85c4 NFS4FC(int, DAT_005b85c4)
#define DAT_005b861c NFS4FC(char, DAT_005b861c)
#define DAT_005b8620 NFS4FC(char, DAT_005b8620)
#define DAT_005b8624 NFS4FC(char, DAT_005b8624)
#define DAT_005b8628 NFS4FC(char, DAT_005b8628)
#define DAT_005b866c NFS4FC(char, DAT_005b866c)
#define DAT_005b86a4 NFS4FD(int, DAT_005b86a4)
#define DAT_005b874c NFS4FC(int, DAT_005b874c)
#define DAT_005b8754 NFS4FD(int, DAT_005b8754)
#define g_statidx NFS4FC(int, g_statidx)
#define DAT_005b876c NFS4FD(int, DAT_005b876c)
#define DAT_005b87a4 NFS4FC(char, DAT_005b87a4)
#define g_fe_racer_order NFS4FC(short, g_fe_racer_order)
#define DAT_005b87f8 NFS4FC(short, DAT_005b87f8)
#define DAT_005b8808 NFS4FC(int, DAT_005b8808)
#define DAT_005b8868 NFS4FC(int, DAT_005b8868)
#define DAT_005b88c8 NFS4FC(int, DAT_005b88c8)
#define DAT_005b8928 NFS4FC(int, DAT_005b8928)
#define DAT_005b8988 NFS4FD(int, DAT_005b8988)
#define DAT_005b89b4 NFS4FC(char *, DAT_005b89b4)
#define DAT_005b89d8 NFS4FC(char *, DAT_005b89d8)
#define DAT_005b89fc NFS4FC(char *, DAT_005b89fc)
#define DAT_005b8a20 NFS4FC(char *, DAT_005b8a20)
#define DAT_005b8a44 NFS4FC(short, DAT_005b8a44)
#define DAT_005b8a56 NFS4FC(short, DAT_005b8a56)
#define DAT_005b8a68 NFS4FC(char *, DAT_005b8a68)
#define DAT_005b8af8 NFS4FC(int *, DAT_005b8af8)
#define DAT_005b8b88 NFS4FC(int, DAT_005b8b88)
#define tbl_ax NFS4FC(short, tbl_ax)
#define tbl_ay NFS4FC(short, tbl_ay)
#define tbl_bx NFS4FC(short, tbl_bx)
#define tbl_by NFS4FC(short, tbl_by)
#define DAT_005b8bf8 NFS4FC(char, DAT_005b8bf8)
#define DAT_005b8c00 NFS4FC(char, DAT_005b8c00)
#define DAT_005b8c08 NFS4FC(char, DAT_005b8c08)
#define DAT_005b8c10 NFS4FC(char, DAT_005b8c10)
#define DAT_005b8c28 NFS4FC(char, DAT_005b8c28)
#define g_slot_x NFS4FD(short, g_slot_x)
#define g_anchor_x NFS4FC(short, g_anchor_x)
#define g_slot_alpha_y NFS4FC(int, g_slot_alpha_y)
#define g_anchor_y NFS4FC(short, g_anchor_y)
#define DAT_005b9276 NFS4FC(short, DAT_005b9276)
#define DAT_005b9284 NFS4FC(char, DAT_005b9284)
#define DAT_005b92a4 NFS4FC(char, DAT_005b92a4)
#define DAT_005b92c4 NFS4FC(char, DAT_005b92c4)
#define DAT_005b92e4 NFS4FC(char, DAT_005b92e4)
#define DAT_005b9304 NFS4FD(float, DAT_005b9304)
#define DAT_005b9308 NFS4FD(int, DAT_005b9308)
#define DAT_005b930c NFS4FD(int, DAT_005b930c)
#define g_last_rand_car NFS4FD(int, g_last_rand_car)
#define g_exh_mode_fmt NFS4FD(int, g_exh_mode_fmt)
#define DAT_005b9318 NFS4FC(int, DAT_005b9318)
#define DAT_005b935c NFS4FC(char, DAT_005b935c)
#define DAT_005b93e8 NFS4FC(float, DAT_005b93e8)
#define DAT_005b93f4 NFS4FC(float, DAT_005b93f4)
#define DAT_005b9400 NFS4FC(char *, DAT_005b9400)
#define DAT_005b9414 NFS4FC(char *, DAT_005b9414)
#define g_part_count NFS4FC(short, g_part_count)
#define DAT_005b9680 NFS4FD(void *, DAT_005b9680)
#define DAT_005b9920 NFS4FC(void *, DAT_005b9920)
#define DAT_005b99c8 NFS4FC(unsigned int, DAT_005b99c8)
#define DAT_005b9a00 NFS4FC(unsigned int, DAT_005b9a00)
#define g_hdr_tbl NFS4FC(short, g_hdr_tbl)
#define g_drv NFS4FD(void * *, g_drv)
#define g_ffb_lastgear NFS4FC(unsigned char, g_ffb_lastgear)
#define DAT_005b9a50 NFS4FD(int, DAT_005b9a50)
#define DAT_005b9a54 NFS4FD(int, DAT_005b9a54)
#define DAT_005b9a58 NFS4FC(char, DAT_005b9a58)
#define DAT_005b9a68 NFS4FC(char, DAT_005b9a68)
#define DAT_005b9ac8 NFS4FC(unsigned char, DAT_005b9ac8)
#define DAT_005b9bc8 NFS4FC(int, DAT_005b9bc8)
#define DAT_005b9be0 NFS4FC(int, DAT_005b9be0)
#define DAT_005b9bf4 NFS4FC(int, DAT_005b9bf4)
#define DAT_005b9c14 NFS4FC(int, DAT_005b9c14)
#define DAT_005b9c28 NFS4FC(int, DAT_005b9c28)
#define DAT_005b9c3c NFS4FC(short, DAT_005b9c3c)
#define DAT_005b9c46 NFS4FC(short, DAT_005b9c46)
#define DAT_005b9c50 NFS4FC(short, DAT_005b9c50)
#define DAT_005b9c60 NFS4FC(char, DAT_005b9c60)
#define DAT_005b9c68 NFS4FC(char, DAT_005b9c68)
#define DAT_005b9c7c NFS4FC(char, DAT_005b9c7c)
#define DAT_005b9c90 NFS4FC(char, DAT_005b9c90)
#define DAT_005b9ca4 NFS4FC(char, DAT_005b9ca4)
#define DAT_005b9cb0 NFS4FC(char, DAT_005b9cb0)
#define DAT_005b9cbc NFS4FC(char, DAT_005b9cbc)
#define DAT_005b9cc8 NFS4FC(char, DAT_005b9cc8)
#define DAT_005b9cd8 NFS4FC(char, DAT_005b9cd8)
#define DAT_005b9ce4 NFS4FC(char, DAT_005b9ce4)
#define DAT_005b9d00 NFS4FC(char, DAT_005b9d00)
#define DAT_005b9d10 NFS4FC(char, DAT_005b9d10)
#define DAT_005b9d18 NFS4FC(char, DAT_005b9d18)
#define DAT_005b9d20 NFS4FC(char, DAT_005b9d20)
#define DAT_005b9d28 NFS4FC(char, DAT_005b9d28)
#define DAT_005b9d30 NFS4FC(char, DAT_005b9d30)
#define DAT_005b9d38 NFS4FC(char, DAT_005b9d38)
#define DAT_005b9d40 NFS4FC(char, DAT_005b9d40)
#define DAT_005b9d48 NFS4FC(char, DAT_005b9d48)
#define DAT_005b9d50 NFS4FC(char, DAT_005b9d50)
#define DAT_005b9d58 NFS4FC(char, DAT_005b9d58)
#define DAT_005b9d60 NFS4FC(char, DAT_005b9d60)
#define DAT_005b9d68 NFS4FC(char, DAT_005b9d68)
#define DAT_005b9d70 NFS4FC(char, DAT_005b9d70)
#define DAT_005b9d78 NFS4FC(char, DAT_005b9d78)
#define DAT_005b9d80 NFS4FC(char, DAT_005b9d80)
#define g_ko_tab_a NFS4FC(char, g_ko_tab_a)
#define DAT_005b9d90 NFS4FD(int, DAT_005b9d90)
#define DAT_005b9d94 NFS4FD(int, DAT_005b9d94)
#define DAT_005b9d98 NFS4FD(int, DAT_005b9d98)
#define DAT_005b9d9c NFS4FD(int, DAT_005b9d9c)
#define DAT_005b9da0 NFS4FD(int, DAT_005b9da0)
#define DAT_005b9da4 NFS4FC(int, DAT_005b9da4)
#define g_ko_tab_cmp NFS4FC(char, g_ko_tab_cmp)
#define g_ko_tab_b NFS4FC(char, g_ko_tab_b)
#define DAT_005b9f88 NFS4FD(int, DAT_005b9f88)
#define DAT_005b9f8c NFS4FD(int, DAT_005b9f8c)
#define DAT_005b9f90 NFS4FD(int, DAT_005b9f90)
#define DAT_005b9f94 NFS4FD(int, DAT_005b9f94)
#define DAT_005b9f98 NFS4FD(int, DAT_005b9f98)
#define DAT_005b9f9c NFS4FC(int, DAT_005b9f9c)
#define g_hp_tab_b NFS4FC(char, g_hp_tab_b)
#define g_hp_tab_a NFS4FC(char, g_hp_tab_a)
#define g_slide_names NFS4FC(int, g_slide_names)
#define g_track_dir_names NFS4FC(char *, g_track_dir_names)
#define g_default_data NFS4FD(int, g_default_data)
#define DAT_005ba26c NFS4FD(float, DAT_005ba26c)
#define DAT_005ba270 NFS4FD(float, DAT_005ba270)
#define DAT_005ba274 NFS4FD(float, DAT_005ba274)
#define DAT_005ba278 NFS4FD(float, DAT_005ba278)
#define DAT_005ba27c NFS4FD(float, DAT_005ba27c)
#define DAT_005ba280 NFS4FD(float, DAT_005ba280)
#define DAT_005ba284 NFS4FD(float, DAT_005ba284)
#define DAT_005ba288 NFS4FD(float, DAT_005ba288)
#define DAT_005ba28c NFS4FD(float, DAT_005ba28c)
#define DAT_005ba290 NFS4FD(float, DAT_005ba290)
#define DAT_005ba294 NFS4FD(float, DAT_005ba294)
#define DAT_005ba298 NFS4FD(float, DAT_005ba298)
#define DAT_005ba29c NFS4FD(float, DAT_005ba29c)
#define DAT_005ba2a0 NFS4FD(float, DAT_005ba2a0)
#define DAT_005ba2a4 NFS4FD(float, DAT_005ba2a4)
#define DAT_005ba2a8 NFS4FD(float, DAT_005ba2a8)
#define DAT_005ba2ac NFS4FD(float, DAT_005ba2ac)
#define DAT_005ba2b0 NFS4FD(float, DAT_005ba2b0)
#define DAT_005ba2b4 NFS4FD(float, DAT_005ba2b4)
#define DAT_005ba2b8 NFS4FD(float, DAT_005ba2b8)
#define g_locale_strings NFS4FC(char *, g_locale_strings)
#define DAT_005ba2d8 NFS4FD(float, DAT_005ba2d8)
#define DAT_005ba2dc NFS4FD(float, DAT_005ba2dc)
#define DAT_005ba2e0 NFS4FD(float, DAT_005ba2e0)
#define DAT_005ba2e4 NFS4FD(float, DAT_005ba2e4)
#define DAT_005ba2e8 NFS4FD(float, DAT_005ba2e8)
#define DAT_005ba2ec NFS4FD(float, DAT_005ba2ec)
#define DAT_005ba2f0 NFS4FD(int, DAT_005ba2f0)
#define DAT_005ba2f4 NFS4FD(int, DAT_005ba2f4)
#define DAT_005ba2f8 NFS4FD(int, DAT_005ba2f8)
#define g_light_vec NFS4FC(float, g_light_vec)
#define DAT_005ba308 NFS4FD(unsigned int, DAT_005ba308)
#define DAT_005ba30c NFS4FC(unsigned int, DAT_005ba30c)
#define DAT_005ba334 NFS4FD(float, DAT_005ba334)
#define DAT_005ba338 NFS4FC(float, DAT_005ba338)
#define DAT_005ba354 NFS4FD(float, DAT_005ba354)
#define DAT_005ba358 NFS4FC(float, DAT_005ba358)
#define DAT_005ba374 NFS4FD(float, DAT_005ba374)
#define DAT_005ba378 NFS4FC(float, DAT_005ba378)
#define DAT_005ba394 NFS4FD(float, DAT_005ba394)
#define DAT_005ba398 NFS4FC(float, DAT_005ba398)
#define DAT_005ba3b4 NFS4FD(float, DAT_005ba3b4)
#define DAT_005ba3b8 NFS4FC(float, DAT_005ba3b8)
#define DAT_005ba3c4 NFS4FC(unsigned int, DAT_005ba3c4)
#define DAT_005ba3d4 NFS4FD(float, DAT_005ba3d4)
#define DAT_005ba3d8 NFS4FC(float, DAT_005ba3d8)
#define DAT_005ba3f4 NFS4FD(float, DAT_005ba3f4)
#define DAT_005ba3f8 NFS4FC(float, DAT_005ba3f8)
#define DAT_005ba414 NFS4FD(float, DAT_005ba414)
#define DAT_005ba418 NFS4FC(float, DAT_005ba418)
#define DAT_005ba434 NFS4FD(float, DAT_005ba434)
#define DAT_005ba438 NFS4FC(float, DAT_005ba438)
#define DAT_005ba454 NFS4FD(float, DAT_005ba454)
#define DAT_005ba458 NFS4FC(float, DAT_005ba458)
#define DAT_005ba474 NFS4FD(float, DAT_005ba474)
#define DAT_005ba478 NFS4FC(float, DAT_005ba478)
#define DAT_005ba494 NFS4FD(float, DAT_005ba494)
#define DAT_005ba498 NFS4FC(float, DAT_005ba498)
#define DAT_005ba4b4 NFS4FD(float, DAT_005ba4b4)
#define DAT_005ba4b8 NFS4FC(float, DAT_005ba4b8)
#define DAT_005ba4d4 NFS4FD(float, DAT_005ba4d4)
#define DAT_005ba4d8 NFS4FC(float, DAT_005ba4d8)
#define DAT_005ba4f4 NFS4FD(float, DAT_005ba4f4)
#define DAT_005ba4f8 NFS4FC(float, DAT_005ba4f8)
#define DAT_005ba504 NFS4FC(unsigned int, DAT_005ba504)
#define DAT_005ba514 NFS4FD(float, DAT_005ba514)
#define DAT_005ba518 NFS4FC(float, DAT_005ba518)
#define DAT_005ba534 NFS4FD(float, DAT_005ba534)
#define DAT_005ba538 NFS4FC(float, DAT_005ba538)
#define DAT_005ba554 NFS4FD(float, DAT_005ba554)
#define DAT_005ba558 NFS4FC(float, DAT_005ba558)
#define DAT_005ba574 NFS4FD(float, DAT_005ba574)
#define DAT_005ba578 NFS4FC(float, DAT_005ba578)
#define DAT_005ba594 NFS4FD(float, DAT_005ba594)
#define DAT_005ba598 NFS4FC(float, DAT_005ba598)
#define DAT_005ba5b4 NFS4FC(float, DAT_005ba5b4)
#define DAT_005ba5d4 NFS4FC(float, DAT_005ba5d4)
#define DAT_005ba654 NFS4FD(float, DAT_005ba654)
#define DAT_005ba658 NFS4FC(float, DAT_005ba658)
#define DAT_005ba664 NFS4FC(unsigned int, DAT_005ba664)
#define DAT_005ba674 NFS4FD(float, DAT_005ba674)
#define DAT_005ba678 NFS4FC(float, DAT_005ba678)
#define DAT_005ba684 NFS4FC(unsigned int, DAT_005ba684)
#define DAT_005ba694 NFS4FD(float, DAT_005ba694)
#define DAT_005ba698 NFS4FC(float, DAT_005ba698)
#define DAT_005ba6a4 NFS4FC(unsigned int, DAT_005ba6a4)
#define DAT_005ba6b4 NFS4FD(float, DAT_005ba6b4)
#define DAT_005ba6b8 NFS4FC(float, DAT_005ba6b8)
#define DAT_005ba6c4 NFS4FC(unsigned int, DAT_005ba6c4)
#define DAT_005ba6d4 NFS4FD(float, DAT_005ba6d4)
#define DAT_005ba6d8 NFS4FC(float, DAT_005ba6d8)
#define DAT_005ba6f4 NFS4FD(float, DAT_005ba6f4)
#define DAT_005ba6f8 NFS4FC(float, DAT_005ba6f8)
#define DAT_005ba714 NFS4FD(float, DAT_005ba714)
#define DAT_005ba718 NFS4FC(float, DAT_005ba718)
#define DAT_005ba734 NFS4FD(float, DAT_005ba734)
#define DAT_005ba738 NFS4FC(float, DAT_005ba738)
#define DAT_005ba754 NFS4FD(float, DAT_005ba754)
#define DAT_005ba758 NFS4FC(float, DAT_005ba758)
#define DAT_005ba774 NFS4FD(float, DAT_005ba774)
#define DAT_005ba778 NFS4FC(float, DAT_005ba778)
#define DAT_005ba794 NFS4FD(float, DAT_005ba794)
#define DAT_005ba798 NFS4FC(float, DAT_005ba798)
#define DAT_005ba7b4 NFS4FD(float, DAT_005ba7b4)
#define DAT_005ba7b8 NFS4FC(float, DAT_005ba7b8)
#define DAT_005ba7d4 NFS4FD(float, DAT_005ba7d4)
#define DAT_005ba7d8 NFS4FC(float, DAT_005ba7d8)
#define DAT_005ba7f4 NFS4FD(float, DAT_005ba7f4)
#define DAT_005ba7f8 NFS4FC(float, DAT_005ba7f8)
#define DAT_005ba814 NFS4FD(float, DAT_005ba814)
#define DAT_005ba818 NFS4FC(float, DAT_005ba818)
#define DAT_005ba834 NFS4FD(float, DAT_005ba834)
#define DAT_005ba838 NFS4FC(float, DAT_005ba838)
#define DAT_005ba854 NFS4FD(float, DAT_005ba854)
#define DAT_005ba858 NFS4FC(float, DAT_005ba858)
#define DAT_005ba874 NFS4FD(float, DAT_005ba874)
#define DAT_005ba878 NFS4FC(float, DAT_005ba878)
#define DAT_005ba894 NFS4FD(unsigned int, DAT_005ba894)
#define DAT_005ba898 NFS4FC(unsigned int, DAT_005ba898)
#define DAT_005ba8b4 NFS4FD(float, DAT_005ba8b4)
#define DAT_005ba8b8 NFS4FC(float, DAT_005ba8b8)
#define DAT_005ba8d4 NFS4FD(float, DAT_005ba8d4)
#define DAT_005ba8d8 NFS4FC(float, DAT_005ba8d8)
#define DAT_005ba8f4 NFS4FD(float, DAT_005ba8f4)
#define DAT_005ba8f8 NFS4FC(float, DAT_005ba8f8)
#define DAT_005ba914 NFS4FD(float, DAT_005ba914)
#define DAT_005ba918 NFS4FC(float, DAT_005ba918)
#define DAT_005ba934 NFS4FD(unsigned int, DAT_005ba934)
#define DAT_005ba938 NFS4FC(unsigned int, DAT_005ba938)
#define DAT_005ba954 NFS4FD(unsigned int, DAT_005ba954)
#define DAT_005ba958 NFS4FC(unsigned int, DAT_005ba958)
#define DAT_005ba974 NFS4FD(float, DAT_005ba974)
#define DAT_005ba978 NFS4FC(float, DAT_005ba978)
#define DAT_005ba994 NFS4FD(float, DAT_005ba994)
#define DAT_005ba998 NFS4FC(float, DAT_005ba998)
#define DAT_005ba9b4 NFS4FD(float, DAT_005ba9b4)
#define DAT_005ba9b8 NFS4FC(float, DAT_005ba9b8)
#define DAT_005ba9d4 NFS4FD(float, DAT_005ba9d4)
#define DAT_005ba9d8 NFS4FC(float, DAT_005ba9d8)
#define DAT_005ba9f4 NFS4FD(unsigned int, DAT_005ba9f4)
#define DAT_005ba9f8 NFS4FC(unsigned int, DAT_005ba9f8)
#define DAT_005baa14 NFS4FD(float, DAT_005baa14)
#define DAT_005baa18 NFS4FC(float, DAT_005baa18)
#define DAT_005baa34 NFS4FD(float, DAT_005baa34)
#define DAT_005baa38 NFS4FC(float, DAT_005baa38)
#define DAT_005baa54 NFS4FD(unsigned int, DAT_005baa54)
#define DAT_005baa58 NFS4FC(unsigned int, DAT_005baa58)
#define DAT_005baa74 NFS4FD(unsigned int, DAT_005baa74)
#define DAT_005baa78 NFS4FC(unsigned int, DAT_005baa78)
#define DAT_005baa94 NFS4FD(unsigned int, DAT_005baa94)
#define DAT_005baa98 NFS4FC(unsigned int, DAT_005baa98)
#define DAT_005baab4 NFS4FD(unsigned int, DAT_005baab4)
#define DAT_005baab8 NFS4FC(unsigned int, DAT_005baab8)
#define DAT_005baad4 NFS4FD(unsigned int, DAT_005baad4)
#define DAT_005baad8 NFS4FC(unsigned int, DAT_005baad8)
#define DAT_005baaf4 NFS4FD(unsigned int, DAT_005baaf4)
#define DAT_005baaf8 NFS4FC(unsigned int, DAT_005baaf8)
#define DAT_005bab14 NFS4FD(unsigned int, DAT_005bab14)
#define DAT_005bab18 NFS4FC(unsigned int, DAT_005bab18)
#define DAT_005bab34 NFS4FD(unsigned int, DAT_005bab34)
#define DAT_005bab38 NFS4FC(unsigned int, DAT_005bab38)
#define DAT_005bab54 NFS4FD(unsigned int, DAT_005bab54)
#define DAT_005bab58 NFS4FC(unsigned int, DAT_005bab58)
#define DAT_005bab74 NFS4FD(unsigned int, DAT_005bab74)
#define DAT_005bab78 NFS4FC(unsigned int, DAT_005bab78)
#define DAT_005bab94 NFS4FD(unsigned int, DAT_005bab94)
#define DAT_005bab98 NFS4FC(unsigned int, DAT_005bab98)
#define DAT_005babb4 NFS4FD(unsigned int, DAT_005babb4)
#define DAT_005babb8 NFS4FC(unsigned int, DAT_005babb8)
#define DAT_005babd4 NFS4FD(unsigned int, DAT_005babd4)
#define DAT_005babd8 NFS4FC(unsigned int, DAT_005babd8)
#define DAT_005babf4 NFS4FD(unsigned int, DAT_005babf4)
#define DAT_005babf8 NFS4FC(unsigned int, DAT_005babf8)
#define DAT_005bac14 NFS4FD(unsigned int, DAT_005bac14)
#define DAT_005bac18 NFS4FC(unsigned int, DAT_005bac18)
#define DAT_005bac34 NFS4FD(unsigned int, DAT_005bac34)
#define DAT_005bac38 NFS4FC(unsigned int, DAT_005bac38)
#define DAT_005bac54 NFS4FC(char, DAT_005bac54)
#define DAT_005bac94 NFS4FD(float, DAT_005bac94)
#define DAT_005bac98 NFS4FC(float, DAT_005bac98)
#define DAT_005baca4 NFS4FC(unsigned int, DAT_005baca4)
#define DAT_005bacb4 NFS4FD(float, DAT_005bacb4)
#define DAT_005bacb8 NFS4FC(float, DAT_005bacb8)
#define DAT_005bacc4 NFS4FC(unsigned int, DAT_005bacc4)
#define DAT_005bacd4 NFS4FD(float, DAT_005bacd4)
#define DAT_005bacd8 NFS4FC(float, DAT_005bacd8)
#define DAT_005bace4 NFS4FC(unsigned int, DAT_005bace4)
#define DAT_005bacf4 NFS4FD(float, DAT_005bacf4)
#define DAT_005bacf8 NFS4FC(float, DAT_005bacf8)
#define DAT_005bad04 NFS4FC(unsigned int, DAT_005bad04)
#define DAT_005bad14 NFS4FD(float, DAT_005bad14)
#define DAT_005bad18 NFS4FC(float, DAT_005bad18)
#define DAT_005bad34 NFS4FD(float, DAT_005bad34)
#define DAT_005bad38 NFS4FC(float, DAT_005bad38)
#define DAT_005bad54 NFS4FD(float, DAT_005bad54)
#define DAT_005bad58 NFS4FC(float, DAT_005bad58)
#define DAT_005bad74 NFS4FD(float, DAT_005bad74)
#define DAT_005bad78 NFS4FC(float, DAT_005bad78)
#define DAT_005bad94 NFS4FD(float, DAT_005bad94)
#define DAT_005bad98 NFS4FC(float, DAT_005bad98)
#define DAT_005badb4 NFS4FD(float, DAT_005badb4)
#define DAT_005badb8 NFS4FC(float, DAT_005badb8)
#define DAT_005badd4 NFS4FD(float, DAT_005badd4)
#define DAT_005badd8 NFS4FC(float, DAT_005badd8)
#define DAT_005badf4 NFS4FD(float, DAT_005badf4)
#define DAT_005badf8 NFS4FC(float, DAT_005badf8)
#define DAT_005bae14 NFS4FD(float, DAT_005bae14)
#define DAT_005bae18 NFS4FC(float, DAT_005bae18)
#define DAT_005bae34 NFS4FD(float, DAT_005bae34)
#define DAT_005bae38 NFS4FC(float, DAT_005bae38)
#define DAT_005bae54 NFS4FD(float, DAT_005bae54)
#define DAT_005bae58 NFS4FC(float, DAT_005bae58)
#define DAT_005bae74 NFS4FD(float, DAT_005bae74)
#define DAT_005bae78 NFS4FC(float, DAT_005bae78)
#define DAT_005bae94 NFS4FC(char, DAT_005bae94)
#define DAT_005baec4 NFS4FC(char, DAT_005baec4)
#define DAT_005baee4 NFS4FD(float, DAT_005baee4)
#define DAT_005baee8 NFS4FC(float, DAT_005baee8)
#define DAT_005baefc NFS4FD(unsigned int, DAT_005baefc)
#define DAT_005baf00 NFS4FD(unsigned int, DAT_005baf00)
#define DAT_005baf04 NFS4FD(float, DAT_005baf04)
#define DAT_005baf08 NFS4FC(float, DAT_005baf08)
#define DAT_005baf1c NFS4FD(unsigned int, DAT_005baf1c)
#define DAT_005baf20 NFS4FD(unsigned int, DAT_005baf20)
#define DAT_005baf24 NFS4FD(float, DAT_005baf24)
#define DAT_005baf28 NFS4FC(float, DAT_005baf28)
#define DAT_005baf3c NFS4FD(unsigned int, DAT_005baf3c)
#define DAT_005baf40 NFS4FD(unsigned int, DAT_005baf40)
#define DAT_005baf44 NFS4FD(float, DAT_005baf44)
#define DAT_005baf48 NFS4FC(float, DAT_005baf48)
#define DAT_005baf5c NFS4FD(unsigned int, DAT_005baf5c)
#define DAT_005baf60 NFS4FD(unsigned int, DAT_005baf60)
#define DAT_005baf64 NFS4FC(char, DAT_005baf64)
#define DAT_005bafc4 NFS4FD(unsigned int, DAT_005bafc4)
#define DAT_005bafc8 NFS4FC(unsigned int, DAT_005bafc8)
#define DAT_005bafe4 NFS4FD(unsigned int, DAT_005bafe4)
#define DAT_005bafe8 NFS4FC(unsigned int, DAT_005bafe8)
#define DAT_005bb004 NFS4FD(unsigned int, DAT_005bb004)
#define DAT_005bb008 NFS4FC(unsigned int, DAT_005bb008)
#define DAT_005bb024 NFS4FD(unsigned int, DAT_005bb024)
#define DAT_005bb028 NFS4FC(unsigned int, DAT_005bb028)
#define DAT_005bb044 NFS4FC(char, DAT_005bb044)
#define DAT_005bb0a4 NFS4FD(float, DAT_005bb0a4)
#define DAT_005bb0a8 NFS4FC(float, DAT_005bb0a8)
#define DAT_005bb0bc NFS4FD(float, DAT_005bb0bc)
#define DAT_005bb0c0 NFS4FD(float, DAT_005bb0c0)
#define DAT_005bb0c4 NFS4FD(float, DAT_005bb0c4)
#define DAT_005bb0c8 NFS4FC(float, DAT_005bb0c8)
#define DAT_005bb0dc NFS4FD(float, DAT_005bb0dc)
#define DAT_005bb0e0 NFS4FD(float, DAT_005bb0e0)
#define DAT_005bb0e4 NFS4FD(float, DAT_005bb0e4)
#define DAT_005bb0e8 NFS4FC(float, DAT_005bb0e8)
#define DAT_005bb0fc NFS4FD(unsigned int, DAT_005bb0fc)
#define DAT_005bb100 NFS4FD(float, DAT_005bb100)
#define DAT_005bb104 NFS4FD(float, DAT_005bb104)
#define DAT_005bb108 NFS4FC(float, DAT_005bb108)
#define DAT_005bb11c NFS4FD(unsigned int, DAT_005bb11c)
#define DAT_005bb120 NFS4FD(float, DAT_005bb120)
#define DAT_005bb124 NFS4FD(float, DAT_005bb124)
#define DAT_005bb128 NFS4FC(float, DAT_005bb128)
#define DAT_005bb144 NFS4FD(float, DAT_005bb144)
#define DAT_005bb148 NFS4FC(float, DAT_005bb148)
#define DAT_005bb164 NFS4FD(unsigned int, DAT_005bb164)
#define DAT_005bb168 NFS4FC(unsigned int, DAT_005bb168)
#define DAT_005bb184 NFS4FD(unsigned int, DAT_005bb184)
#define DAT_005bb188 NFS4FC(unsigned int, DAT_005bb188)
#define DAT_005bb1a4 NFS4FD(unsigned int, DAT_005bb1a4)
#define DAT_005bb1a8 NFS4FC(unsigned int, DAT_005bb1a8)
#define DAT_005bb1c4 NFS4FD(unsigned int, DAT_005bb1c4)
#define DAT_005bb1c8 NFS4FC(unsigned int, DAT_005bb1c8)
#define DAT_005bb1e4 NFS4FD(float, DAT_005bb1e4)
#define DAT_005bb1e8 NFS4FC(float, DAT_005bb1e8)
#define DAT_005bb204 NFS4FD(float, DAT_005bb204)
#define DAT_005bb208 NFS4FC(float, DAT_005bb208)
#define DAT_005bb224 NFS4FD(float, DAT_005bb224)
#define DAT_005bb228 NFS4FC(float, DAT_005bb228)
#define DAT_005bb244 NFS4FD(float, DAT_005bb244)
#define DAT_005bb248 NFS4FC(float, DAT_005bb248)
#define DAT_005bb264 NFS4FD(float, DAT_005bb264)
#define DAT_005bb268 NFS4FC(float, DAT_005bb268)
#define DAT_005bb284 NFS4FD(float, DAT_005bb284)
#define DAT_005bb288 NFS4FC(float, DAT_005bb288)
#define DAT_005bb2a4 NFS4FC(char, DAT_005bb2a4)
#define DAT_005bb304 NFS4FC(char, DAT_005bb304)
#define DAT_005bb364 NFS4FC(char *, DAT_005bb364)
#define DAT_005bb37c NFS4FD(float, DAT_005bb37c)
#define DAT_005bb380 NFS4FC(float, DAT_005bb380)
#define DAT_005bb38c NFS4FC(unsigned int, DAT_005bb38c)
#define DAT_005bb39c NFS4FD(float, DAT_005bb39c)
#define DAT_005bb3a0 NFS4FC(float, DAT_005bb3a0)
#define DAT_005bb3ac NFS4FC(unsigned int, DAT_005bb3ac)
#define DAT_005bb3bc NFS4FD(float, DAT_005bb3bc)
#define DAT_005bb3c0 NFS4FC(float, DAT_005bb3c0)
#define DAT_005bb3cc NFS4FC(unsigned int, DAT_005bb3cc)
#define DAT_005bb3dc NFS4FD(float, DAT_005bb3dc)
#define DAT_005bb3e0 NFS4FC(float, DAT_005bb3e0)
#define DAT_005bb3ec NFS4FC(unsigned int, DAT_005bb3ec)
#define DAT_005bb3fc NFS4FD(unsigned int, DAT_005bb3fc)
#define DAT_005bb400 NFS4FC(unsigned int, DAT_005bb400)
#define DAT_005bb40c NFS4FC(unsigned int, DAT_005bb40c)
#define DAT_005bb41c NFS4FD(float, DAT_005bb41c)
#define DAT_005bb420 NFS4FC(unsigned int, DAT_005bb420)
#define DAT_005bb43c NFS4FD(float, DAT_005bb43c)
#define DAT_005bb440 NFS4FC(float, DAT_005bb440)
#define DAT_005bb45c NFS4FD(unsigned int, DAT_005bb45c)
#define DAT_005bb460 NFS4FC(float, DAT_005bb460)
#define DAT_005bb47c NFS4FD(float, DAT_005bb47c)
#define DAT_005bb480 NFS4FC(unsigned int, DAT_005bb480)
#define DAT_005bb49c NFS4FD(float, DAT_005bb49c)
#define DAT_005bb4a0 NFS4FC(float, DAT_005bb4a0)
#define DAT_005bb4bc NFS4FD(unsigned int, DAT_005bb4bc)
#define DAT_005bb4c0 NFS4FC(unsigned int, DAT_005bb4c0)
#define DAT_005bb4dc NFS4FD(float, DAT_005bb4dc)
#define DAT_005bb4e0 NFS4FC(unsigned int, DAT_005bb4e0)
#define DAT_005bb4fc NFS4FD(float, DAT_005bb4fc)
#define DAT_005bb500 NFS4FC(float, DAT_005bb500)
#define DAT_005bb51c NFS4FD(unsigned int, DAT_005bb51c)
#define DAT_005bb520 NFS4FC(float, DAT_005bb520)
#define DAT_005bb53c NFS4FD(unsigned int, DAT_005bb53c)
#define DAT_005bb540 NFS4FC(unsigned int, DAT_005bb540)
#define DAT_005bb54c NFS4FC(unsigned int, DAT_005bb54c)
#define DAT_005bb55c NFS4FD(float, DAT_005bb55c)
#define DAT_005bb560 NFS4FC(unsigned int, DAT_005bb560)
#define DAT_005bb57c NFS4FD(unsigned int, DAT_005bb57c)
#define DAT_005bb580 NFS4FC(float, DAT_005bb580)
#define DAT_005bb59c NFS4FD(unsigned int, DAT_005bb59c)
#define DAT_005bb5a0 NFS4FC(float, DAT_005bb5a0)
#define DAT_005bb5bc NFS4FC(char, DAT_005bb5bc)
#define DAT_005bb5dc NFS4FD(float, DAT_005bb5dc)
#define DAT_005bb5e0 NFS4FC(float, DAT_005bb5e0)
#define DAT_005bb5fc NFS4FD(float, DAT_005bb5fc)
#define DAT_005bb600 NFS4FC(float, DAT_005bb600)
#define DAT_005bb61c NFS4FD(unsigned int, DAT_005bb61c)
#define DAT_005bb620 NFS4FC(unsigned int, DAT_005bb620)
#define DAT_005bb63c NFS4FD(float, DAT_005bb63c)
#define DAT_005bb640 NFS4FC(float, DAT_005bb640)
#define DAT_005bb65c NFS4FD(float, DAT_005bb65c)
#define DAT_005bb660 NFS4FC(float, DAT_005bb660)
#define DAT_005bb67c NFS4FD(float, DAT_005bb67c)
#define DAT_005bb680 NFS4FC(float, DAT_005bb680)
#define DAT_005bb69c NFS4FD(float, DAT_005bb69c)
#define DAT_005bb6a0 NFS4FC(float, DAT_005bb6a0)
#define DAT_005bb6bc NFS4FD(unsigned int, DAT_005bb6bc)
#define DAT_005bb6c0 NFS4FC(unsigned int, DAT_005bb6c0)
#define DAT_005bb6dc NFS4FD(unsigned int, DAT_005bb6dc)
#define DAT_005bb6e0 NFS4FC(unsigned int, DAT_005bb6e0)
#define DAT_005bb6fc NFS4FD(float, DAT_005bb6fc)
#define DAT_005bb700 NFS4FC(float, DAT_005bb700)
#define DAT_005bb71c NFS4FD(float, DAT_005bb71c)
#define DAT_005bb720 NFS4FC(float, DAT_005bb720)
#define DAT_005bb73c NFS4FD(float, DAT_005bb73c)
#define DAT_005bb740 NFS4FC(float, DAT_005bb740)
#define DAT_005bb75c NFS4FD(float, DAT_005bb75c)
#define DAT_005bb760 NFS4FC(float, DAT_005bb760)
#define DAT_005bb77c NFS4FD(unsigned int, DAT_005bb77c)
#define DAT_005bb780 NFS4FC(unsigned int, DAT_005bb780)
#define DAT_005bb79c NFS4FD(float, DAT_005bb79c)
#define DAT_005bb7a0 NFS4FC(float, DAT_005bb7a0)
#define DAT_005bb7bc NFS4FD(float, DAT_005bb7bc)
#define DAT_005bb7c0 NFS4FC(float, DAT_005bb7c0)
#define DAT_005bb7dc NFS4FD(unsigned int, DAT_005bb7dc)
#define DAT_005bb7e0 NFS4FC(unsigned int, DAT_005bb7e0)
#define DAT_005bb7fc NFS4FD(unsigned int, DAT_005bb7fc)
#define DAT_005bb800 NFS4FC(unsigned int, DAT_005bb800)
#define DAT_005bb81c NFS4FD(unsigned int, DAT_005bb81c)
#define DAT_005bb820 NFS4FC(unsigned int, DAT_005bb820)
#define DAT_005bb83c NFS4FD(unsigned int, DAT_005bb83c)
#define DAT_005bb840 NFS4FC(unsigned int, DAT_005bb840)
#define DAT_005bb85c NFS4FD(unsigned int, DAT_005bb85c)
#define DAT_005bb860 NFS4FC(unsigned int, DAT_005bb860)
#define DAT_005bb87c NFS4FD(unsigned int, DAT_005bb87c)
#define DAT_005bb880 NFS4FC(unsigned int, DAT_005bb880)
#define DAT_005bb89c NFS4FD(unsigned int, DAT_005bb89c)
#define DAT_005bb8a0 NFS4FC(unsigned int, DAT_005bb8a0)
#define DAT_005bb8bc NFS4FD(unsigned int, DAT_005bb8bc)
#define DAT_005bb8c0 NFS4FC(unsigned int, DAT_005bb8c0)
#define DAT_005bb8dc NFS4FD(unsigned int, DAT_005bb8dc)
#define DAT_005bb8e0 NFS4FC(unsigned int, DAT_005bb8e0)
#define DAT_005bb8fc NFS4FD(unsigned int, DAT_005bb8fc)
#define DAT_005bb900 NFS4FC(unsigned int, DAT_005bb900)
#define DAT_005bb91c NFS4FD(unsigned int, DAT_005bb91c)
#define DAT_005bb920 NFS4FC(unsigned int, DAT_005bb920)
#define DAT_005bb93c NFS4FD(unsigned int, DAT_005bb93c)
#define DAT_005bb940 NFS4FC(unsigned int, DAT_005bb940)
#define DAT_005bb95c NFS4FD(unsigned int, DAT_005bb95c)
#define DAT_005bb960 NFS4FC(unsigned int, DAT_005bb960)
#define DAT_005bb97c NFS4FD(unsigned int, DAT_005bb97c)
#define DAT_005bb980 NFS4FC(unsigned int, DAT_005bb980)
#define DAT_005bb99c NFS4FD(unsigned int, DAT_005bb99c)
#define DAT_005bb9a0 NFS4FC(unsigned int, DAT_005bb9a0)
#define DAT_005bb9bc NFS4FD(unsigned int, DAT_005bb9bc)
#define DAT_005bb9c0 NFS4FC(unsigned int, DAT_005bb9c0)
#define DAT_005bb9dc NFS4FC(char, DAT_005bb9dc)
#define DAT_005bba1c NFS4FC(char, DAT_005bba1c)
#define DAT_005bba2c NFS4FC(unsigned int, DAT_005bba2c)
#define DAT_005bbc5c NFS4FD(unsigned int, DAT_005bbc5c)
#define DAT_005bbc60 NFS4FC(unsigned int, DAT_005bbc60)
#define DAT_005bbc7c NFS4FD(float, DAT_005bbc7c)
#define DAT_005bbc80 NFS4FC(unsigned int, DAT_005bbc80)
#define DAT_005bbc9c NFS4FD(float, DAT_005bbc9c)
#define DAT_005bbca0 NFS4FC(float, DAT_005bbca0)
#define DAT_005bbcbc NFS4FD(unsigned int, DAT_005bbcbc)
#define DAT_005bbcc0 NFS4FC(float, DAT_005bbcc0)
#define DAT_005bbcdc NFS4FD(unsigned int, DAT_005bbcdc)
#define DAT_005bbce0 NFS4FC(unsigned int, DAT_005bbce0)
#define DAT_005bbcfc NFS4FD(float, DAT_005bbcfc)
#define DAT_005bbd00 NFS4FC(unsigned int, DAT_005bbd00)
#define DAT_005bbd1c NFS4FD(float, DAT_005bbd1c)
#define DAT_005bbd20 NFS4FC(float, DAT_005bbd20)
#define DAT_005bbd2c NFS4FC(unsigned int, DAT_005bbd2c)
#define DAT_005bbd3c NFS4FD(unsigned int, DAT_005bbd3c)
#define DAT_005bbd40 NFS4FC(unsigned int, DAT_005bbd40)
#define DAT_005bbd4c NFS4FC(unsigned int, DAT_005bbd4c)
#define DAT_005bbd5c NFS4FD(unsigned int, DAT_005bbd5c)
#define DAT_005bbd60 NFS4FC(unsigned int, DAT_005bbd60)
#define DAT_005bbd6c NFS4FC(unsigned int, DAT_005bbd6c)
#define DAT_005bbd7c NFS4FD(float, DAT_005bbd7c)
#define DAT_005bbd80 NFS4FC(unsigned int, DAT_005bbd80)
#define DAT_005bbd8c NFS4FC(unsigned int, DAT_005bbd8c)
#define DAT_005bbd9c NFS4FD(float, DAT_005bbd9c)
#define DAT_005bbda0 NFS4FC(float, DAT_005bbda0)
#define DAT_005bbdac NFS4FC(unsigned int, DAT_005bbdac)
#define DAT_005bbdbc NFS4FD(unsigned int, DAT_005bbdbc)
#define DAT_005bbdc0 NFS4FC(float, DAT_005bbdc0)
#define DAT_005bbdcc NFS4FC(unsigned int, DAT_005bbdcc)
#define DAT_005bbddc NFS4FC(char, DAT_005bbddc)
#define DAT_005bbe5c NFS4FC(int, DAT_005bbe5c)
#define DAT_005bbe6c NFS4FC(int, DAT_005bbe6c)
#define DAT_005bbe7c NFS4FD(float, DAT_005bbe7c)
#define DAT_005bbe80 NFS4FC(float, DAT_005bbe80)
#define DAT_005bbe9c NFS4FD(float, DAT_005bbe9c)
#define DAT_005bbea0 NFS4FC(unsigned int, DAT_005bbea0)
#define DAT_005bbebc NFS4FD(unsigned int, DAT_005bbebc)
#define DAT_005bbec0 NFS4FC(float, DAT_005bbec0)
#define DAT_005bbedc NFS4FD(unsigned int, DAT_005bbedc)
#define DAT_005bbee0 NFS4FC(unsigned int, DAT_005bbee0)
#define DAT_005bbefc NFS4FD(unsigned int, DAT_005bbefc)
#define DAT_005bbf00 NFS4FC(float, DAT_005bbf00)
#define DAT_005bbf0c NFS4FC(unsigned int, DAT_005bbf0c)
#define DAT_005bbf1c NFS4FD(float, DAT_005bbf1c)
#define DAT_005bbf20 NFS4FC(float, DAT_005bbf20)
#define DAT_005bbf2c NFS4FC(unsigned int, DAT_005bbf2c)
#define DAT_005bbf3c NFS4FD(float, DAT_005bbf3c)
#define DAT_005bbf40 NFS4FC(float, DAT_005bbf40)
#define DAT_005bbf4c NFS4FC(unsigned int, DAT_005bbf4c)
#define DAT_005bbf5c NFS4FD(unsigned int, DAT_005bbf5c)
#define DAT_005bbf60 NFS4FC(float, DAT_005bbf60)
#define DAT_005bbf6c NFS4FC(unsigned int, DAT_005bbf6c)
#define DAT_005bbf7c NFS4FD(unsigned int, DAT_005bbf7c)
#define DAT_005bbf80 NFS4FC(float, DAT_005bbf80)
#define DAT_005bbf8c NFS4FC(unsigned int, DAT_005bbf8c)
#define DAT_005bbf9c NFS4FD(float, DAT_005bbf9c)
#define DAT_005bbfa0 NFS4FC(float, DAT_005bbfa0)
#define DAT_005bbfac NFS4FC(unsigned int, DAT_005bbfac)
#define DAT_005bbfbc NFS4FD(float, DAT_005bbfbc)
#define DAT_005bbfc0 NFS4FC(float, DAT_005bbfc0)
#define DAT_005bbfcc NFS4FC(unsigned int, DAT_005bbfcc)
#define DAT_005bbfdc NFS4FD(unsigned int, DAT_005bbfdc)
#define DAT_005bbfe0 NFS4FC(float, DAT_005bbfe0)
#define DAT_005bbfec NFS4FC(unsigned int, DAT_005bbfec)
#define DAT_005bbffc NFS4FD(float, DAT_005bbffc)
#define DAT_005bc000 NFS4FD(float, DAT_005bc000)
#define DAT_005bc004 NFS4FD(unsigned int, DAT_005bc004)
#define DAT_005bc008 NFS4FD(unsigned int, DAT_005bc008)
#define DAT_005bc00c NFS4FC(unsigned int, DAT_005bc00c)
#define DAT_005bc01c NFS4FD(float, DAT_005bc01c)
#define DAT_005bc020 NFS4FC(float, DAT_005bc020)
#define DAT_005bc02c NFS4FC(unsigned int, DAT_005bc02c)
#define DAT_005bc03c NFS4FD(float, DAT_005bc03c)
#define DAT_005bc040 NFS4FC(float, DAT_005bc040)
#define DAT_005bc04c NFS4FC(unsigned int, DAT_005bc04c)
#define DAT_005bc05c NFS4FD(float, DAT_005bc05c)
#define DAT_005bc060 NFS4FC(float, DAT_005bc060)
#define DAT_005bc06c NFS4FC(unsigned int, DAT_005bc06c)
#define DAT_005bc07c NFS4FC(char, DAT_005bc07c)
#define DAT_005bc09c NFS4FC(char, DAT_005bc09c)
#define DAT_005bc0bc NFS4FC(char, DAT_005bc0bc)
#define DAT_005bc0dc NFS4FC(char, DAT_005bc0dc)
#define DAT_005bc0fc NFS4FD(unsigned int, DAT_005bc0fc)
#define DAT_005bc100 NFS4FC(unsigned int, DAT_005bc100)
#define DAT_005bc11c NFS4FD(float, DAT_005bc11c)
#define DAT_005bc120 NFS4FC(unsigned int, DAT_005bc120)
#define DAT_005bc13c NFS4FD(unsigned int, DAT_005bc13c)
#define DAT_005bc140 NFS4FC(float, DAT_005bc140)
#define DAT_005bc15c NFS4FD(unsigned int, DAT_005bc15c)
#define DAT_005bc160 NFS4FC(unsigned int, DAT_005bc160)
#define DAT_005bc17c NFS4FC(char, DAT_005bc17c)
#define DAT_005bc1fc NFS4FC(char, DAT_005bc1fc)
#define DAT_005bc27c NFS4FD(unsigned int, DAT_005bc27c)
#define DAT_005bc280 NFS4FC(unsigned int, DAT_005bc280)
#define DAT_005bc29c NFS4FD(float, DAT_005bc29c)
#define DAT_005bc2a0 NFS4FC(unsigned int, DAT_005bc2a0)
#define DAT_005bc2bc NFS4FD(unsigned int, DAT_005bc2bc)
#define DAT_005bc2c0 NFS4FC(float, DAT_005bc2c0)
#define DAT_005bc2dc NFS4FD(unsigned int, DAT_005bc2dc)
#define DAT_005bc2e0 NFS4FC(unsigned int, DAT_005bc2e0)
#define DAT_005bc2fc NFS4FC(char, DAT_005bc2fc)
#define DAT_005bc37c NFS4FC(char, DAT_005bc37c)
#define DAT_005bc3fc NFS4FD(unsigned int, DAT_005bc3fc)
#define DAT_005bc400 NFS4FC(unsigned int, DAT_005bc400)
#define DAT_005bc41c NFS4FD(float, DAT_005bc41c)
#define DAT_005bc420 NFS4FC(unsigned int, DAT_005bc420)
#define DAT_005bc43c NFS4FD(unsigned int, DAT_005bc43c)
#define DAT_005bc440 NFS4FC(float, DAT_005bc440)
#define DAT_005bc45c NFS4FD(unsigned int, DAT_005bc45c)
#define DAT_005bc460 NFS4FC(unsigned int, DAT_005bc460)
#define DAT_005bc47c NFS4FD(float, DAT_005bc47c)
#define DAT_005bc480 NFS4FC(float, DAT_005bc480)
#define DAT_005bc49c NFS4FD(float, DAT_005bc49c)
#define DAT_005bc4a0 NFS4FC(unsigned int, DAT_005bc4a0)
#define DAT_005bc4bc NFS4FD(unsigned int, DAT_005bc4bc)
#define DAT_005bc4c0 NFS4FC(float, DAT_005bc4c0)
#define DAT_005bc4dc NFS4FD(unsigned int, DAT_005bc4dc)
#define DAT_005bc4e0 NFS4FC(unsigned int, DAT_005bc4e0)
#define DAT_005bc4fc NFS4FC(char, DAT_005bc4fc)
#define DAT_005bc55c NFS4FC(char, DAT_005bc55c)
#define DAT_005bc5bc NFS4FC(char *, DAT_005bc5bc)
#define DAT_005bc5cc NFS4FC(char *, DAT_005bc5cc)
#define DAT_005bc5f4 NFS4FD(float, DAT_005bc5f4)
#define DAT_005bc5f8 NFS4FC(float, DAT_005bc5f8)
#define DAT_005bc604 NFS4FC(unsigned int, DAT_005bc604)
#define DAT_005bc614 NFS4FD(float, DAT_005bc614)
#define DAT_005bc618 NFS4FC(float, DAT_005bc618)
#define DAT_005bc624 NFS4FC(unsigned int, DAT_005bc624)
#define DAT_005bc634 NFS4FD(float, DAT_005bc634)
#define DAT_005bc638 NFS4FC(float, DAT_005bc638)
#define DAT_005bc644 NFS4FC(unsigned int, DAT_005bc644)
#define DAT_005bc654 NFS4FD(float, DAT_005bc654)
#define DAT_005bc658 NFS4FC(float, DAT_005bc658)
#define DAT_005bc664 NFS4FC(unsigned int, DAT_005bc664)
#define DAT_005bc674 NFS4FC(char, DAT_005bc674)
#define DAT_005bc6a4 NFS4FC(char, DAT_005bc6a4)
#define DAT_005bc704 NFS4FC(char, DAT_005bc704)
#define DAT_005bc734 NFS4FC(char, DAT_005bc734)
#define DAT_005bc764 NFS4FC(char, DAT_005bc764)
#define DAT_005bc794 NFS4FC(char, DAT_005bc794)
#define mm_saved_zoom NFS4FD(float, mm_saved_zoom)
#define DAT_005bc898 NFS4FD(unsigned int, DAT_005bc898)
#define DAT_005bc89c NFS4FC(float, DAT_005bc89c)
#define DAT_005bc8b0 NFS4FD(float, DAT_005bc8b0)
#define DAT_005bc8b4 NFS4FD(float, DAT_005bc8b4)
#define DAT_005bc8b8 NFS4FD(unsigned int, DAT_005bc8b8)
#define DAT_005bc8bc NFS4FC(float, DAT_005bc8bc)
#define DAT_005bc8d0 NFS4FD(float, DAT_005bc8d0)
#define DAT_005bc8d4 NFS4FD(float, DAT_005bc8d4)
#define DAT_005bc8d8 NFS4FD(unsigned int, DAT_005bc8d8)
#define DAT_005bc8dc NFS4FC(float, DAT_005bc8dc)
#define DAT_005bc8f0 NFS4FD(float, DAT_005bc8f0)
#define DAT_005bc8f4 NFS4FD(float, DAT_005bc8f4)
#define DAT_005bc8f8 NFS4FD(unsigned int, DAT_005bc8f8)
#define DAT_005bc8fc NFS4FC(float, DAT_005bc8fc)
#define DAT_005bc910 NFS4FD(float, DAT_005bc910)
#define DAT_005bc914 NFS4FC(float, DAT_005bc914)
#define g_named_tbl NFS4FC(unsigned int, g_named_tbl)
#define g_default_1p NFS4FC(unsigned int, g_default_1p)
#define g_default_2p NFS4FC(unsigned int, g_default_2p)
#define g_glow_defaults NFS4FC(char, g_glow_defaults)
#define DAT_005bcdf8 NFS4FC(float, DAT_005bcdf8)
#define DAT_005bce48 NFS4FC(float, DAT_005bce48)
#define DAT_005bce98 NFS4FC(float, DAT_005bce98)
#define g_life_max NFS4FD(int, g_life_max)
#define g_len_scale NFS4FD(float, g_len_scale)
#define DAT_005bcef0 NFS4FD(int, DAT_005bcef0)
#define g_size_scale NFS4FD(float, g_size_scale)
#define g_spread NFS4FD(float, g_spread)
#define g_p0 NFS4FD(float, g_p0)
#define g_p1 NFS4FD(float, g_p1)
#define g_p2 NFS4FD(float, g_p2)
#define g_p3 NFS4FD(float, g_p3)
#define g_p4 NFS4FD(float, g_p4)
#define g_prog_base_5 NFS4FD(float, g_prog_base_5)
#define g_prog_scale NFS4FD(float, g_prog_scale)
#define DAT_005bcf18 NFS4FD(float, DAT_005bcf18)
#define DAT_005bcf1c NFS4FD(float, DAT_005bcf1c)
#define DAT_005bcf20 NFS4FD(float, DAT_005bcf20)
#define DAT_005bcf24 NFS4FD(float, DAT_005bcf24)
#define DAT_005bcf28 NFS4FD(float, DAT_005bcf28)
#define DAT_005bcf2c NFS4FD(float, DAT_005bcf2c)
#define DAT_005bcf30 NFS4FC(unsigned int, DAT_005bcf30)
#define g_menucom_car_transfer NFS4FD(g_menucom_car_transfer_t, g_menucom_car_transfer)
#define g_wheel_enabled NFS4FD(int, g_wheel_enabled)
#define g_mrc_texture_mem_limit NFS4FD(int, g_mrc_texture_mem_limit)
#define g_mrc_light_dir NFS4FD(unsigned int, g_mrc_light_dir)
#define DAT_005bcfd0 NFS4FD(unsigned int, DAT_005bcfd0)
#define DAT_005bcfd4 NFS4FD(unsigned int, DAT_005bcfd4)
#define m_amb_r NFS4FD(unsigned int, m_amb_r)
#define m_amb_g NFS4FD(unsigned int, m_amb_g)
#define m_amb_b NFS4FD(unsigned int, m_amb_b)
#define m_amb_max_r NFS4FD(unsigned int, m_amb_max_r)
#define m_amb_max_g NFS4FD(unsigned int, m_amb_max_g)
#define m_amb_max_b NFS4FD(unsigned int, m_amb_max_b)
#define m_amb_rng_r NFS4FD(unsigned int, m_amb_rng_r)
#define m_amb_rng_g NFS4FD(unsigned int, m_amb_rng_g)
#define m_amb_rng_b NFS4FD(unsigned int, m_amb_rng_b)
#define m_env_color NFS4FD(unsigned int, m_env_color)
#define m_flat_color NFS4FD(unsigned int, m_flat_color)
#define m_dark_color NFS4FD(unsigned int, m_dark_color)
#define m_env_color_alt NFS4FD(unsigned int, m_env_color_alt)
#define m_alpha_a NFS4FD(unsigned int, m_alpha_a)
#define m_alpha_b NFS4FD(unsigned int, m_alpha_b)
#define DAT_005bd014 NFS4FD(int, DAT_005bd014)
#define g_mrc_env_matrix NFS4FD(unsigned int, g_mrc_env_matrix)
#define DAT_005bd01c NFS4FD(unsigned int, DAT_005bd01c)
#define DAT_005bd020 NFS4FD(unsigned int, DAT_005bd020)
#define DAT_005bd024 NFS4FD(unsigned int, DAT_005bd024)
#define DAT_005bd028 NFS4FD(unsigned int, DAT_005bd028)
#define DAT_005bd02c NFS4FD(unsigned int, DAT_005bd02c)
#define DAT_005bd030 NFS4FD(unsigned int, DAT_005bd030)
#define DAT_005bd034 NFS4FD(unsigned int, DAT_005bd034)
#define DAT_005bd038 NFS4FD(unsigned int, DAT_005bd038)
#define DAT_005bd03c NFS4FC(char, DAT_005bd03c)
#define DAT_005bd04c NFS4FC(char, DAT_005bd04c)
#define DAT_005bd05c NFS4FD(unsigned char, DAT_005bd05c)
#define DAT_005bd05d NFS4FD(unsigned char, DAT_005bd05d)
#define DAT_005bd05e NFS4FC(unsigned char, DAT_005bd05e)
#define DAT_005bd060 NFS4FD(unsigned int, DAT_005bd060)
#define DAT_005bd064 NFS4FC(float, DAT_005bd064)
#define DAT_005bd070 NFS4FC(char, DAT_005bd070)
#define DAT_005bd084 NFS4FC(char, DAT_005bd084)
#define g_local_version NFS4FC(char, g_local_version)
#define DAT_005bd118 NFS4FD(int, DAT_005bd118)
#define DAT_005bd11c NFS4FC(int, DAT_005bd11c)
#define g_autoplay_changed NFS4FD(int, g_autoplay_changed)
#define g_autoplay_key NFS4FD(char *, g_autoplay_key)
#define g_autoplay_saved NFS4FC(char, g_autoplay_saved)
#define DAT_005bd160 NFS4FC(char *, DAT_005bd160)
#define DAT_005bd198 NFS4FC(char, DAT_005bd198)
#define g_dll_names NFS4FC(char *, g_dll_names)
#define g_dll_default NFS4FC(char *, g_dll_default)
#define g_peer_version NFS4FC(char, g_peer_version)
#define DAT_005bd284 NFS4FC(char, DAT_005bd284)
#define DAT_005bd2dc NFS4FC(char *, DAT_005bd2dc)
#define DAT_005bd35c NFS4FC(char, DAT_005bd35c)
#define DAT_005bd3dc NFS4FC(int, DAT_005bd3dc)
#define g_cfg_elem_size NFS4FC(unsigned int, g_cfg_elem_size)
#define g_cfg_tbl NFS4FC(char, g_cfg_tbl)
#define g_cfg_defaults1 NFS4FC(char, g_cfg_defaults1)
#define g_cfg_defaults NFS4FC(char, g_cfg_defaults)
#define DAT_005be7d8 NFS4FC(int, DAT_005be7d8)
#define DAT_005be7f8 NFS4FC(char, DAT_005be7f8)
#define DAT_005be810 NFS4FC(char, DAT_005be810)
#define DAT_005be828 NFS4FC(char, DAT_005be828)
#define DAT_005be840 NFS4FC(char, DAT_005be840)
#define DAT_005be858 NFS4FC(char, DAT_005be858)
#define DAT_005be870 NFS4FC(char, DAT_005be870)
#define DAT_005be888 NFS4FC(char, DAT_005be888)
#define DAT_005be8a0 NFS4FC(char, DAT_005be8a0)
#define DAT_005be8b8 NFS4FC(char, DAT_005be8b8)
#define DAT_005be8d0 NFS4FC(char, DAT_005be8d0)
#define DAT_005be8e8 NFS4FC(char, DAT_005be8e8)
#define DAT_005be92e NFS4FC(char, DAT_005be92e)
#define g_ev_panel_x NFS4FD(short, g_ev_panel_x)
#define g_ev_panel_y NFS4FD(short, g_ev_panel_y)
#define DAT_005be934 NFS4FC(int, DAT_005be934)
#define g_page_flags NFS4FD(short, g_page_flags)
#define DAT_005be93a NFS4FC(short, DAT_005be93a)
#define g_cache_tier NFS4FD(int, g_cache_tier)
#define g_cache_event NFS4FD(int, g_cache_event)
#define g_cache_car NFS4FC(int, g_cache_car)
#define g_pages NFS4FC(int, g_pages)
#define DAT_005beb64 NFS4FD(float, DAT_005beb64)
#define DAT_005beb68 NFS4FD(float, DAT_005beb68)
#define DAT_005beb6c NFS4FD(float, DAT_005beb6c)
#define DAT_005beb70 NFS4FD(float, DAT_005beb70)
#define DAT_005beb74 NFS4FD(float, DAT_005beb74)
#define DAT_005beb78 NFS4FC(float, DAT_005beb78)
#define g_series_coef NFS4FC(float, g_series_coef)
#define g_idx_fx NFS4FC(int, g_idx_fx)
#define g_idx_fl NFS4FC(int, g_idx_fl)
#define DAT_005bec68 NFS4FD(unsigned char, DAT_005bec68)
#define DAT_005bec69 NFS4FD(unsigned char, DAT_005bec69)
#define DAT_005bec6a NFS4FD(unsigned char, DAT_005bec6a)
#define DAT_005bec6b NFS4FD(unsigned char, DAT_005bec6b)
#define DAT_005bec6c NFS4FC(char, DAT_005bec6c)
#define DAT_005bec70 NFS4FC(char, DAT_005bec70)
#define DAT_005bec74 NFS4FC(char, DAT_005bec74)
#define DAT_005bec78 NFS4FC(char, DAT_005bec78)
#define DAT_005beccc NFS4FC(char, DAT_005beccc)
#define DAT_005becd0 NFS4FC(char, DAT_005becd0)
#define DAT_005becfc NFS4FD(int, DAT_005becfc)
#define DAT_005bed00 NFS4FD(int, DAT_005bed00)
#define DAT_005bed04 NFS4FD(float, DAT_005bed04)
#define DAT_005bed08 NFS4FD(float, DAT_005bed08)
#define DAT_005bed0c NFS4FD(float, DAT_005bed0c)
#define DAT_005bed10 NFS4FD(unsigned char, DAT_005bed10)
#define DAT_005bed11 NFS4FC(unsigned char, DAT_005bed11)
#define DAT_005bed14 NFS4FC(char, DAT_005bed14)
#define DAT_005bed24 NFS4FC(char, DAT_005bed24)
#define DAT_005bed34 NFS4FC(char, DAT_005bed34)
#define DAT_005bed44 NFS4FC(char, DAT_005bed44)
#define DAT_005bed54 NFS4FC(char, DAT_005bed54)
#define DAT_005bed64 NFS4FC(char, DAT_005bed64)
#define DAT_005bed74 NFS4FC(char, DAT_005bed74)
#define DAT_005bed84 NFS4FC(char, DAT_005bed84)
#define DAT_005bed94 NFS4FC(char, DAT_005bed94)
#define DAT_005beda4 NFS4FC(char, DAT_005beda4)
#define DAT_005bedb4 NFS4FC(char, DAT_005bedb4)
#define DAT_005bedc4 NFS4FC(char, DAT_005bedc4)
#define DAT_005bedd4 NFS4FC(char, DAT_005bedd4)
#define DAT_005bede4 NFS4FC(char, DAT_005bede4)
#define DAT_005bedf4 NFS4FC(char, DAT_005bedf4)
#define DAT_005bee04 NFS4FC(char, DAT_005bee04)
#define DAT_005bee14 NFS4FC(char, DAT_005bee14)
#define DAT_005bee24 NFS4FC(char, DAT_005bee24)
#define DAT_005bee34 NFS4FC(char, DAT_005bee34)
#define DAT_005bee44 NFS4FC(float, DAT_005bee44)
#define DAT_005bee54 NFS4FD(float, DAT_005bee54)
#define DAT_005bee58 NFS4FC(float, DAT_005bee58)
#define g_cam_tab_menu NFS4FC(int, g_cam_tab_menu)
#define g_cam_tab_auto NFS4FC(int, g_cam_tab_auto)
#define g_autologon_b NFS4FC(int, g_autologon_b)
#define DAT_005beee0 NFS4FC(char, DAT_005beee0)
#define DAT_005bef04 NFS4FC(char, DAT_005bef04)
#define npsq_handlers NFS4FC(char, npsq_handlers)
#define g_mode_cur NFS4FD(int, g_mode_cur)
#define DAT_005bef98 NFS4FD(int, DAT_005bef98)
#define DAT_005bef9c NFS4FD(int, DAT_005bef9c)
#define DAT_005befa0 NFS4FD(int, DAT_005befa0)
#define g_vmem NFS4FD(int, g_vmem)
#define DAT_005befa8 NFS4FC(float, DAT_005befa8)
#define DAT_005bf128 NFS4FC(float, DAT_005bf128)
#define DAT_005bf168 NFS4FC(char, DAT_005bf168)
#define DAT_005bf1e8 NFS4FC(char, DAT_005bf1e8)
#define g_idle_count NFS4FD(int, g_idle_count)
#define g_no_send NFS4FD(int, g_no_send)
#define g_flag_5bf270 NFS4FD(int, g_flag_5bf270)
#define g_prop_defs NFS4FC(char, g_prop_defs)
#define DAT_005bf2ac NFS4FD(unsigned int, DAT_005bf2ac)
#define DAT_005bf2b0 NFS4FD(int, DAT_005bf2b0)
#define DAT_005bf2b4 NFS4FD(int, DAT_005bf2b4)
#define DAT_005bf2b8 NFS4FC(char *, DAT_005bf2b8)
#define g_stream_names NFS4FC(char *, g_stream_names)
#define g_up_vec NFS4FC(float, g_up_vec)
#define DAT_005bf300 NFS4FC(float, DAT_005bf300)
#define DAT_005bf310 NFS4FC(char, DAT_005bf310)
#define DAT_005bf4c0 NFS4FC(char, DAT_005bf4c0)
#define DAT_005bf4c4 NFS4FC(int, DAT_005bf4c4)
#define DAT_005bf700 NFS4FC(char, DAT_005bf700)
#define DAT_005bf750 NFS4FD(unsigned char, DAT_005bf750)
#define DAT_005bf751 NFS4FD(unsigned char, DAT_005bf751)
#define DAT_005bf752 NFS4FD(unsigned char, DAT_005bf752)
#define DAT_005bf753 NFS4FD(unsigned char, DAT_005bf753)
#define DAT_005bf754 NFS4FD(unsigned char, DAT_005bf754)
#define DAT_005bf755 NFS4FD(unsigned char, DAT_005bf755)
#define DAT_005bf756 NFS4FD(unsigned char, DAT_005bf756)
#define DAT_005bf757 NFS4FC(unsigned char, DAT_005bf757)
#define DAT_005bf790 NFS4FC(char, DAT_005bf790)
#define DAT_005bf820 NFS4FC(char, DAT_005bf820)
#define DAT_005bfa28 NFS4FD(unsigned char, DAT_005bfa28)
#define DAT_005bfa29 NFS4FD(unsigned char, DAT_005bfa29)
#define DAT_005bfa2a NFS4FD(unsigned char, DAT_005bfa2a)
#define DAT_005bfa2b NFS4FC(unsigned char, DAT_005bfa2b)
#define DAT_005bfb80 NFS4FC(char, DAT_005bfb80)
#define g_sep1 NFS4FC(unsigned char, g_sep1)
#define g_sep2 NFS4FC(unsigned char, g_sep2)
#define g_surface_restitution NFS4FC(float, g_surface_restitution)
#define DAT_005bfce0 NFS4FC(float, DAT_005bfce0)
#define DAT_005bfe00 NFS4FC(int, DAT_005bfe00)
#define DAT_005bfe0c NFS4FC(int, DAT_005bfe0c)
#define DAT_005c0820 NFS4FC(float, DAT_005c0820)
#define g_grip_table NFS4FC(float, g_grip_table)
#define g_font_color NFS4FD(unsigned int, g_font_color)
#define DAT_005c09a4 NFS4FD(int, DAT_005c09a4)
#define DAT_005c09a8 NFS4FC(char *, DAT_005c09a8)
#define DAT_005c2e94 NFS4FC(char *, DAT_005c2e94)
#define g_tex_palette NFS4FD(void *, g_tex_palette)
#define g_clut_ptr NFS4FD(unsigned char *, g_clut_ptr)
#define g_draw_f_a NFS4FD(float, g_draw_f_a)
#define g_draw_f_b NFS4FD(float, g_draw_f_b)
#define g_thrashed_quad_verts NFS4FC(char, g_thrashed_quad_verts)
#define DAT_005c2f3c NFS4FC(char, DAT_005c2f3c)
#define DAT_005c2fbc NFS4FC(char, DAT_005c2fbc)
#define DAT_005c3244 NFS4FD(unsigned char, DAT_005c3244)
#define DAT_005c3245 NFS4FD(unsigned char, DAT_005c3245)
#define DAT_005c3246 NFS4FD(unsigned char, DAT_005c3246)
#define DAT_005c3247 NFS4FC(unsigned char, DAT_005c3247)
#define g_emitter_slots NFS4FD(int, g_emitter_slots)
#define cl_tab_enabled NFS4FC(unsigned short, cl_tab_enabled)
#define cl_coltab NFS4FC(int, cl_coltab)
#define DAT_005c34a0 NFS4FC(char, DAT_005c34a0)
#define DAT_005c3568 NFS4FC(char, DAT_005c3568)
#define g_movie_names NFS4FC(char *, g_movie_names)
#define g_wall_movie_tbl NFS4FC(int, g_wall_movie_tbl)
#define g_wall_panel_idx NFS4FD(int, g_wall_panel_idx)
#define DAT_005c375c NFS4FD(int, DAT_005c375c)
#define DAT_005c3760 NFS4FD(float, DAT_005c3760)
#define DAT_005c3764 NFS4FD(float, DAT_005c3764)
#define DAT_005c3768 NFS4FD(unsigned int, DAT_005c3768)
#define DAT_005c376c NFS4FD(float, DAT_005c376c)
#define DAT_005c3770 NFS4FC(unsigned int, DAT_005c3770)
#define DAT_005c3780 NFS4FD(float, DAT_005c3780)
#define DAT_005c3784 NFS4FD(float, DAT_005c3784)
#define DAT_005c3788 NFS4FD(unsigned int, DAT_005c3788)
#define DAT_005c378c NFS4FD(float, DAT_005c378c)
#define DAT_005c3790 NFS4FC(unsigned int, DAT_005c3790)
#define DAT_005c37a0 NFS4FD(float, DAT_005c37a0)
#define DAT_005c37a4 NFS4FD(float, DAT_005c37a4)
#define DAT_005c37a8 NFS4FD(unsigned int, DAT_005c37a8)
#define DAT_005c37ac NFS4FD(float, DAT_005c37ac)
#define DAT_005c37b0 NFS4FC(unsigned int, DAT_005c37b0)
#define DAT_005c37c0 NFS4FD(float, DAT_005c37c0)
#define DAT_005c37c4 NFS4FD(float, DAT_005c37c4)
#define DAT_005c37c8 NFS4FD(unsigned int, DAT_005c37c8)
#define DAT_005c37cc NFS4FD(float, DAT_005c37cc)
#define DAT_005c37d0 NFS4FC(unsigned int, DAT_005c37d0)
#define g_wall_layout NFS4FC(short, g_wall_layout)
#define g_wall_rows NFS4FD(int, g_wall_rows)
#define g_wall_height NFS4FD(int, g_wall_height)
#define g_wall_fade_on NFS4FD(int, g_wall_fade_on)
#define g_wall_mode NFS4FC(int, g_wall_mode)
#define g_cam_loaded1 NFS4FD(int, g_cam_loaded1)
#define g_cam_loaded2 NFS4FD(int, g_cam_loaded2)
#define g_cam_loaded3 NFS4FD(int, g_cam_loaded3)
#define g_cam_loaded4 NFS4FD(int, g_cam_loaded4)
#define DAT_005c3814 NFS4FD(int, DAT_005c3814)
#define DAT_005c3818 NFS4FC(float, DAT_005c3818)
#define DAT_005c3824 NFS4FD(float, DAT_005c3824)
#define DAT_005c3828 NFS4FC(float, DAT_005c3828)
#define DAT_005c3830 NFS4FC(float, DAT_005c3830)
#define DAT_005c383c NFS4FC(float, DAT_005c383c)
#define g_heap_block NFS4FC(void *, g_heap_block)
#define g_vid_state NFS4FD(int, g_vid_state)
#define DAT_005c390c NFS4FD(int, DAT_005c390c)
#define DAT_005c3910 NFS4FC(char, DAT_005c3910)
#define DAT_005c3914 NFS4FC(char, DAT_005c3914)
#define DAT_005c3918 NFS4FC(char, DAT_005c3918)
#define g_disp_w NFS4FD(int, g_disp_w)
#define g_disp_h NFS4FD(int, g_disp_h)
#define g_default_bpp NFS4FD(int, g_default_bpp)
#define g_config NFS4FD(unsigned int, g_config)
#define g_num_pages NFS4FD(int, g_num_pages)
#define DAT_005c393c NFS4FD(int, DAT_005c393c)
#define g_clip_x NFS4FD(int, g_clip_x)
#define g_clip_y NFS4FD(int, g_clip_y)
#define g_view_w NFS4FD(int, g_view_w)
#define g_view_h NFS4FD(int, g_view_h)
#define g_fpu_flag NFS4FD(int, g_fpu_flag)
#define g_cpu_family6 NFS4FD(int, g_cpu_family6)
#define g_mmx_flag NFS4FD(int, g_mmx_flag)
#define g_cpu_3dnow NFS4FD(int, g_cpu_3dnow)
#define g_cpu_tsc NFS4FD(int, g_cpu_tsc)
#define g_cpu_cmov NFS4FD(int, g_cpu_cmov)
#define g_cpu_is_intel NFS4FD(int, g_cpu_is_intel)
#define g_cpu_is_cyrix NFS4FD(int, g_cpu_is_cyrix)
#define g_cpu_is_amd NFS4FC(int, g_cpu_is_amd)
#define g_timer_rate_hz NFS4FC(int, g_timer_rate_hz)
#define g_page_surf NFS4FD(unsigned int *, g_page_surf)
#define g_commit_count NFS4FD(int, g_commit_count)
#define DAT_005c398c NFS4FD(int, DAT_005c398c)
#define DAT_005c3990 NFS4FD(int, DAT_005c3990)
#define g_dummy_surf NFS4FD(unsigned int *, g_dummy_surf)
#define g_heap_default_flags NFS4FD(unsigned int, g_heap_default_flags)
#define g_last_read_size NFS4FD(unsigned int, g_last_read_size)
#define g_dbg_output NFS4FD(int, g_dbg_output)
#define g_alloc_fail_cnt NFS4FC(int, g_alloc_fail_cnt)
#define g_loc_info NFS4FD(int, g_loc_info)
#define g_quiet_flag NFS4FD(unsigned int, g_quiet_flag)
#define g_thrash_is_fx NFS4FD(int, g_thrash_is_fx)
#define g_abort_filter NFS4FC(char, g_abort_filter)
#define g_abort_cb2 NFS4FD(void *, g_abort_cb2)
#define g_abort_cb3 NFS4FD(int, g_abort_cb3)
#define g_abort_cb1 NFS4FD(unsigned int, g_abort_cb1)
#define g_proj_half_w NFS4FD(int, g_proj_half_w)
#define g_proj_half_h NFS4FD(int, g_proj_half_h)
#define g_proj_org_x NFS4FD(int, g_proj_org_x)
#define g_proj_org_y NFS4FD(int, g_proj_org_y)
#define DAT_005c39d8 NFS4FD(int, DAT_005c39d8)
#define DAT_005c39dc NFS4FD(int, DAT_005c39dc)
#define g_proj_scale_x NFS4FD(int, g_proj_scale_x)
#define g_proj_scale_y NFS4FD(int, g_proj_scale_y)
#define DAT_005c39e8 NFS4FC(unsigned char, DAT_005c39e8)
#define g_proj_hfov NFS4FD(int, g_proj_hfov)
#define g_proj_vfov NFS4FD(int, g_proj_vfov)
#define g_proj_aspect NFS4FC(int, g_proj_aspect)
#define g_serial_flag NFS4FD(int, g_serial_flag)
#define g_mouse_cb0 NFS4FD(void *, g_mouse_cb0)
#define g_mouse_cb1 NFS4FD(void *, g_mouse_cb1)
#define g_mouse_cb2 NFS4FD(void *, g_mouse_cb2)
#define g_mouse_cb3 NFS4FD(void *, g_mouse_cb3)
#define g_mouse_cb NFS4FC(int, g_mouse_cb)
#define g_thread_create_cs NFS4FD(void *, g_thread_create_cs)
#define g_zero_vec NFS4FD(float, g_zero_vec)
#define DAT_005c3a34 NFS4FD(float, DAT_005c3a34)
#define DAT_005c3a38 NFS4FD(float, DAT_005c3a38)
#define g_identity3 NFS4FC(float, g_identity3)
#define DAT_005c3a68 NFS4FC(unsigned int, DAT_005c3a68)
#define g_late_ticks NFS4FD(int, g_late_ticks)
#define g_timer_pause_count NFS4FD(int, g_timer_pause_count)
#define g_cpu_vendor NFS4FC(char, g_cpu_vendor)
#define g_cpu_family NFS4FD(int, g_cpu_family)
#define g_cpu_model NFS4FD(int, g_cpu_model)
#define g_cpu_stepping NFS4FD(int, g_cpu_stepping)
#define g_audio_quality NFS4FC(int, g_audio_quality)
#define g_reg_busy NFS4FD(int, g_reg_busy)
#define DAT_005c3ab8 NFS4FC(int, DAT_005c3ab8)
#define g_find_handle NFS4FC(void *, g_find_handle)
#define DAT_005c3ac4 NFS4FD(char *, DAT_005c3ac4)
#define g_esc_exits NFS4FD(int, g_esc_exits)
#define g_caps_lock NFS4FD(int, g_caps_lock)
#define g_key_state NFS4FD(unsigned char, g_key_state)
#define g_key_abort NFS4FC(unsigned char, g_key_abort)
#define DAT_005c3ae9 NFS4FC(unsigned char, DAT_005c3ae9)
#define g_ctrl NFS4FC(unsigned char, g_ctrl)
#define DAT_005c3af2 NFS4FC(unsigned char, DAT_005c3af2)
#define g_shift_l NFS4FC(unsigned char, g_shift_l)
#define DAT_005c3b06 NFS4FD(unsigned char, DAT_005c3b06)
#define g_key_flag NFS4FD(unsigned char, g_key_flag)
#define DAT_005c3b08 NFS4FC(unsigned char, DAT_005c3b08)
#define DAT_005c3b50 NFS4FC(unsigned char, DAT_005c3b50)
#define DAT_005c3bab NFS4FC(unsigned char, DAT_005c3bab)
#define DAT_005c3c06 NFS4FC(unsigned char, DAT_005c3c06)
#define DAT_005c3c61 NFS4FC(unsigned char, DAT_005c3c61)
#define DAT_005c3cbc NFS4FC(unsigned char, DAT_005c3cbc)
#define g_thrash_dll NFS4FD(int, g_thrash_dll)
#define g_thrash_slot NFS4FD(int, g_thrash_slot)
#define DAT_005c3d20 NFS4FC(unsigned int, DAT_005c3d20)
#define g_ctype_tbl NFS4FC(unsigned char, g_ctype_tbl)
#define DAT_005c4284 NFS4FC(char, DAT_005c4284)
#define DAT_005c4304 NFS4FD(void *, DAT_005c4304)
#define DAT_005c4308 NFS4FC(char, DAT_005c4308)
#define DAT_005c430c NFS4FD(int *, DAT_005c430c)
#define DAT_005c4310 NFS4FD(unsigned int, DAT_005c4310)
#define g_recip_done NFS4FC(int, g_recip_done)
#define g_msg_count NFS4FD(unsigned int, g_msg_count)
#define DAT_005c4320 NFS4FD(void *, DAT_005c4320)
#define g_quit_flag NFS4FD(int, g_quit_flag)
#define g_screensaver NFS4FD(int, g_screensaver)
#define g_lowpower NFS4FD(int, g_lowpower)
#define g_hook_handle NFS4FD(int, g_hook_handle)
#define g_hook_enabled NFS4FD(int, g_hook_enabled)
#define g_hook_filter NFS4FD(int, g_hook_filter)
#define g_hook_cb NFS4FC(char, g_hook_cb)
#define DAT_005c4340 NFS4FD(int, DAT_005c4340)
#define DAT_005c4344 NFS4FD(int, DAT_005c4344)
#define g_activate_cb NFS4FC(char, g_activate_cb)
#define DAT_005c434c NFS4FD(unsigned int, DAT_005c434c)
#define g_mouse_cs NFS4FC(void *, g_mouse_cs)
#define g_scan_remap NFS4FD(unsigned char *, g_scan_remap)
#define DAT_005c435c NFS4FC(char, DAT_005c435c)
#define g_mutex_name NFS4FD(int, g_mutex_name)
#define DAT_005c4364 NFS4FD(int, DAT_005c4364)
#define g_activated NFS4FD(int, g_activated)
#define DAT_005c436c NFS4FC(char, DAT_005c436c)
#define DAT_005c4374 NFS4FD(unsigned char, DAT_005c4374)
#define DAT_005c4375 NFS4FC(unsigned char, DAT_005c4375)
#define DAT_005c4378 NFS4FD(int, DAT_005c4378)
#define DAT_005c437c NFS4FD(int, DAT_005c437c)
#define DAT_005c4380 NFS4FD(int, DAT_005c4380)
#define DAT_005c4384 NFS4FD(int, DAT_005c4384)
#define DAT_005c4388 NFS4FD(int, DAT_005c4388)
#define g_blitter_idx NFS4FD(int, g_blitter_idx)
#define DAT_005c4420 NFS4FC(unsigned int *, DAT_005c4420)
#define DAT_005c4430 NFS4FC(unsigned int, DAT_005c4430)
#define g_blit_hook NFS4FC(unsigned int, g_blit_hook)
#define g_blit_key NFS4FD(unsigned int, g_blit_key)
#define g_poll_cb NFS4FC(char, g_poll_cb)
#define g_deadline NFS4FD(int, g_deadline)
#define DAT_005c445c NFS4FD(int, DAT_005c445c)
#define g_sfont_index_count NFS4FD(int, g_sfont_index_count)
#define g_sfont_index_table NFS4FD(int *, g_sfont_index_table)
#define g_sfont_batch_flag NFS4FD(int, g_sfont_batch_flag)
#define g_sfont_bound_texture NFS4FD(int, g_sfont_bound_texture)
#define g_vidwnd_main NFS4FD(unsigned int, g_vidwnd_main)
#define DAT_005c4474 NFS4FD(int, DAT_005c4474)
#define g_clip_y_org NFS4FC(short, g_clip_y_org)
#define g_clip_left NFS4FD(int, g_clip_left)
#define g_clip_top NFS4FD(int, g_clip_top)
#define g_clip_right NFS4FD(int, g_clip_right)
#define g_clip_bottom NFS4FD(int, g_clip_bottom)
#define g_surface_bpp NFS4FD(unsigned char, g_surface_bpp)
#define g_surface_flags NFS4FD(unsigned char, g_surface_flags)
#define g_fd_nofast NFS4FC(unsigned char, g_fd_nofast)
#define g_fb_base NFS4FC(int, g_fb_base)
#define g_fd_pitch NFS4FD(int, g_fd_pitch)
#define g_fd_rowtab NFS4FD(int *, g_fd_rowtab)
#define g_fd_coltab NFS4FD(int *, g_fd_coltab)
#define DAT_005c44a4 NFS4FD(int, DAT_005c44a4)
#define g_vidwnd_static_a NFS4FD(unsigned int, g_vidwnd_static_a)
#define DAT_005c44ac NFS4FD(int, DAT_005c44ac)
#define DAT_005c44b0 NFS4FC(int, DAT_005c44b0)
#define DAT_005c44c4 NFS4FD(unsigned char, DAT_005c44c4)
#define DAT_005c44c5 NFS4FC(unsigned char, DAT_005c44c5)
#define DAT_005c44d4 NFS4FD(int *, DAT_005c44d4)
#define DAT_005c44d8 NFS4FC(int *, DAT_005c44d8)
#define g_vidwnd_static_b NFS4FC(unsigned int, g_vidwnd_static_b)
#define g_tbl_a NFS4FD(int *, g_tbl_a)
#define g_tbl_b NFS4FC(int *, g_tbl_b)
#define g_async_next_id NFS4FD(int, g_async_next_id)
#define g_font_obj NFS4FD(int *, g_font_obj)
#define g_cs_pool_count NFS4FD(unsigned int, g_cs_pool_count)
#define g_cs_free_list NFS4FD(char *, g_cs_free_list)
#define g_invmap NFS4FD(unsigned char *, g_invmap)
#define g_used_flags NFS4FC(unsigned char, g_used_flags)
#define DAT_005c4858 NFS4FC(char, DAT_005c4858)
#define g_timer_quit NFS4FD(int, g_timer_quit)
#define g_event NFS4FD(void *, g_event)
#define DAT_005c4884 NFS4FC(unsigned int, DAT_005c4884)
#define DAT_005c4e74 NFS4FC(unsigned int, DAT_005c4e74)
#define g_mad_quant NFS4FC(int, g_mad_quant)
#define g_sess_member_tmo NFS4FD(int, g_sess_member_tmo)
#define g_sess_keepalive NFS4FD(int, g_sess_keepalive)
#define g_nt_timeout NFS4FC(int, g_nt_timeout)
#define g_ntrans_provider_count NFS4FD(int, g_ntrans_provider_count)
#define g_nt_init NFS4FC(int, g_nt_init)
#define g_net_timeout NFS4FD(int, g_net_timeout)
#define g_nc_init NFS4FD(int, g_nc_init)
#define g_nc_pollref NFS4FD(int, g_nc_pollref)
#define g_nc_regcs NFS4FD(void *, g_nc_regcs)
#define g_nc_nreg NFS4FD(int, g_nc_nreg)
#define DAT_005c57a4 NFS4FC(char, DAT_005c57a4)
#define g_nc_scale NFS4FC(unsigned short, g_nc_scale)
#define DAT_005c57c4 NFS4FD(char *, DAT_005c57c4)
#define DAT_005c57e0 NFS4FD(void *, DAT_005c57e0)
#define DAT_005c57e4 NFS4FC(void *, DAT_005c57e4)
#define g_ptr_queue_send NFS4FC(char, g_ptr_queue_send)
#define DAT_005c5824 NFS4FD(int, DAT_005c5824)
#define g_wsa_refs NFS4FD(int, g_wsa_refs)
#define DAT_005c582c NFS4FC(char, DAT_005c582c)
#define DAT_005c5844 NFS4FC(char, DAT_005c5844)
#define DAT_005c5890 NFS4FD(char *, DAT_005c5890)
#define DAT_005c5894 NFS4FC(char, DAT_005c5894)
#define g_tcp_result NFS4FD(int, g_tcp_result)
#define g_tcp_registered NFS4FC(int, g_tcp_registered)
#define g_vid_counter NFS4FD(int, g_vid_counter)
#define g_lock_flag NFS4FD(int, g_lock_flag)
#define g_mode2_handler NFS4FC(char, g_mode2_handler)
#define g_exit_if_running NFS4FD(int, g_exit_if_running)
#define g_th_curtex NFS4FD(int *, g_th_curtex)
#define g_th_fmtcode NFS4FC(int, g_th_fmtcode)
#define g_th_fmtbits NFS4FC(int, g_th_fmtbits)
#define g_th_vramtab NFS4FC(int, g_th_vramtab)
#define g_th_textab NFS4FD(int, g_th_textab)
#define DAT_005c59f4 NFS4FC(void *, DAT_005c59f4)
#define DAT_005c5a18 NFS4FD(int, DAT_005c5a18)
#define DAT_005c5a1c NFS4FD(int, DAT_005c5a1c)
#define g_req_status NFS4FD(int, g_req_status)
#define g_req_error NFS4FD(char *, g_req_error)
#define DAT_005c5a28 NFS4FC(char, DAT_005c5a28)
#define g_state_init NFS4FD(int, g_state_init)
#define DAT_005c5d2c NFS4FC(char, DAT_005c5d2c)
#define g_aio_quit NFS4FD(int, g_aio_quit)
#define g_tail_size NFS4FD(int, g_tail_size)
#define g_strict NFS4FD(int, g_strict)
#define g_sqrt_mul NFS4FC(unsigned int, g_sqrt_mul)
#define g_sqrt_add NFS4FC(unsigned int, g_sqrt_add)
#define DAT_005c5ec0 NFS4FC(char, DAT_005c5ec0)
#define g_sel_dev NFS4FD(int, g_sel_dev)
#define g_conn_event NFS4FC(char, g_conn_event)
#define g_rx_callback NFS4FC(char, g_rx_callback)
#define DAT_005c5ed8 NFS4FC(char, DAT_005c5ed8)
#define g_serial_ops_table NFS4FC(char, g_serial_ops_table)
#define g_span_hook_ok NFS4FD(int, g_span_hook_ok)
#define DAT_005c5f1c NFS4FC(char, DAT_005c5f1c)
#define g_span_hook NFS4FC(unsigned int, g_span_hook)
#define g_yuv_counter NFS4FD(int, g_yuv_counter)
#define g_yuv_prev NFS4FC(unsigned int, g_yuv_prev)
#define DAT_005c5f50 NFS4FC(char, DAT_005c5f50)
#define DAT_005c5f54 NFS4FC(char, DAT_005c5f54)
#define DAT_005c5f9c NFS4FC(char, DAT_005c5f9c)
#define DAT_005c5fd0 NFS4FC(char, DAT_005c5fd0)
#define DAT_005c5fd8 NFS4FC(char, DAT_005c5fd8)
#define DAT_005c61c8 NFS4FC(char, DAT_005c61c8)
#define DAT_005c61f8 NFS4FC(char, DAT_005c61f8)
#define DAT_005c61fc NFS4FC(char, DAT_005c61fc)
#define g_voice_generation NFS4FC(unsigned char, g_voice_generation)
#define g_callback_done NFS4FC(int, g_callback_done)
#define g_callback_event NFS4FC(char, g_callback_event)
#define g_load_hook NFS4FD(unsigned int, g_load_hook)
#define g_voice_serial NFS4FC(int, g_voice_serial)
#define DAT_005c6220 NFS4FC(char, DAT_005c6220)
#define DAT_005c6224 NFS4FC(char, DAT_005c6224)
#define DAT_005c6228 NFS4FC(char, DAT_005c6228)
#define DAT_005c622c NFS4FC(char, DAT_005c622c)
#define DAT_005c6230 NFS4FC(char, DAT_005c6230)
#define DAT_005c6234 NFS4FC(char, DAT_005c6234)
#define g_fio_cs NFS4FD(void *, g_fio_cs)
#define g_fio_nslots NFS4FD(int, g_fio_nslots)
#define g_fio_tab NFS4FC(char, g_fio_tab)
#define DAT_005c6248 NFS4FC(unsigned char, DAT_005c6248)
#define g_ratio_frac_up NFS4FC(unsigned char, g_ratio_frac_up)
#define g_ratio_frac_down NFS4FC(unsigned char, g_ratio_frac_down)
#define g_mixer_mono_vol_scale NFS4FD(float, g_mixer_mono_vol_scale)
#define g_atan_tbl NFS4FC(int, g_atan_tbl)
#define g_hook_shutdown NFS4FD(unsigned int, g_hook_shutdown)
#define g_hook_set_mode NFS4FD(unsigned int, g_hook_set_mode)
#define g_hook_update NFS4FD(unsigned int, g_hook_update)
#define g_hook_5c6868 NFS4FD(unsigned int, g_hook_5c6868)
#define g_hook_5c686c NFS4FC(unsigned int, g_hook_5c686c)
#define g_sin_tbl NFS4FC(int, g_sin_tbl)
#define g_rowtbl_pool_size NFS4FD(int, g_rowtbl_pool_size)
#define g_rowtbl_pool NFS4FD(int *, g_rowtbl_pool)
#define g_bpp_tbl NFS4FC(unsigned char, g_bpp_tbl)
#define DAT_005c6d80 NFS4FC(int, DAT_005c6d80)
#define DAT_005c6d88 NFS4FD(unsigned char *, DAT_005c6d88)
#define g_conv_tbl_alpha NFS4FC(void *, g_conv_tbl_alpha)
#define g_conv_tbl_plain NFS4FC(void *, g_conv_tbl_plain)
#define g_compat_tbl NFS4FC(unsigned char, g_compat_tbl)
#define DAT_005c70a0 NFS4FC(char, DAT_005c70a0)
#define g_fd_mode NFS4FD(int, g_fd_mode)
#define g_fd_flag NFS4FC(int, g_fd_flag)
#define DAT_005c70c4 NFS4FC(int, DAT_005c70c4)
#define g_fd_color NFS4FC(unsigned int, g_fd_color)
#define g_fd_pal16 NFS4FC(unsigned int, g_fd_pal16)
#define g_fd_ramp NFS4FD(unsigned int *, g_fd_ramp)
#define g_fd_rampsize NFS4FD(int, g_fd_rampsize)
#define g_fd_blitfn NFS4FD(unsigned int, g_fd_blitfn)
#define g_fd_clr1 NFS4FD(int, g_fd_clr1)
#define g_fd_clr2 NFS4FC(int, g_fd_clr2)
#define g_fd_havepal NFS4FC(int, g_fd_havepal)
#define g_page_size NFS4FC(int, g_page_size)
#define g_mad_dststride NFS4FD(int, g_mad_dststride)
#define g_mad_dst NFS4FD(int *, g_mad_dst)
#define g_mad_t68 NFS4FD(unsigned int, g_mad_t68)
#define g_mad_t6c NFS4FD(unsigned int, g_mad_t6c)
#define g_mad_t70 NFS4FD(unsigned int, g_mad_t70)
#define g_mad_t74 NFS4FD(unsigned int, g_mad_t74)
#define g_idct_mul NFS4FD(int, g_idct_mul)
#define g_idct_c1 NFS4FD(float, g_idct_c1)
#define g_idct_c2 NFS4FD(float, g_idct_c2)
#define g_idct_c3 NFS4FD(float, g_idct_c3)
#define g_idct_magic NFS4FD(float, g_idct_magic)
#define g_idct_tmp NFS4FC(int, g_idct_tmp)
#define g_idct_coef NFS4FC(int, g_idct_coef)
#define g_mad_scale NFS4FC(int, g_mad_scale)
#define g_mad_zigzag NFS4FC(int, g_mad_zigzag)
#define g_sess_seq NFS4FD(unsigned int, g_sess_seq)
#define g_sess_deadline NFS4FD(int, g_sess_deadline)
#define g_sess_refs NFS4FD(int, g_sess_refs)
#define DAT_005c7644 NFS4FC(char, DAT_005c7644)
#define p_RasEnumConnectionsA NFS4FD(p_RasEnumConnectionsA_t, p_RasEnumConnectionsA)
#define p_RasGetProjectionInfoA NFS4FD(p_RasGetProjectionInfoA_t, p_RasGetProjectionInfoA)
#define DAT_005c7698 NFS4FD(void *, DAT_005c7698)
#define crc16_table NFS4FC(unsigned short, crc16_table)
#define g_poll_ticks NFS4FD(int, g_poll_ticks)
#define g_cmd_attn NFS4FD(char *, g_cmd_attn)
#define DAT_005c78a8 NFS4FC(char, DAT_005c78a8)
#define g_echo_match NFS4FD(char *, g_echo_match)
#define g_last_msg NFS4FD(char *, g_last_msg)
#define g_result_count NFS4FD(int, g_result_count)
#define g_result_alt_used NFS4FD(int, g_result_alt_used)
#define g_port_count NFS4FD(int, g_port_count)
#define g_wake_event NFS4FD(void *, g_wake_event)
#define g_serial_cs NFS4FD(void *, g_serial_cs)
#define g_baud_tbl NFS4FC(int, g_baud_tbl)
#define DAT_005c79f4 NFS4FD(int, DAT_005c79f4)
#define g_serial_prov_a NFS4FC(char, g_serial_prov_a)
#define DAT_005c7a10 NFS4FD(int, DAT_005c7a10)
#define g_serial_prov_b NFS4FC(char, g_serial_prov_b)
#define DAT_005c7ae8 NFS4FC(unsigned short, DAT_005c7ae8)
#define DAT_005c7af0 NFS4FC(char, DAT_005c7af0)
#define g_mix_f32_vol_scale NFS4FC(float, g_mix_f32_vol_scale)
#define g_mix_nn32_last NFS4FC(unsigned int, g_mix_nn32_last)
#define g_mix_nn64_esp_save NFS4FD(unsigned int, g_mix_nn64_esp_save)
#define g_mix_nn64_last_a NFS4FD(unsigned int, g_mix_nn64_last_a)
#define g_mix_nn64_last_b NFS4FC(unsigned int, g_mix_nn64_last_b)
#define DAT_005c7b30 NFS4FC(char, DAT_005c7b30)
#define DAT_005c7b40 NFS4FC(char, DAT_005c7b40)
#define g_adpcm_coef_a NFS4FC(int, g_adpcm_coef_a)
#define g_adpcm_coef_b NFS4FC(int, g_adpcm_coef_b)
#define DAT_005c7b74 NFS4FC(char, DAT_005c7b74)
#define DAT_005c7b7c NFS4FC(char, DAT_005c7b7c)
#define g_dl_gain NFS4FD(float, g_dl_gain)
#define DAT_005c7b84 NFS4FC(char, DAT_005c7b84)
#define DAT_005c7b8c NFS4FC(char, DAT_005c7b8c)
#define g_dl_gain_inv NFS4FD(float, g_dl_gain_inv)
#define DAT_005c7b94 NFS4FC(char, DAT_005c7b94)
#define DAT_005c7b9c NFS4FC(char, DAT_005c7b9c)
#define DAT_005c7ba0 NFS4FC(char, DAT_005c7ba0)
#define DAT_005c7ba4 NFS4FC(char, DAT_005c7ba4)
#define DAT_005c7ba8 NFS4FC(char, DAT_005c7ba8)
#define DAT_005c7bac NFS4FC(char, DAT_005c7bac)
#define g_pal_idx_tbl NFS4FC(unsigned char, g_pal_idx_tbl)
#define DAT_005c8e54 NFS4FD(unsigned int, DAT_005c8e54)
#define DAT_005c8e58 NFS4FC(char, DAT_005c8e58)
#define g_thrash_running NFS4FD(unsigned char, g_thrash_running)
#define g_exit_registered NFS4FC(unsigned char, g_exit_registered)
#define g_locked_surf NFS4FD(unsigned int *, g_locked_surf)
#define DAT_005c8e80 NFS4FC(char, DAT_005c8e80)
#define DAT_005c8e84 NFS4FC(char, DAT_005c8e84)
#define DAT_005c8ef8 NFS4FC(char, DAT_005c8ef8)
#define g_rs_f32s_one NFS4FD(float, g_rs_f32s_one)
#define g_rs_f32s_frac_scale NFS4FD(float, g_rs_f32s_frac_scale)
#define g_rs_f32s_frac NFS4FC(unsigned int, g_rs_f32s_frac)
#define DAT_005c8f0a NFS4FC(char, DAT_005c8f0a)
#define g_rs_f32m_one NFS4FD(float, g_rs_f32m_one)
#define g_rs_f32m_frac_scale NFS4FD(float, g_rs_f32m_frac_scale)
#define g_rs_f32m_frac NFS4FC(unsigned int, g_rs_f32m_frac)
#define DAT_005c8f1a NFS4FC(char, DAT_005c8f1a)
#define g_adpcm_refill NFS4FC(char, g_adpcm_refill)
#define g_bit_mask NFS4FC(unsigned int, g_bit_mask)
#define g_coef_tbl_a NFS4FC(float, g_coef_tbl_a)
#define g_coef_tbl_b NFS4FC(float, g_coef_tbl_b)
#define g_code_next NFS4FC(unsigned char, g_code_next)
#define g_code_row NFS4FC(int, g_code_row)
#define DAT_005c95b0 NFS4FC(char, DAT_005c95b0)
#define DAT_005c95c0 NFS4FC(char, DAT_005c95c0)
#define DAT_005c9690 NFS4FC(char, DAT_005c9690)
#define DAT_005c96a0 NFS4FC(char, DAT_005c96a0)
#define DAT_005c96e0 NFS4FC(char, DAT_005c96e0)
#define s_tapi32_dll NFS4FC(char, s_tapi32_dll)
#define DAT_005c974c NFS4FC(char, DAT_005c974c)
#define s_tapi_lineAnswer NFS4FC(char, s_tapi_lineAnswer)
#define DAT_005c97c4 NFS4FC(char, DAT_005c97c4)
#define s_tapi_lineClose NFS4FC(char, s_tapi_lineClose)
#define s_tapi_lineDeallocateCall NFS4FC(char, s_tapi_lineDeallocateCall)
#define s_tapi_lineDrop NFS4FC(char, s_tapi_lineDrop)
#define s_tapi_lineGetDevCaps NFS4FC(char, s_tapi_lineGetDevCaps)
#define s_tapi_lineGetDevConfig NFS4FC(char, s_tapi_lineGetDevConfig)
#define s_tapi_lineGetID NFS4FC(char, s_tapi_lineGetID)
#define s_tapi_lineGetLineDevStatus NFS4FC(char, s_tapi_lineGetLineDevStatus)
#define s_tapi_lineInitialize NFS4FC(char, s_tapi_lineInitialize)
#define DAT_005c9e8c NFS4FC(char, DAT_005c9e8c)
#define s_tapi_lineMakeCall NFS4FC(char, s_tapi_lineMakeCall)
#define s_tapi_lineNegotiateAPIVersion NFS4FC(char, s_tapi_lineNegotiateAPIVersion)
#define s_tapi_lineOpen NFS4FC(char, s_tapi_lineOpen)
#define s_tapi_lineSetDevConfig NFS4FC(char, s_tapi_lineSetDevConfig)
#define DAT_005ca224 NFS4FC(char, DAT_005ca224)
#define s_tapi_lineSetStatusMessages NFS4FC(char, s_tapi_lineSetStatusMessages)
#define s_tapi_lineShutdown NFS4FC(char, s_tapi_lineShutdown)
#define s_tapi_lineTranslateAddress NFS4FC(char, s_tapi_lineTranslateAddress)
#define DAT_005ca890 NFS4FC(char, DAT_005ca890)
#define DAT_005ca8a0 NFS4FC(char, DAT_005ca8a0)
#define DAT_005ca8c0 NFS4FC(char, DAT_005ca8c0)
#define DAT_005ca8ca NFS4FC(char, DAT_005ca8ca)
#define DAT_005ca8d4 NFS4FC(char, DAT_005ca8d4)
#define DAT_005ca8d8 NFS4FC(char, DAT_005ca8d8)
#define DAT_005ca8dc NFS4FC(char, DAT_005ca8dc)
#define DAT_005ca8e6 NFS4FC(char, DAT_005ca8e6)
#define DAT_005ca8f0 NFS4FC(char, DAT_005ca8f0)
#define DAT_005ca8fa NFS4FC(char, DAT_005ca8fa)
#define DAT_005ca904 NFS4FC(char, DAT_005ca904)
#define DAT_005ca90e NFS4FC(char, DAT_005ca90e)
#define DAT_005ca918 NFS4FC(char, DAT_005ca918)
#define DAT_005caa44 NFS4FC(char, DAT_005caa44)
#define g_tapi_module NFS4FC(int, g_tapi_module)
#define DAT_005cab4c NFS4FC(char, DAT_005cab4c)
#define g_tapi_pfn_lineAnswer NFS4FD(int, g_tapi_pfn_lineAnswer)
#define DAT_005cab68 NFS4FC(char, DAT_005cab68)
#define g_tapi_pfn_lineClose NFS4FC(int, g_tapi_pfn_lineClose)
#define g_tapi_pfn_lineDeallocateCall NFS4FC(int, g_tapi_pfn_lineDeallocateCall)
#define g_tapi_pfn_lineDrop NFS4FC(int, g_tapi_pfn_lineDrop)
#define g_tapi_pfn_lineGetDevCaps NFS4FC(int, g_tapi_pfn_lineGetDevCaps)
#define g_tapi_pfn_lineGetDevConfig NFS4FC(int, g_tapi_pfn_lineGetDevConfig)
#define g_tapi_pfn_lineGetID NFS4FC(int, g_tapi_pfn_lineGetID)
#define g_tapi_pfn_lineGetLineDevStatus NFS4FC(int, g_tapi_pfn_lineGetLineDevStatus)
#define g_tapi_pfn_lineInitialize NFS4FD(int, g_tapi_pfn_lineInitialize)
#define DAT_005cacd4 NFS4FC(char, DAT_005cacd4)
#define g_tapi_pfn_lineMakeCall NFS4FC(int, g_tapi_pfn_lineMakeCall)
#define g_tapi_pfn_lineNegotiateAPIVersion NFS4FC(int, g_tapi_pfn_lineNegotiateAPIVersion)
#define g_tapi_pfn_lineOpen NFS4FC(int, g_tapi_pfn_lineOpen)
#define g_tapi_pfn_lineSetDevConfig NFS4FD(int, g_tapi_pfn_lineSetDevConfig)
#define DAT_005cad90 NFS4FC(char, DAT_005cad90)
#define g_tapi_pfn_lineSetStatusMessages NFS4FC(int, g_tapi_pfn_lineSetStatusMessages)
#define g_tapi_pfn_lineShutdown NFS4FC(int, g_tapi_pfn_lineShutdown)
#define g_tapi_pfn_lineTranslateAddress NFS4FC(int, g_tapi_pfn_lineTranslateAddress)
#define DAT_005cb010 NFS4FC(char, DAT_005cb010)
#define g_fatal_file NFS4FD(void *, g_fatal_file)
#define DAT_005cb414 NFS4FD(unsigned int, DAT_005cb414)
#define DAT_005cb418 NFS4FD(unsigned int, DAT_005cb418)
#define DAT_005cb41c NFS4FD(int, DAT_005cb41c)
#define DAT_005cb420 NFS4FD(unsigned int, DAT_005cb420)
#define DAT_005cb424 NFS4FD(unsigned int, DAT_005cb424)
#define DAT_005cb428 NFS4FC(char, DAT_005cb428)
#define g_saved_orders NFS4FC(unsigned char, g_saved_orders)
#define g_prio_masks NFS4FC(unsigned int, g_prio_masks)
#define DAT_005cb588 NFS4FC(char, DAT_005cb588)
#define DAT_005cbc08 NFS4FD(unsigned int, DAT_005cbc08)
#define DAT_005cbc0c NFS4FC(float, DAT_005cbc0c)
#define DAT_005cbc14 NFS4FC(float, DAT_005cbc14)
#define DAT_005cbc30 NFS4FD(float, DAT_005cbc30)
#define DAT_005cbc34 NFS4FD(float, DAT_005cbc34)
#define DAT_005cbc38 NFS4FD(float, DAT_005cbc38)
#define DAT_005cbc3c NFS4FD(int, DAT_005cbc3c)
#define DAT_005cbc40 NFS4FD(int, DAT_005cbc40)
#define DAT_005cbc44 NFS4FC(char, DAT_005cbc44)
#define DAT_005cbc50 NFS4FD(float, DAT_005cbc50)
#define DAT_005cbc54 NFS4FD(float, DAT_005cbc54)
#define DAT_005cbc58 NFS4FD(float, DAT_005cbc58)
#define g_event_bit NFS4FC(unsigned int, g_event_bit)
#define DAT_005cbc94 NFS4FD(unsigned int, DAT_005cbc94)
#define DAT_005cbc98 NFS4FD(unsigned int, DAT_005cbc98)
#define DAT_005cbc9c NFS4FD(unsigned int, DAT_005cbc9c)
#define DAT_005cbca0 NFS4FD(unsigned int, DAT_005cbca0)
#define DAT_005cbca4 NFS4FD(unsigned int, DAT_005cbca4)
#define DAT_005cbca8 NFS4FC(unsigned int, DAT_005cbca8)
#define DAT_005cbcbc NFS4FC(unsigned int, DAT_005cbcbc)
#define DAT_005cbcc8 NFS4FD(unsigned int, DAT_005cbcc8)
#define DAT_005cbccc NFS4FC(unsigned int, DAT_005cbccc)
#define g_heli_event_bit NFS4FC(unsigned int, g_heli_event_bit)
#define g_racer_event_bit NFS4FC(unsigned int, g_racer_event_bit)
#define DAT_005cbd0c NFS4FC(unsigned int, DAT_005cbd0c)
#define DAT_005cbd14 NFS4FC(unsigned int, DAT_005cbd14)
#define DAT_005cbd1c NFS4FC(unsigned int, DAT_005cbd1c)
#define g_owners NFS4FC(char, g_owners)
#define g_ai_car_params NFS4FC(char, g_ai_car_params)
#define DAT_005cc590 NFS4FC(char, DAT_005cc590)
#define g_pool_a_nodes NFS4FC(char, g_pool_a_nodes)
#define g_pool_a_head NFS4FC(char, g_pool_a_head)
#define g_pool_b_nodes NFS4FC(char, g_pool_b_nodes)
#define g_pool_b_head NFS4FC(char, g_pool_b_head)
#define g_leader NFS4FD(Car *, g_leader)
#define DAT_005cca18 NFS4FD(int, DAT_005cca18)
#define DAT_005cca1c NFS4FD(float, DAT_005cca1c)
#define g_focus_cop NFS4FC(Car *, g_focus_cop)
#define g_focus_timer NFS4FC(int, g_focus_timer)
#define g_slot_pos0 NFS4FC(float, g_slot_pos0)
#define g_aicar_traffic_removed_count NFS4FD(int, g_aicar_traffic_removed_count)
#define ai_dt NFS4FD(float, ai_dt)
#define ai_substeps NFS4FD(int, ai_substeps)
#define DAT_005cca48 NFS4FC(char, DAT_005cca48)
#define DAT_005cca4c NFS4FD(float, DAT_005cca4c)
#define DAT_005cca50 NFS4FD(float, DAT_005cca50)
#define DAT_005cca54 NFS4FD(float, DAT_005cca54)
#define DAT_005cca58 NFS4FD(float, DAT_005cca58)
#define DAT_005cca5c NFS4FD(float, DAT_005cca5c)
#define DAT_005cca60 NFS4FD(float, DAT_005cca60)
#define DAT_005cca64 NFS4FD(float, DAT_005cca64)
#define DAT_005cca68 NFS4FD(float, DAT_005cca68)
#define DAT_005cca6c NFS4FD(float, DAT_005cca6c)
#define DAT_005cca70 NFS4FD(float, DAT_005cca70)
#define DAT_005cca74 NFS4FC(float, DAT_005cca74)
#define DAT_005cca7c NFS4FC(char, DAT_005cca7c)
#define DAT_005cca80 NFS4FC(char, DAT_005cca80)
#define DAT_005cca84 NFS4FC(char, DAT_005cca84)
#define DAT_005cca88 NFS4FC(char, DAT_005cca88)
#define DAT_005cca8c NFS4FC(char, DAT_005cca8c)
#define DAT_005cca90 NFS4FC(char, DAT_005cca90)
#define DAT_005cca94 NFS4FC(char, DAT_005cca94)
#define DAT_005cca9c NFS4FC(char, DAT_005cca9c)
#define DAT_005ccaa0 NFS4FC(char, DAT_005ccaa0)
#define DAT_005ccaa8 NFS4FD(float, DAT_005ccaa8)
#define DAT_005ccaac NFS4FD(float, DAT_005ccaac)
#define DAT_005ccab0 NFS4FD(float, DAT_005ccab0)
#define DAT_005ccab4 NFS4FD(float, DAT_005ccab4)
#define DAT_005ccab8 NFS4FD(float, DAT_005ccab8)
#define DAT_005ccabc NFS4FD(float, DAT_005ccabc)
#define DAT_005ccac0 NFS4FC(float, DAT_005ccac0)
#define DAT_005ccac8 NFS4FD(float, DAT_005ccac8)
#define DAT_005ccacc NFS4FC(float, DAT_005ccacc)
#define DAT_005ccad4 NFS4FD(float, DAT_005ccad4)
#define DAT_005ccad8 NFS4FD(float, DAT_005ccad8)
#define DAT_005ccadc NFS4FD(float, DAT_005ccadc)
#define DAT_005ccae0 NFS4FD(float, DAT_005ccae0)
#define DAT_005ccae4 NFS4FD(float, DAT_005ccae4)
#define DAT_005ccae8 NFS4FD(float, DAT_005ccae8)
#define DAT_005ccaec NFS4FC(float, DAT_005ccaec)
#define DAT_005ccaf4 NFS4FD(float, DAT_005ccaf4)
#define DAT_005ccaf8 NFS4FC(float, DAT_005ccaf8)
#define DAT_005ccb00 NFS4FD(float, DAT_005ccb00)
#define DAT_005ccb04 NFS4FD(float, DAT_005ccb04)
#define DAT_005ccb08 NFS4FD(float, DAT_005ccb08)
#define DAT_005ccb0c NFS4FD(float, DAT_005ccb0c)
#define DAT_005ccb10 NFS4FD(float, DAT_005ccb10)
#define DAT_005ccb14 NFS4FD(float, DAT_005ccb14)
#define DAT_005ccb18 NFS4FC(float, DAT_005ccb18)
#define DAT_005ccb20 NFS4FD(float, DAT_005ccb20)
#define DAT_005ccb24 NFS4FD(float, DAT_005ccb24)
#define DAT_005ccb28 NFS4FC(char, DAT_005ccb28)
#define ai_heading_cur NFS4FD(float, ai_heading_cur)
#define ai_heading_err NFS4FD(float, ai_heading_err)
#define ai_heading_want NFS4FD(float, ai_heading_want)
#define ai_damp NFS4FD(float, ai_damp)
#define ai_force NFS4FD(float, ai_force)
#define DAT_005ccb40 NFS4FD(unsigned int, DAT_005ccb40)
#define DAT_005ccb44 NFS4FD(unsigned int, DAT_005ccb44)
#define DAT_005ccb48 NFS4FC(char, DAT_005ccb48)
#define g_behind_count NFS4FD(short, g_behind_count)
#define g_ahead_count NFS4FD(short, g_ahead_count)
#define g_behind_list NFS4FC(char *, g_behind_list)
#define g_ahead_list NFS4FC(char *, g_ahead_list)
#define g_cop_dist_min NFS4FD(int, g_cop_dist_min)
#define DAT_005ccb94 NFS4FD(int *, DAT_005ccb94)
#define DAT_005ccb98 NFS4FC(char, DAT_005ccb98)
#define g_ar_voice NFS4FC(int, g_ar_voice)
#define DAT_005ccdf8 NFS4FD(int, DAT_005ccdf8)
#define DAT_005ccdfc NFS4FD(int, DAT_005ccdfc)
#define g_ar_lastloc NFS4FC(unsigned char, g_ar_lastloc)
#define DAT_005cce20 NFS4FD(unsigned short, DAT_005cce20)
#define DAT_005cce22 NFS4FC(unsigned char, DAT_005cce22)
#define DAT_005cce24 NFS4FD(unsigned int, DAT_005cce24)
#define g_prev_sync_state NFS4FD(int, g_prev_sync_state)
#define g_aicar_lane_car_ahead NFS4FD(char *, g_aicar_lane_car_ahead)
#define g_ahead_mid NFS4FC(Car *, g_ahead_mid)
#define g_aicar_lane_dist_ahead NFS4FD(int, g_aicar_lane_dist_ahead)
#define g_ahead_mid_dist NFS4FC(int, g_ahead_mid_dist)
#define g_aicar_lane_car_behind NFS4FD(char *, g_aicar_lane_car_behind)
#define g_blocker_car NFS4FD(Car *, g_blocker_car)
#define DAT_005cce4c NFS4FD(Car *, DAT_005cce4c)
#define g_aicar_lane_dist_behind NFS4FD(int, g_aicar_lane_dist_behind)
#define DAT_005cce54 NFS4FC(int, DAT_005cce54)
#define g_lane_ahead_flag NFS4FC(unsigned short, g_lane_ahead_flag)
#define g_lane_behind_flag NFS4FC(short, g_lane_behind_flag)
#define g_aicar_target_lane NFS4FD(int, g_aicar_target_lane)
#define g_lane_shift NFS4FD(int, g_lane_shift)
#define g_behind_is_cop NFS4FD(int, g_behind_is_cop)
#define g_aicar_lane_score_rows NFS4FC(int, g_aicar_lane_score_rows)
#define g_lane_pen_c NFS4FC(int, g_lane_pen_c)
#define DAT_005cce88 NFS4FD(int, DAT_005cce88)
#define DAT_005cce8c NFS4FC(int, DAT_005cce8c)
#define DAT_005cce94 NFS4FD(int, DAT_005cce94)
#define g_score_edge NFS4FD(int, g_score_edge)
#define DAT_005cce9c NFS4FD(int, DAT_005cce9c)
#define DAT_005ccea0 NFS4FD(int, DAT_005ccea0)
#define g_score_blocked NFS4FC(int, g_score_blocked)
#define g_score_hazard NFS4FC(int, g_score_hazard)
#define g_score_obstacle NFS4FC(int, g_score_obstacle)
#define g_score_speed_opp NFS4FC(int, g_score_speed_opp)
#define g_score_speed_same NFS4FC(int, g_score_speed_same)
#define g_lane_pen_ee0 NFS4FC(int, g_lane_pen_ee0)
#define g_lane_pen_eec NFS4FC(int, g_lane_pen_eec)
#define g_lane_pen_b NFS4FC(int, g_lane_pen_b)
#define g_blk_left NFS4FD(int, g_blk_left)
#define g_blk_mid NFS4FD(int, g_blk_mid)
#define g_blk_right NFS4FD(int, g_blk_right)
#define g_lane_pen_f10 NFS4FC(int, g_lane_pen_f10)
#define g_vote_b NFS4FC(int, g_vote_b)
#define DAT_005ccf28 NFS4FC(char, DAT_005ccf28)
#define g_aicar_flag_tracks_7_9 NFS4FD(int, g_aicar_flag_tracks_7_9)
#define g_cop_cmp_speed NFS4FD(float, g_cop_cmp_speed)
#define g_aicar_speedfile_disabled NFS4FD(int, g_aicar_speedfile_disabled)
#define g_aicar_track_param_a NFS4FD(int, g_aicar_track_param_a)
#define g_aicar_track_param_b NFS4FD(int, g_aicar_track_param_b)
#define g_aicar_difficulty_scale NFS4FD(float, g_aicar_difficulty_scale)
#define g_aicar_start_segment NFS4FD(int, g_aicar_start_segment)
#define g_aicar_recip_table NFS4FC(float, g_aicar_recip_table)
#define g_aicar_speedfile_speed NFS4FD(unsigned char *, g_aicar_speedfile_speed)
#define g_aicar_speedfile_lane NFS4FD(unsigned char *, g_aicar_speedfile_lane)
#define g_aicar_speedfile_lateral NFS4FD(float *, g_aicar_speedfile_lateral)
#define g_aicar_section_table NFS4FD(unsigned char *, g_aicar_section_table)
#define g_anim_files NFS4FC(char, g_anim_files)
#define g_anim_inst NFS4FC(char, g_anim_inst)
#define g_audio_rnd_tab NFS4FC(int, g_audio_rnd_tab)
#define g_audio_rnd_left NFS4FD(int, g_audio_rnd_left)
#define g_audio_rnd_ntracks NFS4FD(int, g_audio_rnd_ntracks)
#define g_audio_cd_poll_last NFS4FC(int, g_audio_cd_poll_last)
#define g_audio_cd_open NFS4FD(int, g_audio_cd_open)
#define g_audio_cd_door_open NFS4FD(int, g_audio_cd_door_open)
#define g_audio_cd_nodrive NFS4FD(int, g_audio_cd_nodrive)
#define g_audio_cd_flag68 NFS4FD(int, g_audio_cd_flag68)
#define g_audio_cd_flag6c NFS4FD(int, g_audio_cd_flag6c)
#define g_audio_music_src NFS4FD(int, g_audio_music_src)
#define g_audio_3d_flag NFS4FD(int, g_audio_3d_flag)
#define g_audio_cd_ntracks NFS4FD(int, g_audio_cd_ntracks)
#define g_audio_stream_buf NFS4FD(void *, g_audio_stream_buf)
#define g_audio_stream_info NFS4FC(unsigned int, g_audio_stream_info)
#define g_audio_stream_name NFS4FC(char, g_audio_stream_name)
#define g_audio_stream NFS4FD(int, g_audio_stream)
#define g_audio_cd_tick_cnt NFS4FD(int, g_audio_cd_tick_cnt)
#define g_audio_menu_str NFS4FC(char *, g_audio_menu_str)
#define DAT_005cebb0 NFS4FD(int, DAT_005cebb0)
#define DAT_005cebb4 NFS4FD(int, DAT_005cebb4)
#define DAT_005cebb8s NFS4FD(unsigned int, DAT_005cebb8s)
#define DAT_005cebbc_i NFS4FD(int, DAT_005cebbc_i)
#define g_amb NFS4FC(char, g_amb)
#define DAT_005ceca0 NFS4FC(unsigned int, DAT_005ceca0)
#define rs_ann_a NFS4FC(unsigned char, rs_ann_a)
#define rs_ann_b NFS4FC(unsigned char, rs_ann_b)
#define rs_ann_c NFS4FC(unsigned char, rs_ann_c)
#define zl_cnt NFS4FC(int, zl_cnt)
#define zl_tgt NFS4FC(int, zl_tgt)
#define DAT_005ced18 NFS4FD(int, DAT_005ced18)
#define DAT_005ced1c NFS4FD(int, DAT_005ced1c)
#define DAT_005ced20 NFS4FC(int, DAT_005ced20)
#define DAT_005ced30 NFS4FC(float, DAT_005ced30)
#define g_airpm NFS4FD(int, g_airpm)
#define DAT_005ced4c NFS4FC(int, DAT_005ced4c)
#define DAT_005ced9c NFS4FC(int, DAT_005ced9c)
#define DAT_005cedf0 NFS4FC(int, DAT_005cedf0)
#define DAT_005cee04 NFS4FD(int, DAT_005cee04)
#define DAT_005cee08 NFS4FC(char, DAT_005cee08)
#define DAT_005cee58 NFS4FC(int, DAT_005cee58)
#define g_racesnd_listener NFS4FC(float, g_racesnd_listener)
#define DAT_005cef84 NFS4FC(float, DAT_005cef84)
#define DAT_005cef90 NFS4FC(int, DAT_005cef90)
#define g_racesnd_voice_state NFS4FC(unsigned char, g_racesnd_voice_state)
#define DAT_005cefc0 NFS4FC(int, DAT_005cefc0)
#define pb_bridge_pitch NFS4FD(int, pb_bridge_pitch)
#define pb_scrape_counter NFS4FD(int, pb_scrape_counter)
#define pb_last_speed NFS4FD(int, pb_last_speed)
#define pc_paused NFS4FD(int, pc_paused)
#define pb_engine_vol0 NFS4FD(int, pb_engine_vol0)
#define pb_engine_vol1 NFS4FD(int, pb_engine_vol1)
#define rs_engine_id_c NFS4FD(int, rs_engine_id_c)
#define pc_bank_gain NFS4FC(int, pc_bank_gain)
#define rs_ann_lap NFS4FC(unsigned char, rs_ann_lap)
#define rs_ann_gap NFS4FC(int, rs_ann_gap)
#define rs_ann_time NFS4FC(int, rs_ann_time)
#define pb_throttle_smooth NFS4FC(int, pb_throttle_smooth)
#define DAT_005cf060 NFS4FC(unsigned char, DAT_005cf060)
#define rs_slot_flag_cf087 NFS4FD(unsigned char, rs_slot_flag_cf087)
#define rs_ann_interval NFS4FD(int, rs_ann_interval)
#define pc_cur_layer NFS4FD(int, pc_cur_layer)
#define pc_play_count NFS4FD(int, pc_play_count)
#define pb_layers_on NFS4FC(unsigned char, pb_layers_on)
#define g_racesnd_bank_table NFS4FC(int, g_racesnd_bank_table)
#define DAT_005cf0a0 NFS4FD(void *, DAT_005cf0a0)
#define DAT_005cf0a4 NFS4FC(int, DAT_005cf0a4)
#define DAT_005cf0ac NFS4FD(void *, DAT_005cf0ac)
#define pb_engine_bank NFS4FC(int, pb_engine_bank)
#define DAT_005cf0b8 NFS4FD(void *, DAT_005cf0b8)
#define pc_bank_ambient NFS4FC(int, pc_bank_ambient)
#define DAT_005cf0c8 NFS4FC(int, DAT_005cf0c8)
#define g_siren_bank NFS4FC(int, g_siren_bank)
#define g_sfx_bank NFS4FC(int, g_sfx_bank)
#define rs_ann_bank NFS4FC(unsigned int, rs_ann_bank)
#define DAT_005cf0f8 NFS4FC(int, DAT_005cf0f8)
#define DAT_005cf110 NFS4FC(int, DAT_005cf110)
#define DAT_005cf140 NFS4FC(int, DAT_005cf140)
#define DAT_005cf1d0 NFS4FC(int, DAT_005cf1d0)
#define DAT_005cf1dc NFS4FC(int, DAT_005cf1dc)
#define DAT_005cf1e8 NFS4FC(int, DAT_005cf1e8)
#define g_racesnd_voice_slots NFS4FD(int, g_racesnd_voice_slots)
#define DAT_005cf1f8 NFS4FC(int, DAT_005cf1f8)
#define pb_loop_voice0 NFS4FD(unsigned int, pb_loop_voice0)
#define DAT_005cf258 NFS4FD(int, DAT_005cf258)
#define pb_loop_voice1 NFS4FD(unsigned int, pb_loop_voice1)
#define DAT_005cf260 NFS4FC(int, DAT_005cf260)
#define g_voice4 NFS4FC(unsigned int, g_voice4)
#define g_voice5 NFS4FC(unsigned int, g_voice5)
#define g_voice_n NFS4FC(unsigned int, g_voice_n)
#define g_beep_handle NFS4FC(unsigned int, g_beep_handle)
#define g_beep_count NFS4FC(int, g_beep_count)
#define g_beep_target NFS4FC(int, g_beep_target)
#define g_siren_active NFS4FC(int, g_siren_active)
#define g_siren_phase NFS4FC(int, g_siren_phase)
#define g_siren_ticks NFS4FC(int, g_siren_ticks)
#define g_audioeng_state NFS4FC(char, g_audioeng_state)
#define ae_tables NFS4FC(unsigned char *, ae_tables)
#define g_flare_mrc NFS4FD(Mrc *, g_flare_mrc)
#define g_flare_art NFS4FD(int *, g_flare_art)
#define g_dyn_bodies NFS4FC(char, g_dyn_bodies)
#define DAT_005cf58c NFS4FC(char, DAT_005cf58c)
#define DAT_005d4b90 NFS4FC(char, DAT_005d4b90)
#define g_dyn_count NFS4FD(int, g_dyn_count)
#define g_sector_base NFS4FC(char, g_sector_base)
#define DAT_005e05e0 NFS4FC(int, DAT_005e05e0)
#define DAT_005e060c NFS4FC(int, DAT_005e060c)
#define DAT_005e0624 NFS4FD(unsigned int, DAT_005e0624)
#define DAT_005e0628 NFS4FD(unsigned int, DAT_005e0628)
#define g_skid_first_pos NFS4FC(float, g_skid_first_pos)
#define g_skid_cells NFS4FC(char, g_skid_cells)
#define DAT_005e0b18 NFS4FC(char, DAT_005e0b18)
#define DAT_005e0b20 NFS4FC(char, DAT_005e0b20)
#define DAT_005e0b28 NFS4FC(char, DAT_005e0b28)
#define DAT_005e0b30 NFS4FC(char, DAT_005e0b30)
#define DAT_005e0b38 NFS4FC(unsigned int, DAT_005e0b38)
#define DAT_005e0b54 NFS4FC(unsigned int, DAT_005e0b54)
#define DAT_005e0b5c NFS4FD(unsigned int, DAT_005e0b5c)
#define DAT_005e0b60 NFS4FD(unsigned int, DAT_005e0b60)
#define DAT_005e0b64 NFS4FD(unsigned int, DAT_005e0b64)
#define DAT_005e0b68 NFS4FD(unsigned int, DAT_005e0b68)
#define DAT_005e0b6c NFS4FD(unsigned int, DAT_005e0b6c)
#define DAT_005e0b70 NFS4FD(unsigned int, DAT_005e0b70)
#define DAT_005e0b74 NFS4FD(unsigned int, DAT_005e0b74)
#define DAT_005e0b78 NFS4FC(unsigned int, DAT_005e0b78)
#define DAT_006300a8 NFS4FC(char, DAT_006300a8)
#define g_obj_tbl_count NFS4FD(int, g_obj_tbl_count)
#define g_obj_tbl_entries NFS4FD(unsigned char *, g_obj_tbl_entries)
#define g_prop_tbl_count NFS4FD(int, g_prop_tbl_count)
#define g_prop_tbl_entries NFS4FD(unsigned char *, g_prop_tbl_entries)
#define g_track_nodes NFS4FD(g_track_nodes_t, g_track_nodes)
#define g_moving_objs NFS4FD(unsigned char *, g_moving_objs)
#define g_load_cursor NFS4FD(unsigned int, g_load_cursor)
#define g_track_blob NFS4FD(void *, g_track_blob)
#define g_quad_tex NFS4FC(unsigned int, g_quad_tex)
#define DAT_0064f1c0 NFS4FC(char, DAT_0064f1c0)
#define DAT_0064f2c0 NFS4FC(char, DAT_0064f2c0)
#define DAT_0064f3c0 NFS4FC(int, DAT_0064f3c0)
#define g_anim_slots NFS4FC(char, g_anim_slots)
#define g_qfs0 NFS4FC(void *, g_qfs0)
#define g_tex_table NFS4FC(char, g_tex_table)
#define DAT_0064f9d8 NFS4FC(char, DAT_0064f9d8)
#define g_world_flag NFS4FD(int, g_world_flag)
#define g_view_magic NFS4FD(int, g_view_magic)
#define DAT_00655a50 NFS4FD(int, DAT_00655a50)
#define DAT_00655a54 NFS4FC(char, DAT_00655a54)
#define DAT_00655a78 NFS4FC(int, DAT_00655a78)
#define DAT_00655a88 NFS4FD(int, DAT_00655a88)
#define DAT_00655a8c NFS4FC(int, DAT_00655a8c)
#define DAT_00655ac8 NFS4FC(int, DAT_00655ac8)
#define DAT_00655ad8 NFS4FD(int, DAT_00655ad8)
#define DAT_00655adc NFS4FC(int, DAT_00655adc)
#define DAT_00655b94 NFS4FC(char, DAT_00655b94)
#define g_max_sector NFS4FD(int, g_max_sector)
#define g_proj_buf NFS4FC(char, g_proj_buf)
#define g_xform_buf NFS4FC(float, g_xform_buf)
#define DAT_0065a9c0 NFS4FC(float, DAT_0065a9c0)
#define g_node_heights NFS4FD(void *, g_node_heights)
#define g_track_node_count NFS4FD(g_track_node_count_t, g_track_node_count)
#define g_cam_busy NFS4FD(int, g_cam_busy)
#define DAT_0065a9d8 NFS4FC(int, DAT_0065a9d8)
#define DAT_0065a9ec NFS4FD(int, DAT_0065a9ec)
#define DAT_0065a9f0 NFS4FC(char, DAT_0065a9f0)
#define DAT_0065f810 NFS4FC(char, DAT_0065f810)
#define g_cam_objs NFS4FC(int *, g_cam_objs)
#define DAT_00660e08 NFS4FC(int *, DAT_00660e08)
#define g_cam_e30 NFS4FC(char *, g_cam_e30)
#define DAT_00660e40 NFS4FC(int *, DAT_00660e40)
#define DAT_00660e78 NFS4FC(char *, DAT_00660e78)
#define g_cam_e80 NFS4FC(char *, g_cam_e80)
#define g_cam_e88 NFS4FC(char *, g_cam_e88)
#define g_cam_e98 NFS4FC(char *, g_cam_e98)
#define g_cam_ec8 NFS4FC(char *, g_cam_ec8)
#define g_mode_next NFS4FC(int, g_mode_next)
#define g_cam_dirty NFS4FC(int, g_cam_dirty)
#define DAT_00660f78 NFS4FC(int, DAT_00660f78)
#define g_fly_cnt NFS4FD(int, g_fly_cnt)
#define DAT_00660f84 NFS4FD(int, DAT_00660f84)
#define g_fly_node NFS4FD(int, g_fly_node)
#define DAT_00660f8c NFS4FD(int, DAT_00660f8c)
#define g_fly_seg NFS4FD(int, g_fly_seg)
#define DAT_00660f94 NFS4FD(int, DAT_00660f94)
#define DAT_00660f98 NFS4FD(int, DAT_00660f98)
#define DAT_00660f9c NFS4FD(int, DAT_00660f9c)
#define DAT_00660fa0 NFS4FD(int, DAT_00660fa0)
#define DAT_00660fa4 NFS4FD(int, DAT_00660fa4)
#define DAT_00660fa8 NFS4FD(float, DAT_00660fa8)
#define DAT_00660fac NFS4FD(float, DAT_00660fac)
#define DAT_00660fb0 NFS4FD(float, DAT_00660fb0)
#define DAT_00660fb4 NFS4FD(float, DAT_00660fb4)
#define DAT_00660fb8 NFS4FD(int, DAT_00660fb8)
#define DAT_00660fbc NFS4FC(char, DAT_00660fbc)
#define DAT_0066183c NFS4FC(char, DAT_0066183c)
#define DAT_00661848 NFS4FC(char, DAT_00661848)
#define DAT_0066189c NFS4FC(char, DAT_0066189c)
#define DAT_006618a8 NFS4FC(char, DAT_006618a8)
#define DAT_006618fc NFS4FC(char, DAT_006618fc)
#define g_mode_iter NFS4FD(int, g_mode_iter)
#define g_cam_active NFS4FC(int *, g_cam_active)
#define g_cam_obj_a NFS4FC(int *, g_cam_obj_a)
#define DAT_00661960 NFS4FD(int, DAT_00661960)
#define DAT_00661964 NFS4FD(int, DAT_00661964)
#define g_look_dir NFS4FC(int, g_look_dir)
#define g_dbg_flag NFS4FD(int, g_dbg_flag)
#define g_dbg_val NFS4FD(int, g_dbg_val)
#define DAT_00661978 NFS4FD(float, DAT_00661978)
#define g_flag_66197c NFS4FD(int, g_flag_66197c)
#define g_cfg_661980 NFS4FD(int, g_cfg_661980)
#define DAT_00661984 NFS4FD(int, DAT_00661984)
#define DAT_00661988 NFS4FD(int, DAT_00661988)
#define DAT_0066198c NFS4FC(float, DAT_0066198c)
#define DAT_006619dc NFS4FC(float, DAT_006619dc)
#define DAT_00661a04 NFS4FD(int, DAT_00661a04)
#define DAT_00661a08 NFS4FD(int, DAT_00661a08)
#define DAT_00661a0c NFS4FD(int *, DAT_00661a0c)
#define DAT_00661a10 NFS4FD(int, DAT_00661a10)
#define DAT_00661a14 NFS4FD(float, DAT_00661a14)
#define DAT_00661a18 NFS4FD(float, DAT_00661a18)
#define DAT_00661a1c NFS4FD(float, DAT_00661a1c)
#define DAT_00661a20 NFS4FD(float, DAT_00661a20)
#define DAT_00661a24 NFS4FD(float, DAT_00661a24)
#define DAT_00661a28 NFS4FD(float, DAT_00661a28)
#define DAT_00661a2c NFS4FD(float, DAT_00661a2c)
#define DAT_00661a30 NFS4FD(float, DAT_00661a30)
#define DAT_00661a34 NFS4FD(float, DAT_00661a34)
#define DAT_00661a38 NFS4FD(float, DAT_00661a38)
#define DAT_00661a3c NFS4FD(float, DAT_00661a3c)
#define DAT_00661a40 NFS4FD(float, DAT_00661a40)
#define DAT_00661a44 NFS4FD(float, DAT_00661a44)
#define DAT_00661a48 NFS4FD(float, DAT_00661a48)
#define DAT_00661a4c NFS4FD(char *, DAT_00661a4c)
#define DAT_00661a50 NFS4FD(char *, DAT_00661a50)
#define DAT_00661a54 NFS4FC(char *, DAT_00661a54)
#define DAT_00661a5c NFS4FD(void *, DAT_00661a5c)
#define g_all_car_count NFS4FD(int, g_all_car_count)
#define g_661a64 NFS4FD(int, g_661a64)
#define g_cops_a NFS4FD(int, g_cops_a)
#define DAT_00661a6c NFS4FD(int, DAT_00661a6c)
#define g_ai_car_base NFS4FD(int, g_ai_car_base)
#define g_ai_racer_count NFS4FD(int, g_ai_racer_count)
#define DAT_00661a78 NFS4FD(int, DAT_00661a78)
#define g_num_cops NFS4FD(int, g_num_cops)
#define g_racers_active NFS4FD(int, g_racers_active)
#define g_flag_661a84 NFS4FD(int, g_flag_661a84)
#define g_car_ptrs_all NFS4FD(g_car_ptrs_all_t, g_car_ptrs_all)
#define g_car_ptrs_racers NFS4FD(g_car_ptrs_racers_t, g_car_ptrs_racers)
#define g_car_ptrs_ai NFS4FD(g_car_ptrs_ai_t, g_car_ptrs_ai)
#define DAT_00661b48 NFS4FC(char, DAT_00661b48)
#define g_car_ptrs_setup_racers NFS4FD(g_car_ptrs_setup_racers_t, g_car_ptrs_setup_racers)
#define g_car_ptrs_ai_racers NFS4FD(g_car_ptrs_ai_racers_t, g_car_ptrs_ai_racers)
#define g_car_ptrs_traffic NFS4FD(g_car_ptrs_traffic_t, g_car_ptrs_traffic)
#define g_car_ptrs_cops NFS4FD(g_car_ptrs_cops_t, g_car_ptrs_cops)
#define g_car_ptrs_racers_nontraffic NFS4FD(g_car_ptrs_racers_nontraffic_t, g_car_ptrs_racers_nontraffic)
#define g_car_ptrs_cop_racers NFS4FD(g_car_ptrs_cop_racers_t, g_car_ptrs_cop_racers)
#define DAT_00661d08p NFS4FD(Car *, DAT_00661d08p)
#define DAT_00661d0c NFS4FD(Car *, DAT_00661d0c)
#define DAT_00661d10p NFS4FD(Car *, DAT_00661d10p)
#define DAT_00661d14 NFS4FD(Car *, DAT_00661d14)
#define g_car_ptrs_all_b NFS4FD(g_car_ptrs_all_b_t, g_car_ptrs_all_b)
#define g_car_ptrs_all_c NFS4FD(g_car_ptrs_all_c_t, g_car_ptrs_all_c)
#define g_cars NFS4FD(g_cars_t, g_cars)
#define g_carsetup_perf NFS4FD(g_carsetup_perf_t, g_carsetup_perf)
#define g_grid_slots NFS4FC(char, g_grid_slots)
#define g_start_pos NFS4FC(float, g_start_pos)
#define DAT_00671184 NFS4FD(int, DAT_00671184)
#define DAT_00671188 NFS4FD(int, DAT_00671188)
#define DAT_0067118c NFS4FD(int, DAT_0067118c)
#define DAT_00671190 NFS4FD(int, DAT_00671190)
#define DAT_00671194 NFS4FD(int, DAT_00671194)
#define DAT_00671198 NFS4FD(int, DAT_00671198)
#define DAT_0067119c NFS4FD(int, DAT_0067119c)
#define DAT_006711a0 NFS4FD(int, DAT_006711a0)
#define DAT_006711a4 NFS4FD(int, DAT_006711a4)
#define DAT_006711a8 NFS4FD(int, DAT_006711a8)
#define DAT_006711ac NFS4FD(int, DAT_006711ac)
#define DAT_006711b0 NFS4FD(int, DAT_006711b0)
#define DAT_006711b4 NFS4FD(int, DAT_006711b4)
#define DAT_006711b8 NFS4FD(int, DAT_006711b8)
#define DAT_006711bc NFS4FD(unsigned int, DAT_006711bc)
#define DAT_006711c0 NFS4FC(unsigned char, DAT_006711c0)
#define DAT_006711c4 NFS4FD(int, DAT_006711c4)
#define DAT_006711c8 NFS4FD(int, DAT_006711c8)
#define DAT_006711cc NFS4FD(unsigned int, DAT_006711cc)
#define DAT_006711d0 NFS4FC(unsigned char, DAT_006711d0)
#define DAT_006711d4 NFS4FD(int, DAT_006711d4)
#define DAT_006711d8 NFS4FD(float, DAT_006711d8)
#define DAT_006711dc NFS4FD(int, DAT_006711dc)
#define DAT_006711e0 NFS4FD(int, DAT_006711e0)
#define DAT_006711e4 NFS4FD(int, DAT_006711e4)
#define DAT_006711e8 NFS4FD(int, DAT_006711e8)
#define DAT_006711ec NFS4FD(int, DAT_006711ec)
#define DAT_006711f0 NFS4FD(int, DAT_006711f0)
#define DAT_006711f4 NFS4FC(float, DAT_006711f4)
#define DAT_006723f4 NFS4FC(float, DAT_006723f4)
#define DAT_006753f4 NFS4FC(float, DAT_006753f4)
#define DAT_006756f4 NFS4FC(float, DAT_006756f4)
#define DAT_006759f4 NFS4FC(float, DAT_006759f4)
#define DAT_00675cf4 NFS4FC(float, DAT_00675cf4)
#define g_lamp_color NFS4FC(unsigned int, g_lamp_color)
#define g_lamp_level NFS4FC(int, g_lamp_level)
#define g_cs_obj NFS4FD(int, g_cs_obj)
#define DAT_006760b8 NFS4FD(float, DAT_006760b8)
#define DAT_006760bc NFS4FD(float, DAT_006760bc)
#define DAT_006760c0 NFS4FD(float, DAT_006760c0)
#define g_blend_a NFS4FD(float, g_blend_a)
#define g_blend_b NFS4FD(float, g_blend_b)
#define g_blend_idx NFS4FC(int, g_blend_idx)
#define DAT_006760e0 NFS4FC(int, DAT_006760e0)
#define g_seq_table NFS4FC(char, g_seq_table)
#define g_seq_last NFS4FD(int, g_seq_last)
#define g_seq_idx NFS4FD(int, g_seq_idx)
#define DAT_006760fc NFS4FD(float, DAT_006760fc)
#define DAT_00676100 NFS4FD(float, DAT_00676100)
#define DAT_00676104 NFS4FD(int, DAT_00676104)
#define DAT_00676108 NFS4FD(unsigned int, DAT_00676108)
#define DAT_0067610c NFS4FD(unsigned int, DAT_0067610c)
#define DAT_00676110 NFS4FD(unsigned int, DAT_00676110)
#define DAT_00676114 NFS4FD(unsigned int, DAT_00676114)
#define DAT_00676118 NFS4FD(float, DAT_00676118)
#define DAT_0067611c NFS4FD(float, DAT_0067611c)
#define DAT_00676120 NFS4FD(unsigned int, DAT_00676120)
#define DAT_00676124 NFS4FD(unsigned int, DAT_00676124)
#define DAT_00676128 NFS4FD(int, DAT_00676128)
#define g_spot_height NFS4FD(float, g_spot_height)
#define DAT_00676130 NFS4FD(unsigned int, DAT_00676130)
#define DAT_00676134 NFS4FD(float, DAT_00676134)
#define DAT_00676138 NFS4FD(float, DAT_00676138)
#define DAT_0067613c NFS4FD(float, DAT_0067613c)
#define DAT_00676140 NFS4FD(float, DAT_00676140)
#define DAT_00676144 NFS4FD(unsigned int, DAT_00676144)
#define DAT_00676148 NFS4FC(float, DAT_00676148)
#define g_chat_cursor_blink NFS4FD(int, g_chat_cursor_blink)
#define g_chat_pending_list NFS4FC(char, g_chat_pending_list)
#define g_chat_line_list NFS4FC(char, g_chat_line_list)
#define DAT_00676160 NFS4FD(int, DAT_00676160)
#define DAT_00676164 NFS4FD(int, DAT_00676164)
#define g_chat_scroll_pos NFS4FD(int, g_chat_scroll_pos)
#define g_chat_follow_bottom NFS4FD(int, g_chat_follow_bottom)
#define g_cdb_pending_flag NFS4FD(int, g_cdb_pending_flag)
#define g_pend_circuit NFS4FD(int, g_pend_circuit)
#define g_cdb_pending_178 NFS4FD(int, g_cdb_pending_178)
#define g_cdb_pending_17c NFS4FD(int, g_cdb_pending_17c)
#define g_cdb_pending_180 NFS4FD(int, g_cdb_pending_180)
#define g_cdb_pending_184 NFS4FD(int, g_cdb_pending_184)
#define g_cdb_pending_188 NFS4FD(int, g_cdb_pending_188)
#define g_cdb_pending_18c NFS4FD(int, g_cdb_pending_18c)
#define g_cdb_list_names NFS4FC(char, g_cdb_list_names)
#define g_cdb_list_ids NFS4FC(short, g_cdb_list_ids)
#define g_cdb_list_flags NFS4FC(short, g_cdb_list_flags)
#define g_cdb_list_colors NFS4FC(unsigned int, g_cdb_list_colors)
#define g_garage_carids NFS4FC(short, g_garage_carids)
#define g_cdb_list_cars NFS4FC(int, g_cdb_list_cars)
#define g_cdb_file_players NFS4FD(g_cdb_file_players_t, g_cdb_file_players)
#define g_cdb_hdr_buf NFS4FC(int, g_cdb_hdr_buf)
#define g_cdb_path_buf NFS4FC(char, g_cdb_path_buf)
#define g_cdb_car_cache NFS4FC(g_cdb_car_cache_t, g_cdb_car_cache)
#define g_cdb_mam_table NFS4FD(g_cdb_mam_table_t, g_cdb_mam_table)
#define g_cdb_man_lines NFS4FC(char *, g_cdb_man_lines)
#define g_cdb_man_text NFS4FD(char *, g_cdb_man_text)
#define g_cdb_man_line_count NFS4FC(int, g_cdb_man_line_count)
#define g_exc_msg NFS4FC(char, g_exc_msg)
#define g_exc_name_buf NFS4FC(char, g_exc_name_buf)
#define DAT_0067f060 NFS4FC(char, DAT_0067f060)
#define DAT_0067f0cc NFS4FC(char, DAT_0067f0cc)
#define DAT_0067f138 NFS4FC(char, DAT_0067f138)
#define DAT_0067f158 NFS4FC(char, DAT_0067f158)
#define DAT_0067f178 NFS4FC(char, DAT_0067f178)
#define DAT_0067f198 NFS4FC(float *, DAT_0067f198)
#define g_clip_vptr NFS4FC(float *, g_clip_vptr)
#define DAT_0067f3c8 NFS4FC(char, DAT_0067f3c8)
#define DAT_0067fda0 NFS4FC(char, DAT_0067fda0)
#define DAT_0067fdb4 NFS4FC(unsigned int, DAT_0067fdb4)
#define DAT_00680660 NFS4FC(char, DAT_00680660)
#define g_clip_codes NFS4FC(unsigned char, g_clip_codes)
#define g_win_x0 NFS4FD(float, g_win_x0)
#define g_win_x1 NFS4FD(float, g_win_x1)
#define g_win_y0 NFS4FD(float, g_win_y0)
#define g_win_y1 NFS4FD(float, g_win_y1)
#define g_oc_xmin NFS4FD(int, g_oc_xmin)
#define g_oc_xmax NFS4FD(int, g_oc_xmax)
#define g_oc_ymin NFS4FD(int, g_oc_ymin)
#define g_oc_ymax NFS4FD(int, g_oc_ymax)
#define g_zfar NFS4FD(float, g_zfar)
#define g_znear NFS4FD(float, g_znear)
#define g_izfar NFS4FD(int, g_izfar)
#define g_clip_zmax NFS4FD(int, g_clip_zmax)
#define g_proj_ox NFS4FD(float, g_proj_ox)
#define g_proj_oy NFS4FD(float, g_proj_oy)
#define g_one NFS4FD(float, g_one)
#define g_recip_tab NFS4FC(unsigned int, g_recip_tab)
#define g_tick_count_a NFS4FD(int, g_tick_count_a)
#define g_tick_b0 NFS4FD(int, g_tick_b0)
#define g_tick_b4 NFS4FD(int, g_tick_b4)
#define g_tick_active NFS4FD(int, g_tick_active)
#define g_tick_total NFS4FD(int, g_tick_total)
#define g_tick_event NFS4FC(char, g_tick_event)
#define g_pt NFS4FC(float, g_pt)
#define g_dots NFS4FC(float, g_dots)
#define g_bext NFS4FD(float, g_bext)
#define DAT_006813f8 NFS4FD(float, DAT_006813f8)
#define DAT_006813fc NFS4FD(float, DAT_006813fc)
#define DAT_00681400 NFS4FD(float, DAT_00681400)
#define DAT_00681404 NFS4FD(float, DAT_00681404)
#define DAT_00681408 NFS4FD(float, DAT_00681408)
#define DAT_0068140c NFS4FD(float, DAT_0068140c)
#define DAT_00681410 NFS4FD(float, DAT_00681410)
#define DAT_00681414 NFS4FD(float, DAT_00681414)
#define g_aext NFS4FD(float, g_aext)
#define DAT_0068141c NFS4FD(float, DAT_0068141c)
#define DAT_00681420 NFS4FD(float, DAT_00681420)
#define DAT_00681424 NFS4FD(float, DAT_00681424)
#define DAT_00681428 NFS4FD(float, DAT_00681428)
#define DAT_0068142c NFS4FD(float, DAT_0068142c)
#define DAT_00681430 NFS4FD(float, DAT_00681430)
#define DAT_00681434 NFS4FD(float, DAT_00681434)
#define DAT_00681438 NFS4FD(float, DAT_00681438)
#define g_rel_a NFS4FC(float, g_rel_a)
#define g_rel_b NFS4FC(float, g_rel_b)
#define g_normal NFS4FC(float, g_normal)
#define g_contact NFS4FC(float, g_contact)
#define DAT_0068146c NFS4FC(int, DAT_0068146c)
#define DAT_006816d4 NFS4FC(int, DAT_006816d4)
#define g_blob_handle NFS4FD(unsigned int, g_blob_handle)
#define g_blob_hdr NFS4FC(char, g_blob_hdr)
#define g_blob_version NFS4FD(unsigned int, g_blob_version)
#define g_blob_size NFS4FD(int, g_blob_size)
#define g_blob_field8 NFS4FC(int, g_blob_field8)
#define g_anim_last NFS4FD(float, g_anim_last)
#define g_notify_cur NFS4FD(float, g_notify_cur)
#define g_notify_base NFS4FD(float, g_notify_base)
#define g_notify_flags NFS4FC(unsigned char, g_notify_flags)
#define g_spin_angle NFS4FD(int, g_spin_angle)
#define g_visible NFS4FC(unsigned short, g_visible)
#define g_anim_dirty NFS4FD(int, g_anim_dirty)
#define g_lobby_done NFS4FD(int, g_lobby_done)
#define g_xoff NFS4FD(int, g_xoff)
#define DAT_00681724 NFS4FD(short, DAT_00681724)
#define DAT_00681726 NFS4FD(short, DAT_00681726)
#define DAT_00681728 NFS4FD(short, DAT_00681728)
#define DAT_0068172a NFS4FD(short, DAT_0068172a)
#define DAT_0068172c NFS4FD(short, DAT_0068172c)
#define DAT_0068172e NFS4FD(short, DAT_0068172e)
#define DAT_00681730 NFS4FC(short, DAT_00681730)
#define DAT_00681736 NFS4FD(short, DAT_00681736)
#define DAT_00681738 NFS4FD(short, DAT_00681738)
#define DAT_0068173a NFS4FC(short, DAT_0068173a)
#define DAT_00681740 NFS4FD(short, DAT_00681740)
#define DAT_00681742 NFS4FD(short, DAT_00681742)
#define DAT_00681744 NFS4FC(short, DAT_00681744)
#define DAT_0068174a NFS4FD(short, DAT_0068174a)
#define DAT_0068174c NFS4FC(char, DAT_0068174c)
#define DAT_00681754 NFS4FD(short, DAT_00681754)
#define DAT_00681756 NFS4FC(char, DAT_00681756)
#define DAT_0068175e NFS4FD(short, DAT_0068175e)
#define DAT_00681760 NFS4FC(char, DAT_00681760)
#define DAT_00681768 NFS4FD(short, DAT_00681768)
#define DAT_0068176a NFS4FC(char, DAT_0068176a)
#define DAT_00681772 NFS4FD(short, DAT_00681772)
#define DAT_00681774 NFS4FC(char, DAT_00681774)
#define DAT_0068177c NFS4FD(short, DAT_0068177c)
#define DAT_0068177e NFS4FC(char, DAT_0068177e)
#define DAT_00681786 NFS4FD(short, DAT_00681786)
#define DAT_00681788 NFS4FC(char, DAT_00681788)
#define DAT_00681792 NFS4FC(char, DAT_00681792)
#define DAT_0068179a NFS4FD(short, DAT_0068179a)
#define DAT_0068179c NFS4FC(char, DAT_0068179c)
#define DAT_006817a0 NFS4FC(short, DAT_006817a0)
#define DAT_006817a4 NFS4FD(short, DAT_006817a4)
#define DAT_006817a6 NFS4FC(char, DAT_006817a6)
#define DAT_006817aa NFS4FC(short, DAT_006817aa)
#define DAT_006817ae NFS4FD(short, DAT_006817ae)
#define DAT_006817b0 NFS4FC(char, DAT_006817b0)
#define DAT_006817ba NFS4FC(char, DAT_006817ba)
#define DAT_006817c2 NFS4FD(short, DAT_006817c2)
#define DAT_006817c4 NFS4FC(char, DAT_006817c4)
#define DAT_006817cc NFS4FD(short, DAT_006817cc)
#define DAT_006817ce NFS4FC(char, DAT_006817ce)
#define DAT_006817d8 NFS4FC(char, DAT_006817d8)
#define DAT_006817e0 NFS4FD(short, DAT_006817e0)
#define DAT_006817e2 NFS4FC(char, DAT_006817e2)
#define DAT_006817ea NFS4FD(short, DAT_006817ea)
#define g_hover NFS4FD(int, g_hover)
#define g_win_l NFS4FD(int, g_win_l)
#define g_win_t NFS4FD(int, g_win_t)
#define g_win_r NFS4FD(int, g_win_r)
#define g_win_b NFS4FC(int, g_win_b)
#define g_input_buf NFS4FC(char, g_input_buf)
#define g_buttons NFS4FC(int, g_buttons)
#define g_version_str NFS4FC(char, g_version_str)
#define DAT_006818cc NFS4FC(char, DAT_006818cc)
#define g_heli_cars NFS4FD(int, g_heli_cars)
#define g_copter_count NFS4FD(int, g_copter_count)
#define g_copter_viv NFS4FD(void *, g_copter_viv)
#define DAT_00681de0 NFS4FD(char *, DAT_00681de0)
#define DAT_00681de4 NFS4FD(char *, DAT_00681de4)
#define DAT_00681de8 NFS4FD(char *, DAT_00681de8)
#define DAT_00681dec NFS4FD(char *, DAT_00681dec)
#define DAT_00681df0 NFS4FC(char *, DAT_00681df0)
#define DAT_00681df8 NFS4FD(char *, DAT_00681df8)
#define DAT_00681dfc NFS4FD(char *, DAT_00681dfc)
#define DAT_00681e00 NFS4FD(char *, DAT_00681e00)
#define DAT_00681e04 NFS4FD(char *, DAT_00681e04)
#define DAT_00681e08 NFS4FD(char *, DAT_00681e08)
#define DAT_00681e0c NFS4FD(char *, DAT_00681e0c)
#define DAT_00681e10 NFS4FC(char, DAT_00681e10)
#define g_cash_buf NFS4FC(char, g_cash_buf)
#define g_msg_text NFS4FC(char *, g_msg_text)
#define DAT_00681ee8 NFS4FC(char, DAT_00681ee8)
#define DAT_00681f68 NFS4FC(char, DAT_00681f68)
#define DAT_00681fe8 NFS4FC(char, DAT_00681fe8)
#define DAT_00682068 NFS4FC(char, DAT_00682068)
#define DAT_006820b8 NFS4FC(char, DAT_006820b8)
#define DAT_00682108 NFS4FD(int, DAT_00682108)
#define g_speech_q NFS4FC(int, g_speech_q)
#define g_msg_strs NFS4FC(char *, g_msg_strs)
#define DAT_00682198 NFS4FC(char, DAT_00682198)
#define g_value_text NFS4FC(char, g_value_text)
#define g_upgrade_text NFS4FC(char, g_upgrade_text)
#define g_sell_text NFS4FC(char, g_sell_text)
#define DAT_006822a0 NFS4FD(char *, DAT_006822a0)
#define DAT_006822a4 NFS4FD(char *, DAT_006822a4)
#define DAT_006822a8 NFS4FD(char *, DAT_006822a8)
#define DAT_006822ac NFS4FD(char *, DAT_006822ac)
#define DAT_006822b0 NFS4FC(char *, DAT_006822b0)
#define DAT_006822b8 NFS4FC(char, DAT_006822b8)
#define DAT_00682308 NFS4FD(char *, DAT_00682308)
#define DAT_0068230c NFS4FD(char *, DAT_0068230c)
#define DAT_00682310 NFS4FC(int, DAT_00682310)
#define DAT_00682318 NFS4FC(char, DAT_00682318)
#define g_crcirc_circdef NFS4FD(g_crcirc_circdef_t, g_crcirc_circdef)
#define g_sel_screen NFS4FC(int, g_sel_screen)
#define DAT_006824c0 NFS4FD(char *, DAT_006824c0)
#define DAT_006824c4 NFS4FD(char *, DAT_006824c4)
#define DAT_006824c8 NFS4FD(char *, DAT_006824c8)
#define DAT_006824cc NFS4FD(char *, DAT_006824cc)
#define DAT_006824d0 NFS4FC(char, DAT_006824d0)
#define g_level NFS4FC(int, g_level)
#define DAT_00682528 NFS4FC(char, DAT_00682528)
#define DAT_00682728 NFS4FC(char, DAT_00682728)
#define DAT_00682b28 NFS4FC(char, DAT_00682b28)
#define g_nav_bits NFS4FD(unsigned int, g_nav_bits)
#define g_joy_state NFS4FC(unsigned char, g_joy_state)
#define g_dev_list NFS4FC(signed char, g_dev_list)
#define g_err_buf NFS4FC(char, g_err_buf)
#define g_err_msgptr NFS4FD(char *, g_err_msgptr)
#define g_spinner_recs NFS4FC(char, g_spinner_recs)
#define g_spinner_back NFS4FC(char, g_spinner_back)
#define DAT_00683628 NFS4FC(char, DAT_00683628)
#define DAT_00683728 NFS4FC(char, DAT_00683728)
#define DAT_00683828 NFS4FC(char, DAT_00683828)
#define DAT_00683a28 NFS4FC(char, DAT_00683a28)
#define g_dlg_mode NFS4FD(int, g_dlg_mode)
#define g_dlg_x NFS4FD(int, g_dlg_x)
#define g_dlg_y NFS4FC(int, g_dlg_y)
#define g_dlg_w NFS4FD(int, g_dlg_w)
#define g_dlg_h NFS4FD(int, g_dlg_h)
#define g_dlg_nitems NFS4FD(int, g_dlg_nitems)
#define g_dlg_focus NFS4FD(int, g_dlg_focus)
#define g_dlg_caret NFS4FD(int, g_dlg_caret)
#define g_dlg_hot NFS4FD(int, g_dlg_hot)
#define DAT_00684a54 NFS4FC(char, DAT_00684a54)
#define g_draw_cb NFS4FD(int, g_draw_cb)
#define g_key_cb NFS4FD(int, g_key_cb)
#define g_status_ptr NFS4FD(int, g_status_ptr)
#define g_done_cb NFS4FC(char, g_done_cb)
#define g_open_dx NFS4FD(int, g_open_dx)
#define g_open_dy NFS4FD(int, g_open_dy)
#define g_t_start NFS4FD(int, g_t_start)
#define g_t_spin NFS4FD(int, g_t_spin)
#define g_spin_frame NFS4FD(int, g_spin_frame)
#define g_patch_path NFS4FC(char, g_patch_path)
#define g_restart_cmd NFS4FC(char, g_restart_cmd)
#define g_start_pending NFS4FC(int, g_start_pending)
#define g_backface NFS4FC(int, g_backface)
#define g_snd_frame NFS4FD(unsigned int, g_snd_frame)
#define g_shade_dummy NFS4FC(int, g_shade_dummy)
#define g_shade_tab_a NFS4FC(short, g_shade_tab_a)
#define g_shade_tab_b NFS4FC(short, g_shade_tab_b)
#define g_shade_ptr_b NFS4FD(short *, g_shade_ptr_b)
#define g_shade_ptr_g NFS4FD(short *, g_shade_ptr_g)
#define g_shade_ptr_r NFS4FD(short *, g_shade_ptr_r)
#define g_render_draw_handler_table NFS4FC(void *, g_render_draw_handler_table)
#define g_sample_x NFS4FD(float, g_sample_x)
#define g_sample_y NFS4FD(float, g_sample_y)
#define g_render_sampled_pixel_rgb NFS4FD(unsigned int, g_render_sampled_pixel_rgb)
#define g_sample_pend NFS4FD(int, g_sample_pend)
#define g_sample_en NFS4FD(int, g_sample_en)
#define g_sample_buf16a NFS4FC(unsigned int, g_sample_buf16a)
#define g_sample_buf16b NFS4FC(unsigned int, g_sample_buf16b)
#define g_sample_buf32 NFS4FC(unsigned int, g_sample_buf32)
#define g_joy_enumerated NFS4FD(int, g_joy_enumerated)
#define g_joy_prev_btn NFS4FC(int, g_joy_prev_btn)
#define g_effect_table NFS4FC(char, g_effect_table)
#define g_dinput NFS4FD(void *, g_dinput)
#define g_mouse_dev NFS4FD(void *, g_mouse_dev)
#define g_kbd_dev NFS4FD(void *, g_kbd_dev)
#define g_joy_dev NFS4FC(void *, g_joy_dev)
#define g_effect_obj NFS4FC(void *, g_effect_obj)
#define g_mouse_minx NFS4FD(int, g_mouse_minx)
#define g_mouse_miny NFS4FD(int, g_mouse_miny)
#define g_mouse_maxx NFS4FD(int, g_mouse_maxx)
#define g_mouse_maxy NFS4FD(int, g_mouse_maxy)
#define DAT_00689510 NFS4FD(int, DAT_00689510)
#define DAT_00689514 NFS4FD(int, DAT_00689514)
#define DAT_00689518 NFS4FD(unsigned int, DAT_00689518)
#define DAT_0068951c NFS4FD(int, DAT_0068951c)
#define g_mouse_swapped NFS4FD(int, g_mouse_swapped)
#define g_mouse_event NFS4FD(void *, g_mouse_event)
#define g_cursor_hook NFS4FD(void *, g_cursor_hook)
#define g_dev_table NFS4FC(char, g_dev_table)
#define g_joy_count NFS4FD(int, g_joy_count)
#define g_effect_count NFS4FD(int, g_effect_count)
#define g_axes_scratch NFS4FC(int, g_axes_scratch)
#define g_rand_prod NFS4FC(unsigned int, g_rand_prod)
#define g_saved_a NFS4FD(int, g_saved_a)
#define g_saved_c NFS4FD(int, g_saved_c)
#define g_saved_b NFS4FD(int, g_saved_b)
#define g_focus_dd0 NFS4FD(int, g_focus_dd0)
#define g_focus_dd4 NFS4FD(int, g_focus_dd4)
#define g_focus_dd8 NFS4FD(int, g_focus_dd8)
#define g_focus_ddc NFS4FD(int, g_focus_ddc)
#define g_focus_de0 NFS4FD(int, g_focus_de0)
#define g_focus_de4 NFS4FD(int, g_focus_de4)
#define g_music_restart_de8 NFS4FD(int, g_music_restart_de8)
#define g_audiotest_active NFS4FD(int, g_audiotest_active)
#define g_audiotest_voice NFS4FD(unsigned int, g_audiotest_voice)
#define g_audiotest_step NFS4FD(int, g_audiotest_step)
#define g_preview_voice NFS4FD(unsigned int, g_preview_voice)
#define g_bak_music_b NFS4FD(int, g_bak_music_b)
#define g_bak_music_a NFS4FD(int, g_bak_music_a)
#define g_bak_music_d NFS4FD(int, g_bak_music_d)
#define g_bak_music_c NFS4FD(int, g_bak_music_c)
#define g_bak_out_mode NFS4FD(unsigned int, g_bak_out_mode)
#define g_bak_audiotest NFS4FD(int, g_bak_audiotest)
#define g_audio_cd_pref NFS4FD(int, g_audio_cd_pref)
#define DAT_00689e18 NFS4FC(int, DAT_00689e18)
#define g_bak_alt_d04 NFS4FD(int, g_bak_alt_d04)
#define g_bak_alt_d00 NFS4FD(int, g_bak_alt_d00)
#define DAT_00689e6c NFS4FD(char *, DAT_00689e6c)
#define DAT_00689e70 NFS4FD(char *, DAT_00689e70)
#define DAT_00689e74 NFS4FD(char *, DAT_00689e74)
#define g_bak_slot0 NFS4FD(int, g_bak_slot0)
#define g_bak_slot1 NFS4FD(int, g_bak_slot1)
#define g_bak_slot2 NFS4FD(int, g_bak_slot2)
#define g_bak_slot3 NFS4FC(int, g_bak_slot3)
#define g_plac_path NFS4FC(char, g_plac_path)
#define rs_car_skip NFS4FD(int, rs_car_skip)
#define DAT_00689fc0 NFS4FC(short, DAT_00689fc0)
#define DAT_00689fc4 NFS4FC(short, DAT_00689fc4)
#define DAT_0068a022 NFS4FD(short, DAT_0068a022)
#define DAT_0068a024 NFS4FD(short, DAT_0068a024)
#define DAT_0068a026 NFS4FD(short, DAT_0068a026)
#define DAT_0068a028 NFS4FD(short, DAT_0068a028)
#define DAT_0068a02a NFS4FD(short, DAT_0068a02a)
#define DAT_0068a02c NFS4FD(short, DAT_0068a02c)
#define DAT_0068a02e NFS4FC(short, DAT_0068a02e)
#define g_cardb_car_count NFS4FD(int, g_cardb_car_count)
#define g_cardb_index_cache NFS4FD(g_cardb_index_cache_t, g_cardb_index_cache)
#define g_cardb_id_to_index NFS4FC(int, g_cardb_id_to_index)
#define g_cardb_car_list NFS4FD(g_cardb_car_list_t, g_cardb_car_list)
#define g_cardb_cur_car NFS4FD(g_cardb_cur_car_t, g_cardb_cur_car)
#define g_cardb_subdir_find_data NFS4FC(unsigned char, g_cardb_subdir_find_data)
#define g_subdir_name NFS4FC(char, g_subdir_name)
#define g_cardb_subdir_find_handle NFS4FD(void *, g_cardb_subdir_find_handle)
#define g_cardb_file_find_data NFS4FC(unsigned char, g_cardb_file_find_data)
#define g_file_name NFS4FC(char, g_file_name)
#define g_cardb_file_find_handle NFS4FD(void *, g_cardb_file_find_handle)
#define g_cardb_list_cursor NFS4FD(g_cardb_list_cursor_t, g_cardb_list_cursor)
#define g_cardb_dir_path_buf NFS4FC(char, g_cardb_dir_path_buf)
#define DAT_0068a5bc NFS4FD(unsigned int, DAT_0068a5bc)
#define g_cardb_class_lists NFS4FD(g_cardb_class_lists_t, g_cardb_class_lists)
#define g_class_count NFS4FC(int, g_class_count)
#define g_entry_labels NFS4FC(char, g_entry_labels)
#define g_cur_garage_sel NFS4FD(int, g_cur_garage_sel)
#define DAT_0068ab04 NFS4FD(int, DAT_0068ab04)
#define g_cur_event_sel NFS4FD(int, g_cur_event_sel)
#define g_cardb_event_count NFS4FD(int, g_cardb_event_count)
#define g_cev_id_short NFS4FC(short, g_cev_id_short)
#define g_cev_names NFS4FC(char, g_cev_names)
#define g_cev_enabled NFS4FC(short, g_cev_enabled)
#define g_cev_colors NFS4FC(unsigned int, g_cev_colors)
#define g_cardb_event_ids NFS4FC(int, g_cardb_event_ids)
#define g_cash_text NFS4FC(char, g_cash_text)
#define g_car_mode12 NFS4FD(int, g_car_mode12)
#define g_cardb_opponent_table NFS4FC(unsigned char, g_cardb_opponent_table)
#define g_opp_seq_mode NFS4FD(int, g_opp_seq_mode)
#define g_opp_seq_pos NFS4FD(int, g_opp_seq_pos)
#define g_blink NFS4FD(int, g_blink)
#define g_hover_init NFS4FD(int, g_hover_init)
#define g_menu_strs NFS4FC(int, g_menu_strs)
#define DAT_0068c314 NFS4FC(int, DAT_0068c314)
#define DAT_0068c320 NFS4FC(int, DAT_0068c320)
#define DAT_0068c32c NFS4FD(short, DAT_0068c32c)
#define DAT_0068c32e NFS4FD(short, DAT_0068c32e)
#define DAT_0068c330 NFS4FD(short, DAT_0068c330)
#define DAT_0068c332 NFS4FD(short, DAT_0068c332)
#define DAT_0068c334 NFS4FD(short, DAT_0068c334)
#define DAT_0068c336 NFS4FD(short, DAT_0068c336)
#define DAT_0068c338 NFS4FD(short, DAT_0068c338)
#define DAT_0068c33a NFS4FD(short, DAT_0068c33a)
#define DAT_0068c33c NFS4FD(int, DAT_0068c33c)
#define g_ctrl_rows NFS4FD(int, g_ctrl_rows)
#define DAT_0068c344 NFS4FC(char, DAT_0068c344)
#define DAT_0068c3dc NFS4FD(short, DAT_0068c3dc)
#define DAT_0068c3de NFS4FC(short, DAT_0068c3de)
#define DAT_0068c3e8 NFS4FD(short, DAT_0068c3e8)
#define DAT_0068c3ea NFS4FC(short, DAT_0068c3ea)
#define g_cancelled NFS4FD(int, g_cancelled)
#define g_axis_base NFS4FC(int, g_axis_base)
#define g_col_x0 NFS4FD(int, g_col_x0)
#define g_col_x1 NFS4FD(int, g_col_x1)
#define g_col_x2 NFS4FD(int, g_col_x2)
#define g_cap_saved NFS4FD(unsigned int, g_cap_saved)
#define g_cap_key NFS4FD(unsigned int, g_cap_key)
#define g_confirm_col NFS4FD(int, g_confirm_col)
#define DAT_0068c450 NFS4FC(short, DAT_0068c450)
#define g_hue_texture NFS4FC(int, g_hue_texture)
#define DAT_0068c480 NFS4FC(char, DAT_0068c480)
#define DAT_0068c4bc NFS4FC(char, DAT_0068c4bc)
#define DAT_0068c4f8 NFS4FC(char, DAT_0068c4f8)
#define DAT_0068c534 NFS4FD(unsigned int, DAT_0068c534)
#define DAT_0068c538 NFS4FD(unsigned int, DAT_0068c538)
#define DAT_0068c53c NFS4FD(unsigned int, DAT_0068c53c)
#define DAT_0068c540 NFS4FC(char, DAT_0068c540)
#define DAT_0068c544 NFS4FD(char *, DAT_0068c544)
#define DAT_0068c548 NFS4FD(int, DAT_0068c548)
#define DAT_0068c54c NFS4FD(char *, DAT_0068c54c)
#define DAT_0068c550 NFS4FD(char *, DAT_0068c550)
#define DAT_0068c554 NFS4FC(char, DAT_0068c554)
#define DAT_0068c558 NFS4FD(char *, DAT_0068c558)
#define DAT_0068c55c NFS4FD(int, DAT_0068c55c)
#define DAT_0068c560 NFS4FD(char *, DAT_0068c560)
#define DAT_0068c564 NFS4FD(char *, DAT_0068c564)
#define DAT_0068c568 NFS4FC(char, DAT_0068c568)
#define DAT_0068c570 NFS4FC(char, DAT_0068c570)
#define DAT_0068c574 NFS4FC(char *, DAT_0068c574)
#define DAT_0068c57c NFS4FD(char *, DAT_0068c57c)
#define DAT_0068c580 NFS4FD(char *, DAT_0068c580)
#define DAT_0068c584 NFS4FD(char *, DAT_0068c584)
#define DAT_0068c588 NFS4FC(char *, DAT_0068c588)
#define DAT_0068c590 NFS4FC(char, DAT_0068c590)
#define DAT_0068c5b0 NFS4FC(char, DAT_0068c5b0)
#define DAT_0068c5c4 NFS4FD(char *, DAT_0068c5c4)
#define DAT_0068c5c8 NFS4FD(char *, DAT_0068c5c8)
#define DAT_0068c5cc NFS4FD(char *, DAT_0068c5cc)
#define DAT_0068c5d0 NFS4FC(char *, DAT_0068c5d0)
#define DAT_0068c5d8 NFS4FD(char *, DAT_0068c5d8)
#define DAT_0068c5dc NFS4FD(char *, DAT_0068c5dc)
#define DAT_0068c5e0 NFS4FD(char *, DAT_0068c5e0)
#define DAT_0068c5e4 NFS4FD(char *, DAT_0068c5e4)
#define DAT_0068c5e8 NFS4FD(char *, DAT_0068c5e8)
#define DAT_0068c5ec NFS4FD(char *, DAT_0068c5ec)
#define DAT_0068c5f0 NFS4FD(char *, DAT_0068c5f0)
#define DAT_0068c5f4 NFS4FD(char *, DAT_0068c5f4)
#define DAT_0068c5f8 NFS4FC(char *, DAT_0068c5f8)
#define DAT_0068c600 NFS4FC(char *, DAT_0068c600)
#define DAT_0068c60c NFS4FD(char *, DAT_0068c60c)
#define DAT_0068c610 NFS4FD(char *, DAT_0068c610)
#define DAT_0068c614 NFS4FD(char *, DAT_0068c614)
#define DAT_0068c618 NFS4FD(char *, DAT_0068c618)
#define DAT_0068c61c NFS4FD(char *, DAT_0068c61c)
#define g_gamelist NFS4FD(int, g_gamelist)
#define DAT_0068c624 NFS4FD(char *, DAT_0068c624)
#define DAT_0068c628 NFS4FD(char *, DAT_0068c628)
#define DAT_0068c62c NFS4FD(char *, DAT_0068c62c)
#define DAT_0068c630 NFS4FD(char *, DAT_0068c630)
#define g_sess_timer NFS4FD(int, g_sess_timer)
#define g_sess NFS4FD(short *, g_sess)
#define g_nmodems NFS4FD(int, g_nmodems)
#define g_modemnames NFS4FC(char, g_modemnames)
#define g_opt_mode NFS4FC(unsigned int, g_opt_mode)
#define g_track_prev NFS4FD(int, g_track_prev)
#define DAT_0068c810 NFS4FD(int, DAT_0068c810)
#define g_opt_a NFS4FD(int, g_opt_a)
#define g_opt_b NFS4FD(int, g_opt_b)
#define g_mg_tick NFS4FD(int, g_mg_tick)
#define g_cr_timer NFS4FD(int, g_cr_timer)
#define g_cr_slot NFS4FD(short, g_cr_slot)
#define g_cr_xmul NFS4FD(short, g_cr_xmul)
#define g_cr_ymul NFS4FC(short, g_cr_ymul)
#define g_ui_minigame_state NFS4FD(int, g_ui_minigame_state)
#define g_cr_click NFS4FD(int, g_cr_click)
#define g_cr_clicks NFS4FD(int, g_cr_clicks)
#define g_mg_active NFS4FD(int, g_mg_active)
#define g_ui_minigame_level NFS4FD(int, g_ui_minigame_level)
#define g_mg_score NFS4FD(int, g_mg_score)
#define g_mg_high NFS4FD(int, g_mg_high)
#define g_mg_lives NFS4FD(int, g_mg_lives)
#define g_mg_hits NFS4FD(int, g_mg_hits)
#define g_mg_hit NFS4FD(int, g_mg_hit)
#define g_mg_timer NFS4FD(int, g_mg_timer)
#define g_mg_px NFS4FD(int, g_mg_px)
#define g_mg_py NFS4FD(int, g_mg_py)
#define g_mg_missx NFS4FD(int, g_mg_missx)
#define g_mg_missy NFS4FC(int, g_mg_missy)
#define g_menu_screens NFS4FD(g_menu_screens_t, g_menu_screens)
#define g_menu_screen_count NFS4FD(int, g_menu_screen_count)
#define g_menu_entries NFS4FD(g_menu_entries_t, g_menu_entries)
#define g_cur_entry NFS4FD(int, g_cur_entry)
#define g_mnuload_string_pool NFS4FC(char, g_mnuload_string_pool)
#define g_pool_off NFS4FC(unsigned int, g_pool_off)
#define g_sld NFS4FC(unsigned char *, g_sld)
#define DAT_007266e8 NFS4FC(float, DAT_007266e8)
#define g_joy_prev_dev NFS4FD(int, g_joy_prev_dev)
#define DAT_0072672c NFS4FD(int, DAT_0072672c)
#define DAT_00726730 NFS4FC(unsigned int, DAT_00726730)
#define DAT_00726780 NFS4FC(int, DAT_00726780)
#define DAT_007267b4 NFS4FC(char, DAT_007267b4)
#define DAT_007267b8 NFS4FC(char, DAT_007267b8)
#define g_joy_cancel NFS4FC(int, g_joy_cancel)
#define g_ui_cursor_tick NFS4FD(int, g_ui_cursor_tick)
#define DAT_00726bc4 NFS4FD(char *, DAT_00726bc4)
#define DAT_00726bc8 NFS4FD(int, DAT_00726bc8)
#define DAT_00726bcc NFS4FD(int, DAT_00726bcc)
#define g_tip_kind NFS4FD(int, g_tip_kind)
#define g_tip_lastx NFS4FD(int, g_tip_lastx)
#define g_tip_lasty NFS4FD(int, g_tip_lasty)
#define g_tip_x NFS4FD(int, g_tip_x)
#define g_tip_y NFS4FD(int, g_tip_y)
#define g_tip_w NFS4FD(int, g_tip_w)
#define g_tip_h NFS4FD(int, g_tip_h)
#define g_tip_delay NFS4FD(int, g_tip_delay)
#define g_tip_alpha NFS4FD(int, g_tip_alpha)
#define g_ui_tip_text NFS4FD(unsigned char *, g_ui_tip_text)
#define g_ui_input_fresh NFS4FD(int, g_ui_input_fresh)
#define DAT_00726bfc NFS4FD(int, DAT_00726bfc)
#define DAT_00726c00 NFS4FD(int, DAT_00726c00)
#define DAT_00726c04 NFS4FD(int, DAT_00726c04)
#define DAT_00726c08 NFS4FD(int, DAT_00726c08)
#define DAT_00726c0c NFS4FD(int, DAT_00726c0c)
#define g_ui_active NFS4FC(unsigned char, g_ui_active)
#define g_ui_mode NFS4FD(int, g_ui_mode)
#define g_ui_close_cb NFS4FD(int, g_ui_close_cb)
#define DAT_00726c1c NFS4FD(int, DAT_00726c1c)
#define g_ui_msg_count NFS4FD(int, g_ui_msg_count)
#define g_ui_msg_strs NFS4FD(int, g_ui_msg_strs)
#define g_ui_button_disabled NFS4FC(int, g_ui_button_disabled)
#define g_ui_rect NFS4FC(float, g_ui_rect)
#define DAT_00726c60 NFS4FD(int, DAT_00726c60)
#define DAT_00726c64 NFS4FD(int, DAT_00726c64)
#define DAT_00726c68 NFS4FD(int, DAT_00726c68)
#define DAT_00726c6c NFS4FD(int, DAT_00726c6c)
#define DAT_00726c70 NFS4FD(int, DAT_00726c70)
#define DAT_00726c74 NFS4FD(int, DAT_00726c74)
#define DAT_00726c78 NFS4FD(int, DAT_00726c78)
#define DAT_00726c7c NFS4FD(int, DAT_00726c7c)
#define DAT_00726c80 NFS4FD(int, DAT_00726c80)
#define DAT_00726c84 NFS4FD(int, DAT_00726c84)
#define DAT_00726c88 NFS4FD(int, DAT_00726c88)
#define DAT_00726c8c NFS4FD(int, DAT_00726c8c)
#define DAT_00726c90 NFS4FD(int, DAT_00726c90)
#define DAT_00726c94 NFS4FD(int, DAT_00726c94)
#define DAT_00726c98 NFS4FD(int, DAT_00726c98)
#define g_ui_alpha NFS4FD(unsigned int, g_ui_alpha)
#define g_ui_button_rects NFS4FC(short, g_ui_button_rects)
#define g_ui_button_count NFS4FD(int, g_ui_button_count)
#define g_ui_button_texts NFS4FD(char * *, g_ui_button_texts)
#define g_ui_tip_btns NFS4FD(int, g_ui_tip_btns)
#define g_ui_col_cx NFS4FD(int, g_ui_col_cx)
#define DAT_00726d00 NFS4FD(int, DAT_00726d00)
#define DAT_00726d04 NFS4FD(int, DAT_00726d04)
#define DAT_00726d08 NFS4FC(unsigned char, DAT_00726d08)
#define g_ui_input_len NFS4FD(unsigned int, g_ui_input_len)
#define g_ui_input_max NFS4FC(unsigned int, g_ui_input_max)
#define g_ui_input_buffer NFS4FC(char, g_ui_input_buffer)
#define g_ui_input_init NFS4FD(unsigned char *, g_ui_input_init)
#define g_ui_extra_button_rects NFS4FD(int, g_ui_extra_button_rects)
#define DAT_00726e20 NFS4FC(short, DAT_00726e20)
#define g_ui_extra_button_count NFS4FD(int, g_ui_extra_button_count)
#define g_ui_extra_texts NFS4FD(char * *, g_ui_extra_texts)
#define g_ui_extra_state NFS4FD(int * *, g_ui_extra_state)
#define g_ui_tip_extra NFS4FD(int, g_ui_tip_extra)
#define g_list_sel NFS4FD(int, g_list_sel)
#define g_list_count NFS4FD(int, g_list_count)
#define g_list_rows NFS4FD(char * *, g_list_rows)
#define g_list_visible NFS4FD(int, g_list_visible)
#define g_list_first NFS4FD(int, g_list_first)
#define g_list_last NFS4FD(int, g_list_last)
#define g_list_dragging NFS4FD(int, g_list_dragging)
#define g_e7c NFS4FD(float, g_e7c)
#define g_e80 NFS4FD(float, g_e80)
#define g_e84 NFS4FD(float, g_e84)
#define g_e88 NFS4FD(float, g_e88)
#define g_e8c NFS4FD(float, g_e8c)
#define g_e90 NFS4FD(float, g_e90)
#define DAT_00726e94 NFS4FD(float, DAT_00726e94)
#define g_e98 NFS4FD(float, g_e98)
#define g_list_rowcb NFS4FD(int, g_list_rowcb)
#define DAT_00726ea0 NFS4FD(int, DAT_00726ea0)
#define DAT_00726ea4 NFS4FD(int, DAT_00726ea4)
#define g_list_phase NFS4FC(int, g_list_phase)
#define DAT_00726eb0 NFS4FD(char *, DAT_00726eb0)
#define DAT_00726eb4 NFS4FD(char *, DAT_00726eb4)
#define DAT_00726eb8 NFS4FD(char *, DAT_00726eb8)
#define DAT_00726ebc NFS4FD(char *, DAT_00726ebc)
#define DAT_00726ec0 NFS4FD(char *, DAT_00726ec0)
#define DAT_00726ec4 NFS4FD(char *, DAT_00726ec4)
#define DAT_00726ec8 NFS4FD(char *, DAT_00726ec8)
#define DAT_00726ecc NFS4FD(char *, DAT_00726ecc)
#define DAT_00726ed0 NFS4FD(char *, DAT_00726ed0)
#define DAT_00726ed4 NFS4FD(char *, DAT_00726ed4)
#define DAT_00726ed8 NFS4FD(char *, DAT_00726ed8)
#define DAT_00726edc NFS4FD(char *, DAT_00726edc)
#define DAT_00726ee0 NFS4FD(char *, DAT_00726ee0)
#define DAT_00726ee4 NFS4FD(char *, DAT_00726ee4)
#define DAT_00726ee8 NFS4FD(char *, DAT_00726ee8)
#define DAT_00726eec NFS4FD(char *, DAT_00726eec)
#define g_info_line0 NFS4FC(char, g_info_line0)
#define g_info_line1 NFS4FC(char, g_info_line1)
#define g_info_line2 NFS4FC(char, g_info_line2)
#define g_info_line3 NFS4FC(char, g_info_line3)
#define g_ui_save_type NFS4FD(int, g_ui_save_type)
#define g_save_type_shown NFS4FD(int, g_save_type_shown)
#define g_ui_save_list NFS4FC(int, g_ui_save_list)
#define g_save_path NFS4FC(char, g_save_path)
#define g_save_btn_delete NFS4FD(unsigned char *, g_save_btn_delete)
#define g_save_btn_load NFS4FD(unsigned char *, g_save_btn_load)
#define g_save_fn_save NFS4FD(int, g_save_fn_save)
#define g_save_fn_exists NFS4FD(int, g_save_fn_exists)
#define g_save_dlg_type NFS4FD(int, g_save_dlg_type)
#define g_saved NFS4FC(int, g_saved)
#define g_saved_master NFS4FD(int, g_saved_master)
#define DAT_007274dc NFS4FD(int, DAT_007274dc)
#define DAT_007274e0 NFS4FD(int, DAT_007274e0)
#define DAT_007274e4 NFS4FD(int, DAT_007274e4)
#define DAT_007274e8 NFS4FD(int, DAT_007274e8)
#define DAT_007274ec NFS4FC(int, DAT_007274ec)
#define g_gamma_applied NFS4FD(int, g_gamma_applied)
#define g_mode_ids NFS4FC(short, g_mode_ids)
#define DAT_00727524 NFS4FD(int, DAT_00727524)
#define DAT_00727528 NFS4FC(char, DAT_00727528)
#define DAT_0072753c NFS4FC(char, DAT_0072753c)
#define DAT_00728ab8 NFS4FC(int, DAT_00728ab8)
#define g_test_sortable NFS4FD(unsigned int, g_test_sortable)
#define DAT_00728b08 NFS4FD(int, DAT_00728b08)
#define g_sort_grid NFS4FD(int, g_sort_grid)
#define dlg_player NFS4FD(int, dlg_player)
#define dlg_view NFS4FD(int, dlg_view)
#define dlg_flag0 NFS4FD(int, dlg_flag0)
#define dlg_speedo NFS4FD(int, dlg_speedo)
#define dlg_tach NFS4FD(int, dlg_tach)
#define dlg_rear NFS4FD(int, dlg_rear)
#define dlg_map NFS4FD(int, dlg_map)
#define dlg_opp NFS4FD(int, dlg_opp)
#define dlg_cop NFS4FD(int, dlg_cop)
#define dlg_time NFS4FD(int, dlg_time)
#define dlg_damage NFS4FD(int, dlg_damage)
#define bak_rec_a NFS4FC(int, bak_rec_a)
#define bak_rec_b NFS4FC(int, bak_rec_b)
#define dlg_copy NFS4FC(int, dlg_copy)
#define DAT_00728c24 NFS4FD(int, DAT_00728c24)
#define DAT_00728c28 NFS4FD(int, DAT_00728c28)
#define DAT_00728c2c NFS4FD(int, DAT_00728c2c)
#define DAT_00728c30 NFS4FD(int, DAT_00728c30)
#define DAT_00728c34 NFS4FD(int, DAT_00728c34)
#define DAT_00728c38 NFS4FD(int, DAT_00728c38)
#define DAT_00728c3c NFS4FD(int, DAT_00728c3c)
#define DAT_00728c40 NFS4FD(int, DAT_00728c40)
#define DAT_00728c44 NFS4FD(int, DAT_00728c44)
#define DAT_00728c48 NFS4FD(int, DAT_00728c48)
#define DAT_00728c4c NFS4FD(int, DAT_00728c4c)
#define DAT_00728c50 NFS4FD(int, DAT_00728c50)
#define DAT_00728c54 NFS4FD(int, DAT_00728c54)
#define DAT_00728c58 NFS4FD(int, DAT_00728c58)
#define DAT_00728c5c NFS4FD(int, DAT_00728c5c)
#define DAT_00728c60 NFS4FD(int, DAT_00728c60)
#define DAT_00728c64 NFS4FD(int, DAT_00728c64)
#define DAT_00728c68 NFS4FD(int, DAT_00728c68)
#define DAT_00728c6c NFS4FD(int, DAT_00728c6c)
#define DAT_00728c70 NFS4FD(int, DAT_00728c70)
#define DAT_00728c74 NFS4FD(int, DAT_00728c74)
#define DAT_00728c78 NFS4FD(int, DAT_00728c78)
#define DAT_00728c7c NFS4FD(int, DAT_00728c7c)
#define DAT_00728c80 NFS4FD(int, DAT_00728c80)
#define DAT_00728c84 NFS4FD(int, DAT_00728c84)
#define DAT_00728c88 NFS4FD(int, DAT_00728c88)
#define DAT_00728c8c NFS4FD(int, DAT_00728c8c)
#define DAT_00728c90 NFS4FD(int, DAT_00728c90)
#define DAT_00728c94 NFS4FD(int, DAT_00728c94)
#define DAT_00728c98 NFS4FD(int, DAT_00728c98)
#define DAT_00728c9c NFS4FD(int, DAT_00728c9c)
#define DAT_00728ca0 NFS4FD(int, DAT_00728ca0)
#define DAT_00728ca4 NFS4FD(int, DAT_00728ca4)
#define DAT_00728ca8 NFS4FD(int, DAT_00728ca8)
#define DAT_00728cac NFS4FD(int, DAT_00728cac)
#define DAT_00728cb0 NFS4FD(int, DAT_00728cb0)
#define DAT_00728cb4 NFS4FD(int, DAT_00728cb4)
#define DAT_00728cb8 NFS4FD(int, DAT_00728cb8)
#define DAT_00728cbc NFS4FD(int, DAT_00728cbc)
#define DAT_00728cc0 NFS4FD(int, DAT_00728cc0)
#define g_lowres NFS4FD(int, g_lowres)
#define g_p1_has_cop NFS4FD(int, g_p1_has_cop)
#define g_p2_has_cop NFS4FD(int, g_p2_has_cop)
#define DAT_00728cd0 NFS4FD(int, DAT_00728cd0)
#define g_seg NFS4FD(int, g_seg)
#define g_playing NFS4FD(int, g_playing)
#define g_last_playing NFS4FD(int, g_last_playing)
#define DAT_00728ce0 NFS4FD(int, DAT_00728ce0)
#define g_started NFS4FC(int, g_started)
#define DAT_00728cf0 NFS4FC(char, DAT_00728cf0)
#define g_subtitle NFS4FC(char, g_subtitle)
#define DAT_00729270 NFS4FC(char *, DAT_00729270)
#define DAT_0072927c NFS4FD(char *, DAT_0072927c)
#define DAT_00729280 NFS4FD(char *, DAT_00729280)
#define g_fe_alt_render_mode NFS4FD(int, g_fe_alt_render_mode)
#define g_demo NFS4FD(int, g_demo)
#define DAT_0072928c NFS4FD(char *, DAT_0072928c)
#define g_cached_qfs NFS4FD(void *, g_cached_qfs)
#define g_cached_file NFS4FD(void *, g_cached_file)
#define g_cached_name NFS4FC(char, g_cached_name)
#define g_menu_result NFS4FD(int, g_menu_result)
#define g_menu_current_screen NFS4FD(g_menu_current_screen_t, g_menu_current_screen)
#define g_menu_screen_stack NFS4FC(g_menu_screen_stack_t, g_menu_screen_stack)
#define g_pump_result NFS4FD(int, g_pump_result)
#define g_escape_disabled NFS4FD(int, g_escape_disabled)
#define g_return_target NFS4FD(char *, g_return_target)
#define g_hint_x NFS4FD(int, g_hint_x)
#define g_hint_y NFS4FD(int, g_hint_y)
#define g_hint_w NFS4FD(int, g_hint_w)
#define g_hint_h NFS4FD(int, g_hint_h)
#define g_hint_delay NFS4FD(int, g_hint_delay)
#define g_hint_text NFS4FD(char *, g_hint_text)
#define g_hover_suspended NFS4FD(unsigned char, g_hover_suspended)
#define g_quit_confirmed NFS4FC(unsigned char, g_quit_confirmed)
#define g_panel_arg NFS4FD(int, g_panel_arg)
#define g_fxpart_particles NFS4FC(char, g_fxpart_particles)
#define DAT_00729ce0 NFS4FD(char *, DAT_00729ce0)
#define DAT_00729ce4 NFS4FD(char *, DAT_00729ce4)
#define DAT_00729ce8 NFS4FD(char *, DAT_00729ce8)
#define DAT_00729cec NFS4FD(char *, DAT_00729cec)
#define DAT_00729cf0 NFS4FD(char *, DAT_00729cf0)
#define DAT_00729cf4 NFS4FD(char *, DAT_00729cf4)
#define DAT_00729cf8 NFS4FD(char *, DAT_00729cf8)
#define DAT_00729cfc NFS4FD(char *, DAT_00729cfc)
#define DAT_00729d00 NFS4FC(char *, DAT_00729d00)
#define DAT_00729d10 NFS4FD(char *, DAT_00729d10)
#define DAT_00729d14 NFS4FD(char *, DAT_00729d14)
#define DAT_00729d18 NFS4FC(char *, DAT_00729d18)
#define g_ctrl_ok NFS4FD(int, g_ctrl_ok)
#define DAT_00729d38 NFS4FD(int, DAT_00729d38)
#define DAT_00729d3c NFS4FD(int, DAT_00729d3c)
#define DAT_00729d40 NFS4FD(int, DAT_00729d40)
#define DAT_00729d44 NFS4FD(int, DAT_00729d44)
#define DAT_00729d48 NFS4FC(int, DAT_00729d48)
#define DAT_00729d58 NFS4FD(int, DAT_00729d58)
#define DAT_00729d5c NFS4FD(int, DAT_00729d5c)
#define DAT_00729d60 NFS4FD(int, DAT_00729d60)
#define DAT_00729d64 NFS4FD(int, DAT_00729d64)
#define DAT_00729d68 NFS4FC(int, DAT_00729d68)
#define DAT_00729d78 NFS4FC(char, DAT_00729d78)
#define DAT_00729e78 NFS4FC(char, DAT_00729e78)
#define DAT_00729fc4 NFS4FC(int, DAT_00729fc4)
#define g_img_bar_l NFS4FD(int, g_img_bar_l)
#define g_img_bar_r NFS4FD(int, g_img_bar_r)
#define g_img_bar_g NFS4FD(int, g_img_bar_g)
#define g_img_fill_a NFS4FD(int, g_img_fill_a)
#define g_img_fill_b NFS4FD(int, g_img_fill_b)
#define g_img_frame NFS4FD(int, g_img_frame)
#define g_img_edge_bot NFS4FD(int, g_img_edge_bot)
#define g_img_edge_top NFS4FD(int, g_img_edge_top)
#define g_img_anim NFS4FC(int, g_img_anim)
#define g_anim_frame NFS4FD(int, g_anim_frame)
#define g_bar_color2 NFS4FC(unsigned int, g_bar_color2)
#define g_msg_ptrs NFS4FD(char *, g_msg_ptrs)
#define DAT_0072ae04 NFS4FC(char, DAT_0072ae04)
#define DAT_0072ae0c NFS4FC(char, DAT_0072ae0c)
#define DAT_0072ae10 NFS4FC(char, DAT_0072ae10)
#define DAT_0072ae18 NFS4FC(char, DAT_0072ae18)
#define DAT_0072ae20 NFS4FC(char, DAT_0072ae20)
#define g_results_flag10 NFS4FD(int, g_results_flag10)
#define g_cur_sheet NFS4FD(int, g_cur_sheet)
#define g_career_msg_ptr NFS4FD(char *, g_career_msg_ptr)
#define g_career_msg_end NFS4FC(char *, g_career_msg_end)
#define g_career_msg_buf NFS4FC(char, g_career_msg_buf)
#define g_sheet_summary NFS4FD(MenuEntry *, g_sheet_summary)
#define g_sheet_toggle NFS4FD(MenuEntry *, g_sheet_toggle)
#define g_sheet_cascade NFS4FD(MenuEntry *, g_sheet_cascade)
#define g_sheet_hp NFS4FD(MenuEntry *, g_sheet_hp)
#define g_sheet_records NFS4FD(MenuEntry *, g_sheet_records)
#define g_sheet_tourn NFS4FD(MenuEntry *, g_sheet_tourn)
#define g_sheet_cop NFS4FD(MenuEntry *, g_sheet_cop)
#define g_sheet_perf NFS4FD(MenuEntry *, g_sheet_perf)
#define g_speech_flags NFS4FC(int, g_speech_flags)
#define DAT_0072b3d8 NFS4FC(char *, DAT_0072b3d8)
#define DAT_0072b3e0 NFS4FC(char, DAT_0072b3e0)
#define g_rec_file NFS4FD(int *, g_rec_file)
#define g_rec_table NFS4FD(int *, g_rec_table)
#define g_rec_best NFS4FD(int *, g_rec_best)
#define g_img_weel NFS4FD(short, g_img_weel)
#define g_img_badg NFS4FD(short, g_img_badg)
#define g_rec_rank NFS4FC(short, g_rec_rank)
#define g_rec_key NFS4FD(int, g_rec_key)
#define g_rec_track NFS4FD(int, g_rec_track)
#define g_rec_variant NFS4FC(int, g_rec_variant)
#define g_rec_delbtn NFS4FC(MenuEntry *, g_rec_delbtn)
#define DAT_0072b420 NFS4FC(int, DAT_0072b420)
#define DAT_0072b428 NFS4FC(char, DAT_0072b428)
#define DAT_0072b448 NFS4FD(int *, DAT_0072b448)
#define DAT_0072b44c NFS4FD(int, DAT_0072b44c)
#define g_fe_repair_car_rec NFS4FD(g_fe_repair_car_rec_t, g_fe_repair_car_rec)
#define DAT_0072b4f8 NFS4FC(char, DAT_0072b4f8)
#define DAT_0072b508 NFS4FC(char, DAT_0072b508)
#define DAT_0072b548 NFS4FD(float, DAT_0072b548)
#define DAT_0072b54c NFS4FD(float, DAT_0072b54c)
#define DAT_0072b550 NFS4FD(float, DAT_0072b550)
#define DAT_0072b554 NFS4FD(float, DAT_0072b554)
#define DAT_0072b558 NFS4FD(float, DAT_0072b558)
#define DAT_0072b55c NFS4FD(float, DAT_0072b55c)
#define DAT_0072b560 NFS4FD(float, DAT_0072b560)
#define DAT_0072b564 NFS4FD(float, DAT_0072b564)
#define DAT_0072b568 NFS4FD(float, DAT_0072b568)
#define DAT_0072b56c NFS4FD(float, DAT_0072b56c)
#define DAT_0072b570 NFS4FD(float, DAT_0072b570)
#define DAT_0072b574 NFS4FD(float, DAT_0072b574)
#define DAT_0072b578 NFS4FD(float, DAT_0072b578)
#define DAT_0072b57c NFS4FD(float, DAT_0072b57c)
#define DAT_0072b580 NFS4FD(int, DAT_0072b580)
#define DAT_0072b584 NFS4FD(int, DAT_0072b584)
#define DAT_0072b588 NFS4FD(int, DAT_0072b588)
#define DAT_0072b58c NFS4FD(int, DAT_0072b58c)
#define DAT_0072b590 NFS4FD(int, DAT_0072b590)
#define DAT_0072b594 NFS4FD(int, DAT_0072b594)
#define DAT_0072b598 NFS4FD(int, DAT_0072b598)
#define DAT_0072b59c NFS4FD(int, DAT_0072b59c)
#define DAT_0072b5a0 NFS4FD(int, DAT_0072b5a0)
#define DAT_0072b5a4 NFS4FD(unsigned int, DAT_0072b5a4)
#define DAT_0072b5a8 NFS4FD(int, DAT_0072b5a8)
#define g_fe_last_scancode NFS4FD(int, g_fe_last_scancode)
#define g_fe_last_ascii NFS4FD(unsigned int, g_fe_last_ascii)
#define g_last_key NFS4FD(int, g_last_key)
#define g_gl_dblclick NFS4FD(int, g_gl_dblclick)
#define g_fe_cur_font NFS4FD(int, g_fe_cur_font)
#define DAT_0072b5c0 NFS4FD(int, DAT_0072b5c0)
#define DAT_0072b5c4 NFS4FD(int, DAT_0072b5c4)
#define DAT_0072b5c8 NFS4FD(int, DAT_0072b5c8)
#define DAT_0072b5cc NFS4FD(int, DAT_0072b5cc)
#define DAT_0072b5d0 NFS4FD(int, DAT_0072b5d0)
#define g_fe_block_arrows NFS4FD(int, g_fe_block_arrows)
#define DAT_0072b5d8 NFS4FD(int, DAT_0072b5d8)
#define DAT_0072b5dc NFS4FC(int, DAT_0072b5dc)
#define DAT_0072b640 NFS4FD(char *, DAT_0072b640)
#define DAT_0072b644 NFS4FC(char *, DAT_0072b644)
#define DAT_0072b64c NFS4FD(char *, DAT_0072b64c)
#define DAT_0072b650 NFS4FD(char *, DAT_0072b650)
#define DAT_0072b654 NFS4FC(char *, DAT_0072b654)
#define DAT_0072b65c NFS4FC(char *, DAT_0072b65c)
#define DAT_0072b664 NFS4FD(char *, DAT_0072b664)
#define DAT_0072b668 NFS4FD(char *, DAT_0072b668)
#define DAT_0072b66c NFS4FD(char *, DAT_0072b66c)
#define DAT_0072b670 NFS4FD(char *, DAT_0072b670)
#define DAT_0072b674 NFS4FD(char *, DAT_0072b674)
#define DAT_0072b678 NFS4FC(char *, DAT_0072b678)
#define DAT_0072b680 NFS4FD(char *, DAT_0072b680)
#define DAT_0072b684 NFS4FC(char *, DAT_0072b684)
#define DAT_0072b68c NFS4FD(char *, DAT_0072b68c)
#define DAT_0072b690 NFS4FC(char *, DAT_0072b690)
#define DAT_0072b698 NFS4FD(char *, DAT_0072b698)
#define DAT_0072b69c NFS4FC(char *, DAT_0072b69c)
#define DAT_0072b6a4 NFS4FD(char *, DAT_0072b6a4)
#define DAT_0072b6a8 NFS4FC(char *, DAT_0072b6a8)
#define DAT_0072b6bc NFS4FC(int, DAT_0072b6bc)
#define DAT_0072b6d0 NFS4FD(char *, DAT_0072b6d0)
#define DAT_0072b6d4 NFS4FC(char *, DAT_0072b6d4)
#define DAT_0072b6dc NFS4FD(char *, DAT_0072b6dc)
#define DAT_0072b6e0 NFS4FD(char *, DAT_0072b6e0)
#define DAT_0072b6e4 NFS4FC(char *, DAT_0072b6e4)
#define DAT_0072b6f0 NFS4FD(char *, DAT_0072b6f0)
#define DAT_0072b6f4 NFS4FD(char *, DAT_0072b6f4)
#define DAT_0072b6f8 NFS4FD(char *, DAT_0072b6f8)
#define DAT_0072b6fc NFS4FD(char *, DAT_0072b6fc)
#define g_namebuf NFS4FC(char, g_namebuf)
#define DAT_0072b800 NFS4FC(int, DAT_0072b800)
#define DAT_0072b810 NFS4FD(int, DAT_0072b810)
#define DAT_0072b814 NFS4FD(int, DAT_0072b814)
#define g_cmpclass NFS4FD(int, g_cmpclass)
#define DAT_0072b81c NFS4FD(int, DAT_0072b81c)
#define DAT_0072b820 NFS4FD(int, DAT_0072b820)
#define DAT_0072b824 NFS4FD(int, DAT_0072b824)
#define g_fe_scene_name NFS4FD(char *, g_fe_scene_name)
#define g_scenecar NFS4FD(int, g_scenecar)
#define g_scenecar2 NFS4FD(int, g_scenecar2)
#define g_statpage NFS4FD(unsigned int, g_statpage)
#define DAT_0072b838 NFS4FD(int, DAT_0072b838)
#define DAT_0072b83c NFS4FC(int, DAT_0072b83c)
#define DAT_0072b844 NFS4FD(int, DAT_0072b844)
#define g_cmpcar1 NFS4FD(int, g_cmpcar1)
#define g_cmpcar2 NFS4FD(int, g_cmpcar2)
#define DAT_0072b850 NFS4FD(int, DAT_0072b850)
#define DAT_0072b854 NFS4FD(int, DAT_0072b854)
#define DAT_0072b858 NFS4FD(int, DAT_0072b858)
#define DAT_0072b85c NFS4FD(int, DAT_0072b85c)
#define DAT_0072b860 NFS4FD(int, DAT_0072b860)
#define DAT_0072b864 NFS4FD(int, DAT_0072b864)
#define DAT_0072b868 NFS4FD(int, DAT_0072b868)
#define DAT_0072b86c NFS4FD(int, DAT_0072b86c)
#define DAT_0072b870 NFS4FD(int, DAT_0072b870)
#define DAT_0072b874 NFS4FD(int, DAT_0072b874)
#define DAT_0072b878 NFS4FC(int, DAT_0072b878)
#define DAT_0072b880 NFS4FC(char, DAT_0072b880)
#define DAT_0072b900 NFS4FC(char, DAT_0072b900)
#define DAT_0072b980 NFS4FD(int, DAT_0072b980)
#define g_fe_racers NFS4FD(g_fe_racers_t, g_fe_racers)
#define g_fe_racer_count NFS4FD(int, g_fe_racer_count)
#define g_racer_count1 NFS4FD(int, g_racer_count1)
#define g_hp_stage NFS4FD(int, g_hp_stage)
#define g_msg_id NFS4FD(int, g_msg_id)
#define DAT_00741414 NFS4FD(int, DAT_00741414)
#define DAT_00741418 NFS4FD(int, DAT_00741418)
#define DAT_0074141c NFS4FD(int, DAT_0074141c)
#define DAT_00741420 NFS4FD(int, DAT_00741420)
#define DAT_00741424 NFS4FD(int, DAT_00741424)
#define DAT_00741428 NFS4FD(int, DAT_00741428)
#define g_angle NFS4FD(int, g_angle)
#define g_pg_id NFS4FC(short, g_pg_id)
#define g_pg_u NFS4FC(short, g_pg_u)
#define g_pg_v NFS4FC(short, g_pg_v)
#define g_pg_x1 NFS4FC(short, g_pg_x1)
#define g_pg_y1 NFS4FC(short, g_pg_y1)
#define g_img_slot NFS4FD(short, g_img_slot)
#define g_flag_slot NFS4FC(short, g_flag_slot)
#define g_fade_val NFS4FD(int, g_fade_val)
#define g_fade_state NFS4FD(unsigned int, g_fade_state)
#define DAT_0074146c NFS4FD(int, DAT_0074146c)
#define DAT_00741470 NFS4FD(int, DAT_00741470)
#define g_event_shown NFS4FD(int, g_event_shown)
#define DAT_00741478 NFS4FD(int, DAT_00741478)
#define DAT_0074147c NFS4FD(int, DAT_0074147c)
#define g_dpad_img_a NFS4FC(int, g_dpad_img_a)
#define g_dpad_img_b NFS4FC(int, g_dpad_img_b)
#define g_dpad_base NFS4FD(int, g_dpad_base)
#define g_dpad_active NFS4FD(int, g_dpad_active)
#define g_msgbuf NFS4FC(char, g_msgbuf)
#define g_trans_time NFS4FD(int, g_trans_time)
#define g_pulse_next NFS4FD(int, g_pulse_next)
#define g_dd_lastscroll NFS4FD(int, g_dd_lastscroll)
#define g_pd_lastscroll NFS4FD(int, g_pd_lastscroll)
#define g_pl_opensel NFS4FD(int, g_pl_opensel)
#define g_trans_state NFS4FD(int, g_trans_state)
#define g_img_7419e8 NFS4FC(unsigned int, g_img_7419e8)
#define g_img_7419ea NFS4FD(short, g_img_7419ea)
#define g_layout_flag NFS4FD(int, g_layout_flag)
#define g_focus_flag NFS4FD(int, g_focus_flag)
#define g_pulse_phase NFS4FD(int, g_pulse_phase)
#define g_gl_lastclick NFS4FD(int, g_gl_lastclick)
#define g_gl_lastitem NFS4FD(int, g_gl_lastitem)
#define DAT_00741a00 NFS4FD(int, DAT_00741a00)
#define DAT_00741a04 NFS4FC(char, DAT_00741a04)
#define DAT_00741a08 NFS4FC(int, DAT_00741a08)
#define DAT_00741a40 NFS4FD(int, DAT_00741a40)
#define DAT_00741a44 NFS4FD(int, DAT_00741a44)
#define DAT_00741a48 NFS4FD(int, DAT_00741a48)
#define DAT_00741a4c NFS4FD(int, DAT_00741a4c)
#define DAT_00741a50 NFS4FD(float, DAT_00741a50)
#define DAT_00741a54 NFS4FD(float, DAT_00741a54)
#define DAT_00741a58 NFS4FC(int, DAT_00741a58)
#define g_name_go NFS4FC(char, g_name_go)
#define g_name_trk NFS4FC(char, g_name_trk)
#define g_name_car NFS4FC(char, g_name_car)
#define g_sel_car NFS4FD(int, g_sel_car)
#define DAT_00741b84 NFS4FD(int, DAT_00741b84)
#define DAT_00741b88 NFS4FD(int, DAT_00741b88)
#define DAT_00741b8c NFS4FD(int, DAT_00741b8c)
#define DAT_00741b90 NFS4FD(float, DAT_00741b90)
#define DAT_00741b94 NFS4FD(float, DAT_00741b94)
#define DAT_00741b98 NFS4FD(float, DAT_00741b98)
#define DAT_00741b9c NFS4FC(char, DAT_00741b9c)
#define g_car3d_tex_256 NFS4FD(int, g_car3d_tex_256)
#define g_car3d_car_tex NFS4FD(int, g_car3d_car_tex)
#define DAT_00741bb0 NFS4FD(int, DAT_00741bb0)
#define g_car3d_exhaust_tex NFS4FD(int, g_car3d_exhaust_tex)
#define g_glow_handle NFS4FD(int, g_glow_handle)
#define g_car3d_glow_tex NFS4FD(int, g_car3d_glow_tex)
#define DAT_00741bc0 NFS4FD(int, DAT_00741bc0)
#define DAT_00741bc4 NFS4FD(int, DAT_00741bc4)
#define DAT_00741bc8 NFS4FD(int, DAT_00741bc8)
#define g_car3d_3dobj_archive NFS4FD(short *, g_car3d_3dobj_archive)
#define g_bd0 NFS4FD(int, g_bd0)
#define DAT_00741bd4 NFS4FD(unsigned int, DAT_00741bd4)
#define DAT_00741bd8 NFS4FD(unsigned int, DAT_00741bd8)
#define DAT_00741bdc NFS4FD(unsigned int, DAT_00741bdc)
#define DAT_00741be0 NFS4FC(unsigned int, DAT_00741be0)
#define DAT_00741bf0 NFS4FC(char, DAT_00741bf0)
#define DAT_00741c10 NFS4FC(char, DAT_00741c10)
#define DAT_00741c30 NFS4FC(char, DAT_00741c30)
#define DAT_00741c70 NFS4FC(char, DAT_00741c70)
#define g_fog_amount NFS4FD(int, g_fog_amount)
#define g_fog_color NFS4FC(unsigned int, g_fog_color)
#define g_ffb_kick_cd NFS4FD(int, g_ffb_kick_cd)
#define g_ffb_dev NFS4FD(int, g_ffb_dev)
#define g_ffb_car NFS4FD(int, g_ffb_car)
#define g_ffb_airborne NFS4FD(int, g_ffb_airborne)
#define g_ffb_lowpoint NFS4FD(int, g_ffb_lowpoint)
#define DAT_00741cd4 NFS4FC(short, DAT_00741cd4)
#define g_ffb_vib_active NFS4FD(int, g_ffb_vib_active)
#define g_ffb_vib_type NFS4FD(int, g_ffb_vib_type)
#define g_ffb_vib_mag NFS4FD(int, g_ffb_vib_mag)
#define g_ffb_jolt_timer NFS4FD(int, g_ffb_jolt_timer)
#define g_ffb_cond_active NFS4FD(int, g_ffb_cond_active)
#define g_ffb_surface NFS4FD(int, g_ffb_surface)
#define g_ffb_kick_limit NFS4FD(int, g_ffb_kick_limit)
#define g_config_defaulted NFS4FD(int, g_config_defaulted)
#define DAT_00741d74 NFS4FD(int, DAT_00741d74)
#define DAT_00741d78 NFS4FD(int, DAT_00741d78)
#define DAT_00741d7c NFS4FD(int, DAT_00741d7c)
#define DAT_00741d80 NFS4FD(unsigned int, DAT_00741d80)
#define DAT_00741d84 NFS4FD(unsigned int, DAT_00741d84)
#define g_used_tables NFS4FC(unsigned char, g_used_tables)
#define DAT_00742188 NFS4FC(int, DAT_00742188)
#define DAT_00742198 NFS4FC(int, DAT_00742198)
#define DAT_007421a8 NFS4FC(int, DAT_007421a8)
#define g_rec_buf NFS4FC(unsigned char, g_rec_buf)
#define g_last_rec NFS4FD(int, g_last_rec)
#define g_rec_array NFS4FC(unsigned char, g_rec_array)
#define g_loaded_hdr NFS4FC(unsigned char, g_loaded_hdr)
#define g_loaded_count NFS4FD(int, g_loaded_count)
#define g_loaded_array NFS4FC(unsigned char, g_loaded_array)
#define g_loaded_flag NFS4FD(int, g_loaded_flag)
#define g_backup_hdr NFS4FC(char, g_backup_hdr)
#define DAT_007c3c08 NFS4FD(int, DAT_007c3c08)
#define DAT_007c3c0c NFS4FD(int, DAT_007c3c0c)
#define g_lang NFS4FD(int, g_lang)
#define DAT_007c3c14 NFS4FD(int, DAT_007c3c14)
#define g_islan NFS4FD(int, g_islan)
#define DAT_007c3c1c NFS4FC(char, DAT_007c3c1c)
#define g_password NFS4FC(char, g_password)
#define g_port NFS4FD(int, g_port)
#define g_modem NFS4FD(int, g_modem)
#define g_phone NFS4FC(char, g_phone)
#define g_addr NFS4FC(char, g_addr)
#define g_cam_slot0 NFS4FD(int, g_cam_slot0)
#define g_cam_slot1 NFS4FD(int, g_cam_slot1)
#define g_cam_slot2 NFS4FD(int, g_cam_slot2)
#define g_cam_slot3 NFS4FD(int, g_cam_slot3)
#define g_cycle_modes NFS4FD(int, g_cycle_modes)
#define DAT_007c3cac NFS4FD(int, DAT_007c3cac)
#define g_mode_enabled NFS4FD(int, g_mode_enabled)
#define DAT_007c3cb4 NFS4FD(int, DAT_007c3cb4)
#define DAT_007c3cb8 NFS4FD(int, DAT_007c3cb8)
#define DAT_007c3cbc NFS4FD(int, DAT_007c3cbc)
#define g_cr_paused NFS4FD(int, g_cr_paused)
#define g_cr_enabled NFS4FD(int, g_cr_enabled)
#define g_cr_scroll NFS4FD(int, g_cr_scroll)
#define g_ui_credits_index NFS4FD(int, g_ui_credits_index)
#define DAT_007c3cd0 NFS4FC(int, DAT_007c3cd0)
#define DAT_007c3cd8 NFS4FD(int, DAT_007c3cd8)
#define g_audio_opt_a NFS4FD(int, g_audio_opt_a)
#define g_audio_opt_b NFS4FD(int, g_audio_opt_b)
#define g_cd_mode NFS4FD(int, g_cd_mode)
#define g_audio_game_track NFS4FD(int, g_audio_game_track)
#define g_audio_cd_track_game NFS4FD(int, g_audio_cd_track_game)
#define g_music_vol NFS4FD(int, g_music_vol)
#define g_audio_menu_state NFS4FD(int, g_audio_menu_state)
#define g_audio_cd_track_menu NFS4FD(int, g_audio_cd_track_menu)
#define g_audio_music_vol_b NFS4FD(int, g_audio_music_vol_b)
#define g_sfx_volume NFS4FD(int, g_sfx_volume)
#define g_set_vol_d04 NFS4FD(int, g_set_vol_d04)
#define g_set_vol_d08 NFS4FD(int, g_set_vol_d08)
#define g_audio_out_mode NFS4FD(int, g_audio_out_mode)
#define g_cardb_audio_slot_a NFS4FD(int, g_cardb_audio_slot_a)
#define g_audio_slot_b NFS4FD(int, g_audio_slot_b)
#define g_audio_slot_c NFS4FD(int, g_audio_slot_c)
#define DAT_007c3d1c NFS4FD(int, DAT_007c3d1c)
#define DAT_007c3d20 NFS4FD(int, DAT_007c3d20)
#define g_sel_w NFS4FD(int, g_sel_w)
#define g_sel_h NFS4FD(int, g_sel_h)
#define DAT_007c3d2c NFS4FD(int, DAT_007c3d2c)
#define DAT_007c3d30 NFS4FD(int, DAT_007c3d30)
#define DAT_007c3d34 NFS4FD(int, DAT_007c3d34)
#define g_flag_7c3d38 NFS4FD(int, g_flag_7c3d38)
#define g_cfg_7c3d3c NFS4FD(int, g_cfg_7c3d3c)
#define DAT_007c3d40 NFS4FD(int, DAT_007c3d40)
#define g_glow_disable NFS4FD(int, g_glow_disable)
#define g_cfg_7c3d48 NFS4FD(int, g_cfg_7c3d48)
#define DAT_007c3d4c NFS4FD(int, DAT_007c3d4c)
#define g_fov_mode NFS4FD(int, g_fov_mode)
#define g_buffers NFS4FD(int, g_buffers)
#define DAT_007c3d58 NFS4FD(int, DAT_007c3d58)
#define g_fov_wide NFS4FD(int, g_fov_wide)
#define g_state_2e NFS4FD(int, g_state_2e)
#define g_cfg_7c3d64 NFS4FD(int, g_cfg_7c3d64)
#define g_hud_view_state NFS4FD(int, g_hud_view_state)
#define g_hud_mode NFS4FD(int, g_hud_mode)
#define rs_cfg_3d70 NFS4FD(int, rs_cfg_3d70)
#define DAT_007c3d74 NFS4FD(int, DAT_007c3d74)
#define DAT_007c3d78 NFS4FD(int, DAT_007c3d78)
#define DAT_007c3d7c NFS4FD(int, DAT_007c3d7c)
#define g_view_ok NFS4FD(unsigned int, g_view_ok)
#define DAT_007c3d84 NFS4FD(int, DAT_007c3d84)
#define DAT_007c3d88 NFS4FC(int, DAT_007c3d88)
#define DAT_007c3db0 NFS4FD(float, DAT_007c3db0)
#define DAT_007c3db4 NFS4FD(int, DAT_007c3db4)
#define DAT_007c3db8 NFS4FC(int, DAT_007c3db8)
#define rs_cam_cfg NFS4FC(int, rs_cam_cfg)
#define g_hud_p1 NFS4FD(int, g_hud_p1)
#define DAT_007c3dcc NFS4FC(int, DAT_007c3dcc)
#define DAT_007c3dd8 NFS4FD(int, DAT_007c3dd8)
#define DAT_007c3ddc NFS4FC(int, DAT_007c3ddc)
#define DAT_007c3de4 NFS4FD(int, DAT_007c3de4)
#define DAT_007c3de8 NFS4FC(int, DAT_007c3de8)
#define DAT_007c3e10 NFS4FD(float, DAT_007c3e10)
#define DAT_007c3e14 NFS4FC(int, DAT_007c3e14)
#define DAT_007c3e20 NFS4FC(int, DAT_007c3e20)
#define g_hud_p2 NFS4FD(int, g_hud_p2)
#define DAT_007c3e2c NFS4FC(int, DAT_007c3e2c)
#define DAT_007c3e38 NFS4FD(int, DAT_007c3e38)
#define DAT_007c3e3c NFS4FC(int, DAT_007c3e3c)
#define DAT_007c3e44 NFS4FD(int, DAT_007c3e44)
#define DAT_007c3e48 NFS4FC(int, DAT_007c3e48)
#define DAT_007c3e70 NFS4FD(float, DAT_007c3e70)
#define DAT_007c3e74 NFS4FC(int, DAT_007c3e74)
#define g_dev_base NFS4FC(unsigned char, g_dev_base)
#define DAT_007c3e8c NFS4FC(char, DAT_007c3e8c)
#define g_master_val NFS4FC(int, g_master_val)
#define g_ffb_set_kick NFS4FD(int, g_ffb_set_kick)
#define g_ffb_set_surf NFS4FD(int, g_ffb_set_surf)
#define g_ffb_set_rpm NFS4FD(int, g_ffb_set_rpm)
#define g_ffb_set_cond_a NFS4FD(unsigned int, g_ffb_set_cond_a)
#define g_ffb_set_cond_b NFS4FD(unsigned int, g_ffb_set_cond_b)
#define g_joy_ndev NFS4FD(int, g_joy_ndev)
#define DAT_007c4720 NFS4FD(int, DAT_007c4720)
#define g_settings_1p NFS4FC(unsigned char, g_settings_1p)
#define g_settings_2p NFS4FC(unsigned char, g_settings_2p)
#define g_settings_2p_b NFS4FC(unsigned char, g_settings_2p_b)
#define g_final_unlock NFS4FD(int, g_final_unlock)
#define DAT_007c480c NFS4FC(unsigned char, DAT_007c480c)
#define g_s_mask_4810 NFS4FC(unsigned int, g_s_mask_4810)
#define g_s_mask_4818 NFS4FC(unsigned int, g_s_mask_4818)
#define g_s_mask_4824 NFS4FC(unsigned int, g_s_mask_4824)
#define g_hp_table NFS4FC(char, g_hp_table)
#define g_best_lap NFS4FC(int, g_best_lap)
#define g_gamename NFS4FC(char, g_gamename)
#define DAT_007c4b3c NFS4FD(int, DAT_007c4b3c)
#define g_cur_caridx NFS4FD(int, g_cur_caridx)
#define DAT_007c4b44 NFS4FD(int, DAT_007c4b44)
#define cl_my_flag48 NFS4FD(int, cl_my_flag48)
#define g_s_val_b4c NFS4FD(int, g_s_val_b4c)
#define cl_my_col0 NFS4FD(unsigned char, cl_my_col0)
#define cl_my_col1 NFS4FD(unsigned char, cl_my_col1)
#define cl_my_col2 NFS4FD(unsigned char, cl_my_col2)
#define cl_my_col3 NFS4FD(unsigned char, cl_my_col3)
#define g_stat_a NFS4FD(int, g_stat_a)
#define DAT_007c4b58 NFS4FD(int, DAT_007c4b58)
#define DAT_007c4b5c NFS4FD(int, DAT_007c4b5c)
#define g_confirm_a NFS4FD(int, g_confirm_a)
#define g_sel_data_p1 NFS4FC(int, g_sel_data_p1)
#define g_player_id NFS4FD(int, g_player_id)
#define g_name2 NFS4FC(char, g_name2)
#define g_s_carsel2 NFS4FC(int, g_s_carsel2)
#define DAT_007c4b9c NFS4FD(int, DAT_007c4b9c)
#define g_s_val_ba0 NFS4FD(int, g_s_val_ba0)
#define DAT_007c4ba4 NFS4FD(char, DAT_007c4ba4)
#define DAT_007c4ba5 NFS4FD(char, DAT_007c4ba5)
#define DAT_007c4ba6 NFS4FD(char, DAT_007c4ba6)
#define DAT_007c4ba7 NFS4FD(char, DAT_007c4ba7)
#define g_stat_b NFS4FD(int, g_stat_b)
#define DAT_007c4bac NFS4FC(char, DAT_007c4bac)
#define DAT_007c4bb0 NFS4FC(char, DAT_007c4bb0)
#define g_confirm_b NFS4FD(int, g_confirm_b)
#define g_sel_data_p2 NFS4FC(int, g_sel_data_p2)
#define DAT_007c4bd8 NFS4FD(int, DAT_007c4bd8)
#define DAT_007c4bdc NFS4FD(int, DAT_007c4bdc)
#define DAT_007c4be0 NFS4FC(char, DAT_007c4be0)
#define g_net NFS4FD(int, g_net)
#define g_be8 NFS4FD(int, g_be8)
#define g_conntype NFS4FD(int, g_conntype)
#define g_rand_seed NFS4FD(unsigned int, g_rand_seed)
#define g_trackmode NFS4FD(int, g_trackmode)
#define g_ko_ev_b NFS4FD(short, g_ko_ev_b)
#define g_t_bfa NFS4FC(short, g_t_bfa)
#define g_t_c1a NFS4FC(short, g_t_c1a)
#define g_ko_ev_a NFS4FD(short, g_ko_ev_a)
#define g_t_c3c NFS4FC(short, g_t_c3c)
#define g_t_c5c NFS4FC(short, g_t_c5c)
#define g_t_c7c NFS4FC(short, g_t_c7c)
#define g_opt_c9c NFS4FD(int, g_opt_c9c)
#define g_lap_mode NFS4FD(int, g_lap_mode)
#define g_pursuit NFS4FD(int, g_pursuit)
#define DAT_007c4ca8 NFS4FD(int, DAT_007c4ca8)
#define DAT_007c4cac NFS4FD(int, DAT_007c4cac)
#define DAT_007c4cb0 NFS4FD(unsigned char, DAT_007c4cb0)
#define DAT_007c4cb1 NFS4FD(unsigned char, DAT_007c4cb1)
#define g_net_byte NFS4FD(unsigned char, g_net_byte)
#define DAT_007c4cb3 NFS4FD(unsigned char, DAT_007c4cb3)
#define g_cb4 NFS4FD(int, g_cb4)
#define g_cb8 NFS4FD(int, g_cb8)
#define g_cbc NFS4FD(int, g_cbc)
#define g_cc0 NFS4FD(int, g_cc0)
#define g_cc4 NFS4FD(int, g_cc4)
#define g_tune_nitro NFS4FD(int, g_tune_nitro)
#define g_rbody_sim_flag NFS4FD(int, g_rbody_sim_flag)
#define DAT_007c4cd0 NFS4FD(int, DAT_007c4cd0)
#define g_damage_mode NFS4FD(int, g_damage_mode)
#define g_hp_mode NFS4FD(int, g_hp_mode)
#define g_cur_carid NFS4FD(int, g_cur_carid)
#define g_tier_id NFS4FD(int, g_tier_id)
#define g_track NFS4FD(int, g_track)
#define g_opt_ce8 NFS4FD(int, g_opt_ce8)
#define g_lap_count NFS4FD(int, g_lap_count)
#define g_reverse_dir NFS4FD(int, g_reverse_dir)
#define g_mirror NFS4FD(int, g_mirror)
#define g_opt_mir NFS4FD(int, g_opt_mir)
#define g_opt_dir NFS4FD(int, g_opt_dir)
#define g_opt_d00 NFS4FD(int, g_opt_d00)
#define g_opt_d04 NFS4FC(int, g_opt_d04)
#define g_opt_d0c NFS4FD(int, g_opt_d0c)
#define g_opt_d10 NFS4FD(int, g_opt_d10)
#define g_mode_d14 NFS4FD(int, g_mode_d14)
#define g_mode_d18 NFS4FD(int, g_mode_d18)
#define g_level_min NFS4FD(int, g_level_min)
#define g_level_max NFS4FD(int, g_level_max)
#define g_local_slot NFS4FD(int, g_local_slot)
#define g_local_slot2 NFS4FD(int, g_local_slot2)
#define DAT_007c4d2c NFS4FD(int, DAT_007c4d2c)
#define g_flags_d30 NFS4FC(unsigned char, g_flags_d30)
#define DAT_007c4d34 NFS4FD(int, DAT_007c4d34)
#define g_opt_d38 NFS4FD(int, g_opt_d38)
#define g_d4d3c NFS4FD(int, g_d4d3c)
#define g_net_flag_7c4d40 NFS4FD(int, g_net_flag_7c4d40)
#define g_cdb_racer_count NFS4FD(int, g_cdb_racer_count)
#define g_net_slots NFS4FD(int, g_net_slots)
#define g_ai_car_limit NFS4FD(int, g_ai_car_limit)
#define DAT_007c4d50 NFS4FD(int, DAT_007c4d50)
#define g_ai_car_count NFS4FD(int, g_ai_car_count)
#define DAT_007c4d58 NFS4FD(int, DAT_007c4d58)
#define g_num_traffic NFS4FD(int, g_num_traffic)
#define g_num_copters NFS4FD(int, g_num_copters)
#define g_racer_setups NFS4FD(g_racer_setups_t, g_racer_setups)
#define g_start_order NFS4FC(int, g_start_order)
#define DAT_007c54a8 NFS4FD(float, DAT_007c54a8)
#define DAT_007c54ac NFS4FD(float, DAT_007c54ac)
#define DAT_007c54b0 NFS4FD(float, DAT_007c54b0)
#define DAT_007c54b4 NFS4FD(int, DAT_007c54b4)
#define DAT_007c54b8 NFS4FD(int, DAT_007c54b8)
#define DAT_007c54bc NFS4FD(int, DAT_007c54bc)
#define DAT_007c54c0 NFS4FC(int, DAT_007c54c0)
#define DAT_007c5ae8 NFS4FC(char, DAT_007c5ae8)
#define DAT_007c6010 NFS4FC(char, DAT_007c6010)
#define DAT_007c60a0 NFS4FC(char, DAT_007c60a0)
#define DAT_007c72a0 NFS4FC(char, DAT_007c72a0)
#define DAT_007c84a0 NFS4FD(int, DAT_007c84a0)
#define DAT_007c84a4 NFS4FD(int, DAT_007c84a4)
#define DAT_007c84a8 NFS4FD(int, DAT_007c84a8)
#define DAT_007c84ac NFS4FD(float, DAT_007c84ac)
#define DAT_007c84b0 NFS4FD(float, DAT_007c84b0)
#define DAT_007c84b4 NFS4FD(float, DAT_007c84b4)
#define DAT_007c84b8 NFS4FD(float, DAT_007c84b8)
#define DAT_007c84bc NFS4FD(float, DAT_007c84bc)
#define DAT_007c84c0 NFS4FD(unsigned char, DAT_007c84c0)
#define DAT_007c84c1 NFS4FD(unsigned char, DAT_007c84c1)
#define DAT_007c84c2 NFS4FC(unsigned char, DAT_007c84c2)
#define DAT_007c84c4 NFS4FD(unsigned char, DAT_007c84c4)
#define DAT_007c84c5 NFS4FD(unsigned char, DAT_007c84c5)
#define DAT_007c84c6 NFS4FC(unsigned char, DAT_007c84c6)
#define DAT_007c84c8 NFS4FD(unsigned char, DAT_007c84c8)
#define DAT_007c84c9 NFS4FD(unsigned char, DAT_007c84c9)
#define DAT_007c84ca NFS4FC(unsigned char, DAT_007c84ca)
#define DAT_007c84cc NFS4FC(unsigned int, DAT_007c84cc)
#define DAT_007c84cd NFS4FD(unsigned char, DAT_007c84cd)
#define DAT_007c84ce NFS4FC(unsigned char, DAT_007c84ce)
#define DAT_007c84d0 NFS4FC(unsigned int, DAT_007c84d0)
#define DAT_007c850c NFS4FD(unsigned int, DAT_007c850c)
#define DAT_007c8510 NFS4FD(unsigned char, DAT_007c8510)
#define DAT_007c8511 NFS4FD(unsigned char, DAT_007c8511)
#define DAT_007c8512 NFS4FC(unsigned char, DAT_007c8512)
#define DAT_007c8514 NFS4FD(unsigned char, DAT_007c8514)
#define DAT_007c8515 NFS4FD(unsigned char, DAT_007c8515)
#define DAT_007c8516 NFS4FC(unsigned char, DAT_007c8516)
#define DAT_007c8518 NFS4FD(float, DAT_007c8518)
#define DAT_007c851c NFS4FC(char, DAT_007c851c)
#define DAT_007c857c NFS4FD(float, DAT_007c857c)
#define DAT_007c8580 NFS4FD(int, DAT_007c8580)
#define DAT_007c8584 NFS4FD(int, DAT_007c8584)
#define DAT_007c8588 NFS4FD(float, DAT_007c8588)
#define DAT_007c858c NFS4FD(int, DAT_007c858c)
#define DAT_007c8590 NFS4FD(int, DAT_007c8590)
#define DAT_007c8594 NFS4FD(int, DAT_007c8594)
#define DAT_007c8598 NFS4FD(float, DAT_007c8598)
#define DAT_007c859c NFS4FD(float, DAT_007c859c)
#define DAT_007c85a0 NFS4FD(float, DAT_007c85a0)
#define DAT_007c85a4 NFS4FD(int, DAT_007c85a4)
#define DAT_007c85a8 NFS4FD(int, DAT_007c85a8)
#define DAT_007c85ac NFS4FC(char, DAT_007c85ac)
#define DAT_007c85b8 NFS4FD(float, DAT_007c85b8)
#define DAT_007c85bc NFS4FD(float, DAT_007c85bc)
#define DAT_007c85c0 NFS4FD(int, DAT_007c85c0)
#define DAT_007c85c4 NFS4FD(int, DAT_007c85c4)
#define DAT_007c85c8 NFS4FD(int, DAT_007c85c8)
#define DAT_007c85cc NFS4FC(unsigned char, DAT_007c85cc)
#define DAT_007c85d0 NFS4FD(unsigned int, DAT_007c85d0)
#define DAT_007c85d4 NFS4FD(unsigned int, DAT_007c85d4)
#define DAT_007c85d8 NFS4FD(int, DAT_007c85d8)
#define DAT_007c85dc NFS4FD(int, DAT_007c85dc)
#define g_sky_lightning_chance NFS4FD(int, g_sky_lightning_chance)
#define g_sky_lightning_interval NFS4FD(int, g_sky_lightning_interval)
#define DAT_007c85e8 NFS4FD(float, DAT_007c85e8)
#define DAT_007c85ec NFS4FD(unsigned char, DAT_007c85ec)
#define DAT_007c85ed NFS4FD(unsigned char, DAT_007c85ed)
#define DAT_007c85ee NFS4FC(unsigned char, DAT_007c85ee)
#define DAT_007c85f0 NFS4FD(int, DAT_007c85f0)
#define DAT_007c85f4 NFS4FD(int, DAT_007c85f4)
#define DAT_007c85f8 NFS4FC(unsigned char, DAT_007c85f8)
#define g_sky_sun_loaded NFS4FD(int, g_sky_sun_loaded)
#define DAT_007c8a7c NFS4FD(float, DAT_007c8a7c)
#define DAT_007c8a80 NFS4FD(float, DAT_007c8a80)
#define DAT_007c8a84 NFS4FD(float, DAT_007c8a84)
#define DAT_007c8a88 NFS4FD(float, DAT_007c8a88)
#define DAT_007c8a8c NFS4FD(float, DAT_007c8a8c)
#define DAT_007c8a90 NFS4FD(float, DAT_007c8a90)
#define DAT_007c8a94 NFS4FD(float, DAT_007c8a94)
#define DAT_007c8a98 NFS4FD(int, DAT_007c8a98)
#define DAT_007c8a9c NFS4FD(int, DAT_007c8a9c)
#define g_sky_sun_in_front NFS4FD(int, g_sky_sun_in_front)
#define DAT_007c8aa4 NFS4FD(float, DAT_007c8aa4)
#define DAT_007c8aa8 NFS4FD(float, DAT_007c8aa8)
#define DAT_007c8aac NFS4FD(float, DAT_007c8aac)
#define DAT_007c8ab0 NFS4FD(float, DAT_007c8ab0)
#define DAT_007c8ab4 NFS4FD(int, DAT_007c8ab4)
#define DAT_007c8ab8 NFS4FD(float, DAT_007c8ab8)
#define DAT_007c8abc NFS4FD(int, DAT_007c8abc)
#define DAT_007c8ac0 NFS4FD(unsigned char, DAT_007c8ac0)
#define DAT_007c8ac1 NFS4FD(unsigned char, DAT_007c8ac1)
#define DAT_007c8ac2 NFS4FC(unsigned char, DAT_007c8ac2)
#define DAT_007c8ac4 NFS4FC(char, DAT_007c8ac4)
#define DAT_007c8ad0 NFS4FC(char, DAT_007c8ad0)
#define DAT_007c8adc NFS4FC(unsigned int, DAT_007c8adc)
#define DAT_007c8b20 NFS4FC(float, DAT_007c8b20)
#define g_bg_b NFS4FD(unsigned char, g_bg_b)
#define g_bg_g NFS4FD(unsigned char, g_bg_g)
#define g_bg_r NFS4FD(unsigned char, g_bg_r)
#define DAT_007c8b67 NFS4FD(unsigned char, DAT_007c8b67)
#define DAT_007c8b68 NFS4FC(float, DAT_007c8b68)
#define DAT_007c9354 NFS4FC(float, DAT_007c9354)
#define DAT_007c9b40 NFS4FC(unsigned char, DAT_007c9b40)
#define DAT_007cb060 NFS4FD(unsigned int, DAT_007cb060)
#define DAT_007cb064 NFS4FD(int, DAT_007cb064)
#define DAT_007cb068 NFS4FD(unsigned int, DAT_007cb068)
#define g_scale_title NFS4FD(float, g_scale_title)
#define g_scale_a NFS4FD(float, g_scale_a)
#define g_scale_b NFS4FD(float, g_scale_b)
#define g_scale_msg NFS4FD(float, g_scale_msg)
#define mm_b07c NFS4FD(float, mm_b07c)
#define mm_b080 NFS4FD(float, mm_b080)
#define DAT_007cb084 NFS4FD(float, DAT_007cb084)
#define mm_b088 NFS4FD(float, mm_b088)
#define mm_b08c NFS4FD(float, mm_b08c)
#define DAT_007cb090 NFS4FC(int, DAT_007cb090)
#define DAT_007cb092 NFS4FD(unsigned short, DAT_007cb092)
#define g_tex_ui NFS4FC(int, g_tex_ui)
#define DAT_007cb09c NFS4FD(int, DAT_007cb09c)
#define g_tex_default NFS4FC(int, g_tex_default)
#define DAT_007cb0a8 NFS4FD(int, DAT_007cb0a8)
#define g_tex_alt NFS4FC(int, g_tex_alt)
#define DAT_007cb0b4 NFS4FD(int, DAT_007cb0b4)
#define mm_b0b8 NFS4FD(int, mm_b0b8)
#define g_hud_layout_pos NFS4FC(char, g_hud_layout_pos)
#define g_hud_layout_rects NFS4FC(char, g_hud_layout_rects)
#define g_clip_t_u NFS4FD(float, g_clip_t_u)
#define g_clip_c NFS4FD(float, g_clip_c)
#define g_rects NFS4FC(float *, g_rects)
#define g_dash_loaded NFS4FD(int, g_dash_loaded)
#define g_dash_model NFS4FD(g_dash_model_t, g_dash_model)
#define DAT_007cbad4 NFS4FD(int, DAT_007cbad4)
#define DAT_007cbad8 NFS4FD(int, DAT_007cbad8)
#define g_dash_pix_off NFS4FC(unsigned char, g_dash_pix_off)
#define g_dash_pix_on NFS4FC(unsigned char, g_dash_pix_on)
#define DAT_0080badc NFS4FD(float, DAT_0080badc)
#define DAT_0080bae0 NFS4FD(float, DAT_0080bae0)
#define DAT_0080bae4 NFS4FD(float, DAT_0080bae4)
#define DAT_0080bae8 NFS4FC(float, DAT_0080bae8)
#define DAT_0080baf0 NFS4FD(float, DAT_0080baf0)
#define DAT_0080baf4 NFS4FD(float, DAT_0080baf4)
#define DAT_0080baf8 NFS4FD(float, DAT_0080baf8)
#define DAT_0080bafc NFS4FD(float, DAT_0080bafc)
#define DAT_0080bb00 NFS4FD(float, DAT_0080bb00)
#define DAT_0080bb04 NFS4FD(float, DAT_0080bb04)
#define DAT_0080bb08 NFS4FD(float, DAT_0080bb08)
#define DAT_0080bb0f NFS4FD(char, DAT_0080bb0f)
#define DAT_0080bb10 NFS4FC(char, DAT_0080bb10)
#define DAT_0080bb30 NFS4FC(float, DAT_0080bb30)
#define DAT_0080e0b0 NFS4FC(float, DAT_0080e0b0)
#define DAT_00810630 NFS4FC(int, DAT_00810630)
#define DAT_00810638 NFS4FC(char, DAT_00810638)
#define DAT_00810648 NFS4FC(int, DAT_00810648)
#define g_hud_standings_count NFS4FD(int, g_hud_standings_count)
#define DAT_008108bc NFS4FC(unsigned int, DAT_008108bc)
#define DAT_008108d4 NFS4FC(unsigned int, DAT_008108d4)
#define g_target_setup NFS4FC(int, g_target_setup)
#define g_target_unk NFS4FC(int, g_target_unk)
#define DAT_00810abc NFS4FC(char, DAT_00810abc)
#define DAT_00810ae0 NFS4FC(int, DAT_00810ae0)
#define mm_pts NFS4FC(float, mm_pts)
#define mm_npts NFS4FD(int, mm_npts)
#define mm_norm_scale NFS4FD(float, mm_norm_scale)
#define mm_off_x NFS4FD(float, mm_off_x)
#define mm_off_z NFS4FD(float, mm_off_z)
#define mm_rect NFS4FC(float, mm_rect)
#define mm_lines NFS4FC(int, mm_lines)
#define mm_sin NFS4FD(float, mm_sin)
#define mm_cos NFS4FD(float, mm_cos)
#define mm_cx NFS4FC(float, mm_cx)
#define mm_cy NFS4FC(float, mm_cy)
#define mm_scale NFS4FC(float, mm_scale)
#define g_car_colors NFS4FC(unsigned int, g_car_colors)
#define mm_clip_flag NFS4FC(int, mm_clip_flag)
#define mm_sz_5d8 NFS4FD(float, mm_sz_5d8)
#define mm_sz_5dc NFS4FD(float, mm_sz_5dc)
#define mm_sz_5e0 NFS4FD(float, mm_sz_5e0)
#define mm_sz_5e4 NFS4FD(float, mm_sz_5e4)
#define mm_sz_5e8 NFS4FD(float, mm_sz_5e8)
#define mm_sz_5ec NFS4FD(float, mm_sz_5ec)
#define mm_sz_5f0 NFS4FD(float, mm_sz_5f0)
#define mm_sz_5f4 NFS4FD(float, mm_sz_5f4)
#define mm_sz_5f8 NFS4FD(float, mm_sz_5f8)
#define mm_sz_5fc NFS4FD(float, mm_sz_5fc)
#define mm_click_n NFS4FC(int, mm_click_n)
#define mm_click NFS4FC(float, mm_click)
#define mm_saved_mode NFS4FD(int, mm_saved_mode)
#define mm_saved_enable NFS4FD(int, mm_saved_enable)
#define g_repeat_count NFS4FC(int, g_repeat_count)
#define g_in_dword NFS4FC(int, g_in_dword)
#define g_remote_in NFS4FD(unsigned char, g_remote_in)
#define g_in_byte0 NFS4FD(unsigned char, g_in_byte0)
#define g_in_byte1 NFS4FD(unsigned char, g_in_byte1)
#define g_in_cmd NFS4FD(unsigned char, g_in_cmd)
#define g_nibble NFS4FC(unsigned char, g_nibble)
#define g_ring NFS4FC(unsigned int, g_ring)
#define g_ring2 NFS4FC(unsigned int, g_ring2)
#define g_in_a0 NFS4FD(int, g_in_a0)
#define g_in_a NFS4FD(int, g_in_a)
#define g_in_a8 NFS4FD(int, g_in_a8)
#define g_in_c NFS4FD(int, g_in_c)
#define g_in_b0 NFS4FD(int, g_in_b0)
#define g_in_e NFS4FD(int, g_in_e)
#define g_frame_timer NFS4FC(int, g_frame_timer)
#define g_accel NFS4FC(unsigned char, g_accel)
#define DAT_0081aac0 NFS4FC(unsigned int, DAT_0081aac0)
#define DAT_0081ab38 NFS4FD(unsigned int, DAT_0081ab38)
#define DAT_0081ab3c NFS4FD(unsigned int, DAT_0081ab3c)
#define g_snd_a NFS4FD(int, g_snd_a)
#define g_snd_b NFS4FD(int, g_snd_b)
#define g_snd_c NFS4FC(int, g_snd_c)
#define DAT_0081ab54 NFS4FD(unsigned int, DAT_0081ab54)
#define DAT_0081ab58 NFS4FD(unsigned int, DAT_0081ab58)
#define DAT_0081ab5c NFS4FC(unsigned int, DAT_0081ab5c)
#define DAT_0081ab64 NFS4FD(unsigned int, DAT_0081ab64)
#define DAT_0081ab68 NFS4FD(unsigned int, DAT_0081ab68)
#define DAT_0081ab6c NFS4FD(unsigned int, DAT_0081ab6c)
#define DAT_0081ab70 NFS4FD(unsigned int, DAT_0081ab70)
#define DAT_0081ab74 NFS4FD(unsigned int, DAT_0081ab74)
#define DAT_0081ab78 NFS4FC(unsigned int, DAT_0081ab78)
#define DAT_0081ab80 NFS4FC(unsigned int, DAT_0081ab80)
#define DAT_0081ab88 NFS4FD(unsigned int, DAT_0081ab88)
#define DAT_0081ab8c NFS4FC(unsigned int, DAT_0081ab8c)
#define DAT_0081ac38 NFS4FC(unsigned char, DAT_0081ac38)
#define g_key_latch NFS4FC(unsigned char, g_key_latch)
#define g_pano_tex NFS4FC(char, g_pano_tex)
#define DAT_0081acc4 NFS4FC(char, DAT_0081acc4)
#define g_glow_tbl NFS4FC(char, g_glow_tbl)
#define DAT_0081b008 NFS4FD(int, DAT_0081b008)
#define DAT_0081b00c NFS4FC(int, DAT_0081b00c)
#define g_root NFS4FD(int *, g_root)
#define g_loadscr_textw NFS4FD(float, g_loadscr_textw)
#define g_loadscr_redraw NFS4FD(int, g_loadscr_redraw)
#define g_loadscr_barx NFS4FD(float, g_loadscr_barx)
#define g_slide_tiles NFS4FC(unsigned int, g_slide_tiles)
#define g_idle_x NFS4FD(int, g_idle_x)
#define g_idle_y NFS4FD(int, g_idle_y)
#define g_vx NFS4FD(int, g_vx)
#define g_vy NFS4FD(int, g_vy)
#define g_vw NFS4FD(int, g_vw)
#define DAT_0081eb40 NFS4FD(int, DAT_0081eb40)
#define g_tex_mode NFS4FD(int, g_tex_mode)
#define g_nframes NFS4FD(int, g_nframes)
#define g_nqueued NFS4FD(int, g_nqueued)
#define g_shown NFS4FD(int, g_shown)
#define DAT_0081eb54 NFS4FD(int, DAT_0081eb54)
#define DAT_0081eb58 NFS4FD(int, DAT_0081eb58)
#define DAT_0081eb5c NFS4FD(int, DAT_0081eb5c)
#define DAT_0081eb60 NFS4FC(void *, DAT_0081eb60)
#define g_tilesx NFS4FD(int, g_tilesx)
#define g_tilesy NFS4FD(int, g_tilesy)
#define DAT_0081ebe4 NFS4FC(char, DAT_0081ebe4)
#define DAT_008213e4 NFS4FC(int, DAT_008213e4)
#define DAT_00821524 NFS4FD(unsigned int *, DAT_00821524)
#define g_audio_handle NFS4FD(int, g_audio_handle)
#define g_audio_sync NFS4FD(int, g_audio_sync)
#define g_clock_base NFS4FD(int, g_clock_base)
#define g_audio_pos NFS4FD(int, g_audio_pos)
#define g_drift NFS4FD(int, g_drift)
#define g_frame_step NFS4FD(int, g_frame_step)
#define g_mw NFS4FD(int, g_mw)
#define g_mh NFS4FD(int, g_mh)
#define g_nvideo NFS4FD(int, g_nvideo)
#define g_nkeyskip NFS4FD(int, g_nkeyskip)
#define g_neskip NFS4FD(int, g_neskip)
#define g_abort NFS4FD(int, g_abort)
#define g_idle_since NFS4FD(int, g_idle_since)
#define g_demo_next NFS4FD(int, g_demo_next)
#define g_cw_cur NFS4FD(unsigned int, g_cw_cur)
#define g_cw_saved NFS4FC(unsigned int, g_cw_saved)
#define g_cs_options NFS4FC(char, g_cs_options)
#define g_menucom_session_options NFS4FD(g_menucom_session_options_t, g_menucom_session_options)
#define g_menucom_player_info NFS4FD(g_menucom_player_info_t, g_menucom_player_info)
#define g_menucom_local_player_pkt NFS4FD(g_menucom_local_player_pkt_t, g_menucom_local_player_pkt)
#define g_menucom_car_attrs NFS4FD(g_menucom_car_attrs_t, g_menucom_car_attrs)
#define g_slot_flags NFS4FC(int, g_slot_flags)
#define g_xfer_path NFS4FC(char, g_xfer_path)
#define g_xfer_car_id NFS4FD(int, g_xfer_car_id)
#define g_xfer_name NFS4FC(char, g_xfer_name)
#define g_xfer_flags NFS4FD(unsigned int, g_xfer_flags)
#define g_xfer_3b9 NFS4FD(int, g_xfer_3b9)
#define g_xfer_class NFS4FD(int, g_xfer_class)
#define g_viv_header NFS4FC(void *, g_viv_header)
#define cl_mouse_x NFS4FD(int, cl_mouse_x)
#define cl_mouse_y NFS4FD(int, cl_mouse_y)
#define g_mouse_evt NFS4FC(unsigned int, g_mouse_evt)
#define g_mouse_path NFS4FC(char, g_mouse_path)
#define g_mouse_poll_btn NFS4FD(unsigned int, g_mouse_poll_btn)
#define DAT_00821c48 NFS4FD(int, DAT_00821c48)
#define g_mouse_fsh NFS4FD(short *, g_mouse_fsh)
#define g_mrc_header_template NFS4FD(g_mrc_header_template_t, g_mrc_header_template)
#define g_mrc_backface_flip NFS4FD(int, g_mrc_backface_flip)
#define g_mrc_texture_alloc_hook NFS4FD(void *, g_mrc_texture_alloc_hook)
#define m_show_flagged NFS4FD(int, m_show_flagged)
#define g_mrc_draw_list_head NFS4FD(MrcPoly *, g_mrc_draw_list_head)
#define g_mrc_draw_list_tail NFS4FD(MrcPoly *, g_mrc_draw_list_tail)
#define g_mrc_lighting_mode NFS4FD(int, g_mrc_lighting_mode)
#define m_amb_base_r NFS4FD(unsigned int, m_amb_base_r)
#define m_amb_base_g NFS4FD(unsigned int, m_amb_base_g)
#define m_amb_base_b NFS4FD(unsigned int, m_amb_base_b)
#define m_override_tex NFS4FD(int, m_override_tex)
#define DAT_00823cb0 NFS4FC(char, DAT_00823cb0)
#define DAT_00823d14 NFS4FC(char, DAT_00823d14)
#define g_net_sess_opt NFS4FD(int, g_net_sess_opt)
#define DAT_00823d48 NFS4FC(char, DAT_00823d48)
#define DAT_00823d6c NFS4FC(char, DAT_00823d6c)
#define g_net_waitflag NFS4FC(int, g_net_waitflag)
#define g_net_prov_count NFS4FD(int, g_net_prov_count)
#define g_net_provider NFS4FD(int, g_net_provider)
#define g_net_tcp_ok NFS4FD(int, g_net_tcp_ok)
#define g_net_providers NFS4FC(g_net_providers_t, g_net_providers)
#define g_net_sess_count NFS4FC(short, g_net_sess_count)
#define g_net_session_list NFS4FD(g_net_session_list_t, g_net_session_list)
#define g_net_cs NFS4FD(void *, g_net_cs)
#define g_net_queue NFS4FD(void *, g_net_queue)
#define g_net_peer_addrs NFS4FD(g_net_peer_addrs_t, g_net_peer_addrs)
#define g_net_paused NFS4FD(int, g_net_paused)
#define g_net_deadline NFS4FC(int, g_net_deadline)
#define DAT_008244e0 NFS4FC(char, DAT_008244e0)
#define DAT_008244f0 NFS4FC(char, DAT_008244f0)
#define DAT_00824500 NFS4FC(char, DAT_00824500)
#define DAT_00824650 NFS4FD(void *, DAT_00824650)
#define g_ras_conn NFS4FD(unsigned int, g_ras_conn)
#define p_RasDialA NFS4FD(p_RasDialA_t, p_RasDialA)
#define g_pRasEnumConnA NFS4FC(char, g_pRasEnumConnA)
#define p_RasEnumEntriesA NFS4FD(p_RasEnumEntriesA_t, p_RasEnumEntriesA)
#define p_RasGetConnectStatusA NFS4FD(p_RasGetConnectStatusA_t, p_RasGetConnectStatusA)
#define p_RasHangUpA NFS4FD(p_RasHangUpA_t, p_RasHangUpA)
#define g_pRasProjInfoA NFS4FD(void *, g_pRasProjInfoA)
#define g_pRasErrorStringA NFS4FC(char, g_pRasErrorStringA)
#define g_ras_entry_count NFS4FD(unsigned int, g_ras_entry_count)
#define g_ras_entries NFS4FD(g_ras_entries_t, g_ras_entries)
#define g_switch_flags NFS4FD(int, g_switch_flags)
#define g_mad_disabled NFS4FC(int, g_mad_disabled)
#define DAT_00825d4c NFS4FC(int, DAT_00825d4c)
#define g_demo_blocked NFS4FC(int, g_demo_blocked)
#define g_quit_type NFS4FD(int, g_quit_type)
#define g_net_done NFS4FC(int, g_net_done)
#define g_edit_align NFS4FD(int, g_edit_align)
#define DAT_00825d88 NFS4FC(int, DAT_00825d88)
#define DAT_00825d9c NFS4FD(int, DAT_00825d9c)
#define DAT_00825da0 NFS4FC(int, DAT_00825da0)
#define DAT_00825dac NFS4FD(int, DAT_00825dac)
#define DAT_00825db0 NFS4FD(int, DAT_00825db0)
#define DAT_00825db4 NFS4FC(int, DAT_00825db4)
#define p_NPSDLL_CheckVersionString NFS4FD(p_NPSDLL_CheckVersionString_t, p_NPSDLL_CheckVersionString)
#define p_NPSConnectToServer NFS4FD(p_NPSConnectToServer_t, p_NPSConnectToServer)
#define p_NPSInitIdleCallback NFS4FD(p_NPSInitIdleCallback_t, p_NPSInitIdleCallback)
#define p_NPSAddCommChannel NFS4FD(p_NPSAddCommChannel_t, p_NPSAddCommChannel)
#define p_NPSAddCommChannelAtSlot NFS4FD(p_NPSAddCommChannelAtSlot_t, p_NPSAddCommChannelAtSlot)
#define p_NPSRequestSlotPosition NFS4FD(p_NPSRequestSlotPosition_t, p_NPSRequestSlotPosition)
#define p_NPSFreeSlotPosition NFS4FD(p_NPSFreeSlotPosition_t, p_NPSFreeSlotPosition)
#define p_NPSSetChannelClosed NFS4FD(p_NPSSetChannelClosed_t, p_NPSSetChannelClosed)
#define p_NPSGetSlotList NFS4FD(p_NPSGetSlotList_t, p_NPSGetSlotList)
#define p_NPSQueryCommChannel NFS4FD(p_NPSQueryCommChannel_t, p_NPSQueryCommChannel)
#define p_NPSCloseCommChannel NFS4FD(p_NPSCloseCommChannel_t, p_NPSCloseCommChannel)
#define p_NPSLogOffServer NFS4FD(p_NPSLogOffServer_t, p_NPSLogOffServer)
#define p_NPSGetUserList NFS4FD(p_NPSGetUserList_t, p_NPSGetUserList)
#define p_NPSStartGame NFS4FD(p_NPSStartGame_t, p_NPSStartGame)
#define p_NPSStartGameServer NFS4FD(p_NPSStartGameServer_t, p_NPSStartGameServer)
#define p_NPSGetMyUserData NFS4FD(p_NPSGetMyUserData_t, p_NPSGetMyUserData)
#define p_NPSSetMyUserData NFS4FD(p_NPSSetMyUserData_t, p_NPSSetMyUserData)
#define p_NPSSendMessage NFS4FD(p_NPSSendMessage_t, p_NPSSendMessage)
#define p_NPSSendLoggedMessage NFS4FD(p_NPSSendLoggedMessage_t, p_NPSSendLoggedMessage)
#define p_NPSSendCommand NFS4FD(p_NPSSendCommand_t, p_NPSSendCommand)
#define p_NPSGetUserCount NFS4FD(p_NPSGetUserCount_t, p_NPSGetUserCount)
#define p_NPSGetCommChannelCount NFS4FD(p_NPSGetCommChannelCount_t, p_NPSGetCommChannelCount)
#define p_NPSGetUserData NFS4FD(p_NPSGetUserData_t, p_NPSGetUserData)
#define p_NPSGetLastCommError NFS4FD(p_NPSGetLastCommError_t, p_NPSGetLastCommError)
#define p_NPSGetUsersOnServer NFS4FD(p_NPSGetUsersOnServer_t, p_NPSGetUsersOnServer)
#define p_NPSInitializeCommProfile NFS4FD(p_NPSInitializeCommProfile_t, p_NPSInitializeCommProfile)
#define p_NPSGetCommProfile NFS4FD(p_NPSGetCommProfile_t, p_NPSGetCommProfile)
#define p_NPSGetReadyList NFS4FD(p_NPSGetReadyList_t, p_NPSGetReadyList)
#define p_NPSReadGameMessage NFS4FD(p_NPSReadGameMessage_t, p_NPSReadGameMessage)
#define p_NPSGetServerList NFS4FD(p_NPSGetServerList_t, p_NPSGetServerList)
#define p_NPSSetHeartbeatTimeout NFS4FD(p_NPSSetHeartbeatTimeout_t, p_NPSSetHeartbeatTimeout)
#define p_NPSGetHeartbeatTimeout NFS4FD(p_NPSGetHeartbeatTimeout_t, p_NPSGetHeartbeatTimeout)
#define p_NPSSetCommChannelData NFS4FD(p_NPSSetCommChannelData_t, p_NPSSetCommChannelData)
#define p_NPSGetCommChannelData NFS4FD(p_NPSGetCommChannelData_t, p_NPSGetCommChannelData)
#define p_NPSSendFileToPlugIn NFS4FD(p_NPSSendFileToPlugIn_t, p_NPSSendFileToPlugIn)
#define p_NPSBootUserFromChannel NFS4FD(p_NPSBootUserFromChannel_t, p_NPSBootUserFromChannel)
#define p_NPSLocatePlayer NFS4FD(p_NPSLocatePlayer_t, p_NPSLocatePlayer)
#define p_NPSTerminateGameServer NFS4FD(p_NPSTerminateGameServer_t, p_NPSTerminateGameServer)
#define p_NPSGetGameServersList NFS4FD(p_NPSGetGameServersList_t, p_NPSGetGameServersList)
#define p_NPSStartGameServerOnHost NFS4FD(p_NPSStartGameServerOnHost_t, p_NPSStartGameServerOnHost)
#define p_NPSGetRIFFList NFS4FD(p_NPSGetRIFFList_t, p_NPSGetRIFFList)
#define p_NPSGetServerInfo NFS4FD(p_NPSGetServerInfo_t, p_NPSGetServerInfo)
#define p_NPSSetCommChannelFlags NFS4FD(p_NPSSetCommChannelFlags_t, p_NPSSetCommChannelFlags)
#define p_NPSSetServerFlags NFS4FD(p_NPSSetServerFlags_t, p_NPSSetServerFlags)
#define p_NPSSetTimeoutRate NFS4FD(p_NPSSetTimeoutRate_t, p_NPSSetTimeoutRate)
#define p_NPSUserLogin NFS4FD(p_NPSUserLogin_t, p_NPSUserLogin)
#define p_NPSLogOutUser NFS4FD(p_NPSLogOutUser_t, p_NPSLogOutUser)
#define p_NPSLogOutGameUser NFS4FD(p_NPSLogOutGameUser_t, p_NPSLogOutGameUser)
#define p_NPSCreateEaAccount NFS4FD(p_NPSCreateEaAccount_t, p_NPSCreateEaAccount)
#define p_NPSUpdateEaAccount NFS4FD(p_NPSUpdateEaAccount_t, p_NPSUpdateEaAccount)
#define p_NPSGetFirstGamePersona NFS4FD(p_NPSGetFirstGamePersona_t, p_NPSGetFirstGamePersona)
#define p_NPSGetNextGamePersona NFS4FD(p_NPSGetNextGamePersona_t, p_NPSGetNextGamePersona)
#define p_NPSSelectGamePersona NFS4FD(p_NPSSelectGamePersona_t, p_NPSSelectGamePersona)
#define p_NPSCreateGamePersona NFS4FD(p_NPSCreateGamePersona_t, p_NPSCreateGamePersona)
#define p_NPSUpdateGamePersona NFS4FD(p_NPSUpdateGamePersona_t, p_NPSUpdateGamePersona)
#define p_NPSDeleteGamePersona NFS4FD(p_NPSDeleteGamePersona_t, p_NPSDeleteGamePersona)
#define p_NPSGetPersonaInfo NFS4FD(p_NPSGetPersonaInfo_t, p_NPSGetPersonaInfo)
#define p_NPSGetPersonaInfoByName NFS4FD(p_NPSGetPersonaInfoByName_t, p_NPSGetPersonaInfoByName)
#define p_NPSUpdateGameBlob NFS4FD(p_NPSUpdateGameBlob_t, p_NPSUpdateGameBlob)
#define p_NPSGetFirstBuddy NFS4FD(p_NPSGetFirstBuddy_t, p_NPSGetFirstBuddy)
#define p_NPSGetNextBuddy NFS4FD(p_NPSGetNextBuddy_t, p_NPSGetNextBuddy)
#define p_NPSAddToBuddyList NFS4FD(p_NPSAddToBuddyList_t, p_NPSAddToBuddyList)
#define p_NPSAddToBuddyListByName NFS4FD(p_NPSAddToBuddyListByName_t, p_NPSAddToBuddyListByName)
#define p_NPSRemoveFromBuddyList NFS4FD(p_NPSRemoveFromBuddyList_t, p_NPSRemoveFromBuddyList)
#define p_NPSClearBuddyList NFS4FD(p_NPSClearBuddyList_t, p_NPSClearBuddyList)
#define p_NPSGetBuddyInfo NFS4FD(p_NPSGetBuddyInfo_t, p_NPSGetBuddyInfo)
#define p_NPSGetBuddyInfoByName NFS4FD(p_NPSGetBuddyInfoByName_t, p_NPSGetBuddyInfoByName)
#define p_NPSGetGameVersion NFS4FD(p_NPSGetGameVersion_t, p_NPSGetGameVersion)
#define p_NPSGetNextServer NFS4FD(p_NPSGetNextServer_t, p_NPSGetNextServer)
#define p_NPSGetGenericHighScoreData NFS4FD(p_NPSGetGenericHighScoreData_t, p_NPSGetGenericHighScoreData)
#define p_NPSPutGenericHighScoreData NFS4FD(p_NPSPutGenericHighScoreData_t, p_NPSPutGenericHighScoreData)
#define p_NPSDeleteGenericHighScoreData NFS4FD(p_NPSDeleteGenericHighScoreData_t, p_NPSDeleteGenericHighScoreData)
#define p_NPSGetFirstServerData NFS4FD(p_NPSGetFirstServerData_t, p_NPSGetFirstServerData)
#define p_NPSGetNextServerData NFS4FD(p_NPSGetNextServerData_t, p_NPSGetNextServerData)
#define p_NPSGetPlayerRank NFS4FD(p_NPSGetPlayerRank_t, p_NPSGetPlayerRank)
#define p_NPSGetGenericFieldRanking NFS4FD(p_NPSGetGenericFieldRanking_t, p_NPSGetGenericFieldRanking)
#define p_NPSGetFirstTopPlayer NFS4FD(p_NPSGetFirstTopPlayer_t, p_NPSGetFirstTopPlayer)
#define p_NPSGetNextTopPlayer NFS4FD(p_NPSGetNextTopPlayer_t, p_NPSGetNextTopPlayer)
#define p_NPSGetFirstLeaderBoard NFS4FD(p_NPSGetFirstLeaderBoard_t, p_NPSGetFirstLeaderBoard)
#define p_NPSGetNextLeaderBoard NFS4FD(p_NPSGetNextLeaderBoard_t, p_NPSGetNextLeaderBoard)
#define p_NPSFileBugReport NFS4FD(p_NPSFileBugReport_t, p_NPSFileBugReport)
#define p_NPSLOGINCLIENTDLL_CheckVersionString NFS4FD(p_NPSLOGINCLIENTDLL_CheckVersionString_t, p_NPSLOGINCLIENTDLL_CheckVersionString)
#define p_NPSGetMail NFS4FD(p_NPSGetMail_t, p_NPSGetMail)
#define p_NPSSendMail NFS4FD(p_NPSSendMail_t, p_NPSSendMail)
#define p_NPSGetFirstMail NFS4FD(p_NPSGetFirstMail_t, p_NPSGetFirstMail)
#define p_NPSGetNextMail NFS4FD(p_NPSGetNextMail_t, p_NPSGetNextMail)
#define p_NPSDeleteMail NFS4FD(p_NPSDeleteMail_t, p_NPSDeleteMail)
#define p_AnalyzeInit NFS4FD(p_AnalyzeInit_t, p_AnalyzeInit)
#define p_AnalyzeClose NFS4FD(p_AnalyzeClose_t, p_AnalyzeClose)
#define p_AnalyzeSetInternals NFS4FD(p_AnalyzeSetInternals_t, p_AnalyzeSetInternals)
#define p_AnalyzeSetProtocol NFS4FD(p_AnalyzeSetProtocol_t, p_AnalyzeSetProtocol)
#define p_AnalyzeProtocolInit NFS4FD(p_AnalyzeProtocolInit_t, p_AnalyzeProtocolInit)
#define p_AnalyzeProtocolClose NFS4FD(p_AnalyzeProtocolClose_t, p_AnalyzeProtocolClose)
#define p_AnalyzeProtocolPing NFS4FD(p_AnalyzeProtocolPing_t, p_AnalyzeProtocolPing)
#define p_AnalyzeLatency NFS4FD(p_AnalyzeLatency_t, p_AnalyzeLatency)
#define p_AnalyzeThroughput NFS4FD(p_AnalyzeThroughput_t, p_AnalyzeThroughput)
#define p_AnalyzeHops NFS4FD(p_AnalyzeHops_t, p_AnalyzeHops)
#define p_SetVerboseMode NFS4FD(p_SetVerboseMode_t, p_SetVerboseMode)
#define p_SetLobbyMode NFS4FD(p_SetLobbyMode_t, p_SetLobbyMode)
#define p_GetLastNPSError NFS4FD(p_GetLastNPSError_t, p_GetLastNPSError)
#define p_GetErrorString NFS4FD(p_GetErrorString_t, p_GetErrorString)
#define p_ConnectToLobbyServer NFS4FD(p_ConnectToLobbyServer_t, p_ConnectToLobbyServer)
#define p_DisconnectFromLobbyServer NFS4FD(p_DisconnectFromLobbyServer_t, p_DisconnectFromLobbyServer)
#define p_ChangeUserInformation NFS4FD(p_ChangeUserInformation_t, p_ChangeUserInformation)
#define p_GetLobbyUserInformation NFS4FD(p_GetLobbyUserInformation_t, p_GetLobbyUserInformation)
#define p_SetLobbyUserInformation NFS4FD(p_SetLobbyUserInformation_t, p_SetLobbyUserInformation)
#define p_RequestPingUpdate NFS4FD(p_RequestPingUpdate_t, p_RequestPingUpdate)
#define p_FindLobbyCommID NFS4FD(p_FindLobbyCommID_t, p_FindLobbyCommID)
#define p_ConnectToRoomServer NFS4FD(p_ConnectToRoomServer_t, p_ConnectToRoomServer)
#define p_SetRoomServerSleep NFS4FD(p_SetRoomServerSleep_t, p_SetRoomServerSleep)
#define p_SetRoomClosed NFS4FD(p_SetRoomClosed_t, p_SetRoomClosed)
#define p_SetLobbyServerSleep NFS4FD(p_SetLobbyServerSleep_t, p_SetLobbyServerSleep)
#define p_DisconnectFromRoomServer NFS4FD(p_DisconnectFromRoomServer_t, p_DisconnectFromRoomServer)
#define p_ChangeToRoom NFS4FD(p_ChangeToRoom_t, p_ChangeToRoom)
#define p_ChangeToRoomAtSlot NFS4FD(p_ChangeToRoomAtSlot_t, p_ChangeToRoomAtSlot)
#define p_ConnectToRoomLobby NFS4FD(p_ConnectToRoomLobby_t, p_ConnectToRoomLobby)
#define p_ChangeToCreatedRoom NFS4FD(p_ChangeToCreatedRoom_t, p_ChangeToCreatedRoom)
#define p_ChangeToCreatedRoomAtSlot NFS4FD(p_ChangeToCreatedRoomAtSlot_t, p_ChangeToCreatedRoomAtSlot)
#define p_ChangeRoomInformation NFS4FD(p_ChangeRoomInformation_t, p_ChangeRoomInformation)
#define p_BootUserFromRoom NFS4FD(p_BootUserFromRoom_t, p_BootUserFromRoom)
#define p_LeaveRoom NFS4FD(p_LeaveRoom_t, p_LeaveRoom)
#define p_SendChatToRoom NFS4FD(p_SendChatToRoom_t, p_SendChatToRoom)
#define p_SendChatToUserInRoom NFS4FD(p_SendChatToUserInRoom_t, p_SendChatToUserInRoom)
#define p_SendChatToUsersInRoom NFS4FD(p_SendChatToUsersInRoom_t, p_SendChatToUsersInRoom)
#define p_SendChatToLobby NFS4FD(p_SendChatToLobby_t, p_SendChatToLobby)
#define p_SendChatToBuddy NFS4FD(p_SendChatToBuddy_t, p_SendChatToBuddy)
#define p_SendLoggedChatToRoom NFS4FD(p_SendLoggedChatToRoom_t, p_SendLoggedChatToRoom)
#define p_SendLoggedChatToUserInRoom NFS4FD(p_SendLoggedChatToUserInRoom_t, p_SendLoggedChatToUserInRoom)
#define p_SendLoggedChatToUsersInRoom NFS4FD(p_SendLoggedChatToUsersInRoom_t, p_SendLoggedChatToUsersInRoom)
#define p_SendLoggedChatToLobby NFS4FD(p_SendLoggedChatToLobby_t, p_SendLoggedChatToLobby)
#define p_SendLoggedChatToBuddy NFS4FD(p_SendLoggedChatToBuddy_t, p_SendLoggedChatToBuddy)
#define p_RoomReadyPlayer NFS4FD(p_RoomReadyPlayer_t, p_RoomReadyPlayer)
#define p_StartGameServer NFS4FD(p_StartGameServer_t, p_StartGameServer)
#define p_GetGameServerInfo NFS4FD(p_GetGameServerInfo_t, p_GetGameServerInfo)
#define p_RegisterChatCallbacks NFS4FD(p_RegisterChatCallbacks_t, p_RegisterChatCallbacks)
#define p_RegisterListCallbacks NFS4FD(p_RegisterListCallbacks_t, p_RegisterListCallbacks)
#define p_RegisterStatusCallbacks NFS4FD(p_RegisterStatusCallbacks_t, p_RegisterStatusCallbacks)
#define p_RegisterFindCallbacks NFS4FD(p_RegisterFindCallbacks_t, p_RegisterFindCallbacks)
#define p_GetCurrentRoomName NFS4FD(p_GetCurrentRoomName_t, p_GetCurrentRoomName)
#define p_GetLobbyUserCount NFS4FD(p_GetLobbyUserCount_t, p_GetLobbyUserCount)
#define p_GetRoomServerUserCount NFS4FD(p_GetRoomServerUserCount_t, p_GetRoomServerUserCount)
#define p_GetRoomUserCount NFS4FD(p_GetRoomUserCount_t, p_GetRoomUserCount)
#define p_GetFirstLobby NFS4FD(p_GetFirstLobby_t, p_GetFirstLobby)
#define p_StartSinglePlayerGame NFS4FD(p_StartSinglePlayerGame_t, p_StartSinglePlayerGame)
#define p_KickUserOutOfSystem NFS4FD(p_KickUserOutOfSystem_t, p_KickUserOutOfSystem)
#define p_KickUserOutOfRoom NFS4FD(p_KickUserOutOfRoom_t, p_KickUserOutOfRoom)
#define p_SendSystemMessageToRoom NFS4FD(p_SendSystemMessageToRoom_t, p_SendSystemMessageToRoom)
#define p_SendChatToAllUsersLoggedIn NFS4FD(p_SendChatToAllUsersLoggedIn_t, p_SendChatToAllUsersLoggedIn)
#define p_SendLoggedChatToAllUsersLoggedIn NFS4FD(p_SendLoggedChatToAllUsersLoggedIn_t, p_SendLoggedChatToAllUsersLoggedIn)
#define p_ExitCommunicate NFS4FD(p_ExitCommunicate_t, p_ExitCommunicate)
#define p_InitCommunicate NFS4FD(p_InitCommunicate_t, p_InitCommunicate)
#define p_NPSClientDLL_CheckVersionString NFS4FD(p_NPSClientDLL_CheckVersionString_t, p_NPSClientDLL_CheckVersionString)
#define p_GetRoomListFromPartialName NFS4FD(p_GetRoomListFromPartialName_t, p_GetRoomListFromPartialName)
#define p_GetLobbyListFromPartialName NFS4FD(p_GetLobbyListFromPartialName_t, p_GetLobbyListFromPartialName)
#define p_GetUserListFromPartialName NFS4FD(p_GetUserListFromPartialName_t, p_GetUserListFromPartialName)
#define p_UpdateLobbyList NFS4FD(p_UpdateLobbyList_t, p_UpdateLobbyList)
#define p_UpdateRoomList NFS4FD(p_UpdateRoomList_t, p_UpdateRoomList)
#define p_UpdateRoomUserList NFS4FD(p_UpdateRoomUserList_t, p_UpdateRoomUserList)
#define p_GetRoomUpdate NFS4FD(p_GetRoomUpdate_t, p_GetRoomUpdate)
#define p_SetAnalyzeConnectionRange NFS4FD(p_SetAnalyzeConnectionRange_t, p_SetAnalyzeConnectionRange)
#define p_UpdateRoomSlotList NFS4FD(p_UpdateRoomSlotList_t, p_UpdateRoomSlotList)
#define p_RoomRequestSlot NFS4FD(p_RoomRequestSlot_t, p_RoomRequestSlot)
#define p_RoomFreeSlot NFS4FD(p_RoomFreeSlot_t, p_RoomFreeSlot)
#define p_NPSPush_EnQPatch NFS4FD(p_NPSPush_EnQPatch_t, p_NPSPush_EnQPatch)
#define p_NPSPush_EnQSystemPatch NFS4FD(p_NPSPush_EnQSystemPatch_t, p_NPSPush_EnQSystemPatch)
#define p_NPSPush_DeQPatch NFS4FD(p_NPSPush_DeQPatch_t, p_NPSPush_DeQPatch)
#define p_NPSPush_StartUpdates NFS4FD(p_NPSPush_StartUpdates_t, p_NPSPush_StartUpdates)
#define p_NPSPush_GetStatus NFS4FD(p_NPSPush_GetStatus_t, p_NPSPush_GetStatus)
#define p_NPSPush_GetUpdateStatus NFS4FD(p_NPSPush_GetUpdateStatus_t, p_NPSPush_GetUpdateStatus)
#define p_NPSPush_GetPath_PBA NFS4FD(p_NPSPush_GetPath_PBA_t, p_NPSPush_GetPath_PBA)
#define p_NPSPush_Cancel NFS4FD(p_NPSPush_Cancel_t, p_NPSPush_Cancel)
#define p_NPSPush_Abort NFS4FD(p_NPSPush_Abort_t, p_NPSPush_Abort)
#define g_dll_refcnt NFS4FC(int, g_dll_refcnt)
#define g_dll_module NFS4FC(void *, g_dll_module)
#define g_dll_path NFS4FC(char, g_dll_path)
#define g_packet_conns NFS4FD(g_packet_conns_t, g_packet_conns)
#define g_pkt_tbl_c0 NFS4FC(char, g_pkt_tbl_c0)
#define g_net_conns_dirty NFS4FC(short, g_net_conns_dirty)
#define g_dirty_options NFS4FD(short, g_dirty_options)
#define g_dirty_players NFS4FC(short, g_dirty_players)
#define g_hs_flag_ce NFS4FC(short, g_hs_flag_ce)
#define g_peer_reply NFS4FC(short, g_peer_reply)
#define g_dirty_8264da NFS4FC(short, g_dirty_8264da)
#define g_peer_slots NFS4FC(short, g_peer_slots)
#define g_net_pending NFS4FC(short, g_net_pending)
#define g_is_host NFS4FD(short, g_is_host)
#define g_net_abort NFS4FD(short, g_net_abort)
#define g_latency NFS4FD(short, g_latency)
#define g_net_abort2 NFS4FD(short, g_net_abort2)
#define g_flag_6514 NFS4FD(int, g_flag_6514)
#define g_d6518 NFS4FD(int, g_d6518)
#define g_d651c NFS4FC(int, g_d651c)
#define g_packet_peer_conns NFS4FD(g_packet_peer_conns_t, g_packet_peer_conns)
#define g_packet_session_info NFS4FD(g_packet_session_info_t, g_packet_session_info)
#define g_crit_sect NFS4FD(void *, g_crit_sect)
#define g_ack_lock NFS4FC(void *, g_ack_lock)
#define g_driver_path NFS4FC(char, g_driver_path)
#define g_tmp_828610 NFS4FD(int, g_tmp_828610)
#define DAT_00828614 NFS4FD(float, DAT_00828614)
#define DAT_00828618 NFS4FD(float, DAT_00828618)
#define DAT_0082861c NFS4FD(float, DAT_0082861c)
#define g_cfg_line_count NFS4FC(int, g_cfg_line_count)
#define g_cfg_keybuf NFS4FC(char, g_cfg_keybuf)
#define DAT_00828690 NFS4FC(char, DAT_00828690)
#define g_variant NFS4FD(int, g_variant)
#define DAT_0082879c NFS4FD(char *, DAT_0082879c)
#define DAT_008287a0 NFS4FD(int, DAT_008287a0)
#define DAT_008287a4 NFS4FC(int, DAT_008287a4)
#define g_language NFS4FD(int, g_language)
#define DAT_008287bc NFS4FD(int, DAT_008287bc)
#define g_render_flags NFS4FC(unsigned char, g_render_flags)
#define DAT_008287c4 NFS4FD(unsigned int, DAT_008287c4)
#define g_render_mode NFS4FD(int, g_render_mode)
#define g_gfx_zbuf NFS4FD(int, g_gfx_zbuf)
#define g_render_ready NFS4FD(int, g_render_ready)
#define g_gfx_fog NFS4FD(int, g_gfx_fog)
#define DAT_008287d8 NFS4FD(int, DAT_008287d8)
#define g_fpu_skip NFS4FD(int, g_fpu_skip)
#define DAT_008287e0 NFS4FD(int, DAT_008287e0)
#define DAT_008287e4 NFS4FD(int, DAT_008287e4)
#define DAT_008287e8 NFS4FD(int, DAT_008287e8)
#define g_driver_dir NFS4FC(char, g_driver_dir)
#define DAT_00828820 NFS4FC(int, DAT_00828820)
#define g_event_text NFS4FC(char, g_event_text)
#define g_cash_target NFS4FD(int, g_cash_target)
#define g_cash_pending NFS4FD(int, g_cash_pending)
#define g_cash_running NFS4FD(int, g_cash_running)
#define g_cash_step NFS4FD(int, g_cash_step)
#define g_slide_anim NFS4FC(int, g_slide_anim)
#define DAT_008288c2 NFS4FC(char, DAT_008288c2)
#define g_slide_flag NFS4FC(short, g_slide_flag)
#define g_cur_page NFS4FC(int, g_cur_page)
#define g_header_text NFS4FC(char, g_header_text)
#define g_trophy_title NFS4FC(char, g_trophy_title)
#define g_event_title NFS4FC(char, g_event_title)
#define g_repair_total NFS4FC(char, g_repair_total)
#define g_sfx_handle NFS4FD(unsigned int, g_sfx_handle)
#define DAT_00828e54 NFS4FC(float, DAT_00828e54)
#define g_cardraw_player_mrc NFS4FD(g_cardraw_player_mrc_t, g_cardraw_player_mrc)
#define g_last_frame NFS4FD(int, g_last_frame)
#define DAT_00828f5c NFS4FD(short, DAT_00828f5c)
#define DAT_00828f5e NFS4FD(short, DAT_00828f5e)
#define DAT_00828f60 NFS4FC(int, DAT_00828f60)
#define DAT_00828f68 NFS4FD(int, DAT_00828f68)
#define DAT_00828f6c NFS4FD(int, DAT_00828f6c)
#define DAT_00828f70 NFS4FD(int, DAT_00828f70)
#define DAT_00828f74 NFS4FD(int, DAT_00828f74)
#define DAT_00828f78 NFS4FD(int, DAT_00828f78)
#define DAT_00828f7c NFS4FD(int, DAT_00828f7c)
#define DAT_00828f80 NFS4FD(int, DAT_00828f80)
#define DAT_00828f84 NFS4FD(int, DAT_00828f84)
#define DAT_00828f88 NFS4FC(int, DAT_00828f88)
#define DAT_00828fc8 NFS4FD(unsigned int, DAT_00828fc8)
#define DAT_00828fcc NFS4FD(int, DAT_00828fcc)
#define g_node_base NFS4FD(int, g_node_base)
#define g_node_limit NFS4FD(int, g_node_limit)
#define g_arena_cursor NFS4FD(int, g_arena_cursor)
#define mm_hud_flag2 NFS4FD(int, mm_hud_flag2)
#define g_list_head NFS4FD(RPoly *, g_list_head)
#define g_list_tail NFS4FD(RPoly *, g_list_tail)
#define g_view_id NFS4FD(int, g_view_id)
#define g_view_arg NFS4FC(int, g_view_arg)
#define g_cur_list NFS4FD(RList, g_cur_list)
#define g_empty_list NFS4FD(RList, g_empty_list)
#define g_cursor_timer NFS4FD(int, g_cursor_timer)
#define DAT_00829064 NFS4FD(int, DAT_00829064)
#define DAT_00829068 NFS4FD(int, DAT_00829068)
#define g_mouse_btn NFS4FD(unsigned int, g_mouse_btn)
#define DAT_00829070 NFS4FD(int, DAT_00829070)
#define g_wr_pos NFS4FD(int, g_wr_pos)
#define g_cur_blk NFS4FD(int, g_cur_blk)
#define DAT_0082907c NFS4FC(int, DAT_0082907c)
#define g_end_time NFS4FD(int, g_end_time)
#define g_playback_mode NFS4FC(int, g_playback_mode)
#define DAT_008290a8 NFS4FD(int, DAT_008290a8)
#define g_ui_toggle NFS4FD(int, g_ui_toggle)
#define g_playback_speed NFS4FD(int, g_playback_speed)
#define DAT_008290b4 NFS4FD(int, DAT_008290b4)
#define g_ui_cam NFS4FD(int, g_ui_cam)
#define g_playback_evt NFS4FD(int, g_playback_evt)
#define g_ui_cam_dirty NFS4FD(int, g_ui_cam_dirty)
#define g_ui_cam_req NFS4FD(int, g_ui_cam_req)
#define g_ui_sel NFS4FD(int, g_ui_sel)
#define DAT_008290cc NFS4FC(unsigned char, DAT_008290cc)
#define DAT_008294cc NFS4FD(int, DAT_008294cc)
#define DAT_008294d0 NFS4FD(int, DAT_008294d0)
#define DAT_008294d4 NFS4FD(int, DAT_008294d4)
#define DAT_008294d8 NFS4FD(int, DAT_008294d8)
#define DAT_008294dc NFS4FC(int, DAT_008294dc)
#define DAT_008295ec NFS4FC(int, DAT_008295ec)
#define DAT_0082a5cc NFS4FC(int, DAT_0082a5cc)
#define DAT_0082a72c NFS4FC(int, DAT_0082a72c)
#define DAT_0082ae90 NFS4FD(int, DAT_0082ae90)
#define DAT_0082ae94 NFS4FD(int, DAT_0082ae94)
#define g_rle_buf NFS4FC(unsigned char, g_rle_buf)
#define DAT_00848e98 NFS4FC(int, DAT_00848e98)
#define g_out_enc NFS4FC(unsigned char, g_out_enc)
#define g_out_dec NFS4FC(unsigned char, g_out_dec)
#define DAT_008524f8 NFS4FC(int, DAT_008524f8)
#define g_replay_path NFS4FC(char, g_replay_path)
#define DAT_00852640 NFS4FD(unsigned int, DAT_00852640)
#define DAT_00852644 NFS4FD(char *, DAT_00852644)
#define DAT_00852648 NFS4FC(char *, DAT_00852648)
#define DAT_00852650 NFS4FC(char, DAT_00852650)
#define DAT_008526a0 NFS4FD(unsigned int, DAT_008526a0)
#define DAT_008526a4 NFS4FD(char *, DAT_008526a4)
#define DAT_008526a8 NFS4FD(char *, DAT_008526a8)
#define g_psel NFS4FD(char *, g_psel)
#define DAT_008526b0 NFS4FC(char, DAT_008526b0)
#define g_pbuf NFS4FD(void *, g_pbuf)
#define DAT_008526b8 NFS4FC(char, DAT_008526b8)
#define g_lbuf NFS4FD(void *, g_lbuf)
#define g_lsel NFS4FC(char *, g_lsel)
#define DAT_008526d0 NFS4FD(char *, DAT_008526d0)
#define DAT_008526d4 NFS4FD(char *, DAT_008526d4)
#define DAT_008526d8 NFS4FD(char *, DAT_008526d8)
#define DAT_008526dc NFS4FD(char *, DAT_008526dc)
#define DAT_008526e0 NFS4FD(char *, DAT_008526e0)
#define DAT_008526e4 NFS4FD(char *, DAT_008526e4)
#define DAT_008526e8 NFS4FC(char *, DAT_008526e8)
#define g_shifttxt NFS4FC(char, g_shifttxt)
#define DAT_00852754 NFS4FD(void *, DAT_00852754)
#define g_list NFS4FD(void *, g_list)
#define g_selentry NFS4FD(unsigned char *, g_selentry)
#define g_versions NFS4FC(unsigned char, g_versions)
#define g_opt_27c4 NFS4FD(unsigned int, g_opt_27c4)
#define g_title NFS4FC(char, g_title)
#define g_saved_track NFS4FD(int, g_saved_track)
#define g_settings_cur NFS4FC(unsigned char, g_settings_cur)
#define npsq_err_buf NFS4FC(char, npsq_err_buf)
#define npsq_err_ptr NFS4FD(char *, npsq_err_ptr)
#define npsq_analyzed NFS4FD(int, npsq_analyzed)
#define npsq_menu_str NFS4FC(char *, npsq_menu_str)
#define npsq_wait_buf NFS4FC(char, npsq_wait_buf)
#define g_prec NFS4FC(char, g_prec)
#define g_pname NFS4FC(char, g_pname)
#define cl_my_stat0 NFS4FD(int, cl_my_stat0)
#define cl_my_stat1 NFS4FC(int, cl_my_stat1)
#define g_pid NFS4FC(int, g_pid)
#define DAT_00852e34 NFS4FC(int, DAT_00852e34)
#define DAT_00852e3c NFS4FD(int, DAT_00852e3c)
#define DAT_00852e40 NFS4FD(unsigned int, DAT_00852e40)
#define DAT_00852e44 NFS4FD(unsigned int, DAT_00852e44)
#define DAT_00852e48 NFS4FD(int, DAT_00852e48)
#define DAT_00852e4c NFS4FD(unsigned int, DAT_00852e4c)
#define DAT_00852e50 NFS4FD(unsigned int, DAT_00852e50)
#define DAT_00852e54 NFS4FD(int, DAT_00852e54)
#define DAT_00852e58 NFS4FD(unsigned int, DAT_00852e58)
#define DAT_00852e5c NFS4FD(unsigned int, DAT_00852e5c)
#define DAT_00852e60 NFS4FD(int, DAT_00852e60)
#define DAT_00852e64 NFS4FD(int, DAT_00852e64)
#define DAT_00852e68 NFS4FD(int, DAT_00852e68)
#define DAT_00852e6c NFS4FD(int, DAT_00852e6c)
#define DAT_00852e70 NFS4FC(int, DAT_00852e70)
#define DAT_00852e98 NFS4FC(char, DAT_00852e98)
#define g_2edc NFS4FD(int, g_2edc)
#define g_ready NFS4FD(unsigned int, g_ready)
#define cl_my_ping NFS4FC(short, cl_my_ping)
#define g_lobbyname NFS4FC(char, g_lobbyname)
#define g_roomname NFS4FC(char, g_roomname)
#define g_roompass NFS4FC(char, g_roompass)
#define g_row_pwflag NFS4FC(short, g_row_pwflag)
#define g_settings_rx NFS4FD(unsigned char, g_settings_rx)
#define DAT_00853261 NFS4FC(unsigned char, DAT_00853261)
#define g_row_state NFS4FC(unsigned char, g_row_state)
#define g_err NFS4FD(int, g_err)
#define g_payload NFS4FC(char, g_payload)
#define g_payname NFS4FC(short, g_payname)
#define g_req_password NFS4FC(char, g_req_password)
#define g_settings_tx NFS4FC(unsigned char, g_settings_tx)
#define g_8535ac NFS4FC(unsigned int, g_8535ac)
#define DAT_008535bc NFS4FC(char, DAT_008535bc)
#define npsq_thread NFS4FC(int, npsq_thread)
#define npsq_started NFS4FD(int, npsq_started)
#define npsq_busy NFS4FD(int, npsq_busy)
#define npsq_dll_ok NFS4FD(int, npsq_dll_ok)
#define DAT_008535e0 NFS4FC(char, DAT_008535e0)
#define npsq_login_id NFS4FD(int, npsq_login_id)
#define npsq_persona_id NFS4FD(int, npsq_persona_id)
#define npsq_server_hnd NFS4FD(int, npsq_server_hnd)
#define npsq_server_port NFS4FD(int, npsq_server_port)
#define npsq_server_name NFS4FC(char, npsq_server_name)
#define npsq_has_conn NFS4FD(int, npsq_has_conn)
#define npsq_persona_nm NFS4FC(char, npsq_persona_nm)
#define npsq_room_name NFS4FC(char, npsq_room_name)
#define npsq_flag_7c NFS4FC(char, npsq_flag_7c)
#define DAT_00853680 NFS4FC(int, DAT_00853680)
#define DAT_00853698 NFS4FC(char, DAT_00853698)
#define npsq_cfg_f798 NFS4FC(char, npsq_cfg_f798)
#define npsq_cfg_f99c NFS4FC(int, npsq_cfg_f99c)
#define g_surf_w NFS4FD(int, g_surf_w)
#define g_surf_h NFS4FD(int, g_surf_h)
#define DAT_008539ac NFS4FC(int, DAT_008539ac)
#define g_stepcnt NFS4FD(int, g_stepcnt)
#define DAT_008539d0 NFS4FC(int, DAT_008539d0)
#define g_bx NFS4FD(int, g_bx)
#define g_by NFS4FD(int, g_by)
#define g_bw NFS4FD(int, g_bw)
#define g_bh NFS4FD(int, g_bh)
#define g_cx NFS4FD(int, g_cx)
#define g_cy NFS4FD(int, g_cy)
#define g_cw NFS4FD(int, g_cw)
#define g_ch NFS4FD(int, g_ch)
#define DAT_00853a10 NFS4FC(int, DAT_00853a10)
#define g_a20 NFS4FD(int, g_a20)
#define g_a24 NFS4FD(int, g_a24)
#define g_a28 NFS4FD(int, g_a28)
#define g_a2c NFS4FD(int, g_a2c)
#define DAT_00853a30 NFS4FC(char, DAT_00853a30)
#define g_a40 NFS4FC(int, g_a40)
#define g_a48 NFS4FC(int, g_a48)
#define DAT_00853a50 NFS4FC(char, DAT_00853a50)
#define DAT_00853a70 NFS4FC(char, DAT_00853a70)
#define g_screen_rect NFS4FC(int, g_screen_rect)
#define g_scr_w NFS4FD(int, g_scr_w)
#define g_scr_h NFS4FC(int, g_scr_h)
#define DAT_00853ab0 NFS4FC(char, DAT_00853ab0)
#define DAT_00853ad0 NFS4FC(char, DAT_00853ad0)
#define g_sim_split_y NFS4FC(int, g_sim_split_y)
#define g_msg_text_a NFS4FD(int, g_msg_text_a)
#define g_msg_text_b NFS4FD(int, g_msg_text_b)
#define g_peer_info NFS4FD(int, g_peer_info)
#define g_peer_time NFS4FD(int, g_peer_time)
#define g_peer_name NFS4FC(char, g_peer_name)
#define g_sim_mouse_x NFS4FD(int, g_sim_mouse_x)
#define g_sim_mouse_y NFS4FD(int, g_sim_mouse_y)
#define g_sim_minimap_sv NFS4FD(int, g_sim_minimap_sv)
#define g_sim_restart NFS4FD(int, g_sim_restart)
#define g_race_over NFS4FD(int, g_race_over)
#define g_sim_quit NFS4FD(int, g_sim_quit)
#define g_nav_enable_a NFS4FD(int, g_nav_enable_a)
#define g_sim_pause_until NFS4FD(int, g_sim_pause_until)
#define g_sim_audio_off NFS4FD(int, g_sim_audio_off)
#define g_sim_target_tick NFS4FD(int, g_sim_target_tick)
#define g_net_time NFS4FD(int, g_net_time)
#define g_853b38 NFS4FD(int, g_853b38)
#define g_sim_net_quit NFS4FD(int, g_sim_net_quit)
#define g_853b40 NFS4FD(int, g_853b40)
#define g_sim_clk_prev NFS4FD(int, g_sim_clk_prev)
#define g_sim_tick_prev NFS4FD(int, g_sim_tick_prev)
#define g_sim_clk_now NFS4FD(int, g_sim_clk_now)
#define g_sim_clk_delta NFS4FD(int, g_sim_clk_delta)
#define g_sim_tick_delta NFS4FD(int, g_sim_tick_delta)
#define g_net_sync_on NFS4FD(int, g_net_sync_on)
#define g_frame_tick NFS4FD(int, g_frame_tick)
#define g_race_end_time NFS4FD(int, g_race_end_time)
#define g_frame_start NFS4FD(int, g_frame_start)
#define g_sim_input_frame NFS4FD(int, g_sim_input_frame)
#define g_slide NFS4FD(int, g_slide)
#define g_menu_active NFS4FD(int, g_menu_active)
#define g_ovlpanel NFS4FD(int, g_ovlpanel)
#define g_sim_flag78 NFS4FD(int, g_sim_flag78)
#define g_sim_skip_draw NFS4FD(int, g_sim_skip_draw)
#define g_sim_shot_n NFS4FD(int, g_sim_shot_n)
#define g_sim_mouse_xx NFS4FD(int, g_sim_mouse_xx)
#define g_sim_mouse_yy NFS4FD(int, g_sim_mouse_yy)
#define g_sim_mouse_btn NFS4FD(int, g_sim_mouse_btn)
#define g_cblist NFS4FD(int *, g_cblist)
#define g_sim_cblist_a NFS4FD(int *, g_sim_cblist_a)
#define g_sim_slow NFS4FD(int, g_sim_slow)
#define g_sim_settings NFS4FC(int, g_sim_settings)
#define g_ns_key_repeat NFS4FD(int, g_ns_key_repeat)
#define g_ns_last_key NFS4FD(int, g_ns_last_key)
#define g_ns_in_type NFS4FD(char, g_ns_in_type)
#define g_ns_in_lag NFS4FD(char, g_ns_in_lag)
#define g_ns_in_state NFS4FC(char, g_ns_in_state)
#define g_ns_lock NFS4FD(void *, g_ns_lock)
#define g_ns_pause_flag NFS4FD(int, g_ns_pause_flag)
#define g_ns_resume_flag NFS4FD(int, g_ns_resume_flag)
#define g_ns_lead_frames NFS4FD(int, g_ns_lead_frames)
#define g_ns_frame_limit NFS4FD(int, g_ns_frame_limit)
#define g_ns_active NFS4FD(int, g_ns_active)
#define g_ns_chunk_off NFS4FD(int, g_ns_chunk_off)
#define g_ns_chunk_buf NFS4FD(char *, g_ns_chunk_buf)
#define g_click_prev NFS4FD(int, g_click_prev)
#define g_slide_prev_time NFS4FD(int, g_slide_prev_time)
#define g_layout NFS4FC(int, g_layout)
#define g_peek_flag NFS4FD(int, g_peek_flag)
#define g_slide_x NFS4FC(int, g_slide_x)
#define g_sync_current NFS4FC(unsigned int, g_sync_current)
#define DAT_008554d0 NFS4FC(unsigned int, DAT_008554d0)
#define DAT_008564d0 NFS4FC(int, DAT_008564d0)
#define g_sync_consumed NFS4FD(int, g_sync_consumed)
#define g_sync_queued NFS4FC(int, g_sync_queued)
#define g_sync_thr_a NFS4FD(int, g_sync_thr_a)
#define g_sync_thr_b NFS4FD(int, g_sync_thr_b)
#define g_sync_thr_c NFS4FD(int, g_sync_thr_c)
#define g_sync_peak_lag NFS4FC(unsigned char, g_sync_peak_lag)
#define g_skid_outverts NFS4FC(float, g_skid_outverts)
#define g_skid_bufs NFS4FD(char *, g_skid_bufs)
#define g_skid_tmpverts NFS4FC(float, g_skid_tmpverts)
#define g_prop_pool NFS4FC(char, g_prop_pool)
#define g_prop_table NFS4FC(char *, g_prop_table)
#define g_prop_count NFS4FD(int, g_prop_count)
#define g_overlay_zref NFS4FD(float, g_overlay_zref)
#define DAT_0086fa90 NFS4FD(float, DAT_0086fa90)
#define DAT_0086fa94 NFS4FD(float, DAT_0086fa94)
#define DAT_0086fa98 NFS4FD(float, DAT_0086fa98)
#define DAT_0086fa9c NFS4FD(float, DAT_0086fa9c)
#define g_prim_zref0 NFS4FD(float, g_prim_zref0)
#define g_prim_zref2 NFS4FD(float, g_prim_zref2)
#define g_prim_zref1 NFS4FD(float, g_prim_zref1)
#define g_prim_zref3 NFS4FD(float, g_prim_zref3)
#define g_zdepth_bias NFS4FD(float, g_zdepth_bias)
#define DAT_0086fab4 NFS4FC(RList, DAT_0086fab4)
#define g_overlay_list NFS4FD(RList, g_overlay_list)
#define g_far_buckets NFS4FC(RList, g_far_buckets)
#define g_near_buckets NFS4FC(RList, g_near_buckets)
#define g_sort_buckets NFS4FC(RList, g_sort_buckets)
#define g_netsync_state NFS4FD(g_netsync_state_t, g_netsync_state)
#define g_clear_3c NFS4FD(int, g_clear_3c)
#define g_clear_40 NFS4FD(int, g_clear_40)
#define g_snd_handle NFS4FD(unsigned int, g_snd_handle)
#define g_snd_handle2 NFS4FD(unsigned int, g_snd_handle2)
#define g_snd_dist_handle NFS4FC(unsigned int, g_snd_dist_handle)
#define g_snd_impact_handle NFS4FC(unsigned int, g_snd_impact_handle)
#define g_snd_active NFS4FD(int, g_snd_active)
#define DAT_0087ee60 NFS4FD(int, DAT_0087ee60)
#define DAT_0087ee64 NFS4FD(unsigned int, DAT_0087ee64)
#define DAT_0087ee68 NFS4FD(int, DAT_0087ee68)
#define g_snd_type NFS4FC(int, g_snd_type)
#define g_snd_qcount NFS4FC(int, g_snd_qcount)
#define DAT_0087ee7c NFS4FD(int, DAT_0087ee7c)
#define DAT_0087ee80 NFS4FD(int, DAT_0087ee80)
#define g_snd_impact_flag NFS4FC(int, g_snd_impact_flag)
#define g_snd_impact_vol NFS4FC(int, g_snd_impact_vol)
#define g_snd_queue0 NFS4FC(unsigned int, g_snd_queue0)
#define g_snd_queue1 NFS4FC(unsigned int, g_snd_queue1)
#define g_snd_dist_id NFS4FD(int, g_snd_dist_id)
#define g_snd_dist_on NFS4FC(int, g_snd_dist_on)
#define g_snd_impact_on NFS4FC(int, g_snd_impact_on)
#define DAT_0087f334 NFS4FD(unsigned int, DAT_0087f334)
#define DAT_0087f338 NFS4FD(int, DAT_0087f338)
#define DAT_0087f33c NFS4FD(int, DAT_0087f33c)
#define DAT_0087f340 NFS4FD(int, DAT_0087f340)
#define DAT_0087f344 NFS4FD(unsigned int, DAT_0087f344)
#define DAT_0087f348 NFS4FD(int, DAT_0087f348)
#define DAT_0087f34c NFS4FC(int, DAT_0087f34c)
#define DAT_0087f354 NFS4FD(short *, DAT_0087f354)
#define DAT_0087f358 NFS4FC(char, DAT_0087f358)
#define g_spike_slots NFS4FC(char, g_spike_slots)
#define DAT_0087f398 NFS4FD(int, DAT_0087f398)
#define DAT_0087f39c NFS4FC(int, DAT_0087f39c)
#define DAT_0087f3b0 NFS4FC(int, DAT_0087f3b0)
#define DAT_0087f5e4 NFS4FC(unsigned int, DAT_0087f5e4)
#define DAT_0087f5ec NFS4FC(char, DAT_0087f5ec)
#define DAT_0087f6ac NFS4FC(char, DAT_0087f6ac)
#define DAT_0087f76c NFS4FC(char, DAT_0087f76c)
#define DAT_0087f7e0 NFS4FD(unsigned char, DAT_0087f7e0)
#define DAT_0087f7e1 NFS4FC(unsigned char, DAT_0087f7e1)
#define DAT_0089236c NFS4FC(char, DAT_0089236c)
#define DAT_0089812c NFS4FC(char, DAT_0089812c)
#define DAT_008981ac NFS4FC(float, DAT_008981ac)
#define DAT_008981b8 NFS4FC(float, DAT_008981b8)
#define DAT_008981c4 NFS4FC(char, DAT_008981c4)
#define DAT_00898acc NFS4FC(Car *, DAT_00898acc)
#define DAT_00898ad4 NFS4FC(Car *, DAT_00898ad4)
#define g_ranked_count NFS4FD(int, g_ranked_count)
#define g_stream_request_generation NFS4FD(unsigned int, g_stream_request_generation)
#define g_dropdown_tick NFS4FD(int, g_dropdown_tick)
#define g_dropdown_prev NFS4FD(int, g_dropdown_prev)
#define g_font_no_draw NFS4FD(int, g_font_no_draw)
#define g_font_scale NFS4FD(float, g_font_scale)
#define g_font_is_320 NFS4FD(int, g_font_is_320)
#define g_font_scale_saved NFS4FD(float, g_font_scale_saved)
#define g_font_scale_requested NFS4FD(float, g_font_scale_requested)
#define g_font_queued_text NFS4FC(char, g_font_queued_text)
#define g_font_queued_count NFS4FD(int, g_font_queued_count)
#define g_font_object NFS4FD(int, g_font_object)
#define g_font_data NFS4FD(short *, g_font_data)
#define DAT_0089a344 NFS4FD(unsigned short, DAT_0089a344)
#define DAT_0089a346 NFS4FD(unsigned short, DAT_0089a346)
#define DAT_0089a348 NFS4FC(unsigned short, DAT_0089a348)
#define g_text_table NFS4FC(char *, g_text_table)
#define g_tex_index NFS4FC(unsigned char, g_tex_index)
#define DAT_008aa354 NFS4FC(char, DAT_008aa354)
#define DAT_008aa358 NFS4FC(int, DAT_008aa358)
#define DAT_008aa360 NFS4FC(char, DAT_008aa360)
#define DAT_008aa36c NFS4FC(char, DAT_008aa36c)
#define g_skid_palette NFS4FC(char, g_skid_palette)
#define DAT_008aa384 NFS4FC(char, DAT_008aa384)
#define DAT_008aa390 NFS4FC(char, DAT_008aa390)
#define DAT_008aa39c NFS4FD(int, DAT_008aa39c)
#define DAT_008aa3a0 NFS4FC(char, DAT_008aa3a0)
#define DAT_008aa3a8 NFS4FC(unsigned char, DAT_008aa3a8)
#define DAT_008aa3ac NFS4FC(char, DAT_008aa3ac)
#define DAT_008aa3b8 NFS4FC(char, DAT_008aa3b8)
#define DAT_008aa3c4 NFS4FC(char, DAT_008aa3c4)
#define DAT_008aa3c8 NFS4FD(int, DAT_008aa3c8)
#define DAT_008aa3cc NFS4FC(unsigned char, DAT_008aa3cc)
#define DAT_008aa3d0 NFS4FC(char, DAT_008aa3d0)
#define DAT_008aa3d8 NFS4FC(unsigned char, DAT_008aa3d8)
#define DAT_008aa3dc NFS4FC(char, DAT_008aa3dc)
#define DAT_008aa3e8 NFS4FC(char, DAT_008aa3e8)
#define DAT_008aa3f4 NFS4FC(char, DAT_008aa3f4)
#define DAT_008aa400 NFS4FC(char, DAT_008aa400)
#define DAT_008aa404 NFS4FC(int, DAT_008aa404)
#define DAT_008aa460 NFS4FC(char, DAT_008aa460)
#define DAT_008aa46c NFS4FC(char, DAT_008aa46c)
#define DAT_008aa470 NFS4FC(int, DAT_008aa470)
#define DAT_008aa478 NFS4FC(char, DAT_008aa478)
#define DAT_008aa484 NFS4FC(char, DAT_008aa484)
#define g_thrashed_atlas_grid NFS4FC(unsigned char, g_thrashed_atlas_grid)
#define g_last_frame_tick NFS4FD(int, g_last_frame_tick)
#define g_thrashed_tile_table NFS4FC(char, g_thrashed_tile_table)
#define g_atlas_next_tile NFS4FD(int, g_atlas_next_tile)
#define g_thrashed_image_slots NFS4FC(char, g_thrashed_image_slots)
#define g_thrashed_image_count NFS4FD(int, g_thrashed_image_count)
#define g_cursor_enabled NFS4FD(int, g_cursor_enabled)
#define g_thrashed_clear_guard NFS4FD(int, g_thrashed_clear_guard)
#define g_thrashed_cursor_textures NFS4FC(int, g_thrashed_cursor_textures)
#define g_thrashed_cursor_type NFS4FD(int, g_thrashed_cursor_type)
#define g_cursor_prev NFS4FD(int, g_cursor_prev)
#define g_cursor_tick NFS4FD(int, g_cursor_tick)
#define g_thrashed_cursor_frame NFS4FD(int, g_thrashed_cursor_frame)
#define g_thrashed_cursor_hotspots NFS4FD(int, g_thrashed_cursor_hotspots)
#define DAT_008adc08 NFS4FC(int, DAT_008adc08)
#define g_sector_tbl NFS4FC(unsigned int, g_sector_tbl)
#define g_skid_wheels NFS4FC(char, g_skid_wheels)
#define cl_poll_time NFS4FD(int, cl_poll_time)
#define cl_tab_index NFS4FD(int, cl_tab_index)
#define g_chatlist_tab_ptr NFS4FD(int *, g_chatlist_tab_ptr)
#define g_chatlist_players NFS4FC(char, g_chatlist_players)
#define cl_area NFS4FC(char, cl_area)
#define cl_hdr_rect NFS4FC(char, cl_hdr_rect)
#define DAT_008af420 NFS4FC(char, DAT_008af420)
#define cl_unk_4e0 NFS4FC(int, cl_unk_4e0)
#define g_chatlist_xoff NFS4FD(int, g_chatlist_xoff)
#define cl_sel NFS4FD(int, cl_sel)
#define cl_hover_x NFS4FD(int, cl_hover_x)
#define cl_hover_y NFS4FD(int, cl_hover_y)
#define cl_hover_on NFS4FD(int, cl_hover_on)
#define cl_hover_timer NFS4FD(int, cl_hover_timer)
#define cl_hover_id NFS4FD(int, cl_hover_id)
#define cl_hover_entry NFS4FD(unsigned char *, cl_hover_entry)
#define g_chatlist_selected_count NFS4FD(int, g_chatlist_selected_count)
#define cl_sel_ids NFS4FC(int, cl_sel_ids)
#define DAT_008af960 NFS4FC(char, DAT_008af960)
#define g_carspec_table_p1 NFS4FC(unsigned char, g_carspec_table_p1)
#define g_carspec_table_p2 NFS4FC(unsigned char, g_carspec_table_p2)
#define g_path_buf NFS4FC(char, g_path_buf)
#define g_wall_rand_sel NFS4FD(int, g_wall_rand_sel)
#define g_wall_movie_on NFS4FD(int, g_wall_movie_on)
#define g_wall_timer NFS4FD(int, g_wall_timer)
#define g_wall_alpha NFS4FD(int, g_wall_alpha)
#define DAT_008b0f88 NFS4FD(int, DAT_008b0f88)
#define g_wall_movie_sel NFS4FC(int, g_wall_movie_sel)
#define DAT_008b0f94 NFS4FD(int, DAT_008b0f94)
#define DAT_008b0f98 NFS4FD(int, DAT_008b0f98)
#define g_wall_variant4 NFS4FD(int, g_wall_variant4)
#define g_wall_fill_flag NFS4FD(int, g_wall_fill_flag)
#define g_wall_row_base NFS4FD(int, g_wall_row_base)
#define DAT_008b0fa8 NFS4FC(char, DAT_008b0fa8)
#define g_wall_tile_tbl NFS4FC(int, g_wall_tile_tbl)
#define g_tex_corner NFS4FD(int, g_tex_corner)
#define g_tex_edge NFS4FC(int, g_tex_edge)
#define g_wall_still_only NFS4FD(int, g_wall_still_only)
#define w_view_state NFS4FC(int, w_view_state)
#define w_coverage NFS4FC(int, w_coverage)
#define g_weather_id NFS4FD(int, g_weather_id)
#define g_weather_pct NFS4FD(int, g_weather_pct)
#define w_zone_a NFS4FD(int, w_zone_a)
#define w_zone_b NFS4FD(int, w_zone_b)
#define w_zone_c NFS4FC(short, w_zone_c)
#define w_fade_a NFS4FD(int, w_fade_a)
#define w_fade_b NFS4FD(int, w_fade_b)
#define w_fade_c NFS4FD(int, w_fade_c)
#define w_fade_d NFS4FD(int, w_fade_d)
#define g_weather_kind NFS4FD(int, g_weather_kind)
#define w_p_size NFS4FD(float, w_p_size)
#define w_max_count NFS4FD(int, w_max_count)
#define w_color NFS4FD(int, w_color)
#define w_zone_start NFS4FD(short, w_zone_start)
#define w_zone_end NFS4FD(short, w_zone_end)
#define w_zone_ramp NFS4FC(short, w_zone_ramp)
#define w_wind_off NFS4FD(int, w_wind_off)
#define w_fade_base NFS4FD(int, w_fade_base)
#define w_far NFS4FD(float, w_far)
#define w_inv_far NFS4FD(float, w_inv_far)
#define w_box_top NFS4FD(float, w_box_top)
#define w_box_bottom_neg NFS4FD(float, w_box_bottom_neg)
#define w_box_half NFS4FD(float, w_box_half)
#define w_box_ymin NFS4FD(float, w_box_ymin)
#define w_box_ymax NFS4FD(float, w_box_ymax)
#define w_box_yrange NFS4FD(float, w_box_yrange)
#define w_velocity NFS4FC(float, w_velocity)
#define w_splash_count NFS4FD(int, w_splash_count)
#define w_splash_life NFS4FD(int, w_splash_life)
#define w_splash_size NFS4FD(float, w_splash_size)
#define w_splash_alpha NFS4FD(int, w_splash_alpha)
#define w_last_update NFS4FC(int, w_last_update)
#define DAT_008b1c30 NFS4FC(char, DAT_008b1c30)
#define DAT_008b1c3c NFS4FC(char, DAT_008b1c3c)
#define w_pstate NFS4FC(char, w_pstate)
#define w_ppos NFS4FC(char, w_ppos)
#define w_proj NFS4FC(char, w_proj)
#define w_splash NFS4FC(char, w_splash)
#define g_ddo_vidcnt NFS4FD(int, g_ddo_vidcnt)
#define g_ddo_createcnt NFS4FD(int, g_ddo_createcnt)
#define g_ddo_x NFS4FD(int, g_ddo_x)
#define g_ddo_y NFS4FD(int, g_ddo_y)
#define g_ddo_width NFS4FD(int, g_ddo_width)
#define g_ddo_height NFS4FD(int, g_ddo_height)
#define g_ddo_doubled NFS4FD(int, g_ddo_doubled)
#define g_ddovl_mode NFS4FD(int, g_ddovl_mode)
#define g_ddovl_surface NFS4FC(void *, g_ddovl_surface)
#define g_heap_arena_table NFS4FD(char *, g_heap_arena_table)
#define g_heap_arena_copy NFS4FC(int, g_heap_arena_copy)
#define g_thread_main_handle NFS4FD(void *, g_thread_main_handle)
#define g_thread_main_id NFS4FD(unsigned int, g_thread_main_id)
#define g_main_info_done NFS4FC(int, g_main_info_done)
#define DAT_009e6cb4 NFS4FC(unsigned char, DAT_009e6cb4)
#define g_tickreg NFS4FC(int, g_tickreg)
#define g_period16 NFS4FD(int, g_period16)
#define g_resolution NFS4FD(unsigned int, g_resolution)
#define g_next_time NFS4FD(int, g_next_time)
#define g_timer_user_callback NFS4FD(int, g_timer_user_callback)
#define g_timer_event NFS4FD(void *, g_timer_event)
#define g_cbthread NFS4FC(int, g_cbthread)
#define g_timer_mm_id NFS4FD(unsigned int, g_timer_mm_id)
#define g_frac NFS4FD(int, g_frac)
#define g_cb_event NFS4FD(void *, g_cb_event)
#define g_running NFS4FD(int, g_running)
#define g_pit_accum NFS4FD(int, g_pit_accum)
#define g_timer_thread NFS4FC(int, g_timer_thread)
#define g_ms_count NFS4FD(int, g_ms_count)
#define g_ticks NFS4FC(int, g_ticks)
#define g_snd_timer_armed NFS4FD(unsigned char, g_snd_timer_armed)
#define g_snd_activate_set NFS4FD(unsigned char, g_snd_activate_set)
#define g_snd_exit_registered NFS4FD(unsigned char, g_snd_exit_registered)
#define g_snd_thread_flag NFS4FD(unsigned char, g_snd_thread_flag)
#define g_snd_drv_flags NFS4FD(int, g_snd_drv_flags)
#define g_snd_thread_result NFS4FD(int, g_snd_thread_result)
#define g_snd_start_arg NFS4FD(int, g_snd_start_arg)
#define g_mix_rate NFS4FD(unsigned short, g_mix_rate)
#define g_snd_word_9e6d72 NFS4FC(short, g_snd_word_9e6d72)
#define p_iSNDdirectcaps NFS4FD(p_iSNDdirectcaps_t, p_iSNDdirectcaps)
#define p_iSNDdirectstart NFS4FD(p_iSNDdirectstart_t, p_iSNDdirectstart)
#define p_iSNDdirectstop NFS4FD(p_iSNDdirectstop_t, p_iSNDdirectstop)
#define p_iSNDdirectmixlatency NFS4FD(p_iSNDdirectmixlatency_t, p_iSNDdirectmixlatency)
#define p_iSNDdirectrecordstart NFS4FD(p_iSNDdirectrecordstart_t, p_iSNDdirectrecordstart)
#define p_iSNDdirectrecordpacket NFS4FD(p_iSNDdirectrecordpacket_t, p_iSNDdirectrecordpacket)
#define p_iSNDdirectrecordstop NFS4FD(p_iSNDdirectrecordstop_t, p_iSNDdirectrecordstop)
#define p_iSNDdirectfxinit NFS4FD(p_iSNDdirectfxinit_t, p_iSNDdirectfxinit)
#define p_iSNDdirectserve NFS4FD(p_iSNDdirectserve_t, p_iSNDdirectserve)
#define p_iSNDdirectcreate3dbuf NFS4FD(p_iSNDdirectcreate3dbuf_t, p_iSNDdirectcreate3dbuf)
#define p_iSNDdirectremovebuf NFS4FD(p_iSNDdirectremovebuf_t, p_iSNDdirectremovebuf)
#define p_iSNDdirectplay3d NFS4FD(p_iSNDdirectplay3d_t, p_iSNDdirectplay3d)
#define p_iSNDdirectpos3d NFS4FD(p_iSNDdirectpos3d_t, p_iSNDdirectpos3d)
#define p_iSNDdirectvol NFS4FD(p_iSNDdirectvol_t, p_iSNDdirectvol)
#define p_iSNDdirectfxlevel NFS4FD(p_iSNDdirectfxlevel_t, p_iSNDdirectfxlevel)
#define p_iSNDdirectrate NFS4FD(p_iSNDdirectrate_t, p_iSNDdirectrate)
#define p_iSNDdirectstopbuf NFS4FD(p_iSNDdirectstopbuf_t, p_iSNDdirectstopbuf)
#define g_snd_pre_start_cb NFS4FD(void *, g_snd_pre_start_cb)
#define DAT_009e6dc0 NFS4FC(unsigned char, DAT_009e6dc0)
#define DAT_009e6dc5 NFS4FC(char, DAT_009e6dc5)
#define g_snd_driver_module NFS4FC(char, g_snd_driver_module)
#define DAT_009e6fc4 NFS4FD(int, DAT_009e6fc4)
#define DAT_009e7041 NFS4FC(char, DAT_009e7041)
#define g_stream_owner NFS4FC(unsigned char, g_stream_owner)
#define DAT_009e7064 NFS4FC(char, DAT_009e7064)
#define g_dir_len NFS4FD(int, g_dir_len)
#define g_dir_buf NFS4FC(char, g_dir_buf)
#define g_full_path NFS4FC(char, g_full_path)
#define DAT_009e7390 NFS4FC(char, DAT_009e7390)
#define DAT_009e7790 NFS4FC(char, DAT_009e7790)
#define DAT_009e7f90 NFS4FC(char, DAT_009e7f90)
#define g_mix_flag NFS4FD(int, g_mix_flag)
#define DAT_009e7f98 NFS4FC(unsigned int, DAT_009e7f98)
#define p_THRASH_drawpointmesh NFS4FD(p_THRASH_drawpointmesh_t, p_THRASH_drawpointmesh)
#define p_THRASH_drawpointstrip NFS4FD(p_THRASH_drawpointstrip_t, p_THRASH_drawpointstrip)
#define p_THRASH_drawlinestrip NFS4FD(p_THRASH_drawlinestrip_t, p_THRASH_drawlinestrip)
#define p_THRASH_drawlinemesh NFS4FD(p_THRASH_drawlinemesh_t, p_THRASH_drawlinemesh)
#define p_THRASH_drawpoint NFS4FD(p_THRASH_drawpoint_t, p_THRASH_drawpoint)
#define p_THRASH_writerect NFS4FD(p_THRASH_writerect_t, p_THRASH_writerect)
#define p_THRASH_treset NFS4FD(p_THRASH_treset_t, p_THRASH_treset)
#define p_THRASH_drawtristrip NFS4FD(p_THRASH_drawtristrip_t, p_THRASH_drawtristrip)
#define p_THRASH_readrect NFS4FD(p_THRASH_readrect_t, p_THRASH_readrect)
#define p_THRASH_drawtrimesh NFS4FD(p_THRASH_drawtrimesh_t, p_THRASH_drawtrimesh)
#define p_THRASH_drawline NFS4FD(p_THRASH_drawline_t, p_THRASH_drawline)
#define p_THRASH_clip NFS4FD(p_THRASH_clip_t, p_THRASH_clip)
#define p_THRASH_drawquadmesh NFS4FD(p_THRASH_drawquadmesh_t, p_THRASH_drawquadmesh)
#define p_THRASH_restore NFS4FD(p_THRASH_restore_t, p_THRASH_restore)
#define p_THRASH_settexture NFS4FD(p_THRASH_settexture_t, p_THRASH_settexture)
#define p_THRASH_window NFS4FD(p_THRASH_window_t, p_THRASH_window)
#define p_THRASH_pageflip NFS4FD(p_THRASH_pageflip_t, p_THRASH_pageflip)
#define p_THRASH_selectdisplay NFS4FD(p_THRASH_selectdisplay_t, p_THRASH_selectdisplay)
#define p_THRASH_sync NFS4FD(p_THRASH_sync_t, p_THRASH_sync)
#define p_THRASH_drawquad NFS4FD(p_THRASH_drawquad_t, p_THRASH_drawquad)
#define p_THRASH_flushwindow NFS4FD(p_THRASH_flushwindow_t, p_THRASH_flushwindow)
#define p_THRASH_lockwindow NFS4FD(p_THRASH_lockwindow_t, p_THRASH_lockwindow)
#define p_THRASH_setvideomode NFS4FD(p_THRASH_setvideomode_t, p_THRASH_setvideomode)
#define p_THRASH_unlockwindow NFS4FD(p_THRASH_unlockwindow_t, p_THRASH_unlockwindow)
#define p_THRASH_drawtrifan NFS4FD(p_THRASH_drawtrifan_t, p_THRASH_drawtrifan)
#define p_THRASH_tupdate NFS4FD(p_THRASH_tupdate_t, p_THRASH_tupdate)
#define p_THRASH_talloc NFS4FD(p_THRASH_talloc_t, p_THRASH_talloc)
#define p_THRASH_setstate NFS4FD(p_THRASH_setstate_t, p_THRASH_setstate)
#define p_THRASH_clearwindow NFS4FD(p_THRASH_clearwindow_t, p_THRASH_clearwindow)
#define p_THRASH_drawtri NFS4FD(p_THRASH_drawtri_t, p_THRASH_drawtri)
#define p_THRASH_init NFS4FD(p_THRASH_init_t, p_THRASH_init)
#define p_THRASH_about NFS4FD(p_THRASH_about_t, p_THRASH_about)
#define p_THRASH_is NFS4FC(p_THRASH_is_t, p_THRASH_is)
#define g_recip_tbl NFS4FC(unsigned int, g_recip_tbl)
#define g_kbd_queue NFS4FC(unsigned char, g_kbd_queue)
#define g_msg_table NFS4FC(int, g_msg_table)
#define DAT_009e94b0 NFS4FC(int, DAT_009e94b0)
#define g_kbd_head NFS4FD(int, g_kbd_head)
#define DAT_009e94c8 NFS4FD(void *, DAT_009e94c8)
#define g_kbd_tail NFS4FD(int, g_kbd_tail)
#define g_kbd_size NFS4FD(int, g_kbd_size)
#define g_kbd_raw_mode NFS4FD(int, g_kbd_raw_mode)
#define g_kbd_scan NFS4FC(int, g_kbd_scan)
#define DAT_009e94e0 NFS4FC(int, DAT_009e94e0)
#define DAT_009e94f0 NFS4FD(int, DAT_009e94f0)
#define DAT_009e94f4 NFS4FC(unsigned char, DAT_009e94f4)
#define DAT_009e94f8 NFS4FC(int, DAT_009e94f8)
#define DAT_009e9500 NFS4FC(unsigned int *, DAT_009e9500)
#define g_async_reader NFS4FC(char, g_async_reader)
#define g_thread_rec NFS4FC(int, g_thread_rec)
#define g_yuv_b NFS4FC(unsigned int, g_yuv_b)
#define g_yuv_g NFS4FC(unsigned int, g_yuv_g)
#define g_yuv_r NFS4FC(unsigned int, g_yuv_r)
#define g_yuv_t3 NFS4FC(unsigned int, g_yuv_t3)
#define g_yuv_t5 NFS4FC(unsigned int, g_yuv_t5)
#define g_yuv_t7 NFS4FC(unsigned int, g_yuv_t7)
#define g_yuv_bpp_cached NFS4FC(unsigned int, g_yuv_bpp_cached)
#define g_timer_callbacks NFS4FC(char, g_timer_callbacks)
#define g_thread NFS4FC(int, g_thread)
#define g_timer_cs NFS4FD(void *, g_timer_cs)
#define g_mad_dcscale NFS4FC(int, g_mad_dcscale)
#define g_mad_clamp NFS4FC(unsigned char, g_mad_clamp)
#define DAT_009eabe8 NFS4FC(int, DAT_009eabe8)
#define DAT_009eace8 NFS4FC(int, DAT_009eace8)
#define g_mad_vlc NFS4FC(unsigned int, g_mad_vlc)
#define g_mad_tab1 NFS4FC(unsigned int, g_mad_tab1)
#define g_mad_tab2 NFS4FC(unsigned int, g_mad_tab2)
#define g_mad_tab0 NFS4FC(unsigned int, g_mad_tab0)
#define DAT_009ebee8 NFS4FC(int, DAT_009ebee8)
#define g_mad_ready NFS4FD(int, g_mad_ready)
#define g_mad_bitbuf NFS4FD(unsigned int, g_mad_bitbuf)
#define g_mad_flag NFS4FD(int, g_mad_flag)
#define g_mad_bitcnt NFS4FD(int, g_mad_bitcnt)
#define g_mad_ptr NFS4FD(unsigned short *, g_mad_ptr)
#define g_ntrans_providers NFS4FC(int, g_ntrans_providers)
#define g_nt_ent NFS4FC(int, g_nt_ent)
#define g_ntrans_session_list NFS4FC(char, g_ntrans_session_list)
#define g_conn_list_closing NFS4FC(int, g_conn_list_closing)
#define g_conn_list_open NFS4FC(int, g_conn_list_open)
#define DAT_009ec390 NFS4FC(char, DAT_009ec390)
#define g_adv_thread NFS4FC(int, g_adv_thread)
#define g_adv_done NFS4FD(int, g_adv_done)
#define g_adv_running NFS4FD(int, g_adv_running)
#define g_adv_socket NFS4FD(unsigned int, g_adv_socket)
#define g_adv_value NFS4FD(int, g_adv_value)
#define g_adv_sockaddr NFS4FC(unsigned char, g_adv_sockaddr)
#define g_adv_pkt NFS4FC(unsigned char, g_adv_pkt)
#define g_adv_pkt_name NFS4FC(char, g_adv_pkt_name)
#define g_adv_pkt_addr NFS4FC(unsigned char, g_adv_pkt_addr)
#define g_adv_pkt_tail NFS4FC(unsigned short, g_adv_pkt_tail)
#define DAT_009ed410 NFS4FC(char, DAT_009ed410)
#define g_tcp_mtu NFS4FC(unsigned short, g_tcp_mtu)
#define g_exit_fns NFS4FC(void *, g_exit_fns)
#define g_exit_count NFS4FC(int, g_exit_count)
#define DAT_009ed630 NFS4FD(int, DAT_009ed630)
#define DAT_009ed634 NFS4FD(char * *, DAT_009ed634)
#define DAT_009ed638 NFS4FD(int, DAT_009ed638)
#define g_argv NFS4FD(char * *, g_argv)
#define g_mutex NFS4FC(int, g_mutex)
#define DAT_009ed648 NFS4FD(int, DAT_009ed648)
#define g_app_active NFS4FD(int, g_app_active)
#define g_com_obj NFS4FC(int, g_com_obj)
#define DAT_009ed658 NFS4FD(int, DAT_009ed658)
#define DAT_009ed65c NFS4FD(int, DAT_009ed65c)
#define g_mode_table NFS4FD(int, g_mode_table)
#define DAT_009ed664 NFS4FD(int, DAT_009ed664)
#define DAT_009ed668 NFS4FD(int, DAT_009ed668)
#define g_cur_bpp NFS4FD(int, g_cur_bpp)
#define DAT_009ed670 NFS4FC(int, DAT_009ed670)
#define DAT_009eda84 NFS4FD(unsigned char, DAT_009eda84)
#define DAT_009eda85 NFS4FD(unsigned char, DAT_009eda85)
#define DAT_009eda86 NFS4FD(unsigned char, DAT_009eda86)
#define DAT_009eda87 NFS4FC(unsigned char, DAT_009eda87)
#define g_ddraw_locked NFS4FC(int, g_ddraw_locked)
#define g_flag_eda94 NFS4FC(unsigned char, g_flag_eda94)
#define DAT_009eda98 NFS4FC(int, DAT_009eda98)
#define DAT_009edaa0 NFS4FD(int, DAT_009edaa0)
#define DAT_009edaa4 NFS4FD(int, DAT_009edaa4)
#define g_hwnd NFS4FC(int, g_hwnd)
#define g_bpp_byte NFS4FD(unsigned char, g_bpp_byte)
#define g_fullscreen NFS4FD(unsigned char, g_fullscreen)
#define DAT_009edab2 NFS4FD(unsigned char, DAT_009edab2)
#define g_flag_ab3 NFS4FD(unsigned char, g_flag_ab3)
#define DAT_009edab4 NFS4FC(unsigned char, DAT_009edab4)
#define g_flag_ab6 NFS4FD(unsigned char, g_flag_ab6)
#define DAT_009edab7 NFS4FD(unsigned char, DAT_009edab7)
#define DAT_009edab8 NFS4FD(int, DAT_009edab8)
#define DAT_009edabc NFS4FD(int, DAT_009edabc)
#define g_com_count NFS4FC(int, g_com_count)
#define DAT_009edad0 NFS4FD(int, DAT_009edad0)
#define DAT_009edad4 NFS4FD(int, DAT_009edad4)
#define g_mouse_max_y NFS4FD(int, g_mouse_max_y)
#define g_mouse_max_x NFS4FD(int, g_mouse_max_x)
#define g_mouse_zero NFS4FD(int, g_mouse_zero)
#define g_mouse_min_x NFS4FD(int, g_mouse_min_x)
#define g_mouse_min_y NFS4FD(int, g_mouse_min_y)
#define g_mouse_extra NFS4FD(int, g_mouse_extra)
#define g_aio_channels NFS4FC(char, g_aio_channels)
#define g_aio_reqpool NFS4FD(void *, g_aio_reqpool)
#define g_aio_cache_list NFS4FC(int, g_aio_cache_list)
#define g_aio_cs NFS4FD(void *, g_aio_cs)
#define g_aio_cache_seq NFS4FD(int, g_aio_cache_seq)
#define g_aio_free_list NFS4FC(int, g_aio_free_list)
#define DAT_009edb40 NFS4FC(char, DAT_009edb40)
#define DAT_009edb74 NFS4FC(unsigned int, DAT_009edb74)
#define g_t_thread_handle NFS4FC(int, g_t_thread_handle)
#define g_t_thread_id NFS4FD(unsigned int, g_t_thread_id)
#define g_t_hlineapp NFS4FD(unsigned int, g_t_hlineapp)
#define g_t_props NFS4FD(int, g_t_props)
#define g_t_incoming NFS4FD(int, g_t_incoming)
#define g_t_hline NFS4FD(unsigned int, g_t_hline)
#define g_t_ndevs NFS4FD(int, g_t_ndevs)
#define g_t_link NFS4FD(int, g_t_link)
#define g_t_devcaps NFS4FD(unsigned int *, g_t_devcaps)
#define g_t_apiver NFS4FD(unsigned int, g_t_apiver)
#define g_t_hcall NFS4FD(unsigned int, g_t_hcall)
#define g_t_numdevs NFS4FD(unsigned int, g_t_numdevs)
#define g_t_commh NFS4FD(void *, g_t_commh)
#define g_t_devtab NFS4FD(unsigned char *, g_t_devtab)
#define g_t_flag NFS4FD(int, g_t_flag)
#define g_t_state NFS4FD(int, g_t_state)
#define g_t_log NFS4FC(char, g_t_log)
#define g_serial_rx_cb NFS4FC(char, g_serial_rx_cb)
#define s_crinc NFS4FD(int, s_crinc)
#define s_cbinc NFS4FD(int, s_cbinc)
#define s_cginc NFS4FD(int, s_cginc)
#define s_rdp NFS4FD(unsigned int *, s_rdp)
#define s_cdp NFS4FD(unsigned int *, s_cdp)
#define s_cindex NFS4FD(int, s_cindex)
#define s_crgbp NFS4FD(unsigned char *, s_crgbp)
#define s_gcenter NFS4FD(int, s_gcenter)
#define DAT_009eecb0 NFS4FD(int, DAT_009eecb0)
#define s_bcenter NFS4FD(int, s_bcenter)
#define s_colormax NFS4FD(int, s_colormax)
#define s_xsqr NFS4FD(int, s_xsqr)
#define s_gdp NFS4FD(unsigned int *, s_gdp)
#define s_cdist NFS4FD(int, s_cdist)
#define s_rcenter NFS4FD(int, s_rcenter)
#define s_rdist NFS4FD(int, s_rdist)
#define s_rrgbp NFS4FD(unsigned char *, s_rrgbp)
#define s_grgbp NFS4FD(unsigned char *, s_grgbp)
#define s_gdist NFS4FD(int, s_gdist)
#define s_gstride NFS4FD(int, s_gstride)
#define s_rstride NFS4FD(int, s_rstride)
#define s_rxx NFS4FD(int, s_rxx)
#define s_g0 NFS4FD(int, s_g0)
#define s_gmin NFS4FD(int, s_gmin)
#define s_gmax NFS4FD(int, s_gmax)
#define s_gxx0 NFS4FD(int, s_gxx0)
#define s_gxx NFS4FD(int, s_gxx)
#define s_gcdist NFS4FD(int, s_gcdist)
#define s_gcdp NFS4FD(unsigned int *, s_gcdp)
#define s_gcrgbp NFS4FD(unsigned char *, s_gcrgbp)
#define s_b0 NFS4FD(int, s_b0)
#define s_bmin NFS4FD(int, s_bmin)
#define s_bmax NFS4FD(int, s_bmax)
#define s_bxx0 NFS4FC(int, s_bxx0)
#define g_fill_color NFS4FC(unsigned int, g_fill_color)
#define DAT_009eed3c NFS4FC(void *, DAT_009eed3c)
#define snd_ready_flag NFS4FD(unsigned char, snd_ready_flag)
#define g_snd_master_vol NFS4FD(unsigned char, g_snd_master_vol)
#define g_snd_byte_9ef372 NFS4FD(unsigned char, g_snd_byte_9ef372)
#define g_snd_tick8 NFS4FD(unsigned char, g_snd_tick8)
#define g_snd_lock_depth NFS4FD(unsigned char, g_snd_lock_depth)
#define g_snd_ncb NFS4FC(signed char, g_snd_ncb)
#define g_snd_dword_9ef378 NFS4FD(int, g_snd_dword_9ef378)
#define g_snd_dword_9ef37c NFS4FD(int, g_snd_dword_9ef37c)
#define g_snd_cs NFS4FD(void *, g_snd_cs)
#define g_snd_update_cb NFS4FD(unsigned int, g_snd_update_cb)
#define g_snd_cbtab NFS4FC(void *, g_snd_cbtab)
#define g_snd_hook_a0 NFS4FD(unsigned int, g_snd_hook_a0)
#define g_snd_hook_a4 NFS4FC(char, g_snd_hook_a4)
#define g_snd_hook_a8 NFS4FC(char, g_snd_hook_a8)
#define g_snd_hook_ac NFS4FD(unsigned int, g_snd_hook_ac)
#define g_snd_hook_b0 NFS4FC(char, g_snd_hook_b0)
#define g_snd_hook_b4 NFS4FC(char, g_snd_hook_b4)
#define g_voice_base NFS4FC(unsigned char, g_voice_base)
#define g_banks NFS4FC(int, g_banks)
#define DAT_009f0040 NFS4FC(unsigned char, DAT_009f0040)
#define DAT_009f0338 NFS4FD(int, DAT_009f0338)
#define DAT_009f033c NFS4FD(int, DAT_009f033c)
#define DAT_009f0340 NFS4FD(int, DAT_009f0340)
#define DAT_009f0344 NFS4FD(int, DAT_009f0344)
#define g_sndeng_callback NFS4FC(char, g_sndeng_callback)
#define g_pick_list NFS4FC(signed char, g_pick_list)
#define DAT_009f034f NFS4FD(char, DAT_009f034f)
#define g_mx_frame_bytes NFS4FD(unsigned short, g_mx_frame_bytes)
#define g_mx_stereo NFS4FD(unsigned char, g_mx_stereo)
#define g_mx_stereo_copy NFS4FD(unsigned char, g_mx_stereo_copy)
#define g_mx_clear_fn NFS4FD(void *, g_mx_clear_fn)
#define g_mx_post_init_fn NFS4FD(void *, g_mx_post_init_fn)
#define g_mx_chan_hook_fn NFS4FD(void *, g_mx_chan_hook_fn)
#define g_mx_pre_out_fn NFS4FD(void *, g_mx_pre_out_fn)
#define g_convert_fn_a NFS4FC(void *, g_convert_fn_a)
#define g_convert_fn_b NFS4FC(unsigned int, g_convert_fn_b)
#define g_mix_fn NFS4FC(unsigned int, g_mix_fn)
#define g_fn_c NFS4FC(unsigned int, g_fn_c)
#define g_mx_kern_d4 NFS4FD(void *, g_mx_kern_d4)
#define g_mx_kern_d8 NFS4FD(void *, g_mx_kern_d8)
#define g_mx_kern_dc NFS4FD(void *, g_mx_kern_dc)
#define g_mx_kern_e0 NFS4FD(void *, g_mx_kern_e0)
#define g_mx_kern_e4 NFS4FD(void *, g_mx_kern_e4)
#define g_mx_kern_e8 NFS4FD(void *, g_mx_kern_e8)
#define g_mx_kern_ec NFS4FD(void *, g_mx_kern_ec)
#define g_mx_kern_f0 NFS4FD(void *, g_mx_kern_f0)
#define g_mx_kern_f4 NFS4FD(void *, g_mx_kern_f4)
#define g_mx_kern_f8 NFS4FD(void *, g_mx_kern_f8)
#define g_mx_kern_fc NFS4FD(void *, g_mx_kern_fc)
#define g_mx_kern_400 NFS4FD(void *, g_mx_kern_400)
#define g_mx_conv_404 NFS4FD(void *, g_mx_conv_404)
#define g_mx_conv_408 NFS4FD(void *, g_mx_conv_408)
#define g_mx_conv_40c NFS4FD(void *, g_mx_conv_40c)
#define g_mx_conv_410 NFS4FD(void *, g_mx_conv_410)
#define g_mx_callback NFS4FD(void *, g_mx_callback)
#define g_mx_out_fn NFS4FD(void *, g_mx_out_fn)
#define g_lpc_hook NFS4FD(void *, g_lpc_hook)
#define DAT_009f0420 NFS4FC(char, DAT_009f0420)
#define DAT_009f0c28 NFS4FC(char, DAT_009f0c28)
#define DAT_009f4d90 NFS4FC(char, DAT_009f4d90)
#define g_mx_buf_a NFS4FD(int, g_mx_buf_a)
#define g_mx_buf_b NFS4FD(int, g_mx_buf_b)
#define g_mx_buf_c NFS4FD(int, g_mx_buf_c)
#define g_mx_chans NFS4FC(unsigned char, g_mx_chans)
#define g_sndeng_streams NFS4FC(unsigned int, g_sndeng_streams)
#define g_drive_cs NFS4FC(void *, g_drive_cs)
#define g_rowtbl_pool_end NFS4FD(int *, g_rowtbl_pool_end)
#define DAT_00a11334 NFS4FC(char, DAT_00a11334)
#define DAT_00a11338 NFS4FC(char, DAT_00a11338)
#define g_palette NFS4FD(unsigned int, g_palette)
#define DAT_00a1173a NFS4FC(char, DAT_00a1173a)
#define g_pal16 NFS4FC(unsigned int, g_pal16)
#define g_map_hi NFS4FC(unsigned char, g_map_hi)
#define g_hook_table NFS4FC(unsigned int, g_hook_table)
#define g_map_lo NFS4FC(unsigned char, g_map_lo)
#define DAT_00a11e40 NFS4FC(char, DAT_00a11e40)
#define g_echo_buf NFS4FC(char, g_echo_buf)
#define g_ports NFS4FC(char, g_ports)
#define g_io_thread NFS4FC(int, g_io_thread)
#define g_shift_float_tbl NFS4FC(float, g_shift_float_tbl)
#define g_shift_int_tbl NFS4FC(int, g_shift_int_tbl)
#define g_s8_to_float NFS4FC(float, g_s8_to_float)
#define g_dl_ptr_a NFS4FD(unsigned int, g_dl_ptr_a)
#define DAT_00a133b4 NFS4FC(char, DAT_00a133b4)
#define DAT_00a133b8 NFS4FC(char, DAT_00a133b8)
#define DAT_00a133bc NFS4FC(char, DAT_00a133bc)
#define g_dl_buffer NFS4FC(unsigned int, g_dl_buffer)
#define g_dl_ptr_b NFS4FD(unsigned int, g_dl_ptr_b)
#define DAT_00a1e2c4 NFS4FC(char, DAT_00a1e2c4)
#define DAT_00a1e2c8 NFS4FC(char, DAT_00a1e2c8)
#define DAT_00a1e2cc NFS4FC(char, DAT_00a1e2cc)
#define g_dl_ptr_c NFS4FD(unsigned int, g_dl_ptr_c)
#define DAT_00a1e2d4 NFS4FC(char, DAT_00a1e2d4)
#define DAT_00a1e2d8 NFS4FC(char, DAT_00a1e2d8)
#define DAT_00a1e2dc NFS4FC(char, DAT_00a1e2dc)
#define g_dl_ptr_d NFS4FC(unsigned int, g_dl_ptr_d)
#define g_dl_zero NFS4FD(unsigned int, g_dl_zero)
#define DAT_00a1e2f4 NFS4FC(char, DAT_00a1e2f4)
#define DAT_00a1e2f8 NFS4FC(char, DAT_00a1e2f8)
#define DAT_00a1e2fc NFS4FC(char, DAT_00a1e2fc)
#define g_dl_ptr_e NFS4FD(unsigned int, g_dl_ptr_e)
#define DAT_00a1e304 NFS4FC(char, DAT_00a1e304)
#define DAT_00a1e308 NFS4FC(char, DAT_00a1e308)
#define DAT_00a1e30c NFS4FC(char, DAT_00a1e30c)
#define g_pe_out NFS4FD(unsigned char *, g_pe_out)
#define g_pe_left NFS4FD(unsigned char *, g_pe_left)
#define g_pe_src NFS4FD(unsigned char *, g_pe_src)
#define g_pe_right NFS4FD(unsigned char *, g_pe_right)
#define g_pe_kind NFS4FC(unsigned char *, g_pe_kind)
#define DAT_00a1e340 NFS4FD(int, DAT_00a1e340)
#define DAT_00a1e344 NFS4FC(char * *, DAT_00a1e344)
#define g_locked_desc NFS4FC(unsigned int *, g_locked_desc)
#define DAT_00a1e370 NFS4FC(char, DAT_00a1e370)
#define DAT_00a1e374 NFS4FC(char, DAT_00a1e374)
#define DAT_00a1e378 NFS4FC(char, DAT_00a1e378)
#define DAT_0072b4b4 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x64)
#define DAT_0072b4b8 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x68)
#define DAT_0072b4bc NFS4FI(unsigned int, g_fe_repair_car_rec, 0x6c)
#define DAT_0072b4c0 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x70)
#define DAT_0072b4c4 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x74)
#define DAT_0072b4c8 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x78)
#define DAT_0072b4cc NFS4FI(unsigned int, g_fe_repair_car_rec, 0x7c)
#define DAT_0072b4d0 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x80)
#define DAT_0072b4d4 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x84)
#define DAT_0072b4d8 NFS4FI(unsigned int, g_fe_repair_car_rec, 0x88)
#define DAT_007c4d8c NFS4FI(unsigned char, g_racer_setups, 0x28)
#define DAT_007c4d8d NFS4FI(unsigned char, g_racer_setups, 0x29)
#define DAT_007c4d8e NFS4FI(unsigned char, g_racer_setups, 0x2a)
#define DAT_007c4d90 NFS4FI(unsigned char, g_racer_setups, 0x2c)
#define DAT_007c4dc8 NFS4FI(int, g_racer_setups, 0x64)
#define DAT_00825710 NFS4FI(char, g_ras_entries, 0x1098)
#define g_main_thread_h NFS4FI(void *, g_ras_entries, 0x119c)
#define g_dbg_break NFS4FI(int, g_ras_entries, 0x11a0)
#define g_load_abort NFS4FI(int, g_ras_entries, 0x11a4)
#define g_exit_url_choice NFS4FI(int, g_ras_entries, 0x11a8)
#define DAT_00825830 NFS4FI(char, g_ras_entries, 0x11b8)
#define g_cd_mixer_volume NFS4FI(int, g_ras_entries, 0x12b8)
#define g_usage_buf NFS4FI(char, g_ras_entries, 0x12c8)
#define g_sesscount NFS4FI(int, g_packet_session_info, 0x22)
#define g_session_slot_word NFS4FI(short, g_packet_session_info, 0x24)
#define g_rank_tbl NFS4FI(short, g_packet_session_info, 0x28)
#define DAT_0082905c NFS4FI(RPoly *, g_empty_list, 0x4)
#endif

/* spec R09b (D21/D31): on x86-64 with the layout, the names of a pointer word read the mirror, the names of an object
   of a struct with pointers read the object (generated by tools/data_ptr64.py) */
#include "nfs4_data_ptr.h"

#endif
