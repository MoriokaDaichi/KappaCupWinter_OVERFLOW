#include "stdafx.h"
#include "scene/MoviePlayer.h"

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <cstring>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

namespace
{
	constexpr float HNS_TO_SECOND = 1.0f / 10000000.0f;		///< Media Foundation の時間（100 ナノ秒）を秒に直す
	constexpr DXGI_FORMAT TEXTURE_FORMAT = DXGI_FORMAT_B8G8R8A8_UNORM;	///< RGB32 はメモリ上で B・G・R・X の順なので、これにそのまま写せる
	constexpr uint32_t ALPHA_MASK = 0xFF000000;				///< RGB32 の 4 バイト目（X）は決まっていないので、不透明にする

	/** COM のポインタを片付けて nullptr にする */
	template <class T>
	void SafeRelease(T*& p)
	{
		if (p != nullptr)
		{
			p->Release();
			p = nullptr;
		}
	}
}

MoviePlayer::~MoviePlayer()
{
	Close();
}

bool MoviePlayer::Open(const wchar_t* filePath)
{
	m_isEnd = true;		// 途中で失敗したら、最初から「終わった」扱いにする

	if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE)))
	{
		return false;
	}
	m_isMfStarted = true;

	// 読む係は、相対の位置だと開けないことがあるので、フルパスにして渡す
	wchar_t fullPath[MAX_PATH] = {};
	if (GetFullPathNameW(filePath, MAX_PATH, fullPath, nullptr) == 0)
	{
		return false;
	}

	// 「動画の処理を使う」を付けると、H.264 の色の形（NV12）から RGB32 への変換を Media Foundation がしてくれる
	IMFAttributes* attributes = nullptr;
	if (FAILED(MFCreateAttributes(&attributes, 1)))
	{
		return false;
	}
	attributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
	const HRESULT createResult = MFCreateSourceReaderFromURL(fullPath, attributes, &m_reader);
	SafeRelease(attributes);
	if (FAILED(createResult))
	{
		return false;
	}

	// 映像だけを読む（音は別の WAV で鳴らす）
	const DWORD videoStream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
	m_reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
	m_reader->SetStreamSelection(videoStream, TRUE);

	IMFMediaType* type = nullptr;
	if (FAILED(MFCreateMediaType(&type)))
	{
		return false;
	}
	type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
	const HRESULT setResult = m_reader->SetCurrentMediaType(videoStream, nullptr, type);
	SafeRelease(type);
	if (FAILED(setResult))
	{
		return false;
	}

	// 変換した後の大きさ
	IMFMediaType* currentType = nullptr;
	if (FAILED(m_reader->GetCurrentMediaType(videoStream, &currentType)))
	{
		return false;
	}
	UINT32 width = 0;
	UINT32 height = 0;
	MFGetAttributeSize(currentType, MF_MT_FRAME_SIZE, &width, &height);
	// デコーダーが 16 の倍数へ詰め物を足していることがある（720 → 736 など）。見せる範囲があれば、その大きさにする
	MFVideoArea area = {};
	if (SUCCEEDED(currentType->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, reinterpret_cast<UINT8*>(&area), sizeof(area), nullptr)))
	{
		width = min(width, static_cast<UINT32>(area.Area.cx));
		height = min(height, static_cast<UINT32>(area.Area.cy));
	}
	SafeRelease(currentType);
	m_width = static_cast<int>(width);
	m_height = static_cast<int>(height);
	if (m_width <= 0 || m_height <= 0 || !CreateTextures())
	{
		return false;
	}

	// 最初のコマを読んでおく（時間 0 から見せる）
	m_isEnd = false;
	m_time = 0.0f;
	m_nextFrameTime = 0.0f;
	ReadFrame();
	return !m_isEnd;
}

