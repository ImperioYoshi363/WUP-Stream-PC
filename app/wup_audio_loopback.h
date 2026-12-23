#ifndef WUP_AUDIO_LOOPBACK_H
#define WUP_AUDIO_LOOPBACK_H

#define COBJMACROS
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WA_RING 16384u

typedef struct {
    CRITICAL_SECTION lock;
    HANDLE stop, ready, thread;
    int16_t ring[WA_RING * 2];
    uint64_t wr, rd;
    uint64_t captured, dropped, underruns;
    volatile LONG failed;
    volatile LONG started;
} WupAudio;

static int16_t wa_convert(float s) {
    if (s >= 1.0f) return 32767;
    if (s <= -1.0f) return -32768;
    return (int16_t)(s * 32768.0f);
}

static DWORD WINAPI wa_worker(LPVOID arg) {
    WupAudio *a = (WupAudio *)arg;
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *device = NULL;
    IAudioClient *client = NULL;
    IAudioCaptureClient *capture = NULL;
    WAVEFORMATEX *fmt = NULL;
    int com_ok = 0;
    int playing = 0;
    HRESULT hr;

    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) goto done;
    com_ok = 1;

    hr = CoCreateInstance(
        &CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
        &IID_IMMDeviceEnumerator, (void **)&enumerator
    );
    if (FAILED(hr)) goto done;

    hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(
        enumerator, eRender, eConsole, &device
    );
    if (FAILED(hr)) goto done;

    hr = IMMDevice_Activate(
        device, &IID_IAudioClient, CLSCTX_ALL,
        NULL, (void **)&client
    );
    if (FAILED(hr)) goto done;

    hr = IAudioClient_GetMixFormat(client, &fmt);
    if (FAILED(hr)) goto done;

    int is_float =
        fmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
        (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
         fmt->cbSize >= 22 &&
         ((WAVEFORMATEXTENSIBLE *)fmt)->SubFormat.Data1 == 3);

    if (fmt->nSamplesPerSec != 48000 ||
        fmt->nChannels != 2 ||
        fmt->wBitsPerSample != 32 ||
        !is_float) {
        fprintf(stderr,
            "[AUDIO-ERROR] Formato inesperado: %lu Hz, "
            "%u canales, %u bits\n",
            (unsigned long)fmt->nSamplesPerSec,
            fmt->nChannels, fmt->wBitsPerSample);
        hr = E_INVALIDARG;
        goto done;
    }

    hr = IAudioClient_Initialize(
        client, AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK,
        1000000, 0, fmt, NULL
    );
    if (FAILED(hr)) goto done;

    hr = IAudioClient_GetService(
        client, &IID_IAudioCaptureClient,
        (void **)&capture
    );
    if (FAILED(hr)) goto done;

    hr = IAudioClient_Start(client);
    if (FAILED(hr)) goto done;
    playing = 1;

    InterlockedExchange(&a->started, 1);
    SetEvent(a->ready);

    fprintf(stderr,
        "[AUDIO] WASAPI Loopback activo: "
        "48000 Hz, estereo, Float32 -> PCM16\n");

    while (WaitForSingleObject(a->stop, 3) == WAIT_TIMEOUT) {
        UINT32 pending = 0;

        hr = IAudioCaptureClient_GetNextPacketSize(
            capture, &pending
        );
        if (FAILED(hr)) break;

        while (pending) {
            BYTE *data = NULL;
            UINT32 frames = 0;
            DWORD flags = 0;

            hr = IAudioCaptureClient_GetBuffer(
                capture, &data, &frames,
                &flags, NULL, NULL
            );
            if (FAILED(hr)) break;

            EnterCriticalSection(&a->lock);

            for (UINT32 i = 0; i < frames; i++) {
                int16_t left = 0, right = 0;

                if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT)) {
                    const float *pcm = (const float *)data;
                    left = wa_convert(pcm[i * 2]);
                    right = wa_convert(pcm[i * 2 + 1]);
                }

                unsigned at = (unsigned)(a->wr % WA_RING);
                a->ring[at * 2] = left;
                a->ring[at * 2 + 1] = right;
                a->wr++;
                a->captured++;

                if (a->wr - a->rd > WA_RING) {
                    a->rd++;
                    a->dropped++;
                }
            }

            LeaveCriticalSection(&a->lock);

            hr = IAudioCaptureClient_ReleaseBuffer(
                capture, frames
            );
            if (FAILED(hr)) break;

            hr = IAudioCaptureClient_GetNextPacketSize(
                capture, &pending
            );
            if (FAILED(hr)) break;
        }

        if (FAILED(hr)) break;
    }

done:
    if (FAILED(hr)) {
        InterlockedExchange(&a->failed, 1);
        fprintf(stderr,
            "[AUDIO-ERROR] WASAPI HRESULT=0x%08lX\n",
            (unsigned long)hr);
    }

    if (!InterlockedCompareExchange(&a->started, 0, 0) &&
        a->ready)
        SetEvent(a->ready);

    if (playing) IAudioClient_Stop(client);
    if (capture) IAudioCaptureClient_Release(capture);
    if (client) IAudioClient_Release(client);
    if (device) IMMDevice_Release(device);
    if (enumerator) IMMDeviceEnumerator_Release(enumerator);
    if (fmt) CoTaskMemFree(fmt);
    if (com_ok) CoUninitialize();

    return FAILED(hr) ? 1 : 0;
}

static void wa_take(WupAudio *a, int16_t *out, unsigned n) {
    memset(out, 0, (size_t)n * 2 * sizeof(int16_t));

    EnterCriticalSection(&a->lock);

    uint64_t available = a->wr - a->rd;

    /* Evitar que se acumule audio antiguo. */
    if (available > (uint64_t)n + 2880) {
        uint64_t skip = available - ((uint64_t)n + 1440);
        a->rd += skip;
        a->dropped += skip;
        available -= skip;
    }

    unsigned take = available < n ?
        (unsigned)available : n;

    for (unsigned i = 0; i < take; i++) {
        unsigned at = (unsigned)((a->rd + i) % WA_RING);
        out[i * 2] = a->ring[at * 2];
        out[i * 2 + 1] = a->ring[at * 2 + 1];
    }

    a->rd += take;
    a->underruns += n - take;

    LeaveCriticalSection(&a->lock);
}

#endif
