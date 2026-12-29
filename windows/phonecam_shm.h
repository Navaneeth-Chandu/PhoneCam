#ifndef PHONECAM_SHM_H
#define PHONECAM_SHM_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <sddl.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PHONECAM_SHM_MAGIC   0x4D414350u /* 'PCAM' */
#define PHONECAM_SHM_VERSION 1u

#define PHONECAM_SHM_NAME    L"Local\\PhoneCamVideoShm"
#define PHONECAM_EVENT_NAME  L"Local\\PhoneCamFrameEvent"

#define PHONECAM_MAX_W       4096u
#define PHONECAM_MAX_H       3072u
#define PHONECAM_SLOT_BYTES  (PHONECAM_MAX_W * PHONECAM_MAX_H * 3u / 2u)
#define PHONECAM_HEADER_SIZE 128u
#define PHONECAM_TOTAL_SHM_BYTES (PHONECAM_HEADER_SIZE + 2u * PHONECAM_SLOT_BYTES)

typedef struct PhoneCamShmHeader {
    uint32_t magic;
    uint32_t version;
    volatile LONG active_slot;    /* 0 or 1 */
    volatile LONG receiver_alive; /* 1 when streaming receiver is active */
    volatile LONG slot_gen[2];    /* Odd while writer updates slot, even when stable */
    uint32_t width;               /* Current YUV420p frame width (even) */
    uint32_t height;              /* Current YUV420p frame height (even) */
    uint32_t fps_num;             /* Hint FPS numerator */
    uint32_t fps_den;             /* Hint FPS denominator */
    uint64_t frame_id;            /* Monotonically increasing frame counter */
    uint64_t timestamp_qpc;       /* QueryPerformanceCounter at publish */
    uint32_t slot_bytes;          /* PHONECAM_SLOT_BYTES */
    uint32_t header_bytes;        /* PHONECAM_HEADER_SIZE */
    uint8_t  reserved[64];
} PhoneCamShmHeader;

static inline void phonecam_memory_barrier(void) {
#ifdef _MSC_VER
    MemoryBarrier();
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

static inline uint8_t *phonecam_shm_slot(PhoneCamShmHeader *hdr, uint32_t slot_idx) {
    return ((uint8_t *)hdr) + PHONECAM_HEADER_SIZE + (size_t)(slot_idx & 1u) * (size_t)PHONECAM_SLOT_BYTES;
}

static inline BOOL phonecam_shm_header_valid(const PhoneCamShmHeader *hdr) {
    return hdr != NULL &&
           hdr->magic == PHONECAM_SHM_MAGIC &&
           hdr->version == PHONECAM_SHM_VERSION &&
           hdr->header_bytes == PHONECAM_HEADER_SIZE &&
           hdr->slot_bytes == PHONECAM_SLOT_BYTES;
}

/*
 * Builds a least-privilege SECURITY_ATTRIBUTES for the current user's objects:
 * - SYSTEM (SY) and the current user SID get full control (GA).
 * - ALL APPLICATION PACKAGES (AC) get only read/sync access (never write/delete/DACL),
 *   so sandboxed capture apps (Chrome/Edge/Discord/Store apps) can read frames safely
 *   without being able to tamper with shared memory headers or video data.
 */
static inline BOOL phonecam_create_user_sa(SECURITY_ATTRIBUTES *sa, BOOL is_event) {
    if (!sa) return FALSE;
    sa->nLength = sizeof(SECURITY_ATTRIBUTES);
    sa->lpSecurityDescriptor = NULL;
    sa->bInheritHandle = FALSE;

    HANDLE hToken = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        return FALSE;
    }

    DWORD needed = 0;
    GetTokenInformation(hToken, TokenUser, NULL, 0, &needed);
    if (needed == 0) {
        CloseHandle(hToken);
        return FALSE;
    }
    TOKEN_USER *tu = (TOKEN_USER *)LocalAlloc(LPTR, needed);
    if (!tu) {
        CloseHandle(hToken);
        return FALSE;
    }
    BOOL ok = FALSE;
    LPWSTR sid_str = NULL;
    if (GetTokenInformation(hToken, TokenUser, tu, needed, &needed) &&
        ConvertSidToStringSidW(tu->User.Sid, &sid_str) && sid_str) {
        wchar_t sddl[256];
        /* For events: SYNCHRONIZE (0x00100000). For file mapping: FILE_GENERIC_READ (FR). */
        const wchar_t *ac_rights = is_event ? L"0x00100000" : L"FR";
        _snwprintf(sddl, 256, L"D:(A;;GA;;;SY)(A;;GA;;;%ls)(A;;%ls;;;AC)", sid_str, ac_rights);
        sddl[255] = L'\0';
        ok = ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl, SDDL_REVISION_1, &sa->lpSecurityDescriptor, NULL);
    }
    if (sid_str) LocalFree(sid_str);
    LocalFree(tu);
    CloseHandle(hToken);
    return ok;
}

static inline void phonecam_free_sa(SECURITY_ATTRIBUTES *sa) {
    if (sa && sa->lpSecurityDescriptor) {
        LocalFree(sa->lpSecurityDescriptor);
        sa->lpSecurityDescriptor = NULL;
    }
}

#ifdef __cplusplus
}
#endif

#endif /* PHONECAM_SHM_H */
