#include "ParaseilMotionController.h"

#include <algorithm>
#include <cmath>
#include "../../../Manager/TimeScale/TimeScale.h"

#pragma region 移動制御

void ParaseilMotionController::Update(float timeScale)
{
    if (!physicsBody || physicsBody->IsFrozen() || timeScale <= 0.0f) return;
    if (physicsBody->GetMode() != PhysicsBody::MotionMode::Character) return;

    // パラセールを開いてないときはなにもしない。
    if (!IsParaseiled()) { return; }

    Vector3 velocity = physicsBody->GetVelocity();

    //  水平方向でゆっくり減速 airDrag＊時間によりマイナスされる。
    // 入力が決まっているとき
    const float speed = std::sqrt(velocity.x * velocity.x + velocity.z * velocity.z);
    if (speed > 0.0f && !hasInput) {
        const float remaining = speed - airDrag * timeScale;
        const float ratio = remaining > 0.0f ? remaining / speed : 0.0f;

        velocity.x *= ratio;
        velocity.z *= ratio;
    }

    // 垂直方向は重力によりゆっくり下がっていく上限で止める
    velocity.y -= glideGravity * timeScale;
    if (velocity.y < -maxFallSpeed) { velocity.y = -maxFallSpeed; }

    physicsBody->SetVelocity(velocity);

    // 入力フレームは使い切り
    hasInput = false;
}
void ParaseilMotionController::ApplyInput(const Vector3& inputDirection)
{
    // パラセールを開いてないときはなにもしない。
    if (!IsParaseiled()) { return; }

    if (!physicsBody) return;
    PhysicsBody& body = *physicsBody;
    // 持ち主の時間倍率
    const float timeScale = CurrentTimeScale();
    // 物理停止中・時間停止中は処理しない
    if (body.IsFrozen() || timeScale <= 0.0f) return;

    // 入力を受け付け
    Vector3 input(inputDirection);
    input.y = 0.0f;

    // 入力の判定
    hasInput = input.LengthSq() > 0.0001f;
    
    // 現在の速度を取得
    Vector3 v = body.GetVelocity();
    Vector3 horizontal(v.x, 0.0f, v.z);

    // 現在の水平移動速度を取得
    const float speed = horizontal.Length();

    // 高速移動中か判定
    const bool highSpeed = speed > momentumThreshold;

    // パラセール状態の加速度を計算
    const float accel =
        airAcceleration * (highSpeed ? momentumSteering : 1.0f) * timeScale;

    // 高速移動中の場合
    // 勢いを保ったまま少し曲げる
    if (highSpeed)
    {
        // 入力がある場合のみ弱い加速度を加算
        if (input.Length() > 0.0001f)
        {
            horizontal += input * accel;

            // 曲がるのはOKだが、速さは増やさないようにする
            // 減速はUpdateに任せる
            const float newSpeed = horizontal.Length();
            if (newSpeed > speed) {
                horizontal *= (speed / newSpeed);
            }
        }
    }
    // 通常移動中の場合 
    // 入力方向に進む。
    else
    {
        const Vector3 target = input * moveSpeed;

        // 現在速度から目標速度への差を計算
        Vector3 delta = target - horizontal;

        // 速度差の大きさを取得
        const float len = delta.Length();

        // 1フレームあたりの加速度に制限
        if (len > accel && len > 0.0001f)
        {
            delta *= (accel / len);
        }

        // 目標速度へ向けて加減速
        horizontal += delta;
    }

    // 入力方向へ近い回り方へ回す
    if (hasInput) {
        RotateTowards(input, timeScale);
    }

    // 水平方向の速度を反映
    v.x = horizontal.x;
    v.z = horizontal.z;

    // 更新した速度を設定
    body.SetVelocity(v);

}

void ParaseilMotionController::SetHorizontalVelocity(const Vector3& horizontal)
{
    if (!physicsBody || physicsBody->IsFrozen()) return;

    Vector3 v = physicsBody->GetVelocity();
    v.x = horizontal.x;
    v.z = horizontal.z;
    physicsBody->SetVelocity(v);
}