bool MoviePlayer::CreateTextures()
{
	ID3D12Device5* device = g_graphicsEngine->GetD3DDevice();

	// 描くテクスチャ（GPU だけが触る DEFAULT ヒープ）。最初は写される側の状態で作る
	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Width = static_cast<UINT64>(m_width);
	desc.Height = static_cast<UINT>(m_height);
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.Format = TEXTURE_FORMAT;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	D3D12_HEAP_PROPERTIES defaultHeap = {};
	defaultHeap.Type = D3D12_HEAP_TYPE_DEFAULT;
	if (FAILED(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_texture))))
	{
		return false;
	}
	m_textureState = D3D12_RESOURCE_STATE_COPY_DEST;

	// 写すための板（CPU から書ける UPLOAD ヒープ）。1 行のバイト数は 256 の倍数にそろえる必要があるので、並びは D3D12 に出してもらう
	UINT64 uploadSize = 0;
	device->GetCopyableFootprints(&desc, 0, 1, 0, &m_footprint, nullptr, nullptr, &uploadSize);
	D3D12_RESOURCE_DESC bufferDesc = {};
	bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	bufferDesc.Width = uploadSize;
	bufferDesc.Height = 1;
	bufferDesc.DepthOrArraySize = 1;
	bufferDesc.MipLevels = 1;
	bufferDesc.Format = DXGI_FORMAT_UNKNOWN;
	bufferDesc.SampleDesc.Count = 1;
	bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	D3D12_HEAP_PROPERTIES uploadHeap = {};
	uploadHeap.Type = D3D12_HEAP_TYPE_UPLOAD;
	for (ID3D12Resource*& buffer : m_uploadBuffers)
	{
		if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
		{
			return false;
		}
	}
	m_frame.assign(static_cast<size_t>(m_width) * m_height, ALPHA_MASK);

	// 画面いっぱい（UI の空間 1920×1080）の板。テクスチャは Texture に入れて渡す（Texture も参照を 1 つ持つ）
	m_textureView.InitFromD3DResource(m_texture);
	SpriteInitData initData;
	initData.m_textures[0] = &m_textureView;
	initData.m_fxFilePath = "Assets/shader/sprite.fx";
	initData.m_width = UI_SPACE_WIDTH;
	initData.m_height = UI_SPACE_HEIGHT;
	m_sprite.Init(initData);
	m_sprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
	m_isSpriteReady = true;
	return true;
}

void MoviePlayer::ReadFrame()
{
	// 次のコマが出るまで読む（「流れの区切り」の知らせなど、コマのない返事もある）
	while (true)
	{
		DWORD flags = 0;
		LONGLONG timestamp = 0;
		IMFSample* sample = nullptr;
		const HRESULT result = m_reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, nullptr, &flags, &timestamp, &sample);
		if (FAILED(result) || (flags & MF_SOURCE_READERF_ENDOFSTREAM) || (flags & MF_SOURCE_READERF_ERROR))
		{
			SafeRelease(sample);
			m_isEnd = true;
			return;
		}
		if (sample == nullptr)
		{
			continue;
		}

		// このコマが見えている長さ。次のコマはその後に出す
		LONGLONG duration = 0;
		sample->GetSampleDuration(&duration);
		m_nextFrameTime = (timestamp + duration) * HNS_TO_SECOND;

		IMFMediaBuffer* buffer = nullptr;
		if (SUCCEEDED(sample->ConvertToContiguousBuffer(&buffer)))
		{
			// 1 行のバイト数（pitch）は、2D の形で開けると分かる。マイナスなら下の行から並んでいる
			IMF2DBuffer* buffer2D = nullptr;
			BYTE* scanline0 = nullptr;
			LONG pitch = 0;
			BYTE* data = nullptr;
			const bool is2D = SUCCEEDED(buffer->QueryInterface(IID_PPV_ARGS(&buffer2D))) && SUCCEEDED(buffer2D->Lock2D(&scanline0, &pitch));
			if (!is2D && SUCCEEDED(buffer->Lock(&data, nullptr, nullptr)))
			{
				scanline0 = data;
				pitch = m_width * 4;
			}
			if (scanline0 != nullptr)
			{
				for (int y = 0; y < m_height; y++)
				{
					const uint32_t* src = reinterpret_cast<const uint32_t*>(scanline0 + static_cast<ptrdiff_t>(pitch) * y);
					uint32_t* dst = &m_frame[static_cast<size_t>(y) * m_width];
					for (int x = 0; x < m_width; x++)
					{
						dst[x] = src[x] | ALPHA_MASK;
					}
				}
				m_hasFrame = true;
				m_isFrameDirty = true;
			}
			if (is2D)
			{
				buffer2D->Unlock2D();
			}
			else if (data != nullptr)
			{
				buffer->Unlock();
			}
			SafeRelease(buffer2D);
			SafeRelease(buffer);
		}
		SafeRelease(sample);
		return;
	}
}

