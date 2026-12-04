#include "WarpHole.h"

#include <algorithm>
#include <cmath>

#include "../../Common/Shader/WarpHoleShader.h"

WarpHole::WarpHole(float radius) :
	ActorBase(),
	RADIUS(radius),
	state(STATE::Inactive),
	faceDir(0.0f, 0.0f, 1.0f),
	isBillboard(true),
	openFrame(1.0f),
	closeFrame(1.0f),
	timer(0.0f),
	scaleRate(0.0f),
	openRate(0.0f),
	closeStartScale(1.0f),
	closeStartOpen(1.0f),
	elapsed(0.0f),
	warpShader(nullptr)
{
	// 板ポリの三角形2枚（0:左上 1:右上 2:左下 3:右下）
	indices[0] = 0; indices[1] = 1; indices[2] = 2;
	indices[3] = 2; indices[4] = 1; indices[5] = 3;

	for (int i = 0; i < 4; i++) { vertices[i] = VERTEX3DSHADER(); }
}

WarpHole::~WarpHole()
{
	if (warpShader != nullptr)
	{
		warpShader->Release();
		delete warpShader;
		warpShader = nullptr;
	}
}

void WarpHole::Load(void)
{
	// ここでは何もしない
	// Load は読み込み用の別スレッドから呼ばれることがあり、
	// そこでシェーダーや定数バッファを作ると描画とロックを取り合って固まる。
	// → シェーダーの準備は、メインスレッドで動く SubDraw の最初の1回でやる
}

void WarpHole::SubInit(void)
{
	ForceDeactivate();
}

void WarpHole::Open(const Vector3& pos, const Vector3& faceDir, float frame)
{
	trans.pos = pos;

	// 長さ0ならビルボード
	isBillboard = (faceDir.LengthSq() < 0.0001f);
	if (!isBillboard) { this->faceDir = faceDir.Normalized(); }

	openFrame = (frame > 0.0f) ? frame : 1.0f;

	timer = 0.0f;
	scaleRate = 0.0f;
	openRate = 0.0f;

	SetIsDraw(true);

	state = STATE::Opening;
}

void WarpHole::Close(float frame)
{
	// 使っていない・もう閉じかけているなら何もしない
	if (state == STATE::Inactive || state == STATE::Closing) { return; }

	closeFrame = (frame > 0.0f) ? frame : 1.0f;

	// 今の大きさから縮める
	closeStartScale = scaleRate;
	closeStartOpen = openRate;
	timer = 0.0f;

	state = STATE::Closing;
}

void WarpHole::ForceDeactivate(void)
{
	state = STATE::Inactive;
	timer = 0.0f;
	scaleRate = 0.0f;
	openRate = 0.0f;

	SetIsDraw(false);
}

void WarpHole::SubUpdate(void)
{
	if (state == STATE::Inactive) { return; }

	const float timeScale = GetTimeScale();

	// シェーダー用の時間（秒）。スローもそのまま効く
	elapsed += timeScale / 60.0f;

	timer += timeScale;

	switch (state) {

	case STATE::Opening:
	{
		const float t = std::clamp(timer / openFrame, 0.0f, 1.0f);

		// 大きさは少し行き過ぎてから戻る、明るさは素直に
		scaleRate = EaseOutBack(t);
		openRate = t;

		if (timer >= openFrame) {
			scaleRate = 1.0f;
			openRate = 1.0f;
			timer = 0.0f;
			state = STATE::Stay;
		}
		break;
	}

	case STATE::Stay:
		break;

	case STATE::Closing:
	{
		const float t = std::clamp(timer / closeFrame, 0.0f, 1.0f);

		// 最初ゆっくり、最後に一気にしぼむ
		scaleRate = closeStartScale * (1.0f - t * t);
		openRate = closeStartOpen * (1.0f - t);

		if (timer >= closeFrame) { ForceDeactivate(); }
		break;
	}

	default:
		break;
	}
}

void WarpHole::SubDraw(void)
{
	if (state == STATE::Inactive) { return; }

	// 初めて描くときにシェーダーを準備（メインスレッドなので安全）
	if (warpShader == nullptr)
	{
		warpShader = new WarpHoleShader();
		warpShader->Init();
	}

	const float size = RADIUS * scaleRate;
	if (size <= 1.0f) { return; }

	BuildVertices(size);

	// ===== シェーダーに値を渡す =====
	warpShader->SetTime(elapsed);
	warpShader->SetOpenRate(openRate);

	// ===== 描画設定 =====
	warpShader->Apply();

	// 奥のものには隠れるけど、自分はZを書かない
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);

	// 裏からも見えるように
	SetUseBackCulling(FALSE);

	// 加算で光らせる
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);

	DrawPolygonIndexed3DToShader(vertices, 4, indices, 2);

	// ===== 元に戻す =====
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);

	warpShader->ResetApply();
}

void WarpHole::BuildVertices(float size)
{
	VECTOR right;
	VECTOR up;
	VECTOR norm;

	if (isBillboard)
	{
		// カメラの右・上をそのまま使う
		right = GetCameraRightVector();
		up = GetCameraUpVector();
		norm = VScale(GetCameraFrontVector(), -1.0f);
	}
	else
	{
		// faceDir に垂直な2本の軸を作る（真上・真下を向くときは基準を変える）
		norm = faceDir.ToVECTOR();
		const VECTOR base = (std::abs(norm.y) > 0.99f) ? VGet(0.0f, 0.0f, 1.0f) : VGet(0.0f, 1.0f, 0.0f);
		right = VNorm(VCross(base, norm));
		up = VNorm(VCross(norm, right));
	}

	const VECTOR r = VScale(right, size);
	const VECTOR u = VScale(up, size);
	const VECTOR c = trans.pos.ToVECTOR();

	// 0:左上 1:右上 2:左下 3:右下
	const VECTOR pos[4] =
	{
		VAdd(VSub(c, r), u),
		VAdd(VAdd(c, r), u),
		VSub(VSub(c, r), u),
		VSub(VAdd(c, r), u),
	};
	const float uvTable[4][2] =
	{
		{ 0.0f, 0.0f },
		{ 1.0f, 0.0f },
		{ 0.0f, 1.0f },
		{ 1.0f, 1.0f },
	};

	for (int i = 0; i < 4; i++)
	{
		VERTEX3DSHADER& v = vertices[i];
		v.pos = pos[i];
		v.spos.x = 0.0f; v.spos.y = 0.0f; v.spos.z = 0.0f; v.spos.w = 1.0f;
		v.norm = norm;
		v.tan = VGet(0.0f, 0.0f, 0.0f);
		v.binorm = VGet(0.0f, 0.0f, 0.0f);
		v.dif = GetColorU8(255, 255, 255, 255);
		v.spc = GetColorU8(0, 0, 0, 0);
		v.u = uvTable[i][0];
		v.v = uvTable[i][1];
		v.su = v.u;
		v.sv = v.v;
	}
}

float WarpHole::EaseOutBack(float t)const
{
	const float c1 = 1.70158f;
	const float c3 = c1 + 1.0f;
	const float x = t - 1.0f;
	return 1.0f + c3 * x * x * x + c1 * x * x;
}