void ParaseilMotionController::SetVerticalVelocity(float y)
{
    if (!physicsBody || physicsBody->IsFrozen()) return;

    Vector3 v = physicsBody->GetVelocity();
    v.y = y;
    physicsBody->SetVelocity(v);
}

void ParaseilMotionController::FaceDirection(const Vector3& direction)
{
    const float timeScale = CurrentTimeScale();
    if (timeScale <= 0.0f) return;
    RotateTowards(direction, timeScale);
}

void ParaseilMotionController::Brake(float decelerationPerFrame)
{
    if (!physicsBody || physicsBody->IsFrozen()) return;

    const float timeScale = CurrentTimeScale();
    if (timeScale <= 0.0f) return;

    Vector3 v = physicsBody->GetVelocity();
    const float speed = std::sqrt(v.x * v.x + v.z * v.z);
    if (speed <= 0.0f) return;

    const float remaining = speed - decelerationPerFrame * timeScale;
    const float ratio = remaining > 0.0f ? remaining / speed : 0.0f;

    v.x *= ratio;
    v.z *= ratio;
    physicsBody->SetVelocity(v);
}

void ParaseilMotionController::ApplyImpulse(const Vector3& impulse)
{
    if (!physicsBody || physicsBody->IsFrozen()) return;

    // 開いてないときは受けない
    if (!IsParaseiled()) return;

    // 上昇気流に乗ったとき速度を付与する。
    physicsBody->AddVelocity(impulse);

}

void ParaseilMotionController::OnOpen(void)
{
    // 現在の向きからyawを取り出す
    if (transform) {
        const Vector3 fwd = transform->rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f));
        yaw = atan2f(fwd.x, fwd.z);
    }

    if (!physicsBody)return;
    Vector3 v = physicsBody->GetVelocity();

    // 落下中だけ止める
    if (v.y < 0.0f) v.y = 0.0f;

    physicsBody->SetVelocity(v);
}

void ParaseilMotionController::ApplyWind(const Vector3& force, float maxRiseSpeed)
{
    if (!physicsBody || physicsBody->IsFrozen()) return;

    // 開いてないときは気流に乗れない
    if (!IsParaseiled()) return;

    // 持ち主の時間倍率（スロー中は気流の効きもゆっくりにする）
    const float timeScale = CurrentTimeScale();
    if (timeScale <= 0.0f) return;

    // 風力がなければ何もしない（ベクトルなので長さで判定）
    if (force.LengthSq() <= 0.0001f) return;

    const float forceLen = std::sqrt(force.LengthSq());
    const Vector3 dir = force / forceLen;

    // 現在の速度
    Vector3 v = physicsBody->GetVelocity();

    // 風向きの進んでいる成分
    const float current = v.Dot(dir);

    // すでに上限の速さで動いているなら、これ以上足さない
    if (current >= maxRiseSpeed) return;

    // 今フレームに足す風向きの速度
    float add = forceLen *timeScale;

    // 足すと上限を超える場合は、上限ぴったりになる分だけ足す
    if (current + add > maxRiseSpeed) { add = maxRiseSpeed - current; }

    v += dir * add;
    physicsBody->SetVelocity(v);

}

void ParaseilMotionController::RotateTowards(const Vector3& direction, float timeScale)
{
    if (!transform) return;

    const Vector3 flat(direction.x, 0.0f, direction.z);
    if (flat.LengthSq() <= 0.0001f) return;

    // 目的方向 targetYaw
    const float targetYaw = atan2f(flat.x, flat.z);

    // 差を -π〜π に折り返す
    float diff = targetYaw - yaw;
    while (diff > DX_PI_F) diff -= DX_TWO_PI_F;
    while (diff < -DX_PI_F) diff += DX_TWO_PI_F;

    // 1フレームで回せる角度の制限
    const float maxStep = turnRate * timeScale;
    if (diff > maxStep) diff = maxStep;
    if (diff < -maxStep) diff = -maxStep;

    yaw += diff;

    // yaw自体も-π∼πに保つ
    if (yaw > DX_PI_F) yaw -= DX_TWO_PI_F;
    if (yaw < -DX_PI_F) yaw += DX_TWO_PI_F;

    transform->SetRotation(Quaternion::FromRotationY(yaw));
}

#pragma endregion
