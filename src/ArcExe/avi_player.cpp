// avi_player.cpp - the Video for Windows AVI player (CAviPlayer).
//
// Open prepares the stream and the codec, Start sets a multimedia timer that
// advances the frame number, and the caller calls DecodeFrame once per
// drawn frame to decompress the current frame into the two textures.
//


#include "Common.h"
#include <mmsystem.h>
#include <vfw.h>
#pragma comment(lib, "vfw32.lib")
#include "AviPlayer.h"
#include "Device.h"
#include "App.h"

// The parameter block of the Indeo 5 private messages (ICM_USER + 0x1000
// and + 0x1001). The first six fields appear to be the common header of
// the Indeo developer kit (size, FOURCC, interface version, message type,
// environment, flags); the meaning of the rest was not traced.
struct IndeoMsg
{
    DWORD size;         // +0x00
    DWORD fourcc;       // +0x04
    DWORD version;      // +0x08
    DWORD type;         // +0x0C
    DWORD environment;  // +0x10
    DWORD flags;        // +0x14
    DWORD value18;      // +0x18
    DWORD value1C;      // +0x1C
    DWORD rest[3];      // +0x20
};

// Declared in reverse of the original's .bss order (precompiled-header layout).
IndeoMsg g_indeoSet;    // 00E0F870
IndeoMsg g_indeoQuery;  // 00E0F840

CAviPlayer::CAviPlayer()
{
    m_playing = 0;
    m_inFormat = NULL;
    m_outFormat = NULL;
    m_inBuf = NULL;
    m_outBuf = NULL;
    AVIFileInit();
}

CAviPlayer::~CAviPlayer()
{
    if (m_playing)
        Stop();
    AVIFileExit();
    m_left.Release();
    m_right.Release();
}

// Opens "file", sets up the two 256 x 256 textures and the codec, and
// computes the frame rate. Returns false (after a message box) when the
// file cannot be opened or no codec is installed for it.
bool CAviPlayer::Open(const char* file)
{
    HRESULT         result;
    DDSURFACEDESC2* desc;
    LONG            cb;

    if (m_playing)
        Stop();

    // m_frame is cleared twice in the original.
    m_frame = 0;
    m_stream = NULL;
    m_length = 0;
    m_frame = 0;
    m_hic = NULL;

    // Point sampling for the movie textures. It is not set back.
    g_h.GetD3DDevice()->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
    g_h.GetD3DDevice()->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);

    result = AVIStreamOpenFromFile(&m_stream, file, streamtypeVIDEO, 0, OF_READ, NULL);
    if (result != 0)
    {
        ShowError("Error Opening aviFile");
        ShowError(file);
        return false;
    }

    m_left.Create(256, 256);
    m_right.Create(256, 256);

    // The output format is the input format with 16-bit 565 bit fields,
    // so it needs at least a BITMAPV4HEADER.
    AVIStreamReadFormat(m_stream, 0, NULL, &cb);
    m_inFormat = (LPBITMAPINFOHEADER)malloc(cb);
    m_outFormat = (LPBITMAPV4HEADER)malloc(max(cb, sizeof(BITMAPV4HEADER)));
    memset(m_outFormat, 0, sizeof(BITMAPV4HEADER));
    AVIStreamReadFormat(m_stream, 0, m_inFormat, &cb);
    m_length = AVIStreamLength(m_stream);
    memset(&m_info, 0, sizeof(m_info));
    AVIStreamInfo(m_stream, &m_info, sizeof(m_info));

    desc = &m_left.m_desc;
    memcpy(m_outFormat, m_inFormat, cb);
    m_outFormat->bV4BitCount = (WORD)desc->ddpfPixelFormat.dwRGBBitCount;
    m_outFormat->bV4V4Compression = BI_BITFIELDS;
    m_outFormat->bV4ClrUsed = 0;
    m_outFormat->bV4RedMask = 0xF800;
    m_outFormat->bV4GreenMask = 0x07E0;
    m_outFormat->bV4BlueMask = 0x001F;
    m_outFormat->bV4SizeImage = ((m_outFormat->bV4Width + 3) & ~3)
        * m_outFormat->bV4Height * (m_outFormat->bV4BitCount >> 3);

    m_inSize = m_inFormat->biWidth * m_inFormat->biHeight * (m_inFormat->biBitCount >> 3);
    if (m_info.dwSuggestedBufferSize)
        m_inSize = m_info.dwSuggestedBufferSize;

    // BUG-GFX-012: reject movies wider than 320 or taller than 256 that cannot fit the two 256x256 decals.
    if (m_outFormat->bV4Width <= 0 || m_outFormat->bV4Width > 320
        || m_outFormat->bV4Height <= 0 || m_outFormat->bV4Height > 256)
    {
        ShowError("Unsupported AVI dimensions");
        free(m_inFormat);
        m_inFormat = NULL;
        free(m_outFormat);
        m_outFormat = NULL;
        m_left.Release();
        m_right.Release();
        AVIStreamRelease(m_stream);
        m_stream = NULL;
        return false;
    }

    m_hic = ICLocate(ICTYPE_VIDEO, m_info.fccHandler, m_inFormat,
                     (LPBITMAPINFOHEADER)m_outFormat, ICMODE_DECOMPRESS);
    if (m_hic == NULL)
    {
        // BUG-GFX-011: release the stream, format blocks and decals on ICLocate failure.
        // "Error: the codec is not installed"
        ShowError("\xbf\xc0\xb7\xf9 : \xc4\xda\xb5\xa6\xc0\xcc "
                  "\xbc\xb3\xc4\xa1\xb5\xc7\xbe\xee\xc0\xd6\xc1\xf6 \xbe\xca\xc0\xbd");
        free(m_inFormat);
        m_inFormat = NULL;
        free(m_outFormat);
        m_outFormat = NULL;
        m_left.Release();
        m_right.Release();
        AVIStreamRelease(m_stream);
        m_stream = NULL;
        return false;
    }

    if (m_info.fccHandler == mmioFOURCC('I', 'V', '5', '0') ||
        m_info.fccHandler == mmioFOURCC('i', 'v', '5', '0'))
        SetIndeoOptions();

    m_inBuf = (BYTE*)malloc(m_inSize);
    memset(m_inBuf, 0, m_inSize);
    m_outBuf = (BYTE*)malloc(m_outFormat->bV4SizeImage);
    memset(m_outBuf, 0, m_outFormat->bV4SizeImage);
    m_stride = m_outFormat->bV4Width * (m_outFormat->bV4BitCount >> 3);

    ICDecompressBegin(m_hic, m_inFormat, m_outFormat);

    m_fps = m_info.dwRate / m_info.dwScale;
    m_msPerFrame = (m_info.dwScale * 1000 + m_info.dwRate / 2) / m_info.dwRate;
    return true;
}

