// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CXGraphicsSubsystem.generated.h"

/** 그래픽 프리셋(.claude/Plans/그래픽 설정 기획.md 3장). Custom은 어느 프리셋과도 다른 값 묶음(선택 불가, 표시용). */
UENUM()
enum class ECXGraphicsPreset : uint8
{
	Performance,
	Balanced,
	Quality,
	Custom
};

/**
 *  그래픽 설정 서브시스템(PC 로컬 설정 — 복제 없음).
 *  - 프리셋/개별 항목(렌더 스케일, 텍스처, 그림자, 조명)을 UGameUserSettings 스케일러빌리티로 적용하고
 *    VRAM 보호용 텍스처 풀 상한(r.Streaming.PoolSize / LimitPoolSizeToVRAM=1)을 함께 건다.
 *  - 첫 실행(bGraphicsAutoDetectDone=false) 때 전용 VRAM만 보고 프리셋을 자동 선택한다.
 *  - 콘솔: CXGfxState / CXGfxPreset / CXGfxFakeVram / CXGfxAutoDetect
 */
UCLASS()
class UCXGraphicsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// --- 프리셋 / 개별 항목 ---
	void ApplyPreset(ECXGraphicsPreset Preset);
	ECXGraphicsPreset IdentifyPreset() const;

	int32 GetRenderScalePercent() const;
	void SetRenderScalePercent(int32 Percent);
	/** 1 LOW / 2 MEDIUM / 3 HIGH */
	int32 GetTextureLevel() const;
	void SetTextureLevel(int32 Level);
	int32 GetShadowLevel() const;
	void SetShadowLevel(int32 Level);
	int32 GetLightingLevel() const;
	void SetLightingLevel(int32 Level);

	// --- 자동 설정 ---
	/** 전용 VRAM(MB). 모르면 0. CXGfxFakeVram이 있으면 그 값. */
	int32 GetDedicatedVramMB() const;
	static ECXGraphicsPreset PresetForVram(int32 VramMB);
	/** VRAM으로 프리셋 선택 + 해상도(바탕화면)/창 모드(BORDERLESS)/60fps/VSync OFF 초기화. 저장까지. */
	ECXGraphicsPreset RunAutoDetect();
	void SetFakeVramMB(int32 VramMB) { FakeVramMB = VramMB; }

	// --- 해상도 목록(1280x720 이상, 바탕화면 이하) ---
	const TArray<FIntPoint>& GetResolutions() const { return Resolutions; }
	int32 FindResolutionIndex(const FIntPoint& Res);

	FString DescribeState() const;
	static const TCHAR* PresetName(ECXGraphicsPreset Preset);

private:
	void BuildResolutionList();
	/** 현재 텍스처 단계에 맞는 풀 상한을 건다(LimitPoolSizeToVRAM=1 강제). */
	void ApplyProtectiveCVars();
	static int32 PoolSizeForTextureLevel(int32 Level);

	TArray<FIntPoint> Resolutions;

	int32 FakeVramMB = -1;
};