void MoviePlayer::Update(const float dt)
{
	if (m_isEnd || m_reader == nullptr)
	{
		return;
	}
	m_time += dt;
	// 遅れていたら、追いつくまで読む（見せるのは最後に読んだコマだけ）
	while (!m_isEnd && m_time >= m_nextFrameTime)
	{
		ReadFrame();
	}
}

void MoviePlayer::Draw()
{
	if (!m_isSpriteReady || !m_hasFrame)
	{
		return;
	}

	if (m_isFrameDirty)
	{
		m_isFrameDirty = false;
		// 書く板を毎回入れ替える。描く命令は 1 フレーム遅れて GPU で動くので、前のフレームの板はまだ読まれているかもしれないため
		// （エンジンは次のフレームの終わりで前のフレームの描画を待つので、2 枚あれば足りる）
		m_uploadIndex = (m_uploadIndex + 1) % UPLOAD_BUFFER_NUM;
		ID3D12Resource* upload = m_uploadBuffers[m_uploadIndex];
		BYTE* mapped = nullptr;
		const D3D12_RANGE noRead = { 0, 0 };
		if (SUCCEEDED(upload->Map(0, &noRead, reinterpret_cast<void**>(&mapped))))
		{
			const size_t rowBytes = static_cast<size_t>(m_width) * 4;
			for (int y = 0; y < m_height; y++)
			{
				memcpy(mapped + m_footprint.Offset + static_cast<size_t>(m_footprint.Footprint.RowPitch) * y, &m_frame[static_cast<size_t>(y) * m_width], rowBytes);
			}
			upload->Unmap(0, nullptr);

			// 板からテクスチャへ写す命令を積む（このフレームの描画より前に動く）
			RenderContext& rc = g_graphicsEngine->GetRenderContext();
			if (m_textureState != D3D12_RESOURCE_STATE_COPY_DEST)
			{
				rc.TransitionResourceState(m_texture, m_textureState, D3D12_RESOURCE_STATE_COPY_DEST);
			}
			D3D12_TEXTURE_COPY_LOCATION dst = {};
			dst.pResource = m_texture;
			dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			dst.SubresourceIndex = 0;
			D3D12_TEXTURE_COPY_LOCATION src = {};
			src.pResource = upload;
			src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			src.PlacedFootprint = m_footprint;
			g_graphicsEngine->GetCommandList()->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
			rc.TransitionResourceState(m_texture, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			m_textureState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		}
	}

	// 1 回も写していない（白紙の）テクスチャは描かない
	if (m_textureState == D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE)
	{
		g_renderingEngine->AddRenderObject(this);
	}
}

void MoviePlayer::OnRender2D(RenderContext& rc)
{
	m_sprite.Draw(rc);
}

void MoviePlayer::Close()
{
	SafeRelease(m_reader);
	if (m_isMfStarted)
	{
		MFShutdown();
		m_isMfStarted = false;
	}
	// GPU がまだ使っているかもしれないので、エンジンに 1 フレーム遅らせて片付けてもらう
	// （テクスチャは m_textureView も参照を持っているので、MoviePlayer が消えるときに Texture が最後に片付ける）
	// アプリを閉じるときはエンジンが先に消えていることがあるので、そのときはすぐに返す（もう描かないので大丈夫）
	auto release = [](ID3D12Resource*& resource)
	{
		if (resource == nullptr)
		{
			return;
		}
		if (g_graphicsEngine != nullptr)
		{
			g_graphicsEngine->ReleaseD3D12Object(resource);
		}
		else
		{
			resource->Release();
		}
		resource = nullptr;
	};
	for (ID3D12Resource*& buffer : m_uploadBuffers)
	{
		release(buffer);
	}
	release(m_texture);
	m_frame.clear();
	m_frame.shrink_to_fit();
	m_hasFrame = false;
	m_isFrameDirty = false;
	m_isEnd = true;
}