// Sends two parameter blocks to the Indeo 5 codec. The first result is
// not kept and the other two are stored but not checked.
void CAviPlayer::SetIndeoOptions()
{
    LRESULT result;

    g_indeoQuery.size = sizeof(IndeoMsg);
    g_indeoQuery.fourcc = mmioFOURCC('I', 'V', '5', '0');
    g_indeoQuery.version = 0x10001;
    g_indeoQuery.type = 3;
    g_indeoQuery.environment = 2;
    g_indeoQuery.flags = 0x80000007;
    ICSendMessage(m_hic, ICM_USER + 0x1000, (DWORD)&g_indeoQuery, sizeof(IndeoMsg));

    memcpy(&g_indeoSet, &g_indeoQuery, sizeof(IndeoMsg));
    g_indeoSet.type = 4;
    g_indeoSet.flags = 0x80000001;
    result = ICSendMessage(m_hic, ICM_USER + 0x1000, (DWORD)&g_indeoSet, g_indeoSet.size);
    g_indeoSet.value1C = 1;
    g_indeoSet.value18 = 0x015A2D75;
    result = ICSendMessage(m_hic, ICM_USER + 0x1001, (DWORD)&g_indeoSet, g_indeoSet.size);
}

void CALLBACK CAviPlayer::TimerProc(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2)
{
    ((CAviPlayer*)user)->Tick();
}

void CAviPlayer::Start()
{
    m_timer = timeSetEvent(m_msPerFrame, 5, TimerProc, (DWORD)this, TIME_PERIODIC);
    Tick();
    m_playing = (m_timer != 0);
}

// Runs on the multimedia timer thread.
void CAviPlayer::Tick()
{
    if (!m_playing)
        return;
    m_frame++;
}

