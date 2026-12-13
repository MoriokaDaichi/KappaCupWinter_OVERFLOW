#pragma once
#include <vector>

struct IMFSourceReader;

/**
 * 動画（mp4。H.264）を 1 本流して、画面いっぱいに 2D で描く係（タイトルのオープニングで使う）
 * k2Engine には動画を流す仕組みがないので、Windows の Media Foundation（IMFSourceReader）で 1 コマずつ BGRA の絵にして、
 * 自分で作ったテクスチャへ写し、Sprite で描く。音は動画に入れず、別の WAV を nsSound で鳴らす
 *
 * 流れ: Open → 毎フレーム Update（時間を進め、追いついたコマを CPU 側の板へ写す）→ Draw（GPU のテクスチャへ写す命令を積み、描く予約をする）
 * 開けなかったとき（ファイルがない・読めない形式）は IsEnd が最初から true になるので、呼ぶ側は飛ばしてそのまま進めばよい
 */
class MoviePlayer : public IRenderer
{
public:
	~MoviePlayer();

	/**
	 * 動画を開いて、最初から流す準備をする。1 つの MoviePlayer で 1 回だけ呼ぶ（中の Sprite は作り直せないため）
	 * @param filePath	動画のファイル（Assets/movie/〜.mp4 のような、実行ファイルのフォルダからの位置）
	 * @return			開けたら true
	 */
	bool Open(const wchar_t* filePath);
	/** 時間を dt 秒進め、その時間までのコマを読む。毎フレーム呼ぶ */
	void Update(const float dt);
	/** 今のコマを画面いっぱいに描く予約をする（Render から毎フレーム呼ぶ。呼ばなかったフレームは出ない） */
	void Draw();
	/** 最後まで流したか（開けなかったときも true） */
	bool IsEnd() const { return m_isEnd; }
	/** 動画を閉じる（読む係・写すための板を片付ける）。流し終わったら呼んで、デコーダーとメモリを早めに返す */
	void Close();

private:
	/** 2D の描画のときに呼ばれる */
	void OnRender2D(RenderContext& rc) override;
	/** 次のコマを 1 つ読んで、CPU 側の入れ物（m_frame）へ写す。最後まで読んだら m_isEnd を true にする */
	void ReadFrame();
	/** 描くテクスチャと、写すための板を作る（大きさが分かった後に 1 回） */
	bool CreateTextures();

private:
	static constexpr int UPLOAD_BUFFER_NUM = 2;	///< 写すための板の数（GPU が前のフレームの板を読んでいる間に、もう一方へ書く）

	IMFSourceReader* m_reader = nullptr;		///< 動画を読む係（Media Foundation）
	bool m_isMfStarted = false;					///< MFStartup を呼んだか（Close で MFShutdown を呼ぶため）
	int m_width = 0;							///< 動画の幅（ピクセル。デコーダーが下に詰め物を足していても、見せる大きさ）
	int m_height = 0;							///< 動画の高さ
	float m_time = 0.0f;						///< 流し始めてからの秒数
	float m_nextFrameTime = 0.0f;				///< 次に読むコマを出す時間（秒）
	bool m_isEnd = false;						///< 最後まで流したか
	bool m_hasFrame = false;					///< 1 コマでも読めたか（読めるまでは描かない）
	bool m_isFrameDirty = false;				///< 新しいコマを板へ写したが、まだテクスチャへ写していないか

	ID3D12Resource* m_texture = nullptr;		///< 描くテクスチャ（GPU 側。B8G8R8A8）
	D3D12_RESOURCE_STATES m_textureState = D3D12_RESOURCE_STATE_COPY_DEST;	///< m_texture の今の状態
	ID3D12Resource* m_uploadBuffers[UPLOAD_BUFFER_NUM] = {};	///< CPU から書く板（UPLOAD ヒープ）
	int m_uploadIndex = 0;						///< 最後にコマを書いた板の番号
	std::vector<uint32_t> m_frame;				///< 最後に読んだコマ（CPU 側。BGRA。Draw で板へ写す）
	D3D12_PLACED_SUBRESOURCE_FOOTPRINT m_footprint = {};		///< 板の中の並び（1 行のバイト数は 256 の倍数にそろう）
	Texture m_textureView;						///< m_texture を Sprite に渡すための入れ物
	Sprite m_sprite;							///< 画面いっぱいの板
	bool m_isSpriteReady = false;				///< m_sprite を作ったか
};