// Decompresses frame m_frame and copies the left and right 160 columns
// into the two textures, converting 565 to 555 when the texture format
// is 555. Returns 0, or the Lock error.
HRESULT CAviPlayer::DecodeFrame()
{
    LONG           error;
    WORD*          src;
    WORD           dstPitch;
    HRESULT        hr;
    WORD*          dst;
    int            rows;
    DDSURFACEDESC2 ddsd;
    int            rgb15;

    if (!m_playing)
        return 0;

    if (m_frame < m_length)
    {
        error = AVIStreamRead(m_stream, m_frame, 1, m_inBuf, m_inSize, NULL, NULL);
        if (error)
        {
            m_frame = m_length;
            return 0;
        }
        error = ICDecompress(m_hic, 0, m_inFormat, m_inBuf,
                             (LPBITMAPINFOHEADER)m_outFormat, m_outBuf);
        if (error)
        {
            m_frame = m_length;
            return 0;
        }
    }
    else
        return 0;

    // Left half. ddsd is not cleared before Lock; only dwSize is set.
    ddsd.dwSize = sizeof(ddsd);
    hr = m_left.m_sysSurface->Lock(NULL, &ddsd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);
    if (FAILED(hr))
    {
        ShowError("aviDecal lock \xbd\xc7\xc6\xd0");     // "... failed"
        if (hr == DDERR_INVALIDOBJECT)
            ShowError("invalidObject");
        else if (hr == DDERR_INVALIDPARAMS)
            ShowError("invalidParams");
        else if (hr == DDERR_OUTOFMEMORY)
            ShowError("outofmemory");
        else if (hr == DDERR_SURFACEBUSY)
            ShowError("surface busy");
        else if (hr == DDERR_SURFACELOST)
            ShowError("surfaceLosT");
        else if (hr == DDERR_WASSTILLDRAWING)
            ShowError("wasStillDrawing");
        else
            ShowError("unknown error");
        return hr;
    }

    rgb15 = (ddsd.ddpfPixelFormat.dwGBitMask == 0x3E0);
    src = (WORD*)m_outBuf;
    dst = (WORD*)ddsd.lpSurface;
    dstPitch = (WORD)ddsd.lPitch;

    // BUG-GFX-012: clamp copied rows to 256 and copied columns to the movie width.
    int maxRows = m_outFormat->bV4Height < 256 ? m_outFormat->bV4Height : 256;
    int leftCols = m_outFormat->bV4Width < 160 ? m_outFormat->bV4Width : 160;
    int rightCols = m_outFormat->bV4Width > 160 ? m_outFormat->bV4Width - 160 : 0;
    if (rightCols > 160)
        rightCols = 160;

    if (leftCols > 0)
    {
        for (rows = 0; rows < maxRows; rows++)
        {
            if (rgb15)
            {
                src = (WORD*)m_outBuf + m_stride * rows / sizeof(WORD);
                dst = (WORD*)ddsd.lpSurface + dstPitch * rows / sizeof(WORD);
                for (int x = 0; x < leftCols; x++)
                {
                    WORD p = *src++;
                    *dst++ = (p & 0x1F) | ((p & 0xFFC0) >> 1);
                }
            }
            else
            {
                memcpy(dst, src, leftCols * sizeof(WORD));
                src += m_stride / sizeof(WORD);
                dst += dstPitch / sizeof(WORD);
            }
        }
    }

    m_left.m_sysSurface->Unlock(NULL);
    m_left.Upload();

    // Right half: the same, starting at column 160.
    hr = m_right.m_sysSurface->Lock(NULL, &ddsd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);
    if (FAILED(hr))
    {
        ShowError("aviDecal right lock \xbd\xc7\xc6\xd0");
        return hr;
    }

    src = (WORD*)m_outBuf;
    dst = (WORD*)ddsd.lpSurface;
    dstPitch = (WORD)ddsd.lPitch;

    if (rightCols > 0)
    {
        for (rows = 0; rows < maxRows; rows++)
        {
            if (rgb15)
            {
                src = (WORD*)m_outBuf + m_stride * rows / sizeof(WORD) + 160;
                dst = (WORD*)ddsd.lpSurface + dstPitch * rows / sizeof(WORD);
                for (int x = 0; x < rightCols; x++)
                {
                    WORD p = *src++;
                    *dst++ = (p & 0x1F) | ((p & 0xFFC0) >> 1);
                }
            }
            else
            {
                memcpy(dst, src + 160, rightCols * sizeof(WORD));
                src += m_stride / sizeof(WORD);
                dst += dstPitch / sizeof(WORD);
            }
        }
    }

    m_right.m_sysSurface->Unlock(NULL);
    m_right.Upload();
    return 0;
}

void CAviPlayer::Stop()
{
    timeKillEvent(m_timer);
    m_playing = 0;

    if (m_hic)
    {
        ICDecompressEnd(m_hic);
        ICClose(m_hic);
    }

    if (m_inFormat)
    {
        free(m_inFormat);
        m_inFormat = NULL;
    }
    if (m_outFormat)
    {
        free(m_outFormat);
        m_outFormat = NULL;
    }
    if (m_inBuf)
    {
        free(m_inBuf);
        m_inBuf = NULL;
    }
    if (m_outBuf)
    {
        free(m_outBuf);
        m_outBuf = NULL;
    }

    m_left.Release();
    m_right.Release();
    AVIStreamRelease(m_stream);
}
